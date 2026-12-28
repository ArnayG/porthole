"""Detect unattached islands above the first layer and measure short spans."""
from argparse import ArgumentParser
from pathlib import Path
import json
import trimesh as tm
import numpy as np
import manifold3d as mf


def evaluate(path,lheight):
    mesh=tm.load_mesh(path,process=True)
    m=mf.Manifold(mf.Mesh(np.array(mesh.vertices,dtype=np.float32),np.array(mesh.faces,dtype=np.uint32)))
    prev=None
    floaters=[];limit=0.;wides=[];stations=0
    for i,z in enumerate(np.arange(lheight/2.,mesh.bounds[1,2]-1.e-5,lheight)):
        layer=m.slice(z)
        if not i:
            contact=layer.area(); base_islands=len(layer.decompose())
        if layer.area()<0.0001:continue
        stations+=1
        if prev:
            for comp in layer.decompose():
                if comp.area()>0.001:
                    sup=(prev^comp).area()
                    if sup<1.e-6:
                        floaters.append((round(z,3),round(comp.area(),5),[round(x,3) for x in comp.bounds()]))
            if (layer-prev).area()>.0001:
                lo=0;hi=10
                for _ in range(9):
                    d=(lo+hi)/2
                    ext=layer-prev.offset(d,quality=12)
                    if ext.area()>.0001:
                        lo=d
                    else:hi=d
                if hi>limit:limit=hi
                if hi>1.55:wides.append([round(z,3),round(hi,2)])
        prev=layer
    return {'layers':stations,'first_layer_islands':base_islands,'bed_contact_mm2':round(contact,1),
            'unattached':floaters,'max_unsupported_radius_mm_approx':round(limit,2),
            'large_spans_layer_midpoint_mm':wides}


if __name__=="__main__":
    ap=ArgumentParser(description=__doc__)
    ap.add_argument("--root",default=Path("build"),type=Path)
    ap.add_argument("--layer",default=.24,type=float)
    args=ap.parse_args()
    root=args.root
    summary={}
    for f in sorted([*root.glob('print/*.stl'),*root.glob('fit/*.stl')]):
        data=evaluate(f,args.layer)
        print(f.stem,data,flush=True)
        summary[f.stem]=data
        assert not data["unattached"] and not data["large_spans_layer_midpoint_mm"],f
    assert len(summary)==5
    (root/"checks/layers.json").write_text(json.dumps(summary,indent=2)+"\n")
