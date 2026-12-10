#!/usr/bin/env python3
"""Console série de la NUCLEO-N657X0-Q (USART1 / PE5 -> ST-Link VCP, 460800 8N1).

Affiche les messages du firmware en couleur et met en forme les résultats
d'inférence (protocole RESULT / OUTi / TIME_US / End, cf. README firmware §9) :
chiffre prédit, probabilités par classe sous forme de barres, temps NPU.

Usage :
    venv/bin/python tools/console.py              # port détecté automatiquement
    venv/bin/python tools/console.py --raw        # affichage brut, sans mise en forme
    venv/bin/python tools/console.py --port /dev/ttyACM0 --log session.txt

Journal : chaque session est enregistrée automatiquement dans
tools/logs/console_AAAAMMJJ_HHMMSS.log, et copiée dans tools/logs/latest.log
(écrasé à chaque lancement, pratique pour le relire). --no-log pour désactiver.

    # Flash guidé (indique quand changer les jumpers), puis console :
    venv/bin/python tools/console.py --flash             # flashe build/nor_image.bin
    venv/bin/python tools/console.py --build --flash     # make, puis flash
    venv/bin/python tools/console.py --flash --weights   # + poids NPU (network_data.hex)
    venv/bin/python tools/console.py --replug            # coupure d'alimentation guidée seule

    # Reconstitution des tracés en direct (fenêtre matplotlib, cf. trace_view.py) :
    venv/bin/python tools/console.py --plot              # une figure par inférence
    venv/bin/python tools/console.py --save              # + touches 0-9 : enregistre le
                                                         #   tracé dans user_dataset/<chiffre>/

    # Session d'étiquetage guidée (chiffre demandé à l'écran, ordre aléatoire) :
    venv/bin/python tools/console.py --label             # 5 essais par chiffre 0-9
    venv/bin/python tools/console.py --label --repeat 10 --digits 069

Après chaque flash, le script fait débrancher puis rebrancher l'USB : un
simple RESET ne suffit pas, XSPI2 reste bloqué (NOR BUSY, « NOR tentative
A/B/C failed ») tant que la carte n'a pas été mise hors tension
(cf. memory/bringup_stm32n6_console_horloges.md §12). Le script détecte
le débranchement et le rebranchement du ST-Link tout seul.

Quitter : Ctrl+C.
"""

import argparse
import datetime as dt
import glob
import os
import re
import shutil
import subprocess
import sys
import select
import time
from pathlib import Path
from types import SimpleNamespace

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    sys.exit("pyserial manquant : venv/bin/python -m pip install pyserial")

BAUDRATE = 460800
ST_VID = 0x0483

sys.path.insert(0, str(Path(__file__).resolve().parent))
from stai_quant import read_quant  # noqa: E402

# Quantification de la sortie du modèle (Softmax int8) : p = (q - zp) * scale
OUT_SCALE, OUT_ZERO_POINT = read_quant("OUT_1", 0.00390625, -128)

# Couleurs ANSI
RESET = "\033[0m"
BOLD = "\033[1m"
DIM = "\033[2m"
RED = "\033[31m"
GREEN = "\033[32m"
YELLOW = "\033[33m"
BLUE = "\033[34m"
CYAN = "\033[36m"

RE_RESULT = re.compile(r"^RESULT:\s*(\d+)")
RE_OUT = re.compile(r"^OUT(\d+):\s*(\S+)")
RE_TIME = re.compile(r"^TIME_US:\s*(\d+)")
RE_SAMPLE = re.compile(r"^x:\s*(-?\d+)\s+y:\s*(-?\d+)")
RE_DIR = re.compile(r"^DIR:\s*(normal|inverse)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)")
RE_PRED = re.compile(r"^PRED:\s*(\?|\d+)\s+(\d+)")


# ----------------------------------------------------------------------
# Build + flash
# ----------------------------------------------------------------------
REPO = Path(__file__).resolve().parent.parent
FW_DIR = REPO / "nucleo_stm32n657_xspiboot"
NOR_IMAGE = FW_DIR / "build" / "nor_image.bin"
WEIGHTS_HEX = REPO / "deployment" / "network_data.hex"
WEIGHTS_BIN = REPO / "deployment" / "network_data.xSPI2.bin"
try:
    WEIGHTS_SIGNATURE = " ".join(f"{b:02x}" for b in WEIGHTS_BIN.read_bytes()[:4])
