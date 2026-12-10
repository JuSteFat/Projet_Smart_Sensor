"""Paramètres de quantification du réseau, lus dans le stai_network.h généré
par STEdgeAI : les outils PC suivent ainsi automatiquement un nouveau modèle."""
import re
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
STAI_NETWORK_H = REPO_ROOT / "nucleo_stm32n657_xspiboot" / "Core" / "Inc" / "stai_network.h"


def read_quant(name, default_scale, default_zp):
    """Échelle / zéro d'un tenseur (IN_1 ou OUT_1) lus dans stai_network.h
    (généré par STEdgeAI) : suit automatiquement un nouveau modèle."""
    try:
        text = STAI_NETWORK_H.read_text(encoding="utf-8", errors="replace")
        sc = re.search(rf"STAI_NETWORK_{name}_SCALES\s*\\\s*\{{\s*\\?\s*([-0-9.eE+]+)", text)
        zp = re.search(rf"STAI_NETWORK_{name}_OFFSETS\s*\\\s*\{{\s*\\?\s*(-?\d+)", text)
        if sc and zp:
            return float(sc.group(1)), int(zp.group(1))
    except OSError:
        pass
    return default_scale, default_zp
