#!/usr/bin/env python3
"""Reconstitution des chiffres tracés à partir des mesures de la souris.

La souris mesure une accélération (X, Y). Le tracé est reconstitué par double
intégration : accélération -> vitesse (somme cumulée, dérive retirée pour que
la vitesse soit nulle au début et à la fin du geste) -> position. La forme est
approximative mais lisible (méthode validée sur le dataset).

Pour chaque inférence, la fenêtre affiche :
  - le tracé vu par le réseau (entrée int8 du NPU, ligne « IN: ») ;
  - le tracé complet reconstitué depuis les mesures brutes (bloc « RAW: »),
    la partie conservée par le prétraitement en couleur, le reste en gris ;
  - les probabilités des 10 classes ;
  - les accélérations brutes dans le temps, zone conservée surlignée ;
  - l'hodographe (Y en fonction de X) vu par le réseau ;
  - 3 exemples du dataset pour la classe prédite (ou la classe choisie).

Touches dans la fenêtre :
  ← / →      tracé précédent / suivant
  0 .. 9     affiche les exemples du dataset de ce chiffre ; avec --save,
             enregistre aussi le tracé courant comme exemple de ce chiffre
             (CSV « X,Y » comme le dataset, dans <dossier>/<chiffre>/)

Usage :
  venv/bin/python tools/trace_view.py                       # relit tools/logs/latest.log
  venv/bin/python tools/trace_view.py tools/logs/console_20261210_090000.log
  venv/bin/python tools/trace_view.py --save user_dataset   # + enregistrement par touche
  venv/bin/python tools/trace_view.py --png trace.png       # exporte le dernier tracé, sans fenêtre
  venv/bin/python tools/console.py --plot [--save]          # en direct (cf. console.py)
  venv/bin/python tools/console.py --label                  # session d'étiquetage guidée

Session d'étiquetage (--label dans console.py) : la fenêtre demande un
chiffre à tracer (ordre aléatoire, N essais par chiffre), enregistre chaque
tracé dans user_dataset/<chiffre>/ et un index
user_dataset/sessions/session_<date>.csv (fichier, chiffre demandé, prédiction,
confiance, sens retenu). Touche Retour arrière : annule le dernier tracé
(fichier supprimé, chiffre redemandé). Bilan par chiffre à la fin.
"""

import argparse
import csv
import datetime as dt
import random
import re
import sys
from dataclasses import dataclass, field
from pathlib import Path

import numpy as np

REPO = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO / "ml"))
from preprocessing import (  # noqa: E402
    SEQ_LEN,
    lowpass_moving_average,
    preprocess_sequence,
    strip_zero_padding,
    trim_quiet_margins,
)

DATA_DIR = REPO / "Pro_S9_Smart_Sensor_Project"
DEFAULT_LOG = Path(__file__).resolve().parent / "logs" / "latest.log"
DEFAULT_SAVE_DIR = REPO / "user_dataset"

# Quantification du réseau (stai_network.h) : réel = scale * (q - zero_point)
sys.path.insert(0, str(Path(__file__).resolve().parent))
from stai_quant import read_quant  # noqa: E402

IN_SCALE, IN_ZERO_POINT = read_quant("IN_1", 0.0311496965587139, 11)
OUT_SCALE, OUT_ZERO_POINT = read_quant("OUT_1", 0.00390625, -128)

RE_STAMP = re.compile(r"^\d\d:\d\d:\d\d\.\d{3} ")
RE_SAMPLE = re.compile(r"^x:\s*(-?\d+)\s+y:\s*(-?\d+)")


# ----------------------------------------------------------------------
# Données d'un tracé + lecture du protocole série
# ----------------------------------------------------------------------
# eq=False : deux tracés ne sont égaux que s'il s'agit du même objet (comparer les
# tableaux numpy champ à champ lève une erreur, par ex. dans « tr in labeler.done »).
@dataclass(eq=False)
class Trace:
    raw: np.ndarray | None = None          # (n, 2) mesures brutes (LSB)
    inp: np.ndarray | None = None          # (128, 2) entrée du réseau, déquantifiée
    probs: list[float] | None = None       # 10 probabilités
    time_us: int | None = None
    direction: str | None = None           # "normal" / "inverse" (ligne DIR:)
    dir_detail: tuple | None = None        # (préd normale, %, préd inversée, %)
    uncertain: bool = False                # ligne PRED: ? (sous le seuil)
    label: int | None = None               # chiffre réellement tracé (étiquetage)
    stamp: str = field(default_factory=lambda: dt.datetime.now().strftime("%H:%M:%S"))
    saved: Path | None = None              # CSV enregistré pour ce tracé

    @property
    def predicted(self):
        return None if not self.probs else int(np.argmax(self.probs))


