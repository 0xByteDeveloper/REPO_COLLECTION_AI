from .ocr_engine import read_text, read_math, detect_objects, available  # noqa: F401
from .slider import (slide_match, slide_comparison, gap_from_gradient,  # noqa: F401
                     human_trajectory)
from .rotation import solve as solve_rotation  # noqa: F401
from .click import solve_click, parse_order, find_targets  # noqa: F401
from .audio import transcribe  # noqa: F401
from . import pow_solver  # noqa: F401
from .gauntlet import ThanosFix, solve  # noqa: F401
