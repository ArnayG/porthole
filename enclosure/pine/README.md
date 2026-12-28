# Porthole Pine, first compact version

**This earlier build uses screws.** For the current X1C design, use [Pine Snap](../snap/README.md) and its [screwless fit plate](../snap/fit/Fit-X1C-0.6.3mf).

A three-piece TV for the Hosyond 3.5-inch ES3C35P. The cabinet stands **114 mm wide × 81 mm high × 43.5 mm deep** including the rear screw heads. It leans back 4.5°. The feet and single decorative dial are part of the shells. Controls live on the touchscreen. The speaker faces out the back.

[Print and assembly guide with 1:1 templates](Pine-guide.pdf) · [Scale model for Quick Look](preview/Porthole-Pine.usdz) · [Cabinet STEP](cad/Porthole-Pine.step)

| Rocky | Snoopy |
| --- | --- |
| [![Pine TV with Rocky](preview/Pine.png)](preview/Pine.png) | [![Pine TV with Snoopy](preview/Flying.png)](preview/Flying.png) |

## Print on the X1 Carbon

Open each 3MF **as a project** in Bambu Studio. Check the 0.6 mm nozzle, plate and filament against your printer. Keep the saved orientations. Slice and review the preview before printing. These files include local presets and geometry. They contain no pre-sliced print job.

| Order | Bambu Studio project | Contents | Estimated PETG | Time |
| --- | --- | --- | ---: | ---: |
| 1 | [Fit-X1C-0.6.3mf](fit/Fit-X1C-0.6.3mf) | USB end, speaker pocket and reusable bar | 14.6 g | 37 min |
| 2 | [Pine-X1C-0.6.3mf](print/Pine-X1C-0.6.3mf) | Front, back and bar | 75.8 g | 2 h 25 min |

Both projects use **Generic PETG**, a textured PEI plate, 0.24 mm layers, 0.62 mm nominal lines, three Arachne walls, five top and bottom layers, 15% gyroid, no supports and no brim. The front and back print exterior down. Remove `03_Speaker_bar` from the second plate if you are reusing the first one. The estimates include a bar on each plate. Your spool, plate and calibration can change the result.

Plain geometry is also available in [Fit-check.3mf](fit/Fit-check.3mf) and [Pine.3mf](print/Pine.3mf). The [case STLs](print/) and [sample STLs](fit/) use millimetres.

## Check the actual hardware first

**Physical fit is unverified.** The [manufacturer drawing](https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf) gives the board, display and mounting positions. Page 1 of the [guide](Pine-guide.pdf) has paper outlines. Print it at 100% and check the 50 mm scale mark.