class TraceParser:
    """Reconstitue les tracés à partir des lignes de la console (direct ou journal).

    feed(line) retourne un Trace complet à la fin d'un bloc (« End »), sinon None.
    Reconnaît : RAW: n + n lignes « x y », IN: …, RESULT/OUTi/TIME_US, et le
    bloc « Send state » + « x: v y: v » du mode capteur seul.
    """

    def __init__(self):
        self.cur = Trace()
        self.raw_left = 0
        self.raw_rows = []
        self.out_pending = False
        self.in_send = False
        self.send_rows = []
        self.stamp = None

    def feed(self, line, stamp=None):
        line = line.strip()
        if stamp:
            self.stamp = stamp

        if self.raw_left > 0:
            parts = line.split()
            if len(parts) == 2 and all(re.fullmatch(r"-?\d+", p) for p in parts):
                self.raw_rows.append((int(parts[0]), int(parts[1])))
                self.raw_left -= 1
                if self.raw_left == 0:
                    self.cur.raw = np.array(self.raw_rows, dtype=np.float32).reshape(-1, 2)
                return None
            self.raw_left = 0      # bloc tronqué : on garde ce qu'on a
            if self.raw_rows:
                self.cur.raw = np.array(self.raw_rows, dtype=np.float32)

        if self.out_pending:
            self.out_pending = False
            try:
                q = [int(v) for v in line.split()]
                self.cur.probs = [(v - OUT_ZERO_POINT) * OUT_SCALE for v in q]
            except ValueError:
                pass
            return None

        if self.in_send:
            m = RE_SAMPLE.match(line)
            if m:
                self.send_rows.append((int(m.group(1)), int(m.group(2))))
                return None

        if line.startswith("RAW:"):
            self.cur = Trace()
            self.raw_rows = []
            self.raw_left = int(line.split()[1])
            if self.raw_left == 0:
                self.cur.raw = np.zeros((0, 2), dtype=np.float32)
        elif line.startswith("IN:"):
            vals = line.split()[1:]
            if len(vals) == SEQ_LEN * 2:
                q = np.array(vals, dtype=np.float32).reshape(SEQ_LEN, 2)
                self.cur.inp = (q - IN_ZERO_POINT) * IN_SCALE
        elif line.startswith("DIR:"):
            m = re.match(r"^DIR:\s*(normal|inverse)\s+(\d+)\s+(\d+)\s+(\d+)\s+(\d+)", line)
            if m:
                self.cur.direction = m.group(1)
                self.cur.dir_detail = tuple(int(v) for v in m.groups()[1:])
        elif line.startswith("PRED:"):
            self.cur.uncertain = line.split()[1:2] == ["?"]
        elif re.match(r"^OUT0:\s*\d+", line):
            self.out_pending = True
        elif line.startswith("TIME_US:"):
            self.cur.time_us = int(line.split()[1])
        elif line.startswith("Send state"):
            self.cur = Trace()
            self.in_send = True
            self.send_rows = []
        elif line == "End":
            if self.in_send:
                self.in_send = False
                self.cur.raw = np.array(self.send_rows, dtype=np.float32).reshape(-1, 2)
            done = self.cur
            self.cur = Trace()
            if done.raw is None and done.inp is None:
                return None
            if self.stamp:
                done.stamp = self.stamp
            return done
        return None


def read_log(path):
    """Tous les tracés d'un journal de console.py."""
    parser = TraceParser()
    traces = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = RE_STAMP.match(line)
            stamp = line[:8] if m else None
            content = line[m.end():] if m else line
            t = parser.feed(content, stamp)
            if t is not None:
                traces.append(t)
    return traces


