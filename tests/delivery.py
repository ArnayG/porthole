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
sizes = json.loads((CASE / "checks/geometry.json").read_text())


def check_guides():
    count = 0
    for path in [ROOT / "README.md", CASE / "README.md", *sorted((ROOT / "docs").glob("*.md"))]:
        for raw in re.findall(r'(?:\]\(|href="|src=")([^)"#\s]+)', path.read_text()):
            if "://" in raw:
                continue
            target = (path.parent / unquote(raw)).resolve()
            assert target.is_relative_to(ROOT) and target.exists(), (path, raw)
            count += 1
    for path in [ROOT / "Start Here.pdf", CASE / "Build-guide.pdf"]:
        pdf = path.read_bytes()
        assert pdf.startswith(b"%PDF-") and pdf.rstrip().endswith(b"%%EOF"), path
        assert len(re.findall(rb"/Type\s*/Page\b", pdf)) == 2, path
    for name in ("Install.command", "Restore.command"):
        cmd = ROOT / name
        assert cmd.read_bytes().startswith(b"#!/bin/zsh\n") and (cmd.stat().st_mode & 0o111), cmd
    print(f"Guides · {count} local links, two two-page PDFs, both executable launchers")


def check_stls():
    meshes = sorted([*(CASE / "print").glob("*.stl"), *(CASE / "test-fit").glob("*.stl")])
    assert {p.stem for p in meshes} == sizes["STL"].keys() and len(meshes) == 11
    for path in meshes:
        stl = path.read_bytes()
        triangles, = struct.unpack_from("<I", stl, 80)
        assert triangles == sizes["STL"][path.stem]["triangles"]
        assert len(stl) == 84 + 50 * triangles
        # Each undirected edge must occur twice with opposite winding.
        edges = Counter()
        for tri in struct.iter_unpack("<12x9f2x", stl[84:]):
            a, b, c = tri[:3], tri[3:6], tri[6:]
            assert a != b and b != c and a != c
            edges.update(((a, b), (b, c), (c, a)))
        assert len(edges) == 3 * triangles
        assert all(edges[b, a] == 1 for a, b in edges), path
    for name, key in [("Porthole-35", "STEP"), ("Reference-only", "reference_STEP")]:
        data = (CASE / "cad" / (name + ".step")).read_bytes()
        assert data.count(b"MANIFOLD_SOLID_BREP") == sizes[key]["valid_solids_after_reimport"]
        assert data.rstrip().endswith(b"END-ISO-10303-21;")
    print("Enclosure · 11 closed, consistently wound STLs and both STEP solid counts")


def plate(name, expected):
    with ZipFile(CASE / name) as z:
        assert z.testzip() is None
        assert set(z.namelist()) == {"3D/3dmodel.model", "_rels/.rels", "[Content_Types].xml"}
        root = ET.fromstring(z.read("3D/3dmodel.model"))
    assert root.get("unit") == "millimeter"
    objects = {}
    for obj in root.findall(".//{*}object"):
        part = obj.get("name").rsplit("_", 1)[0]
        assert len(obj.findall(".//{*}triangle")) == sizes["STL"][part]["triangles"]
        objects[obj.get("id")] = part
    instances = [objects[item.get("objectid")] for item in root.findall(".//{*}item")]
    assert Counter(instances) == Counter(expected)


if __name__ == "__main__":
    check_guides()
    check_stls()
    plate("test-fit/Fit-check.3mf", ["test_USBC", "test_speaker", "06_clamp"])
    plate("print/Porthole-35_256mm.3mf",
          [part for part in sizes["STL"] if not part.startswith("test_")] + ["07_foot", "09_service_key"])
    with ZipFile(CASE / "preview/Porthole-35.usdz") as archive:
        assert archive.testzip() is None
        assert archive.read("0/display.png") == (ROOT / "docs/orbit.png").read_bytes()
    print("Enclosure · 3 fit pieces and 11 full-plate instances, geometry only, matching USDZ display")