- **Board.** The 101.5 × 54.5 mm PCB has four 3.2 mm holes on a 94.5 × 47.9 mm pattern. Face the glass with USB-C left and MIC lower right. Support the loose end of the board on the trial. Check the two posts, 4.2 mm display stack and the nominal 0.6 mm glass gap. The screen should sit free of the plastic.
- **USB-C.** Plug in your actual cable. Lay a straightedge across the sample’s open side to mimic the rear shell. The plug should seat fully without lifting the straightedge. The assumed port axis is 1.65 mm above the board’s rear surface. The nominal cutout is 18.4 × 12.06 mm, with 1.32 mm minimum clearance around a modeled 15 × 9 mm straight plug.
- **Speaker.** The [board specification](https://www.lcdwiki.com/3.5inch_ESP32-S3_Display) omits its dimensions. The model uses **40.5 × 28.5 × 10 mm** from a [same-kit build](https://polyzon.org/en/model/thingiverse/tv-7420392?r=6519tYfFzqI-pGT3). Check the housing, rim, wire exit and lead length. The 42.3 × 30.3 mm pocket supports two edges about 1.44 mm above the grille. Nothing should press on the moving cone.
- **Screws.** Use short 2.5 mm thread-forming screws for plastic. Check a 2.2 mm pilot on the trial before fitting electronics. Turn by hand and stop if the post flexes, cracks or takes excessive force. Head limits are 4.9 mm across and 2 mm high.

## Assemble

[![Speaker in the back, board in the front, parts open on the bench](preview/Inside.png)](preview/Inside.png)

Test the bare board first. Unplug USB. Lay the shells flat with their outer faces protected. The interior rendering shows schematic components.

1. Place the board screen down on the four short posts with USB-C in the notch. Use **four M2.5 × 6 mm** screws. Check that the lower front slot leaves the mic clear.
2. In the back, aim the speaker through the horizontal grille. Place a soft foam strip about 7 × 18 mm under the retaining bar, on the solid back of the speaker. Start at 1.5–2 mm thick, compressed to about 1.2 mm. Use **two M2.5 × 8 mm** screws. The bar should seat without bowing.
3. Plug into **SPEAKER** on the board’s bottom edge. Keep slack beside the speaker, clear of posts and seams. Align the tall posts with the sockets. Close without force and fit **four M2.5 × 8 mm** screws from the back.
4. Restore USB power. Open **gear → Board check**, tap all four corners and test sound at low volume. Leave space behind the grille. Facing the back, the upper right hole reaches BOOT and the lower one RESET. Use a blunt 2 mm plastic tool. Remove the back if a button does not click easily.

| Rear grille and button access | USB-C on the left |
| --- | --- |
| [![Rear of the case](preview/Rear.png)](preview/Rear.png) | [![Cable inserted at the seam](preview/Port.png)](preview/Port.png) |

## Measurements and source

The [cabinet STEP](cad/Porthole-Pine.step) contains only the three printed pieces. Import [Reference-only.step](cad/Reference-only.step) at the same origin to see clearance envelopes for the board, speaker and screw heads. The shanks end where the threads enter the pilots. The screen artwork comes from [the project](../../docs/art.md). The render color uses Bambu’s [Pine Green reference](https://store.bblcdn.com/s2/default/d2138ff5c32b4b2896f60508df9a27bf/PETG_Basic_Hex_Code_Table.pdf), `#034638`. Surface finish and lighting affect the printed shade.

- [Geometry report](checks/geometry.json) includes STEP re-imports, manifold mesh checks, assembly sweeps, a 3 × 3 mm wire corridor and tool clearances. At nominal size the aperture clears the active pixel corners by 1.27 mm.
- [Layer report](checks/layers.json) examines 0.24 mm cross-sections. The recessed dial center starts directly on the bed. No new island starts in midair.
- [Slice report](checks/slicing.json) records a fresh offline slice of each saved Bambu project, with no profile overrides or slicer warnings. The [path checker](cad/toolpaths.py) estimates the openings from commanded line widths, arcs and tool offsets. It cannot predict shrinkage or the actual fit of your screws.

### Resize a speaker pocket

Edit [the dimensions](cad/pine.py) or supply measured housing width, height and thickness in mm. From `enclosure/pine` on a Mac with Python 3.12 and Bambu Studio, run the following commands. The default output is `build/` and leaves the original files intact.

```sh
python3.12 -m venv .venv
.venv/bin/python -m pip install -r ../cad/requirements.txt
.venv/bin/python cad/build.py --speaker 40.5 28.5 10
.venv/bin/python cad/layers.py
.venv/bin/python cad/bambu.py
```

Use the resulting sample and bar together. Changing the height changes the hole spacing. The script checks the assembly again and adjusts the slot count for shorter speakers. `--pilot` and `--glass-stack` tune the hole diameter and board-to-glass stack. The Bambu exporter uses the installed system profiles. To check the supplied projects without replacing them, use `.venv/bin/python cad/bambu.py --root . --verify-only`.

The [optional visual sources](cad/) use the stock dimensions. `cad/build.py --scene ../../.build/pine/scene` and `cad/details.py` prepare the meshes. In a separate Python 3.11 environment with `bpy==4.5.7`, run `cad/render.py Pine 1624 44`. The other views are `Flying`, `Inside`, `Rear` and `Port`. Use `Cabinet 1856 36` for the live preview background. The [Quick Look exporter](cad/quicklook.py) also needs `usd-core==26.11`. The [print guide](cad/guide_mac.py) uses ReportLab 4.4.9 and macOS fonts.
