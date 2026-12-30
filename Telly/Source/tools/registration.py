"""Encode only Stanford's public residential registration URL. qrcode 8.2."""
from pathlib import Path
import qrcode
q=qrcode.QRCode(version=2,error_correction=qrcode.constants.ERROR_CORRECT_M,border=0,box_size=1)
q.add_data(b"https://rnt.stanford.edu/",optimize=0)
q.make(fit=False)
data=q.get_matrix()
assert len(data)==25 and all(len(row)==25 for row in data)
bits=[sum(int(b)<<i for i,b in enumerate(row)) for row in data]
(Path(__file__).resolve().parents[1]/'main'/'registration.hpp').write_text(
    '#pragma once\n// https://rnt.stanford.edu/   Fixed URL. No device or account identifiers.\n'
    +'inline constexpr unsigned registrationCode[25]={\n'
    +','.join(hex(n) for n in bits)+'};\n')