except OSError:
    WEIGHTS_SIGNATURE = "?"
LOG_DIR = Path(__file__).resolve().parent / "logs"
APP_ADDR = "0x70000000"
LOADER_NAME = "MX25UM51245G_STM32N6570-NUCLEO.stldr"

CLI_CANDIDATES = [
    "/tools/ST/STM32CubeProgrammer/bin/STM32_Programmer_CLI",
    os.path.expanduser("~/STMicroelectronics/STM32Cube/STM32CubeProgrammer/bin/STM32_Programmer_CLI"),
    "/opt/st/stm32cubeide_*/plugins/*cubeprogrammer*/tools/bin/STM32_Programmer_CLI",
    r"C:\Program Files\STMicroelectronics\STM32Cube\STM32CubeProgrammer\bin\STM32_Programmer_CLI.exe",
    r"C:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins\*cubeprogrammer*\tools\bin\STM32_Programmer_CLI.exe",
]
MAKE_CANDIDATES = [
    r"C:\ST\STM32CubeIDE_*\STM32CubeIDE\plugins\*externaltools.make*\tools\bin\make.exe",
]


def find_tool(name, candidates):
    path = shutil.which(name)
    if path:
        return path
    for pattern in candidates:
        hits = sorted(glob.glob(pattern))
        if hits:
            return hits[-1]
    return None


def ask(message):
    """Affiche une consigne et attend Entrée (Ctrl+C pour annuler)."""
    input(f"\n{BOLD}{YELLOW}➜ {message}{RESET}\n  {DIM}puis Entrée…{RESET} ")


def st_link_ports():
    """Ports série du ST-Link (VID ST) actuellement présents."""
    return [p.device for p in list_ports.comports() if p.vid == ST_VID]


def wait_until(condition, timeout):
    """Attend que condition() soit vraie ; False si le délai est dépassé."""
    t0 = time.monotonic()
    while time.monotonic() - t0 < timeout:
        if condition():
            return True
        time.sleep(0.3)
    return False


def power_cycle():
    """Coupure d'alimentation guidée (débrancher / rebrancher l'USB du ST-Link).

    Nécessaire après un flash en mode dev ou un plantage : XSPI2 reste
    bloqué (NOR BUSY) tant que la carte est alimentée, même après RESET.
    Le débranchement et le rebranchement sont détectés via le port série
    du ST-Link ; si la détection ne marche pas, on retombe sur Entrée.
    """
    print(f"\n{BOLD}{YELLOW}➜ Débranche le câble USB de la carte "
          f"(coupure d'alimentation complète, pour débloquer la NOR){RESET}", flush=True)
    if not st_link_ports():
        # ST-Link non détecté (autre OS, pilote…) : guidage manuel.
        ask("Débranche l'USB, attends 2 s, rebranche-le")
        return
    if wait_until(lambda: not st_link_ports(), 120):
        print(f"  {GREEN}✔ Carte débranchée{RESET}", flush=True)
        time.sleep(2)   # laisse les condensateurs se décharger
    else:
        ask("Carte toujours détectée : débranche bien l'USB, puis rebranche-le")
        return

    print(f"{BOLD}{YELLOW}➜ Rebranche le câble USB{RESET}", flush=True)
    if wait_until(st_link_ports, 300):
        print(f"  {GREEN}✔ Carte rebranchée ({', '.join(st_link_ports())}){RESET}", flush=True)
        time.sleep(1)   # le port série met un peu de temps à être utilisable
    else:
        ask("Carte non détectée : rebranche l'USB")


def run_make():
    make = find_tool("make", MAKE_CANDIDATES)
    if make is None:
        sys.exit(f"{RED}make introuvable{RESET}")
    print(f"{CYAN}Compilation du firmware…{RESET}", flush=True)
    res = subprocess.run([make, "-C", str(FW_DIR)], capture_output=True, text=True)
    if res.returncode != 0:
        print(res.stdout[-3000:], res.stderr[-3000:], sep="\n")
        sys.exit(f"{BOLD}{RED}Échec de la compilation{RESET}")
    size = NOR_IMAGE.stat().st_size if NOR_IMAGE.exists() else 0
    print(f"{GREEN}Compilation OK{RESET} {DIM}nor_image.bin : {size} octets{RESET}")


