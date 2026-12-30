# Willow • screwless PLA enclosure

The **Hosyond ES3C35P** sits in landscape with USB-C on the left and MIC at lower right. The assembled case measures **115.2 × 82.1 × 42.9 mm** (width × height × depth) and leans back 4.5 degrees. Two identical keys hold the shells together. Four pins and matching cups trap the board at its mounting holes. A bowed strip presses the speaker's hard back. No screws, inserts, glue or foam are needed.

## Print

Use the separately supplied **Willow-X1C-PLA-0.6.3mf**. Open as a project and select your actual PLA and surface before slicing. The project assumes a textured PEI plate, X1 Carbon and a 0.6 mm nozzle. The first layer and others are 0.20 mm, the standard lines are 0.62 mm wide, with four walls, five top and bottom layers, 15% gyroid, Arachne, a 5 mm outer brim with a 0.18 mm gap and no supports. Keep the placement, orientation and 100% scale.

- **Plate 1** has the two USB end gauges, a T-shaped cradle, test lid, two keys, the spring and a pick. Let the parts cool. Remove rims and strings. Support the unpowered board at its far end while you test the two USB pins and a disconnected cable. Test the speaker with the grille down and lead left. Lower the little lid loop into the square bay. Slide the keys from the right, solid tips first, humps down. The lower key floats between the short guides. The upper fork should catch and release with the pick. Stop for binding, cracking, whitening or pressure on the cone.
- **Plate 2** supplies both shells, three keys including a spare, one spring and one pick. The two flexures print flat and bend within the layers. Structural walls are 2.7 mm with 2.8 mm panels. Pins, movable springs, grille ribs and short tunnel walls use local thicknesses suited to their function.

## Assemble

1. Place the rear shell grille down, feet toward you. Place the speaker face down, cable left. Center the spring pad on the rigid back and put its ends between the guides. Route the wire to the left of the spring and below the lower key path.
2. Connect the unpowered board at SPEAKER as you lower it glass up onto all four pins. Leave the microSD slot empty. Fit the front straight down and hold both rims together.
3. Slide each key from the right, lower first, solid tip first, straight edge toward the display, humps toward the rear. Use the wide end of the pick to seat the fork. Connect the cable once both keys hold.
4. To reopen, unplug. Hold the rims together. Use the thin pick in each small hole above and below USB-C. Push each key right 9 to 10 mm, then pull it out by its fork. Lift the front gently. The speaker is still connected. From the back, BOOT is above RESET on the right. The front dial is decorative.

## Fit and evidence

- The [board drawing](https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf) gives a 101.5 × 54.5 mm board, 94.5 × 47.9 mm mounting pitch and 73.44 × 48.96 mm lit area. The ruler photo gives about 73.4 × 48.8 mm of lit screen. The photograph is excluded from this package.
- The measured **40.5 × 28.5 × 10.5 mm** housing sits in a 41.0 × 29.0 mm pocket with 0.50 mm spring take-up. The 3.60 mm keys run in 4.10 mm slots. The board pins have 0.24 mm radial clearance and fit their front cups with 0.25 mm radial clearance. The spring guides have 0.24 mm per side.
- The USB-C center is estimated 1.65 mm above the rear PCB surface. The gauge allows a straight 15 × 9 mm cable body. The model assumes a 4.2 mm glass stack, 1.6 mm PCB and 4.7 mm component envelope. The back of the actual board, printed shrinkage, spring feel and long-term wear need a physical trial.
- The six reports in `checks/` document the 563 collision checks, extra board and wire checks on reimported STEP, motion, estimated flex, geometric layer sections and independent 3MF readback. The nine STL designs are closed and manifold. All 102,612 placed triangles matched their sources in lib3mf strict mode. The 716 layer sections had no floating islands and the longest sampled bridge was 3.6 mm. No desktop slicer was run. The 3MF holds printer presets, no sliced toolpath.

## Edit or reproduce

The [CadQuery model](cad/pine.py) and [hardware envelopes](cad/fixtures.py) use millimeters. `cad/Willow-PLA.step` contains five installed solids. `cad/Reference-only.step` contains seven simplified hardware solids at the same origin. `cad/Print-parts.step` contains seven unloaded solids on plate 2. Use `print/` for individual replacement STL parts and `fit/` for the four special test shapes. `preview/Cabinet.png` is a transparent, straight-on view of the front shell.

A clean rebuild uses Python 3.12. Run the following from this directory in a virtual environment.

```sh
python3 -m pip install -r cad/requirements.txt
python3 cad/rebuild.py --out build
```

The main project appears at `build/Willow-X1C-PLA-0.6.3mf`. The two unprofiled 3MF files generated in the intermediate folders are used only to test the layout. Add `--guide` to render the views and regenerate the matching guide. The PDF uses system Avenir Next and Georgia when available. The `--speaker 40.5 28.5 10.5`, `--pin 2.72`, `--tooth 1.14`, `--rise 0.58` and `--glass-stack 4.20` options adjust the CAD. Recheck any changed dimensions and update the guide text before generating a revised guide.

The X1 Carbon project uses a custom 0.20 mm process based on the [stock 0.24 mm parent](https://github.com/bambulab/BambuStudio/blob/f37d54a3179954f85202d52178d4ff7497bb61f5/resources/profiles/BBL/process/0.24mm%20Standard%20%40BBL%20X1C%200.6%20nozzle.json) and [Generic PLA](https://github.com/bambulab/BambuStudio/blob/f37d54a3179954f85202d52178d4ff7497bb61f5/resources/profiles/BBL/filament/Generic%20PLA.json). All project settings can be inspected in `cad/x1c-pla.json`. The two-plate packaging follows Bambu's [plate placement](https://github.com/bambulab/BambuStudio/blob/f37d54a3179954f85202d52178d4ff7497bb61f5/src/slic3r/GUI/PartPlate.cpp) and [3MF format](https://github.com/bambulab/BambuStudio/blob/f37d54a3179954f85202d52178d4ff7497bb61f5/src/libslic3r/Format/bbs_3mf.cpp).


The supplied STLs are the meshes placed in the separate 3MF. OpenCascade can subdivide the same curved surfaces differently on another build. In a fresh test build, both shells and all four test fixtures were byte-identical. The spring and pick had equal solid geometry with different triangle ordering. Nine vertices on the curved key differed in sampling position, with less than 0.0005 mm from either mesh to the other at those vertices. Both builds passed the same fit, motion, layer and spring checks.
