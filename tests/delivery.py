"""Sanity-check the files as a recipient would get them. Python standard library only."""
from collections import Counter
from hashlib import sha256
from itertools import product
import json
from pathlib import Path
import re
import struct
from urllib.parse import unquote
import xml.etree.ElementTree as ET
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[1]
CASE = ROOT / "enclosure"
PINE = CASE / "pine"
SNAP = CASE / "snap"
sizes = json.loads((CASE / "checks/geometry.json").read_text())
pine = json.loads((PINE / "checks/geometry.json").read_text())


def check_guides():
    count = 0
    for path in [ROOT / "README.md", ROOT / "link/README.md", CASE / "README.md", PINE / "README.md",
                 SNAP / "README.md", SNAP / "cad/README.md", *sorted((ROOT / "docs").glob("*.md"))]:
        for raw in re.findall(r'(?:\]\(|href="|src=")([^)"#\s]+)', path.read_text()):
            if "://" in raw:
                continue
            target = (path.parent / unquote(raw)).resolve()
            assert target.is_relative_to(ROOT) and target.exists(), (path, raw)
            count += 1
    guides = {ROOT / "Start Here.pdf": 2, CASE / "Build-guide.pdf": 2,
              PINE / "Pine-guide.pdf": 2, SNAP / "Pine-Snap-guide.pdf": 3}
    for path, pages in guides.items():
        pdf = path.read_bytes()
        assert pdf.startswith(b"%PDF-") and pdf.rstrip().endswith(b"%%EOF"), path
        assert len(re.findall(rb"/Type\s*/Page\b", pdf)) == pages, path
    for name in ("Install.command", "Restore.command"):
        cmd = ROOT / name
        assert cmd.read_bytes().startswith(b"#!/bin/zsh\n") and (cmd.stat().st_mode & 0o111), cmd
    print(f"Guides · {count} local links, four PDFs totalling nine pages, both executable launchers")


def check_stls(directory, report, samples, n, step_name):
    meshes = sorted([*(directory / "print").glob("*.stl"), *(directory / samples).glob("*.stl")])
    assert {p.stem for p in meshes} == report["STL"].keys() and len(meshes) == n
    for path in meshes:
        stl = path.read_bytes()
        triangles, = struct.unpack_from("<I", stl, 80)
        assert triangles == report["STL"][path.stem]["triangles"]
        assert len(stl) == 84 + 50 * triangles
        # Each undirected edge must occur twice with opposite winding.
        edges = Counter()
        for tri in struct.iter_unpack("<12x9f2x", stl[84:]):
            a, b, c = tri[:3], tri[3:6], tri[6:]
            assert a != b and b != c and a != c
            edges.update(((a, b), (b, c), (c, a)))
        assert len(edges) == 3 * triangles
        assert all(edges[b, a] == 1 for a, b in edges), path
    steps = [(step_name, "STEP"), ("Reference-only", "reference_STEP")]
    if "print_STEP" in report:
        steps.append(("Print-parts", "print_STEP"))
    for name, key in steps:
        data = (directory / "cad" / (name + ".step")).read_bytes()
        assert data.count(b"MANIFOLD_SOLID_BREP") == report[key]["valid_solids_after_reimport"]
        assert data.rstrip().endswith(b"END-ISO-10303-21;")
    print(f"{step_name} · {n} closed, consistently wound STLs and {len(steps)} STEP solid counts")


def plate(name, expected, directory=CASE, report=sizes, aliases=None):
    with ZipFile(directory / name) as z:
        assert z.testzip() is None
        assert set(z.namelist()) == {"3D/3dmodel.model", "_rels/.rels", "[Content_Types].xml"}
        root = ET.fromstring(z.read("3D/3dmodel.model"))
    assert root.get("unit") == "millimeter"
    objects = {}
    for obj in root.findall(".//{*}object"):
        part = obj.get("name")
        if directory == CASE:
            part = part.rsplit("_", 1)[0]
        source = aliases[part] if aliases else part
        assert len(obj.findall(".//{*}triangle")) == report["STL"][source]["triangles"]
        objects[obj.get("id")] = part
    instances = [objects[item.get("objectid")] for item in root.findall(".//{*}item")]
    assert Counter(instances) == Counter(expected)