def run_programmer(cli, loader, args, label):
    """Lance STM32_Programmer_CLI ; True si l'opération est vérifiée."""
    cmd = [cli, "-c", "port=SWD", "mode=UR", "reset=HWrst", "-el", loader] + args
    print(f"{CYAN}{label}…{RESET}", flush=True)
    res = subprocess.run(cmd, capture_output=True, text=True)
    out = re.sub(r"\x1b\[[0-9;]*m", "", res.stdout + res.stderr)
    ok = res.returncode == 0 and "verified successfully" in out
    if ok:
        print(f"{GREEN}✔ {label} : écrit et vérifié{RESET}")
    else:
        errors = [l.strip() for l in out.splitlines() if "Error" in l]
        print(f"{BOLD}{RED}✘ {label} : échec{RESET}")
        for l in dict.fromkeys(errors):
            print(f"  {RED}{l}{RESET}")
        if any("erase" in l or "CONNECT" in l for l in errors):
            print(f"  {YELLOW}Vérifie que BOOT1 (JP2) est bien sur 2-3 (mode dev) "
                  f"et que la carte est branchée. Si c'est le cas, débranche et "
                  f"rebranche l'USB (cible bloquée).{RESET}")
    return ok


def flash(with_weights):
    cli = find_tool("STM32_Programmer_CLI", CLI_CANDIDATES)
    if cli is None:
        sys.exit(f"{RED}STM32_Programmer_CLI introuvable (installer STM32CubeProgrammer){RESET}")
    loader = str(Path(cli).parent / "ExternalLoader" / LOADER_NAME)
    if not os.path.exists(loader):
        sys.exit(f"{RED}Loader externe introuvable : {loader}{RESET}")
    if not NOR_IMAGE.exists():
        sys.exit(f"{RED}{NOR_IMAGE} absent : lancer avec --build{RESET}")

    ask("Mets BOOT1 (JP2) sur 2-3 (mode dev, BOOT0 reste sur 1-2)")
    while True:
        # Écrit seulement les secteurs couverts par le fichier : les poids NPU
        # à 0x70380000 ne sont jamais effacés (pas d'effacement complet).
        ok = run_programmer(cli, loader, ["-d", str(NOR_IMAGE), APP_ADDR, "-v"],
                            "Flash de l'app (nor_image.bin @ 0x70000000)")
        if ok and with_weights:
            ok = run_programmer(cli, loader, ["-d", str(WEIGHTS_HEX), "-v"],
                                "Flash des poids (network_data.hex @ 0x70380000)")
        if ok:
            break
        ask("Corrige le problème (jumpers, câble) pour réessayer, ou Ctrl+C pour abandonner")

    ask("Remets BOOT1 (JP2) sur 1-2 (boot NOR)")
    power_cycle()
    print(f"{GREEN}Ouverture de la console : appuie sur RESET quand elle est connectée "
          f"(la carte démarre avant que l'USB soit prêt).{RESET}\n")


def now():
    return dt.datetime.now().strftime("%H:%M:%S.%f")[:-3]


def find_port():
    """Retourne le port du ST-Link (VID ST), sinon le premier ttyACM/COM."""
    ports = list(list_ports.comports())
    for p in ports:
        if p.vid == ST_VID:
            return p.device
    for p in ports:
        if "ACM" in p.device or p.device.upper().startswith("COM"):
            return p.device
    return None


class SessionLog:
    """Écrit chaque ligne (horodatée) dans le journal de session et dans latest.log."""

    def __init__(self, path):
        LOG_DIR.mkdir(exist_ok=True)
        self.files = [open(path, "a", encoding="utf-8")]
        if Path(path).resolve() != (LOG_DIR / "latest.log").resolve():
            self.files.append(open(LOG_DIR / "latest.log", "w", encoding="utf-8"))
        self.path = path

    def write(self, line):
        stamp = dt.datetime.now().strftime("%H:%M:%S.%f")[:-3]
        for f in self.files:
            f.write(f"{stamp} {line}\n")
            f.flush()

    def close(self):
        for f in self.files:
            f.close()



