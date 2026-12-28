"""Sanity-check the files as a recipient would get them. Python standard library only."""
from collections import Counter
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
sizes = json.loads((CASE / "checks/geometry.json").read_text())
pine = json.loads((PINE / "checks/geometry.json").read_text())


def check_guides():
    count = 0
    for path in [ROOT / "README.md", ROOT / "link/README.md", CASE / "README.md", PINE / "README.md",
                 *sorted((ROOT / "docs").glob("*.md"))]:
        for raw in re.findall(r'(?:\]\(|href="|src=")([^)"#\s]+)', path.read_text()):
            if "://" in raw:
                continue
            target = (path.parent / unquote(raw)).resolve()
            assert target.is_relative_to(ROOT) and target.exists(), (path, raw)
            count += 1
    for path in [ROOT / "Start Here.pdf", CASE / "Build-guide.pdf", PINE / "Pine-guide.pdf"]:
        pdf = path.read_bytes()
        assert pdf.startswith(b"%PDF-") and pdf.rstrip().endswith(b"%%EOF"), path
        assert len(re.findall(rb"/Type\s*/Page\b", pdf)) == 2, path
    for name in ("Install.command", "Restore.command"):
        cmd = ROOT / name
        assert cmd.read_bytes().startswith(b"#!/bin/zsh\n") and (cmd.stat().st_mode & 0o111), cmd
    print(f"Guides · {count} local links, three two-page PDFs, both executable launchers")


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
    for name, key in [(step_name, "STEP"), ("Reference-only", "reference_STEP")]:
        data = (directory / "cad" / (name + ".step")).read_bytes()
        assert data.count(b"MANIFOLD_SOLID_BREP") == report[key]["valid_solids_after_reimport"]
        assert data.rstrip().endswith(b"END-ISO-10303-21;")
    print(f"{step_name} · {n} closed, consistently wound STLs and both STEP solid counts")


def plate(name, expected, directory=CASE, report=sizes):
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
        assert len(obj.findall(".//{*}triangle")) == report["STL"][part]["triangles"]
        objects[obj.get("id")] = part
    instances = [objects[item.get("objectid")] for item in root.findall(".//{*}item")]
    assert Counter(instances) == Counter(expected)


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
        with ZipFile(PINE / profiled) as z:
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
            assert len(items) == 3 and all(n.get("printable") == "1" for n in items)
            cfg = ET.fromstring(z.read("Metadata/model_settings.config"))
            assert [n.get("value") for n in cfg.findall("./object/metadata[@key='name']")] == parts
            for name, obj in zip(parts, cfg.findall("./object")):
                stats = obj.find("part/mesh_stat")
                assert int(stats.get("face_count")) == pine["STL"][name]["triangles"]
                assert all(int(v) == 0 for k, v in stats.attrib.items() if k != "face_count")
    with ZipFile(PINE / "preview/Porthole-Pine.usdz") as archive:
        assert archive.testzip() is None
        assert archive.read("0/display.png") == (ROOT / "docs/orbit.png").read_bytes()
    print("Pine · 2 X1C projects, 2 portable plates, assembly clearances, layer checks and USDZ")


if __name__ == "__main__":
    check_guides()
    check_pine()
    check_stls(CASE, sizes, "test-fit", 11, "Porthole-35")
    plate("test-fit/Fit-check.3mf", ["test_USBC", "test_speaker", "06_clamp"])
    plate("print/Porthole-35_256mm.3mf",
          [part for part in sizes["STL"] if not part.startswith("test_")] + ["07_foot", "09_service_key"])
    with ZipFile(CASE / "preview/Porthole-35.usdz") as archive:
        assert archive.testzip() is None
        assert archive.read("0/display.png") == (ROOT / "docs/orbit.png").read_bytes()
    print("Enclosure · 3 fit pieces and 11 full-plate instances, geometry only, matching USDZ display")