# ----------------------------------------------------------------------
# Reconstitution
# ----------------------------------------------------------------------
def reconstruct(acc):
    """Accélération (T, 2) -> trajectoire (T, 2) par double intégration.

    La vitesse est ramenée à 0 au début et à la fin (stylo immobile) en
    retirant une droite. Le signe des deux axes est inversé : le capteur est
    monté tourné de 180° (vérifié sur le dataset, les chiffres sont alors
    à l'endroit).
    """
    if acc is None or len(acc) < 3:
        return None
    a = acc - acc.mean(axis=0)
    v = np.cumsum(a, axis=0)
    v -= np.linspace(v[0], v[-1], len(v))
    return -np.cumsum(v, axis=0)


def motion_zone(filtered, ratio=0.10, margin_frac=0.02):
    """Zone [start, end) où la souris bouge vraiment : |a - repos| > 10 % du max.

    Sert uniquement à l'affichage du geste complet : intégrer aussi les longs
    temps morts ferait dériver la trajectoire (bruit intégré deux fois).
    """
    mag = np.linalg.norm(filtered - np.median(filtered, axis=0), axis=1)
    active = np.where(mag > ratio * mag.max())[0] if mag.max() > 0 else []
    if len(active) < 3:
        return 0, len(filtered)
    margin = max(1, int(margin_frac * len(filtered)))
    return max(0, int(active[0]) - margin), min(len(filtered), int(active[-1]) + 1 + margin)


def raw_analysis(raw):
    """Pour les mesures brutes : séquence sans padding, séquence filtrée, zone
    [start, end) conservée par le prétraitement et zone de mouvement."""
    seq = strip_zero_padding(raw)
    trimmed = trim_quiet_margins(seq)
    # trim_quiet_margins renvoie une vue de seq : son décalage donne le début.
    start = (trimmed.__array_interface__["data"][0]
             - seq.__array_interface__["data"][0]) // seq.strides[0]
    start = int(min(max(start, 0), len(seq)))
    filtered = lowpass_moving_average(seq, SEQ_LEN)
    return seq, filtered, (start, start + len(trimmed)), motion_zone(filtered)


def load_references(per_class=3):
    """Quelques exemples du dataset par classe, prétraités comme à l'entraînement."""
    refs = {}
    for c in range(10):
        files = sorted((DATA_DIR / str(c)).glob("*.csv"))
        if not files:
            continue
        idx = np.linspace(0, len(files) - 1, per_class + 2)[1:-1].astype(int)
        refs[c] = []
        for i in idx:
            raw = np.loadtxt(files[i], delimiter=",", skiprows=1, dtype=np.float32)
            refs[c].append((files[i].name, preprocess_sequence(raw, SEQ_LEN)))
    return refs


# ----------------------------------------------------------------------
# Session d'étiquetage guidée
# ----------------------------------------------------------------------
def save_trace_csv(trace, folder):
    """Écrit les mesures brutes au format du dataset (CSV « X,Y »)."""
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f"user_{dt.datetime.now():%Y%m%d_%H%M%S_%f}.csv"
    np.savetxt(path, trace.raw.astype(int), fmt="%d", delimiter=",", header="X,Y", comments="")
    return path