class TerminalKeys:
    """Lit les touches tapées dans le terminal, sans attendre Entrée.

    Les touches de la fenêtre matplotlib dépendent du focus clavier, qui ne
    suit pas toujours (selon le gestionnaire de fenêtres) : le terminal de la
    console, lui, reçoit toujours le clavier. Ctrl+C reste actif (mode cbreak).
    """

    KEYS = {"\x7f": "backspace", "\x08": "backspace", "u": "backspace",
            "\x1b[D": "left", "\x1b[C": "right", "p": "left", "n": "right"}

    def __init__(self):
        self.old = None
        if not sys.stdin.isatty():
            return
        try:
            import termios
            import tty
            self.termios = termios
            self.old = termios.tcgetattr(sys.stdin)
            tty.setcbreak(sys.stdin.fileno())
        except (ImportError, OSError):
            self.old = None

    def poll(self):
        """Renvoie la liste des touches tapées depuis le dernier appel."""
        if self.old is None:
            return []
        data = ""
        while select.select([sys.stdin], [], [], 0)[0]:
            chunk = os.read(sys.stdin.fileno(), 64).decode("utf-8", errors="ignore")
            if not chunk:
                break
            data += chunk
        keys = []
        i = 0
        while i < len(data):
            if data.startswith("\x1b[", i) and i + 2 < len(data):
                seq = data[i:i + 3]
                i += 3
            else:
                seq = data[i]
                i += 1
            if seq in self.KEYS:
                keys.append(self.KEYS[seq])
            elif seq.isdigit():
                keys.append(seq)
        return keys

    def restore(self):
        if self.old is not None:
            self.termios.tcsetattr(sys.stdin, self.termios.TCSADRAIN, self.old)
            self.old = None

