#!/usr/bin/env python3
"""Console série de la NUCLEO-N657X0-Q (USART6 -> ST-Link VCP, 460800 8N1).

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
import time
from pathlib import Path

try:
    import serial
    from serial.tools import list_ports
except ImportError:
    sys.exit("pyserial manquant : venv/bin/python -m pip install pyserial")

BAUDRATE = 460800
ST_VID = 0x0483

# Quantification de la sortie du modèle (Softmax int8) : p = (q - zp) * scale
OUT_SCALE = 0.00390625
OUT_ZERO_POINT = -128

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


# ----------------------------------------------------------------------
# Build + flash
# ----------------------------------------------------------------------
REPO = Path(__file__).resolve().parent.parent
FW_DIR = REPO / "nucleo_stm32n657_xspiboot"
NOR_IMAGE = FW_DIR / "build" / "nor_image.bin"
WEIGHTS_HEX = REPO / "deployment" / "network_data.hex"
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
                  f"et que la carte est branchée.{RESET}")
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

    ask("Remets BOOT1 (JP2) sur 1-2 (boot NOR), sans appuyer sur RESET")
    print(f"{GREEN}Ouverture de la console : appuie sur RESET quand elle est connectée.{RESET}\n")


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


class Console:
    def __init__(self, raw, log_file):
        self.raw = raw
        self.log_file = log_file
        self.mode = None          # None, "infer" ou "send"
        self.outputs = {}         # index -> liste de valeurs int8
        self.pending_out = None   # index de la sortie dont on attend les valeurs
        self.time_us = None
        self.samples = []

    def emit(self, text, color=""):
        print(f"{DIM}{now()}{RESET} {color}{text}{RESET}", flush=True)

    def log(self, line):
        if self.log_file:
            self.log_file.write(line)

    # ------------------------------------------------------------------
    def handle(self, line):
        self.log(line)
        if self.raw:
            print(line, flush=True)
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
        if "ERROR" in line or "FAIL" in line or "failed" in line:
            self.emit(line, BOLD + RED)
        elif line.startswith("NOR @"):
            ok = line.rstrip().endswith("f1 36 0f f1")
            self.emit(line + ("   ✔ poids OK" if ok else "   ✘ poids attendus : f1 36 0f f1"),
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
        print(f"  {BOLD}{GREEN}╔══ Chiffre prédit : {best}  ({probs[best] * 100:5.1f} %)   "
              f"temps NPU : {t}{RESET}")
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
    args = parser.parse_args()

    if os.name == "nt":
        os.system("")  # active les séquences ANSI dans la console Windows

    try:
        if args.build:
            run_make()
        if args.flash:
            flash(args.weights)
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
                       f"weights={args.weights} | nor_image.bin : {image} ===")
    console = Console(args.raw, log_file)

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
                time.sleep(1)
                continue
            try:
                with serial.Serial(port, args.baud, timeout=0.2) as ser:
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
            except serial.SerialException as exc:
                print(f"{YELLOW}Port perdu ({exc}), reconnexion…{RESET}", flush=True)
                if log_file:
                    log_file.write(f"=== Port perdu ({exc}) ===")
                time.sleep(1)
    except KeyboardInterrupt:
        print(f"\n{DIM}Fin de la console.{RESET}")
    finally:
        if log_file:
            log_file.close()


if __name__ == "__main__":
    main()
