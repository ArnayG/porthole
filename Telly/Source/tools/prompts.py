"""Verify the two synthetic speech-recognition probes. No microphone access.
These fixtures were rendered by eSpeak NG at 16 kHz mono and encoded as
mu-law. They go to the offline recognizer only. For the audible Spruce
bank use spruce.py and bank.py. Never replace that bank from this tool.
"""
import hashlib
from pathlib import Path
main=Path(__file__).resolve().parents[1]/"main"
probes=(main/"test_input.bin").read_bytes()
assert hashlib.sha256(probes).hexdigest()=="c631040ca07eefcc5f90ad5d35ed608cec532cc265598eb8eefe15b5c9fdbb59"
assert len(probes)==34656
assert "{0,12008,0},{12008,22648,103}" in (main/"test_input.hpp").read_text()
print("PASS silent internal wake and three-minute probes")
