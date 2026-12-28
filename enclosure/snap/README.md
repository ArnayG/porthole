# Porthole · Pine Snap

A screwless tabletop TV for the **Hosyond ES3C35P** and its wired speaker. The cabinet is **114 × 80.9 × 41.6 mm** wide, tall and deep, including the feet. It leans back 4.5°. Two identical keys lock the halves and hold a spring against the speaker. Four pins locate the board. No screws, inserts, glue or foam.

[Illustrated guide and full-size template](Pine-Snap-guide.pdf) · [3D preview](preview/Pine-Snap.usdz) · [Exploded view](preview/Exploded.jpg)

![Pine green CAD render with the Orbit screen](preview/Pine.png)

## Print the fit plate first

Open the files **as projects** in Bambu Studio. Keep the prearranged orientation and slice locally. Both use an X1 Carbon, 0.6 mm nozzle, 0.24 mm layers, textured PEI, Generic PETG, three walls, 15% gyroid, no supports and no brim. Select your dark pine green PETG. The times below are offline estimates.

| Project | What prints | Filament | Time |
| --- | --- | ---: | ---: |
| [1 · Check the fit](fit/Fit-X1C-0.6.3mf) | Test cradle, lid, USB pair, two keys, spring and pick | 22.79 g | 1 h |
| [2 · Print the case](print/Pine-Snap-X1C-0.6.3mf) | Front, back, three keys, spring and pick | 86.61 g | 2 h 52 min |

**Physical fit is untested.** The [board drawing](https://www.lcdwiki.com/res/ES3C35P/3.5inch_ESP32-S3_touch_Size.pdf) gives a 101.5 × 54.5 mm PCB. The **40.5 × 28.5 × 10 mm** speaker housing comes from a [reported kit measurement](https://polyzon.org/en/model/thingiverse/tv-7420392?r=6519tYfFzqI-pGT3). The USB-C center is estimated at 1.65 mm above the PCB back. Check your speaker, pins and straight cable with the **[test pieces](preview/Fit.jpg)** on page 2. The lid must lock and release easily and the spring must contact only the hard speaker back. If the size differs, [resize the model](cad/README.md) before printing the cabinet.

## Put it together

1. Lay the back grille down, feet toward you. Put the speaker face down over the grille, lead left. Set the spring pad on its back and the flat ends between the guides. Route the wire to the left of the spring. [See the open back.](preview/Inside.png)
2. Connect the unpowered board at **SPEAKER**. Leave the microSD slot empty. Lower the board glass up onto the pins. The 480 × 320 display has **USB-C on the left and MIC at lower right** as seen from the front. Lower the front straight down. Keep wires clear and press only on the rim.
3. Slide the keys in from the **right**, lower one first. Solid tip first, straight edge toward the screen, humps toward the rear. Seat each fork with the wide end of the pick. Keep the spare key and pick. [Check the key shape](preview/Keys.jpg) and [insertion direction](preview/Slide.jpg).
4. Plug in a [straight USB-C cable](preview/Port.jpg) with a plug body up to 15 × 9 mm. Use **gear → Board check** to test all four touch corners, colors and sound. The firmware leaves the microphone off. Looking at the [back](preview/Rear.jpg), BOOT is above RESET. Use the thin pick gently. The dial is decorative.

**To reopen**, unplug, lay the unit screen up and hold the rims together. Use the [two small holes above and below USB-C](preview/Access.jpg). Push each key 9–10 mm to the right with the thin pick, then pull the fork straight out. Lift the front after both keys are free. The speaker is still connected to the board. If a key binds, clear any strings and check the spring position before trying again.

## Files and checks

- [Assembly STEP](cad/Pine-Snap.step) · [Print-state STEP](cad/Print-parts.step) · [Hardware envelopes](cad/Reference-only.step) · [Editable CadQuery source](cad/README.md)
- All STLs are in mm. The [neutral cabinet 3MF](print/Pine-Snap.3mf) and [neutral test 3MF](fit/Fit-check.3mf) preserve layout only. Neither project pair contains G-code.
- Nine watertight STLs, 563 [assembly and clearance checks](checks/geometry.json) with no unintended intersections, [key travel](checks/motion.json), [estimated spring behavior](checks/flex.json) and [layer checks](checks/layers.json). [Both saved X1C projects sliced successfully](checks/slicing.json). [Every placed triangle matched its STL](checks/mesh-match.json).
- [Flight screen](preview/Flying.png) · [Front view with transparent background](preview/Cabinet.webp)
