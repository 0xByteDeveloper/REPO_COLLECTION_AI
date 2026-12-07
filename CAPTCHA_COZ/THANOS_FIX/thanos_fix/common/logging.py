"""Small logging helper with Thanos-flavored prefixes."""
from __future__ import annotations

import logging
import sys

_FMT = "%(asctime)s | %(levelname)-7s | %(name)s | %(message)s"
_configured = False


def _configure() -> None:
    global _configured
    if _configured:
        return
    h = logging.StreamHandler(sys.stderr)
    h.setFormatter(logging.Formatter(_FMT, datefmt="%H:%M:%S"))
    root = logging.getLogger("thanos")
    root.addHandler(h)
    root.setLevel(logging.INFO)
    root.propagate = False
    _configured = True


def get_logger(name: str = "thanos") -> logging.Logger:
    _configure()
    if not name.startswith("thanos"):
        name = f"thanos.{name}"
    return logging.getLogger(name)
