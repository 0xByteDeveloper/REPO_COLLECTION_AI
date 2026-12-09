from .ocr_engine import read_text, read_math, detect_objects, available, CustomOnnxOcr  # noqa: F401
from .slider import (slide_match, slide_comparison, gap_from_gradient,  # noqa: F401
                     human_trajectory, refine_with_ssim, gap_from_orb, gap_from_hough)
from .rotation import solve as solve_rotation  # noqa: F401
from .click import (solve_click, parse_order, find_targets,  # noqa: F401
                    match_icons_by_histogram, solve_icon_click)
from .audio import transcribe, transcribe_any, transcribe_vosk, transcribe_whisper  # noqa: F401
from . import pow_solver  # noqa: F401
from . import crypto_kit  # noqa: F401
from .strategies import (bezier_drag, easeinout_cubic, timing_profile,  # noqa: F401
                          click_sequence)
from .gauntlet import ThanosFix, solve  # noqa: F401
