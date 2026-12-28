"""Detect unattached islands above the first layer and measure short spans."""
from argparse import ArgumentParser
from pathlib import Path
import json
import trimesh as tm
import numpy as np
import manifold3d as mf
import shapely as sh


def profile(section):
    rings=[]
    for v in section.to_polygons():
        rings.append(sh.LinearRing(v))
    return sh.build_area(sh.GeometryCollection(rings))


def bridge(above,below):
    # Only examine regions outside the approximately half-bead offset.
    # For each sampled point seek two-sided support in one of eight directions.
    # The interval between first supported samples bounds the unsupported span.
    low=profile(below)
    high=profile(above)
    # 0.25 mm is smaller than half the nominal 0.62 mm bead. Sample
    # possible nozzle centers, not the free outside edge of a curved bead.
    # The separate path checker also inspects the actual curved toolpaths.
    outside=high.buffer(-.25).difference(low.buffer(.37))
    if outside.area<.0003:return 0.,0,0
    sh.prepare(low)
    sh.prepare(high)
    bad=hits=0
    longest=0.
    for r in sh.get_parts(outside):
        if r.area<.0003:continue
        x,y,u,v=r.bounds
        xx,yy=np.meshgrid(np.arange(x,u+.10,.18),np.arange(y,v+.10,.18))
        take=sh.contains_xy(r,xx,yy)
        c=r.representative_point()
        a=np.r_[xx[take],c.x]
        b=np.r_[yy[take],c.y]
        best=np.full_like(a,100.)
        # Sample along a line in both directions every 0.10 mm.
        D=np.arange(.1,4.01,.1)
        for t in np.arange(8)*np.pi/8:
            span=np.zeros_like(a)
            for side in (-1.,1.):
                l=a[:,None]+side*np.cos(t)*D[None,:]
                j=b[:,None]+side*np.sin(t)*D[None,:]
                valid=np.logical_and.accumulate(sh.contains_xy(high,l,j),axis=1)
                support=sh.contains_xy(low,l,j)&valid
                span+=np.where(support.any(axis=1),D[support.argmax(axis=1)],100.)
            best=np.minimum(best,span)
        bad+=int((best>4.0).sum())
        hits+=len(a)
        longest=max(longest,float(best.max()))
    return round(longest,3),hits,bad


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
                if hi>.37:
                    span,points,bad=bridge(layer,prev)
                    if points:wides.append({"layer_mid_mm":float(round(z,3)),
                        "max_radius_mm":round(hi,3),"max_chord_mm":span,
                        "samples":points,"without_two_sided_support":bad})
        prev=layer
    return {'layers':stations,'first_layer_islands':base_islands,'bed_contact_mm2':round(contact,1),
            'unattached':floaters,'max_unsupported_radius_mm_approx':round(limit,2),
            'bridge_regions':wides}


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
        assert not data["unattached"],f
        assert all(r['without_two_sided_support']==0 for r in data['bridge_regions']),f
    assert len(summary)==9
    (root/"checks/layers.json").write_text(json.dumps({
        "layer_mm":args.layer,
        "method":"STL at each layer midpoint. Every new island must overlap the preceding section. Beyond a 0.37 mm offset, test potential bead centers 0.25 mm inside the boundary on a 0.18 mm grid for a two-sided chord of at most 4 mm in one of eight directions. See slicing.json for actual toolpaths.",
        "parts":summary},indent=2)+"\n")
