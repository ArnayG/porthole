"""Package both X1 Carbon projects in Bambu Studio and prove each re-slices.

Mac example, from the case folder:
    python cad/bambu.py --root .
Uses only local system presets. Never connects to a printer or starts a print.
"""
from argparse import ArgumentParser
from dataclasses import replace
from pathlib import Path
import hashlib
import json
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory
from zipfile import ZipFile

from pine import P
from toolpaths import measure,roof_spans

MACHINE="Bambu Lab X1 Carbon 0.6 nozzle"
PROCESS="0.24mm Standard @BBL X1C 0.6 nozzle"
MATERIAL="Generic PETG"
PLATE="Textured PEI Plate"
COLOUR="#034638"
PRESETS={"machine":MACHINE,"process":PROCESS,"filament":MATERIAL}
JOBS={"Pine":("print/Pine-Snap.3mf","print/Pine-Snap-X1C-0.6.3mf"),
      "Fit-check":("fit/Fit-check.3mf","fit/Fit-X1C-0.6.3mf")}
OVERRIDES={"initial_layer_print_height":"0.24","wall_loops":"3","top_shell_layers":"5",
           "bottom_shell_layers":"5","sparse_infill_density":"15%","sparse_infill_pattern":"gyroid",
           "enable_support":"0","brim_type":"no_brim","seam_position":"back",
           "wall_generator":"arachne","outer_wall_speed":["60"],"bridge_speed":["25"]}


def merge(base,kind,name):
    data=json.loads((base/kind/(name+".json")).read_text())
    parent=data.pop("inherits",None)
    result=merge(base,kind,parent) if parent else {}
    for inc in data.pop("include",[]):
        result.update(merge(base,kind,inc))
    result.update(data)
    return result


def settings(base,dest):
    for kind,name in PRESETS.items():
        data=merge(base,kind,name)
        if kind=="filament":
            assert MACHINE in data["compatible_printers"]
            data.update(default_filament_colour=[COLOUR],filament_colour=[COLOUR])
        elif kind=="process":
            data.update(OVERRIDES)
        (dest/(kind+".json")).write_text(json.dumps(data,indent=2))


def run(executable,dest,source,*options):
    dest.mkdir(exist_ok=True)
    args=[str(executable),"--debug","3",*options,"--arrange","0","--orient","0",
          "--outputdir",str(dest),str(source)]
    proc=subprocess.run(args,cwd=dest,capture_output=True,text=True,timeout=180)
    if proc.returncode:
        raise RuntimeError((proc.stdout+proc.stderr)[-2000:])
    result=json.loads((dest/"result.json").read_text())
    assert result["return_code"]==0,result
    return result


def read_project(path):
    with ZipFile(path) as z:
        assert z.testzip() is None
        assert not any(s.lower().endswith((".gcode",".bgcode")) for s in z.namelist())
        assert all(b"/Users/" not in z.read(n) and b"/private/" not in z.read(n)
                   for n in z.namelist() if not n.endswith(".png"))
        cfg=json.loads(z.read("Metadata/project_settings.config"))
        expected={**OVERRIDES,"nozzle_diameter":["0.6"],"printer_settings_id":MACHINE,
                  "print_settings_id":PROCESS,"curr_bed_type":PLATE,"layer_height":"0.24",
                  "filament_colour":[COLOUR],"filament_settings_id":[MATERIAL],
                  "filament_type":["PETG"],"line_width":"0.62"}
        for key,setting in expected.items():
            assert cfg[key]==setting,(key,cfg[key],setting)


def report_job(directory,result,geom,p):
    plate,=result["sliced_plates"]
    assert plate["warning_message"]=="" and "Support" not in str(plate["feature_type_times"])
    full=any(o["name"]=="01_Front" for o in plate["objects"])
    layout=geom["3MF" if full else "test_3MF"]["layout"]
    assert sorted(o["name"] for o in plate["objects"])==sorted(layout)
    for obj in plate["objects"]:
        assert obj["triangle_count"]==geom["STL"][layout[obj["name"]]["source"]]["triangles"]
        assert abs(obj["bbox"]["z"])<.001
    lines=(directory/"plate_1.gcode").read_text().splitlines()
    header="\n".join(lines[:700])
    def extract(pattern):
        return re.search(pattern,header).group(1).strip()
    for k,v in [("printer_settings_id",MACHINE),("nozzle_diameter","0.6"),("curr_bed_type",PLATE),
                ("filament_type","PETG"),("filament_colour",COLOUR),("enable_support","0"),
                ("layer_height","0.24"),("wall_loops","3"),("wall_generator","arachne")]:
        assert f"; {k} = {v}" in lines[:700],k
    return {"status":result["error_string"],"slicer":lines[1][2:],"warning":plate["warning_message"],
            "parts":[o["name"] for o in plate["objects"]],"triangles":plate["triangle_count"],
            "layers":int(extract(r"total layer number: (\d+)")),
            "filament_g":float(extract(r"total filament weight \[g\] : ([\d.]+)")),
            "total_time":extract(r"total estimated time: (.*)"),
            "max_height_mm":float(extract(r"max_z_height: ([\d.]+)")),
            "estimated_dimensions_mm":measure(lines,plate["objects"],p,geom),
            "roof_paths":roof_spans(lines,plate["objects"],geom)}


def main():
    app=Path("/Applications/BambuStudio.app/Contents")
    ap=ArgumentParser(description=__doc__)
    ap.add_argument("--root",default=Path("build"),type=Path)
    ap.add_argument("--bambu",default=app/"MacOS/BambuStudio",type=Path)
    ap.add_argument("--profiles",default=app/"Resources/profiles/BBL",type=Path)
    ap.add_argument("--verify-only",action="store_true",help="Re-slice the existing Bambu projects")
    args=ap.parse_args()
    root=args.root.resolve()
    geom=json.loads((root/"checks/geometry.json").read_text())
    p=replace(P,**geom["inputs_mm_except_angles"])
    report={"presets":PRESETS,"bed":PLATE,"colour_reference":COLOUR,
            "process_overrides":OVERRIDES,"jobs":{},
            "method":"Offline slice of each saved project without overrides. No print was sent.",
            "roof_test":"Consecutive commanded runs with less than 0.04 mm of overlap against the previous layer. Samples at 0.06 mm or closer. Surface geometry and toolpath span are distinct.",
            "limits":"Widths use commanded extrusion paths. Actual flow, bridge sag and shrinkage are untested."}
    with TemporaryDirectory(prefix="pine-slice-") as folder:
        tmp=Path(folder).resolve()
        if not args.verify_only: settings(args.profiles,tmp)
        staged=[]
        for key,(source,target) in JOBS.items():
            path=root/target
            if not args.verify_only:
                dest=tmp/key
                run(args.bambu,dest,root/source,
                    "--load-settings",f"{tmp}/machine.json;{tmp}/process.json",
                    "--load-filaments",str(tmp/"filament.json"),"--curr-bed-type",PLATE,
                    "--export-3mf",path.name)
                staged.append((dest/path.name,path))
                path=dest/path.name
            read_project(path)
            dest=tmp/("check-"+key)
            result=run(args.bambu,dest,path,"--slice","0")
            job=report_job(dest,result,geom,p)
            job["project_sha256"]=hashlib.sha256(path.read_bytes()).hexdigest()
            print(key,job["filament_g"],"g",job["total_time"],job["estimated_dimensions_mm"])
            report["jobs"][key]=job
        for path,target in staged: shutil.copyfile(path,target)
    (root/"checks/slicing.json").write_text(json.dumps(report,indent=2)+"\n")


if __name__=="__main__":main()
