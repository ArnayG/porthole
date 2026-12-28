"""Visual assets local to this design. Custom scenes use PINE_WORK."""
from pathlib import Path
from os import environ
ROOT=Path(__file__).resolve().parents[1]
BASE=Path(environ.get("PINE_WORK", ROOT/"build/visuals")).resolve()
ART=ROOT/"cad/art"
