# Editing Pine Snap

All distances are in millimeters. The assembled [STEP](Pine-Snap.step) has five solids in their installed shapes at the desk angle. [Print-parts.step](Print-parts.step) holds the two shells, three relaxed keys, spring and pick on the bed. Print the relaxed parts. [Reference-only.step](Reference-only.step) contains separate, simplified hardware bodies in assembly registration. Keep those out of the slicer.

## Rebuild

From the folder containing the guide, use Python 3.12 with the packages in [requirements.txt](requirements.txt). The default output is a new `build/` folder. The last two commands use the Bambu Studio CLI and the stock BBL profiles installed with it. The default paths are for macOS. Supply `--bambu` and `--profiles` to point to another installation.

```sh
python3.12 -m venv .cad
source .cad/bin/activate
python -m pip install -r cad/requirements.txt
python cad/build.py --speaker 40.5 28.5 10 --scene build/visuals/scene
python cad/layers.py
python cad/motion.py
python cad/flex.py --pitch 0.30 0.20 0.16
python cad/bambu.py
python cad/verify.py
```

To recheck the supplied plate meshes without a CAD rebuild, use `python cad/verify.py --root .`. To slice the supplied projects again, use `python cad/bambu.py --root . --verify-only` first. Those commands update reports in `checks/`. The slicer uses local temporary files and never starts a print. Keep the STEP files, STLs, projects and reports from one run together. Open Cascade can tessellate fillets differently on a later run.

## Fit changes

Edit [pine.py](pine.py) or change the arguments to [build.py](build.py). **Start with the fit plate**, especially after changing a dimension. Use a calibrated PETG profile and clear stray strands before changing the design. Avoid scaling the cabinet because it also changes the LCD window and mounting pattern.

| Argument | Default | What changes |
| --- | --- | --- |
| `--speaker W H T` | 40.5 28.5 10 | Measure the rectangular housing including the hard rim. Width runs across the grille. Rebuild the back, cradle and spring for a new size. |
| `--tooth` | 1.29 | Retention at the split end. For a stiff catch, try 1.20 on a fresh key. Verify that it still locks. |
| `--rise` | 0.65 | Height of the two bowed areas. Try 0.59 to reduce drag at the cover loops. Check the seam. |
| `--pin` | 2.48 | Rear pin diameter. A small reduction helps if the printed pins bind in the board. Recheck both USB samples. |
| `--glass-stack` | 4.20 | Distance from the PCB front to the glass face. Rebuild both shells and USB gauges if it differs. |

The default [hardware model](fixtures.py) follows the [ES3C35P page](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display) and [V1 drawing](https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf). Facing the LCD, X runs right, Y down and Z into the case. The portrait drawing rotates clockwise 90° to USB-C left and MIC lower right. The firmware uses landscape 480 × 320. Leave the microSD slot empty.

- A 76.68 × 52.20 opening clears the 73.44 × 48.96 active area. The smallest corner margin is 1.27 mm. The glass has at least 0.60 mm depth clearance. The 3.20 mm board holes have 0.36 mm radial play around the nominal pins. The PCB can move 0.32 mm between its support lands.
- The [reported speaker size](https://polyzon.org/en/model/thingiverse/tv-7420392?r=6519tYfFzqI-pGT3), wire exit, component envelope and USB center height are provisional. The pocket allows 0.90 mm per side. The rim sits 1.44 mm off the grille, with a 3 × 3 mm route from the left edge to the plug. A straight 15 × 9 mm plug body clears the cabinet by at least 1.29 mm in the model.
- Each 3.36 mm key slides through a 4.32 mm channel. The first key leaves 1.04 mm of calculated entry clearance for the second with the lower key installed first. Each bowed pad deflects 0.17 mm at its loop. The speaker spring takes up 0.84 mm at rest and up to 1.49 mm as the key passes. The beam ends must stay free to slide. The pick reaches both catches with the USB cable unplugged.

## How the checks work

- [Geometry](../checks/geometry.json) covers STEP reimport, manifold tests, model clearances, insertion envelopes, plugged and unplugged states and the pick. Positive volumes under `blocked_motion_overlap_mm3` are deliberate attempts to move locked parts. All other overlap checks require zero interference within the modeling tolerance.
- [Motion](../checks/motion.json) samples the key stroke every 0.05 mm on cross-sections of the STLs, including the pitched opening and edge bevels. [Flex](../checks/flex.json) uses a 2D elastic model at three mesh sizes and a [nominal PETG modulus](https://sourcegraphics.com/wp-content/uploads/2023/06/Bambu_PETG_Basic_Technical_Data_Sheet.pdf). The fork test conservatively applies the larger displacement to both sides. It cannot establish actual force, fatigue, creep or printed strength.
- [Layers](../checks/layers.json) checks support at every 0.24 mm section. [Slicing](../checks/slicing.json) measures commanded paths, including a 7.19 mm dial bridge and up to 2.64 mm across the cabinet key tunnels. Bridge sag and flow depend on the printer. [Mesh match](../checks/mesh-match.json) verifies cyclic face winding, scale, orientation and all 30 placements across the two neutral and two profiled projects. It includes file hashes tied to the saved offline slices.

## Reproduce the pictures and guide

The published visuals and guide use the stock dimensions. After the scene build above, run `python cad/details.py`. For the gallery, use a separate Python 3.11 environment with `bpy==4.5.7` and `numpy==1.26.4`. Run `python cad/render.py Pine 1856 36`. The other views are `Flying`, `Cabinet`, `Rear`, `Port`, `Inside`, `Slide`, `Access`, `Fit`, `Keys` and `Exploded`. Outputs land in `build/visuals/renders/`. The last eight use 1536 pixels and 32 samples. The images in [art](art) are the supplied screen textures. The RGB reference is [Pine Green #034638](https://store.bblcdn.com/s2/default/d2138ff5c32b4b2896f60508df9a27bf/PETG_Basic_Hex_Code_Table.pdf).

For Apple Quick Look use Python 3.11 with `usd-core==26.11`, `numpy==1.26.4`, `networkx==3.5` and `trimesh==5.2.6`. Run `python cad/quicklook.py` to write and validate the scale model in `preview/`. For the US Letter guide, `python cad/guide_mac.py` reads the published pictures from `preview/` and print times from `checks/slicing.json`. It uses ReportLab 4.4.9, macOS fonts and the system JPEG encoder. Update the printed template and captions if you resize the parts.