def same_print_mesh(stl, model, angle):
    # A profiled plate recenters vertices. Compare the actual geometry and
    # oriented faces, not just the part name, dimension or published count.
    assert angle in (0, 90)
    def rotate(p):
        return (-p[1], p[0], p[2]) if angle else p

    def oriented(a, b, c):
        return min((a, b, c), (b, c, a), (c, a, b))

    faces = Counter()
    coords = {}
    for tri in struct.iter_unpack("<12x9f2x", stl.read_bytes()[84:]):
        points = [rotate(tri[k:k+3]) for k in (0, 3, 6)]
        faces[oriented(*(coords.setdefault(p, len(coords)) for p in points))] += 1
    vertices = [tuple(float(v.get(k)) for k in "xyz") for v in model.findall(".//{*}vertex")]
    shift = [min(a)-min(b) for a, b in zip(zip(*coords), zip(*vertices))]
    bins = {}
    for p in coords:
        bins.setdefault(tuple(round(x*1000) for x in p), []).append(p)
    ids = []
    for vertex in vertices:
        p = [a+b for a,b in zip(vertex,shift)]
        key = tuple(round(x*1000) for x in p)
        options = bins.get(key, [])
        if not options:
            options = [v for q in product(*[range(i-1,i+2) for i in key]) for v in bins.get(q, [])]
        assert options, (stl, vertex)
        nearest = min(options, key=lambda v: sum((a-b)**2 for a,b in zip(p,v)))
        assert max(abs(a-b) for a,b in zip(nearest,p)) < 0.0002, (stl, vertex)
        ids.append(coords[nearest])
    emitted = Counter(oriented(*(ids[int(t.get(k))] for k in ("v1", "v2", "v3")))
                      for t in model.findall(".//{*}triangle"))
    assert emitted == faces, f"Stale geometry or winding in {stl.name}"


def check_profile(path, parts, report, aliases, layout=None):
    with ZipFile(path) as z:
        assert z.testzip() is None
        assert not any(n.lower().endswith((".gcode", ".bgcode")) for n in z.namelist())
        cfg = json.loads(z.read("Metadata/project_settings.config"))
        assert cfg["printer_settings_id"] == "Bambu Lab X1 Carbon 0.6 nozzle"
        assert cfg["nozzle_diameter"] == ["0.6"] and cfg["layer_height"] == "0.24"
        assert cfg["filament_colour"] == ["#034638"] and cfg["filament_type"] == ["PETG"]
        assert cfg["wall_loops"] == "3" and cfg["enable_support"] == "0"
        model = ET.fromstring(z.read("3D/3dmodel.model"))
        assert model.get("unit") == "millimeter"
        items = model.findall(".//{*}item")
        assert len(items) == len(parts) and all(n.get("printable") == "1" for n in items)
        cfg = ET.fromstring(z.read("Metadata/model_settings.config"))
        assert [n.get("value") for n in cfg.findall("./object/metadata[@key='name']")] == parts
        for name, obj in zip(parts, cfg.findall("./object")):
            stats = obj.find("part/mesh_stat")
            assert int(stats.get("face_count")) == report["STL"][aliases[name]]["triangles"]
            assert all(int(v) == 0 for k, v in stats.attrib.items() if k != "face_count")
            if layout:
                component = model.find(".//{*}object[@id='" + obj.get("id") + "']/{*}components/{*}component")
                local = next(v.lstrip("/") for k,v in component.attrib.items() if k.endswith("}path"))
                mesh = ET.fromstring(z.read(local))
                source = aliases[name]
                stl = path.parents[1] / ("fit" if source.startswith("Test_") else "print") / (source + ".stl")
                same_print_mesh(stl, mesh, layout[name]["angle"])