class LabelSession:
    """Demande les chiffres à tracer, enregistre et étiquette chaque tracé.

    Les chiffres sont demandés dans un ordre aléatoire (chaque chiffre
    `repeat` fois) pour ne pas prendre l'habitude d'une même suite.
    """

    def __init__(self, save_dir, digits="0123456789", repeat=5, seed=None):
        self.save_dir = Path(save_dir)
        self.queue = [int(d) for d in digits for _ in range(repeat)]
        random.Random(seed).shuffle(self.queue)
        self.done = []           # traces enregistrées, dans l'ordre
        self.index_path = (self.save_dir / "sessions" /
                           f"session_{dt.datetime.now():%Y%m%d_%H%M%S}.csv")

    @property
    def current(self):
        return self.queue[len(self.done)] if len(self.done) < len(self.queue) else None

    def prompt(self):
        if self.current is None:
            return "Session terminée"
        return f"Tracez un {self.current}   ({len(self.done) + 1}/{len(self.queue)})"

    def record(self, trace):
        """Enregistre le tracé comme le chiffre demandé ; renvoie un message."""
        digit = self.current
        if digit is None:
            return None
        if trace.raw is None or len(trace.raw) == 0:
            return "Tracé sans mesures brutes (bloc RAW absent) : non compté, recommencez"
        trace.label = digit
        trace.saved = save_trace_csv(trace, self.save_dir / str(digit))
        self.done.append(trace)
        self.write_index()
        pred = trace.predicted
        if trace.uncertain:
            verdict = f"incertain ({pred} ?)"
        else:
            verdict = "✔ correct" if pred == digit else f"✘ prédit {pred}"
        sens = " [à l'envers]" if trace.direction == "inverse" else ""
        return f"« {digit} » enregistré : {verdict}{sens}"

    def relabel(self, trace, digit):
        """Corrige l'étiquette d'un tracé déjà enregistré (fichier déplacé)."""
        if trace.saved is not None and trace.saved.exists():
            trace.saved.unlink()
        trace.label = digit
        trace.saved = save_trace_csv(trace, self.save_dir / str(digit))
        self.write_index()

    def undo(self):
        """Annule le dernier tracé (fichier supprimé, chiffre redemandé)."""
        if not self.done:
            return "Rien à annuler"
        trace = self.done.pop()
        if trace.saved is not None and trace.saved.exists():
            trace.saved.unlink()
        trace.saved, trace.label = None, None
        self.write_index()
        return f"Dernier tracé annulé : {self.prompt()}"

    def write_index(self):
        self.index_path.parent.mkdir(parents=True, exist_ok=True)
        with open(self.index_path, "w", newline="", encoding="utf-8") as f:
            w = csv.writer(f)
            w.writerow(["fichier", "chiffre", "prediction", "confiance", "incertain",
                        "sens", "n_mesures"])
            for t in self.done:
                rel = t.saved.relative_to(self.save_dir) if t.saved else ""
                w.writerow([rel, t.label, t.predicted,
                            f"{max(t.probs):.3f}" if t.probs else "",
                            int(t.uncertain), t.direction or "", len(t.raw)])

    def summary(self):
        """Bilan texte : précision globale et par chiffre."""
        if not self.done:
            return "Aucun tracé enregistré."
        lines = []
        ok = sum(t.predicted == t.label and not t.uncertain for t in self.done)
        unc = sum(t.uncertain for t in self.done)
        lines.append(f"Bilan : {ok}/{len(self.done)} corrects, {unc} incertains "
                     f"(index : {self.index_path})")
        for d in sorted({t.label for t in self.done}):
            ts = [t for t in self.done if t.label == d]
            good = sum(t.predicted == d and not t.uncertain for t in ts)
            wrong = [str(t.predicted) + ("?" if t.uncertain else "")
                     for t in ts if t.predicted != d or t.uncertain]
            lines.append(f"  {d} : {good}/{len(ts)}" + (f"   erreurs : {' '.join(wrong)}" if wrong else ""))
        return "\n".join(lines)


