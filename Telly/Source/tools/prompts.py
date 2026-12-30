"""Check the fixed, internal recognition examples. No microphone access.
Three Hi Telly greetings generated locally with Kokoro, then the original
eSpeak NG three-minute request. The recognizer receives 16 kHz mu-law
decoded to mono PCM. The speaker never plays these examples.
"""
from pathlib import Path
from hashlib import sha256
main=Path(__file__).resolve().parents[1]/"main"
assert sha256((main/"test_input.bin").read_bytes()).hexdigest()=='0d0d90626bdd3de1dea90ab018310a1316ecb53248673e9de08ab90eb185271f'
assert '{0,16384,0},{16384,15360,0},{31744,14336,0},{46080,22648,103}' in (main/"test_input.hpp").read_text()
print("PASS internal Hi Telly and three-minute fixtures")