class Console:
    def __init__(self, raw, log_file, viewer=None):
        self.raw = raw
        self.log_file = log_file
        self.viewer = viewer      # TraceViewer (--plot) ou None
        self.parser = None
        if viewer is not None:
            from trace_view import TraceParser
            self.parser = TraceParser()
        self.raw_left = 0         # lignes restantes du bloc RAW
        self.label_done = False   # bilan d'étiquetage déjà affiché
        self.mode = None          # None, "infer" ou "send"
        self.outputs = {}         # index -> liste de valeurs int8
        self.pending_out = None   # index de la sortie dont on attend les valeurs
        self.time_us = None
        self.direction = None     # ligne DIR: (normal / inverse + détails)
        self.uncertain = False    # ligne PRED: ? (sous le seuil de confiance)
        self.samples = []
        self.nor_hint = False     # conseil « débrancher l'USB » déjà affiché

    def emit(self, text, color=""):
        print(f"{DIM}{now()}{RESET} {color}{text}{RESET}", flush=True)

    def log(self, line):
        if self.log_file:
            self.log_file.write(line)

    # ------------------------------------------------------------------
    def handle(self, line):
        self.log(line)
        self._handle(line)
        if self.parser is not None:
            trace = self.parser.feed(line)
            if trace is not None:
                try:
                    self.viewer.add(trace)
                except Exception as exc:   # la console doit continuer quoi qu'il arrive
                    self.emit(f"Affichage du tracé impossible : {exc}", RED)
                lab = self.viewer.labeler
                if lab is not None:
                    if self.viewer.message:
                        self.emit(self.viewer.message, BOLD + CYAN)
                    if lab.current is None and not self.label_done:
                        self.label_done = True
                        print(f"\n{BOLD}{GREEN}{lab.summary()}{RESET}\n", flush=True)
                    elif lab.current is not None:
                        self.emit(f"➜ {lab.prompt()}", BOLD + YELLOW)

    def _handle(self, line):
        if self.raw:
            print(line, flush=True)
            return

        # --- Bloc RAW (mesures brutes, APP_DUMP_RAW) : gardé dans le journal ---
        if self.raw_left > 0:
            self.raw_left -= 1
            return
        if line.startswith("RAW:"):
            try:
                self.raw_left = int(line.split()[1])
            except (IndexError, ValueError):
                self.raw_left = 0
            self.emit(f"RAW: {self.raw_left} mesures brutes (détail dans le journal)", DIM)
            return

        # --- Bloc d'inférence ---------------------------------------
        if self.mode == "infer":
            if self.pending_out is not None:
                try:
                    self.outputs[self.pending_out] = [int(v) for v in line.split()]
                except ValueError:
                    self.emit(f"valeurs illisibles : {line}", RED)
                self.pending_out = None
                return
            m = RE_OUT.match(line)
            if m:
                if m.group(2).startswith("<"):
                    self.emit(f"OUT{m.group(1)} : erreur côté carte", RED)
                else:
                    self.pending_out = int(m.group(1))
                return
            m = RE_TIME.match(line)
            if m:
                self.time_us = int(m.group(1))
                return
            if line == "End":
                self.show_inference()
                self.mode = None
                return

        # --- Bloc d'envoi de la séquence brute (mode capteur seul) ----
        if self.mode == "send":
            m = RE_SAMPLE.match(line)
            if m:
                self.samples.append((int(m.group(1)), int(m.group(2))))
                return
            if line == "End":
                self.show_samples()
                self.mode = None
                return

        # --- Lignes de décision du firmware (avant RESULT) -------------
        m = RE_DIR.match(line)
        if m:
            self.direction = m.groups()
            return
        m = RE_PRED.match(line)
        if m:
            self.uncertain = m.group(1) == "?"
            return

        # --- Début de bloc ------------------------------------------
        m = RE_RESULT.match(line)
        if m:
            self.mode = "infer"
            self.outputs, self.pending_out, self.time_us = {}, None, None
            return
        if line.startswith("Send state"):
            self.mode = "send"
            self.samples = []
            self.emit(line, BLUE)
            return

        # --- Messages simples ---------------------------------------
        if line.startswith("IN:"):
            # Entrée int8 envoyée au NPU (APP_DEBUG) : gardée entière dans le journal.
            self.emit(f"IN: {len(line.split()) - 1} valeurs int8 (détail dans le journal)", DIM)
        elif "ERROR" in line or "FAIL" in line or "failed" in line:
            self.emit(line, BOLD + RED)
            if ("NOR tentative" in line or "NOR_Init failed" in line) and not self.nor_hint:
                self.nor_hint = True
                self.emit("→ NOR bloquée : un RESET ne suffit pas. Débranche puis rebranche "
                          "l'USB (JP2 sur 1-2), puis appuie sur RESET. La console se "
                          "reconnecte toute seule.", BOLD + YELLOW)
        elif line.startswith("NOR @"):
            # Les 4 premiers octets des poids dépendent du modèle : on compare
            # au fichier flashé (deployment/network_data.xSPI2.bin).
            ok = line.rstrip().endswith(WEIGHTS_SIGNATURE)
            self.emit(line + ("   ✔ poids OK" if ok else
                              f"   ✘ poids attendus : {WEIGHTS_SIGNATURE} "
                              f"(reflasher avec --flash --weights)"),
                      GREEN if ok else BOLD + RED)
        elif line.endswith("state"):
            color = {"Acquire": YELLOW, "Save": YELLOW, "Infer": CYAN}.get(line.split()[0], BLUE)
            self.emit(line, color)
        elif line == "End":
            self.emit(line, DIM)
        else:
            self.emit(line)

    # ------------------------------------------------------------------
    def show_inference(self):
        print()
        if not self.outputs:
            self.emit("Inférence terminée sans sortie exploitable", RED)
            return
        q = self.outputs[min(self.outputs)]
        probs = [(v - OUT_ZERO_POINT) * OUT_SCALE for v in q]
        best = max(range(len(probs)), key=probs.__getitem__)
        t = f"{self.time_us} µs" if self.time_us is not None else "?"
        if self.uncertain:
            print(f"  {BOLD}{YELLOW}╔══ Incertain : {best} ?  ({probs[best] * 100:5.1f} %) "
                  f"→ retracez   temps NPU : {t}{RESET}")
        else:
            print(f"  {BOLD}{GREEN}╔══ Chiffre prédit : {best}  ({probs[best] * 100:5.1f} %)   "
                  f"temps NPU : {t}{RESET}")
        if self.direction is not None:
            d, pn, qn, pi, qi = self.direction
            if d == "inverse":
                print(f"  {BOLD}{CYAN}║ tracé à l'envers reconnu : lu à rebours {pi} ({qi} %), "
                      f"à l'endroit {pn} ({qn} %){RESET}")
            else:
                print(f"  {DIM}║ sens normal : {pn} ({qn} %) ; à rebours {pi} ({qi} %){RESET}")
        self.direction, self.uncertain = None, False
        for i, p in enumerate(probs):
            bar = "█" * round(p * 40)
            color = BOLD + GREEN if i == best else DIM
            print(f"  {color}║ {i} │{bar:<40}│ {p * 100:5.1f} %  (q={q[i]}){RESET}")
        print(f"  {BOLD}{GREEN}╚{'═' * 60}{RESET}\n", flush=True)

    def show_samples(self):
        n = len(self.samples)
        if n == 0:
            self.emit("Séquence vide", RED)
            return
        xs = [s[0] for s in self.samples]
        ys = [s[1] for s in self.samples]
        self.emit(f"Séquence reçue : {n} échantillons  "
                  f"x ∈ [{min(xs)}, {max(xs)}]  y ∈ [{min(ys)}, {max(ys)}]", BLUE)