# ----------------------------------------------------------------------
# Affichage
# ----------------------------------------------------------------------
class TraceViewer:
    def __init__(self, save_dir=None, interactive=True, labeler=None):
        import matplotlib
        if not interactive:
            matplotlib.use("Agg")
        import matplotlib.pyplot as plt
        from matplotlib.collections import LineCollection
        # Raccourcis matplotlib désactivés : ils entrent en conflit avec les nôtres
        # (Retour arrière / ← / → = « vue précédente », q = fermer la fenêtre,
        # s = enregistrer, etc.).
        for key in list(matplotlib.rcParams):
            if key.startswith("keymap."):
                matplotlib.rcParams[key] = []
        self.plt = plt
        self.LineCollection = LineCollection

        self.save_dir = Path(save_dir) if save_dir else None
        self.traces = []
        self.index = -1
        self.ref_class = None
        self.refs = load_references()
        self.fig = None
        self.interactive = interactive
        self.message = ""
        self.labeler = labeler           # LabelSession (console.py --label) ou None
        self.on_message = None           # rappel console : affiche aussi les messages

    # --- fenêtre ---------------------------------------------------------
    def _ensure_figure(self):
        if self.fig is not None and self.plt.fignum_exists(self.fig.number):
            return
        self.fig = self.plt.figure(figsize=(15, 8.5))
        try:
            self.fig.canvas.manager.set_window_title("Smart Sensor - tracés")
        except AttributeError:
            pass
        self.fig.canvas.mpl_connect("key_press_event", self._on_key)
        if self.interactive:
            self.plt.show(block=False)

    def pump(self, interval=0.01):
        """Laisse la fenêtre réagir (à appeler régulièrement en direct)."""
        if self.fig is None or not self.interactive:
            return
        if not self.plt.fignum_exists(self.fig.number):
            return
        self.fig.canvas.flush_events()
        self.fig.canvas.start_event_loop(interval)

    def wait(self):
        """Bloque jusqu'à la fermeture de la fenêtre (relecture)."""
        if self.interactive and self.fig is not None:
            self.plt.show(block=True)

    def add(self, trace):
        """Ajoute un tracé et l'affiche (direct)."""
        self.traces.append(trace)
        self.index = len(self.traces) - 1
        self.ref_class = None
        self.message = ""
        if self.labeler is not None:
            self.message = self.labeler.record(trace) or ""
            self.ref_class = trace.label
        self.draw()

    def show_waiting(self, note=None):
        self._ensure_figure()
        self.fig.clf()
        if note:
            self.fig.text(0.5, 0.88, note, ha="center", va="center", fontsize=14,
                          fontweight="bold", color="tab:red")
        self.fig.text(0.5, 0.5, "En attente d'un tracé…\n(maintenir le bouton, tracer, relâcher)",
                      ha="center", va="center", fontsize=16, color="gray")
        if self.labeler is not None:
            self.fig.text(0.5, 0.75, self.labeler.prompt(), ha="center", va="center",
                          fontsize=30, fontweight="bold", color="tab:blue")
        self.fig.canvas.draw_idle()

    # --- clavier ---------------------------------------------------------
    def _on_key(self, event):
        if not self.traces:
            return
        if event.key == "left" and self.index > 0:
            self.index -= 1
            self.ref_class, self.message = None, ""
        elif event.key == "right" and self.index < len(self.traces) - 1:
            self.index += 1
            self.ref_class, self.message = None, ""
        elif event.key is not None and len(event.key) == 1 and event.key.isdigit():
            digit = int(event.key)
            self.ref_class = digit
            tr = self.traces[self.index]
            if self.labeler is not None and tr in self.labeler.done:
                self.labeler.relabel(tr, digit)
                self.message = f"Étiquette corrigée : « {digit} »"
            elif self.save_dir:
                self.message = self._save(tr, digit)
        elif event.key == "backspace" and self.labeler is not None:
            self.message = self.labeler.undo()
            self.index = len(self.traces) - 1
            if self.on_message and self.message:
                self.on_message(self.message)
            if self.message != "Rien à annuler":
                # Le tracé annulé n'est plus affiché : écran d'attente avec le
                # chiffre redemandé, pour voir clairement que l'annulation a eu lieu.
                self.show_waiting(self.message)
                return
            self.draw()
            return
        else:
            return
        if self.on_message and self.message:
            self.on_message(self.message)
        self.draw()

    def _save(self, trace, digit):
        if trace.raw is None or len(trace.raw) == 0:
            return "Pas de mesures brutes pour ce tracé (bloc RAW absent) : rien enregistré"
        if trace.saved is not None and trace.saved.exists():
            trace.saved.unlink()          # nouveau chiffre choisi : on déplace l'exemple
        path = save_trace_csv(trace, self.save_dir / str(digit))
        trace.saved, trace.label = path, digit
        try:
            shown = path.relative_to(REPO)
        except ValueError:
            shown = path
        return f"Enregistré comme « {digit} » : {shown}"

    # --- dessin ----------------------------------------------------------
    def _traj(self, ax, acc, title, highlight=None, small=False):
        ax.set_title(title, fontsize=9 if small else 10)
        ax.set_xticks([])
        ax.set_yticks([])
        ax.set_aspect("equal", adjustable="datalim")
        p = reconstruct(acc)
        if p is None:
            ax.text(0.5, 0.5, "pas de données", ha="center", va="center",
                    transform=ax.transAxes, color="gray")
            return
        segs = np.stack([p[:-1], p[1:]], axis=1)
        t = np.linspace(0, 1, len(segs))
        if highlight is not None:
            s, e = highlight
            gray = np.r_[np.ones(s), np.zeros(max(e - s - 1, 0)), np.ones(max(len(segs) - e + 1, 0))]
            gray = gray[: len(segs)].astype(bool)
            ax.add_collection(self.LineCollection(segs[gray], colors="lightgray", linewidths=1.5))
            lc = self.LineCollection(segs[~gray], cmap="viridis", linewidths=2.5)
            lc.set_array(t[~gray])
        else:
            lc = self.LineCollection(segs, cmap="viridis", linewidths=1.5 if small else 2.5)
            lc.set_array(t)
        ax.add_collection(lc)
        ax.plot(*p[0], "o", color="tab:green", ms=4 if small else 8, label="début")
        ax.plot(*p[-1], "s", color="tab:red", ms=3 if small else 6, label="fin")
        ax.autoscale_view()
        if not small:
            ax.legend(loc="upper right", fontsize=8, framealpha=0.6)

    def draw(self):
        self._ensure_figure()
        fig = self.fig
        fig.clf()
        if not self.traces:
            self.show_waiting()
            return
        tr = self.traces[self.index]
        pred = tr.predicted

        gs = fig.add_gridspec(2, 4, width_ratios=[1, 1, 1, 0.55], hspace=0.35, wspace=0.25,
                              left=0.03, right=0.98, top=0.85, bottom=0.08)

        head = f"Tracé {self.index + 1}/{len(self.traces)}  ({tr.stamp})"
        head_color = "black"
        if pred is not None:
            t = f"   temps NPU : {tr.time_us} µs" if tr.time_us is not None else ""
            if tr.uncertain:
                head += f"   —   Incertain : {pred} ?  ({tr.probs[pred] * 100:.1f} %) → retracez{t}"
                head_color = "tab:orange"
            else:
                head += f"   —   Chiffre prédit : {pred}  ({tr.probs[pred] * 100:.1f} %){t}"
            if tr.direction == "inverse":
                head += "   [tracé à l'envers reconnu]"
        if tr.label is not None:
            head += f"   —   tracé : « {tr.label} »"
            if not tr.uncertain:
                head_color = "tab:green" if pred == tr.label else "tab:red"
        fig.suptitle(head, fontsize=14, fontweight="bold", y=0.985, color=head_color)
        help_txt = "← / → : tracé précédent / suivant     0-9 : exemples du dataset"
        if self.labeler is not None:
            help_txt = (f"{self.labeler.prompt()}     |     Retour arrière : annuler le dernier "
                        f"tracé     0-9 : corriger l'étiquette     ← / → : historique")
        elif self.save_dir:
            help_txt += " + enregistrer ce tracé comme ce chiffre"
        fig.text(0.5, 0.935, help_txt, ha="center",
                 fontsize=12 if self.labeler is not None else 9,
                 color="tab:blue" if self.labeler is not None else "gray",
                 fontweight="bold" if self.labeler is not None else "normal")
        if self.message:
            fig.text(0.5, 0.015, self.message, ha="center", fontsize=10, color="tab:blue")
        elif tr.saved is not None:
            fig.text(0.5, 0.015, f"Déjà enregistré : {tr.saved.parent.name}/{tr.saved.name}",
                     ha="center", fontsize=10, color="tab:blue")

        # 1. Ce que voit le réseau
        title = "Tracé vu par le réseau (entrée NPU, 128 pts)"
        if tr.dir_detail is not None:
            pn, qn, pi, qi = tr.dir_detail
            title += f"\nà l'endroit : {pn} ({qn} %)   à rebours : {pi} ({qi} %)"
        self._traj(fig.add_subplot(gs[0, 0]), tr.inp, title)

        # 2. Geste complet depuis les mesures brutes
        ax_full = fig.add_subplot(gs[0, 1])
        ax_time = fig.add_subplot(gs[1, 0:2])
        if tr.raw is not None and len(tr.raw) >= 3:
            seq, filtered, (s, e), (ms, me) = raw_analysis(tr.raw)
            # Trajectoire sur la zone de mouvement ; en gris ce qui sort de
            # la zone conservée par le prétraitement.
            hs = min(max(s - ms, 0), me - ms)
            he = min(max(e - ms, hs), me - ms)
            self._traj(ax_full, filtered[ms:me],
                       f"Geste complet (mesures brutes, mouvement {ms}..{me})\n"
                       f"gris = coupé par le prétraitement", highlight=(hs, he))
            n = np.arange(len(seq))
            ax_time.plot(n, seq[:, 0], lw=0.8, color="tab:blue", alpha=0.35)
            ax_time.plot(n, seq[:, 1], lw=0.8, color="tab:orange", alpha=0.35)
            ax_time.plot(n, filtered[:, 0], lw=1.5, color="tab:blue", label="X (filtré)")
            ax_time.plot(n, filtered[:, 1], lw=1.5, color="tab:orange", label="Y (filtré)")
            ax_time.axvspan(s, e, color="tab:green", alpha=0.08, label="zone conservée")
            ax_time.axvline(ms, color="gray", ls=":", lw=1)
            ax_time.axvline(me, color="gray", ls=":", lw=1)
            ax_time.set_xlim(0, max(len(seq) - 1, 1))
            ax_time.set_xlabel("échantillon")
            ax_time.set_ylabel("accélération (LSB)")
            ax_time.legend(loc="upper right", fontsize=8, ncol=3)
            ax_time.set_title(f"Accélérations brutes : {len(tr.raw)} échantillons reçus, "
                              f"zone conservée {s}..{e} (vert), mouvement {ms}..{me} "
                              f"(pointillés)", fontsize=10)
        else:
            self._traj(ax_full, None, "Geste complet (bloc RAW absent)")
            ax_time.set_title("Accélérations brutes : bloc RAW absent (APP_DUMP_RAW = 0 ?)",
                              fontsize=10)
            ax_time.set_xticks([])
            ax_time.set_yticks([])

        # 3. Probabilités
        ax_p = fig.add_subplot(gs[0, 2])
        if tr.probs:
            colors = ["tab:green" if i == pred else "tab:gray" for i in range(len(tr.probs))]
            ax_p.bar(range(len(tr.probs)), [p * 100 for p in tr.probs], color=colors)
            ax_p.set_xticks(range(len(tr.probs)))
            ax_p.set_ylim(0, 100)
            ax_p.set_ylabel("%")
            ax_p.set_title("Probabilités par chiffre", fontsize=10)
        else:
            ax_p.set_title("Pas de résultat d'inférence", fontsize=10)
            ax_p.set_xticks([])
            ax_p.set_yticks([])

        # 4. Hodographe
        ax_h = fig.add_subplot(gs[1, 2])
        ax_h.set_title("Hodographe vu par le réseau (accélération Y vs X)", fontsize=10)
        if tr.inp is not None:
            ax_h.scatter(-tr.inp[:, 0], -tr.inp[:, 1], c=np.arange(len(tr.inp)),
                         cmap="viridis", s=8)
            ax_h.plot(-tr.inp[:, 0], -tr.inp[:, 1], lw=0.5, color="gray")
            ax_h.set_aspect("equal", adjustable="datalim")
        ax_h.set_xticks([])
        ax_h.set_yticks([])

        # 5. Exemples du dataset
        ref = self.ref_class if self.ref_class is not None else pred
        sub = gs[:, 3].subgridspec(3, 1, hspace=0.3)
        examples = self.refs.get(ref, []) if ref is not None else []
        for k in range(3):
            ax = fig.add_subplot(sub[k])
            if k < len(examples):
                title = f"Dataset : « {ref} »" if k == 0 else ""
                self._traj(ax, examples[k][1], title, small=True)
            else:
                ax.axis("off")

        fig.canvas.draw_idle()
        if self.interactive:
            self.pump(0.05)

    def save_png(self, path):
        self.draw()
        self.fig.savefig(path, dpi=90)


# ----------------------------------------------------------------------
def main():
    parser = argparse.ArgumentParser(description="Relecture des tracés d'un journal de console.py")
    parser.add_argument("log", nargs="?", default=str(DEFAULT_LOG),
                        help="journal (défaut : tools/logs/latest.log)")
    parser.add_argument("--save", nargs="?", const=str(DEFAULT_SAVE_DIR), metavar="DOSSIER",
                        help="touches 0-9 : enregistre le tracé (défaut : user_dataset/)")
    parser.add_argument("--png", metavar="FICHIER",
                        help="exporte le dernier tracé en image, sans ouvrir de fenêtre")
    args = parser.parse_args()

    traces = read_log(args.log)
    if not traces:
        sys.exit(f"Aucun tracé dans {args.log}")
    print(f"{len(traces)} tracé(s) dans {args.log}")

    viewer = TraceViewer(save_dir=args.save, interactive=args.png is None)
    viewer.traces = traces
    viewer.index = len(traces) - 1
    if args.png:
        viewer.save_png(args.png)
        print(f"Image : {args.png}")
        return
    viewer.draw()
    viewer.wait()


if __name__ == "__main__":
    main()
