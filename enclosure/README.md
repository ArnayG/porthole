# Porthole enclosures

**Start with [Pine Snap](snap/README.md) for the X1 Carbon with a 0.6 mm nozzle.** The current screwless case measures 114 × 80.9 × 41.6 mm. [Fit samples](snap/fit/Fit-X1C-0.6.3mf) · [Full Bambu project](snap/print/Pine-Snap-X1C-0.6.3mf) · [Print and assembly guide](snap/Pine-Snap-guide.pdf).

[![Pine green case with the flight screen](snap/preview/Flying.png)](snap/README.md)

The first [compact Pine version](pine/README.md) and the larger gray cabinet below use screws. Keep the parts for each design separate.

## Original larger cabinet

The files below belong to the earlier 0.4 mm design.

A gray PETG tabletop TV for the Hosyond ES3C35P (B0H28X8SQ4). The cabinet leans back 6.5° and stands **124 W × 83 D × 170 H mm** including screw heads, about 127 mm high without the lift-out aerial. Both dials are decorative. The controls are on the touchscreen.

[Build guide and 1:1 templates](Build-guide.pdf) · [3D preview](preview/Porthole-35.usdz) · [Exploded view](preview/Exploded.jpg) · [Inside](preview/Inside.png) · [USB-C](preview/USB-C.jpg) · [Rear](preview/Rear.jpg) · [Without aerial](preview/Without-aerial.jpg)

![Porthole 35 CAD render with the project’s orbit screen](preview/Porthole.png)

### Orientation and fit

Facing the glass in 480 × 320 landscape, **USB-C exits left, MIC is lower right** and the speaker header is on the bottom edge. Rotate [LCDwiki’s portrait drawing](https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf) 90° clockwise. For coordinates aligned with that drawing, landscape (x, y) = (479 − portrait y, portrait x).

**Physical fit is unverified.** Print [Fit-check.3mf](test-fit/Fit-check.3mf) first. The two samples and reusable clamp take about 14 g of PETG.

- Support the board while checking the USB-end posts, 4.2 mm glass stack and actual plug. The 18 × 11.6 mm cutaway clears a modeled 15 × 9 mm straight boot by at least 1.03 mm. Port height is inferred from the side view.
- Measure the speaker housing, rim, lead exit and reach. The [vendor page](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display) leaves the size open. A [same-kit build](https://polyzon.org/en/model/thingiverse/tv-7420392?r=6519tYfFzqI-pGT3) reports **40.5 × 28.5 × 10 mm**. The 42.3 × 30.3 mm pocket supports the outer rim. Shim the sides as needed and adjust the back foam for a snug fit with the diaphragm free.

### Print and assemble

Use the [256 mm plate](print/Porthole-35_256mm.3mf) or [individual millimetre STLs](print/). Print 01–06 once each, 07 twice, optional 08 once and optional 09 twice. The plate already includes those quantities. Omit 06 if reusing the test clamp.

Keep the exported orientations. The A1 test slice with generic PETG, 0.4 mm nozzle, 0.20 mm layers, four walls, five top and bottom layers, 15% gyroid and supports off estimated **172 g / 8 h 26 min**. Both plates also passed offline slicing on P1S and X1 Carbon profiles. The 256 mm layout leaves the front-left cutter area clear. The 3MFs contain geometry only. Slice for your printer.

Use 4 × M2.5×6 for the PCB and 12 × M2.5×8 for dials, clamp, feet and back. Bring thin mounting tape and soft foam. Follow [page 2 of the guide](Build-guide.pdf#page=2) for screw placement, wiring and button access. Leave the mic duct open. Check all four touch corners and audio after assembly.

### CAD and validation

[Cabinet STEP](cad/Porthole-35.step) contains nine printed solids. [Reference STEP](cad/Reference-only.step) contains approximate hardware at the same origin. [Fit and mesh results](checks/geometry.json) · [Slice results](checks/slicing.json). Nominal clearance is 1.62 mm around the active pixels and 0.55 mm over the glass.

Edit [the CadQuery parameters](cad/model.py) or replace the example speaker width, height and depth in mm. From this directory with Python 3.12, run

```sh
python3.12 -m venv .venv
.venv/bin/python -m pip install -r cad/requirements.txt
.venv/bin/python cad/build.py --speaker 40.5 28.5 10 --out build
```

The build reopens both STEPs, checks the meshes and tests the assembled clearances. For a variant, use the new samples in `build/test-fit` and re-slice.