def check_snap(directory=SNAP):
    data = directory / "checks"
    g = json.loads((data / "geometry.json").read_text())
    matched = json.loads((data / "mesh-match.json").read_text())
    for name, expected in matched["sha256"].items():
        source = (directory / name).resolve()
        assert source.is_relative_to(directory.resolve())
        assert sha256(source.read_bytes()).hexdigest() == expected, name
    check_stls(directory, g, "fit", 9, "Pine-Snap")
    assert g["interference"]["positive_volume_clashes"] == 0
    assert g["STEP"]["valid_solids_after_reimport"] == 5
    assert g["print_STEP"]["valid_solids_after_reimport"] == 7
    gaps = g["minimum_gaps_mm"]
    assert gaps["straight_USB_15x9_to_case"] > 1
    assert all(gaps[name] > 0 for name in (
        "actual_pick_to_guide", "actual_pick_to_eject_port", "glass_to_front",
        "speaker_plug_to_shell", "pcb_hole_radial", "pixels_after_0.8_XY_offset"))
    for amount in g["retention"]["blocked_motion_overlap_mm3"].values():
        assert min(amount if isinstance(amount, list) else [amount]) > 0
    travel = json.loads((data / "motion.json").read_text())
    assert travel["fork_grille_side_and_comparison"]["clear_at_10mm"]
    assert travel["speaker_spring"]["second_key_entry_mm"] > 0
    assert min(travel["speaker_spring"]["flat_first_key_tip_gaps_mm"]) > 0
    layers = json.loads((data / "layers.json").read_text())["parts"]
    assert set(layers) == set(g["STL"])
    assert all(not layer["unattached"] for layer in layers.values())
    jobs = json.loads((data / "slicing.json").read_text())["jobs"]
    for tag, kind, neutral, profiled, count in [
            ("3MF", "Pine", "print/Pine-Snap.3mf", "print/Pine-Snap-X1C-0.6.3mf", 7),
            ("test_3MF", "Fit-check", "fit/Fit-check.3mf", "fit/Fit-X1C-0.6.3mf", 8)]:
        aliases = {name: row["source"] for name, row in g[tag]["layout"].items()}
        job = jobs[kind]
        parts = job["parts"]
        assert job["status"] == "Success." and not job["warning"]
        assert len(parts) == count and set(parts) == aliases.keys()
        assert job["project_sha256"] == matched["sha256"][profiled]
        for plate_name in (profiled, neutral):
            result = matched["plates"][plate_name]
            assert result["triangles"] == job["triangles"]
            assert result["objects"].keys() == aliases.keys()
            for row in result["objects"].values():
                assert row["oriented_faces_identical"] and row["max_xyz_error_mm"] <= matched["vertex_tolerance_mm"]
        assert all(part in aliases for part in ("03_Key", "03_Key_B", "04_Speaker_spring", "05_Service_pick"))
        assert job["layers"] == max(layers[aliases[name]]["layers"] for name in parts)
        assert job["estimated_dimensions_mm"]["USB_width_over_boot_height"] > 16.5
        plate(neutral, parts, directory, g, aliases)
        check_profile(directory / profiled, parts, g, aliases, g[tag]["layout"])
    with ZipFile(directory / "preview/Pine-Snap.usdz") as archive:
        assert archive.testzip() is None
        assert archive.read("0/display.png") == (ROOT / "docs/orbit.png").read_bytes()
    print("Pine Snap · 2 X1C projects match STLs, portable plates, latches, spring, clearances, slices and USDZ")


def check_pine():
    check_stls(PINE, pine, "fit", 5, "Porthole-Pine")
    assert pine["interference"]["positive_volume_clashes"] == 0
    assert pine["STEP"]["valid_solids_after_reimport"] == 3
    assert pine["minimum_gaps_mm"]["straight_USB_15x9_to_case"] > 1
    assert pine["minimum_gaps_mm"]["pixels_after_0.8_XY_offset"] > 0
    layers = json.loads((PINE / "checks/layers.json").read_text())
    assert set(layers) == set(pine["STL"])
    assert all(not v["unattached"] and not v["large_spans_layer_midpoint_mm"] for v in layers.values())
    jobs = json.loads((PINE / "checks/slicing.json").read_text())["jobs"]
    for kind, neutral, profiled in [
            ("Pine", "print/Pine.3mf", "print/Pine-X1C-0.6.3mf"),
            ("Fit-check", "fit/Fit-check.3mf", "fit/Fit-X1C-0.6.3mf")]:
        job = jobs[kind]
        parts = job["parts"]
        assert len(parts) == 3 and job["status"] == "Success." and not job["warning"]
        assert job["layers"] == max(layers[name]["layers"] for name in parts)
        assert job["estimated_clear_widths_mm"]["USB_width_over_boot_height"] > 16.5
        plate(neutral, parts, PINE, pine)
        check_profile(PINE / profiled, parts, pine, {name: name for name in parts})
    with ZipFile(PINE / "preview/Porthole-Pine.usdz") as archive:
        assert archive.testzip() is None
        assert archive.read("0/display.png") == (ROOT / "docs/orbit.png").read_bytes()
    print("Pine · 2 X1C projects, 2 portable plates, assembly clearances, layer checks and USDZ")


if __name__ == "__main__":
    check_guides()
    check_snap()
    check_pine()
    check_stls(CASE, sizes, "test-fit", 11, "Porthole-35")
    plate("test-fit/Fit-check.3mf", ["test_USBC", "test_speaker", "06_clamp"])
    plate("print/Porthole-35_256mm.3mf",
          [part for part in sizes["STL"] if not part.startswith("test_")] + ["07_foot", "09_service_key"])
    with ZipFile(CASE / "preview/Porthole-35.usdz") as archive:
        assert archive.testzip() is None
        assert archive.read("0/display.png") == (ROOT / "docs/orbit.png").read_bytes()
    print("Enclosure · 3 fit pieces and 11 full-plate instances, geometry only, matching USDZ display")