def main():
    parser = argparse.ArgumentParser(description="Console série NUCLEO-N657 (460800 8N1)")
    parser.add_argument("--port", help="port série (défaut : détection du ST-Link)")
    parser.add_argument("--baud", type=int, default=BAUDRATE)
    parser.add_argument("--raw", action="store_true", help="affichage brut")
    parser.add_argument("--log", help="fichier journal (défaut : tools/logs/console_<date>.log)")
    parser.add_argument("--no-log", action="store_true", help="n'enregistre pas de journal")
    parser.add_argument("--build", action="store_true", help="compile le firmware (make) avant")
    parser.add_argument("--flash", action="store_true",
                        help="flash guidé de build/nor_image.bin avant d'ouvrir la console")
    parser.add_argument("--weights", action="store_true",
                        help="avec --flash : flashe aussi deployment/network_data.hex")
    parser.add_argument("--plot", action="store_true",
                        help="reconstitue chaque tracé dans une fenêtre (matplotlib)")
    parser.add_argument("--save", nargs="?", const="user_dataset", metavar="DOSSIER",
                        help="avec la fenêtre : touches 0-9 = enregistre le tracé comme ce "
                             "chiffre (défaut : user_dataset/) ; implique --plot")
    parser.add_argument("--label", action="store_true",
                        help="session d'étiquetage guidée : demande les chiffres à tracer et "
                             "enregistre chaque tracé (user_dataset/) ; implique --plot")
    parser.add_argument("--repeat", type=int, default=5,
                        help="avec --label : essais par chiffre (défaut 5)")
    parser.add_argument("--digits", default="0123456789",
                        help="avec --label : chiffres demandés (défaut 0123456789)")
    parser.add_argument("--replug", action="store_true",
                        help="coupure d'alimentation guidée (débrancher/rebrancher l'USB) "
                             "avant la console ; déjà incluse dans --flash")
    args = parser.parse_args()

    if os.name == "nt":
        os.system("")  # active les séquences ANSI dans la console Windows

    try:
        if args.build:
            run_make()
        if args.flash:
            flash(args.weights)
        elif args.replug:
            power_cycle()
    except KeyboardInterrupt:
        sys.exit(f"\n{DIM}Annulé.{RESET}")

    log_file = None
    if not args.no_log:
        path = args.log or LOG_DIR / f"console_{dt.datetime.now():%Y%m%d_%H%M%S}.log"
        log_file = SessionLog(path)
        image = (f"{NOR_IMAGE.stat().st_size} octets, "
                 f"{dt.datetime.fromtimestamp(NOR_IMAGE.stat().st_mtime):%Y-%m-%d %H:%M:%S}"
                 if NOR_IMAGE.exists() else "absente")
        log_file.write(f"=== Session console : build={args.build} flash={args.flash} "
                       f"weights={args.weights} replug={args.replug or args.flash} "
                       f"| nor_image.bin : {image} ===")
    viewer = None
    labeler = None
    if args.label and not args.save:
        args.save = "user_dataset"
    if args.plot or args.save or args.label:
        try:
            from trace_view import LabelSession, TraceViewer
            save_dir = (REPO / args.save) if args.save and not os.path.isabs(args.save) else args.save
            if args.label:
                labeler = LabelSession(save_dir, digits=args.digits, repeat=args.repeat)
            viewer = TraceViewer(save_dir=save_dir, labeler=labeler)
            viewer.on_message = lambda msg: print(f"{BOLD}{CYAN}{msg}{RESET}", flush=True)
            viewer.show_waiting()
            if labeler is not None:
                print(f"{BOLD}{CYAN}Session d'étiquetage : {len(labeler.queue)} tracés "
                      f"({args.repeat} par chiffre, ordre aléatoire){RESET}\n"
                      f"{BOLD}Touches à taper ICI, dans ce terminal :{RESET} "
                      f"Retour arrière (ou u) = annuler le dernier tracé, "
                      f"0-9 = corriger l'étiquette du tracé affiché, "
                      f"← / → (ou p / n) = historique, Ctrl+C = arrêter et voir le bilan.\n"
                      f"{BOLD}{YELLOW}➜ {labeler.prompt()}{RESET}")
            print(f"{CYAN}Fenêtre des tracés ouverte{RESET} {DIM}(← / → : historique, "
                  f"0-9 : exemples du dataset"
                  f"{', + enregistrement dans ' + str(save_dir) if save_dir else ''}){RESET}")
        except ImportError as exc:
            print(f"{YELLOW}Fenêtre des tracés indisponible ({exc}) : "
                  f"venv/bin/python -m pip install matplotlib{RESET}")
    console = Console(args.raw, log_file, viewer)

    keys = TerminalKeys() if viewer is not None else None

    def pump(interval):
        """Fenêtre réactive + touches tapées dans le terminal."""
        viewer.pump(interval)
        for key in keys.poll():
            try:
                viewer._on_key(SimpleNamespace(key=key))
            except Exception as exc:   # une touche ne doit jamais arrêter la console
                print(f"{RED}Touche « {key} » : {exc}{RESET}", flush=True)
                continue
            lab = viewer.labeler
            if key == "backspace" and lab is not None and lab.current is not None:
                print(f"{BOLD}{YELLOW}➜ {lab.prompt()}{RESET}", flush=True)

    def idle(seconds):
        """Attend en laissant la fenêtre des tracés réactive."""
        if viewer is None:
            time.sleep(seconds)
            return
        t_end = time.monotonic() + seconds
        while time.monotonic() < t_end:
            pump(0.05)

    print(f"{BOLD}Console NUCLEO-N657{RESET} — {args.baud} 8N1 — Ctrl+C pour quitter")
    print(f"{DIM}Appuie sur RESET pour voir le démarrage ; maintiens le bouton bleu "
          f"pendant le tracé.{RESET}\n")

    waiting_msg = False
    try:
        while True:
            port = args.port or find_port()
            if port is None:
                if not waiting_msg:
                    print(f"{YELLOW}Aucune carte détectée, en attente…{RESET}", flush=True)
                    waiting_msg = True
                idle(1)
                continue
            try:
                # Délai court avec la fenêtre : elle est rafraîchie entre deux lectures.
                timeout = 0.02 if viewer else 0.2
                with serial.Serial(port, args.baud, timeout=timeout) as ser:
                    print(f"{GREEN}Connecté à {port}{RESET}\n", flush=True)
                    if log_file:
                        log_file.write(f"=== Connecté à {port} ===")
                        print(f"{DIM}Journal : {log_file.path} (+ tools/logs/latest.log){RESET}\n",
                              flush=True)
                    waiting_msg = False
                    buf = b""
                    while True:
                        buf += ser.read(ser.in_waiting or 1)
                        while b"\n" in buf:
                            raw, buf = buf.split(b"\n", 1)
                            line = raw.decode("utf-8", errors="replace").strip("\r\x00 ")
                            if line:
                                console.handle(line)
                        if viewer is not None:
                            pump(0.01)
            except (serial.SerialException, OSError) as exc:
                # OSError (EIO) : la carte a disparu pendant ioctl() (in_waiting),
                # pyserial ne la convertit pas en SerialException.
                # Même traitement : on attend que le port revienne.
                print(f"{YELLOW}Port perdu ({exc}), reconnexion…{RESET}", flush=True)
                if log_file:
                    log_file.write(f"=== Port perdu ({exc}) ===")
                idle(1)
    except KeyboardInterrupt:
        print(f"\n{DIM}Fin de la console.{RESET}")
        if labeler is not None and not console.label_done:
            print(f"\n{BOLD}{GREEN}{labeler.summary()}{RESET}")
    finally:
        if keys is not None:
            keys.restore()
        if log_file:
            log_file.close()


if __name__ == "__main__":
    main()
