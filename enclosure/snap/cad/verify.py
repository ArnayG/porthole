"""Independently compare placed neutral and Bambu 3MF triangles against the STLs.

Run after build.py and bambu.py. Reads finished files directly and does not
depend on either exporter. A moved, mirrored, re-tessellated or stale mesh fails.
"""
from argparse import ArgumentParser
from hashlib import sha256
import json
from pathlib import Path
from zipfile import ZipFile

from lxml.etree import fromstring
import numpy as np
from scipy.spatial import cKDTree
import trimesh as tm

PLATES = (('Pine','3MF','print/Pine-Snap.3mf','print/Pine-Snap-X1C-0.6.3mf'),
          ('Fit-check','test_3MF','fit/Fit-check.3mf','fit/Fit-X1C-0.6.3mf'))
TOL_MM = 0.00015  # packing reports round coordinates to 0.0001 mm


def require(condition,msg):
    if not condition:
        raise ValueError(msg)


def moved(vertices,node):
    s = node.get('transform')
    if not s:
        return vertices
    affine = np.fromstring(s,sep=' ').reshape(4,3)
    return vertices @ affine[:3] + affine[3]


def models(z):
    model = fromstring(z.read('3D/3dmodel.model'))
    require(model.get('unit','millimeter')=='millimeter','Scale')
    objects = {o.get('id'):o for o in model.findall('./{*}resources/{*}object')}
    names = {}
    if 'Metadata/model_settings.config' in z.namelist():
        meta = fromstring(z.read('Metadata/model_settings.config'))
        names = {o.get('id'):o.find("metadata[@key='name']").get('value') for o in meta.findall('object')}
    for item in model.findall('./{*}build/{*}item'):
        require(item.get('printable','1')=='1','Non-printable item')
        oid = item.get('objectid')
        obj = objects[oid]
        name = names.get(oid,obj.get('name'))
        components = obj.findall('./{*}components/{*}component')
        if components:
            require(len(components)==1,name+' has an unexpected component')
            component = components[0]
            path = next(v for k,v in component.attrib.items() if k.endswith('}path'))
            ext = fromstring(z.read(path.lstrip('/')))
            require(ext.get('unit','millimeter')=='millimeter','Component scale')
            obj = next(o for o in ext.findall('./{*}resources/{*}object') if o.get('id')==component.get('objectid'))
        mesh = obj.find('{*}mesh')
        v = np.array([(p.get('x'),p.get('y'),p.get('z')) for p in mesh.find('{*}vertices')],float)
        f = np.array([(p.get('v1'),p.get('v2'),p.get('v3')) for p in mesh.find('{*}triangles')],int)
        if components:
            v = moved(v,component)
        yield name,moved(v,item),f


def oriented(faces):
    # Allow only cyclic permutations. Preserve duplicates and face winding.
    cols = (np.arange(3)[None,:]+faces.argmin(axis=1)[:,None])%3
    f = np.take_along_axis(faces,cols,axis=1)
    return f[np.lexsort(f.T[::-1])]


def compare(root,info,name,vertices,faces,geom):
    source = info['source']
    f = root/('fit' if source.startswith('Test') else 'print')/(source+'.stl')
    mesh = tm.load_mesh(f)
    require(len(faces)==len(mesh.faces)==geom['STL'][source]['triangles'],name+' triangle count')
    mesh.apply_transform(tm.transformations.rotation_matrix(np.deg2rad(info['angle']),[0,0,1]))
    xy = np.mean(info['bounds_xy_mm'],axis=0)-np.mean(mesh.bounds[:,:2],axis=0)
    mesh.apply_translation([*xy,0])
    err,idx = cKDTree(mesh.vertices).query(vertices)
    require(err.max()<TOL_MM,f'{name} off by {err.max():.6f} mm')
    require(len(np.unique(idx))==len(mesh.vertices),name+' missing vertices')
    require(np.array_equal(oriented(idx[faces]),oriented(mesh.faces)),name+' topology / winding mismatch')
    return {'stl':f.relative_to(root).as_posix(),'triangles':len(faces),
            'max_xyz_error_mm':round(float(err.max()),8),'oriented_faces_identical':True}


def main(root):
    checks=root/'checks'
    geom=json.loads((checks/'geometry.json').read_text())
    slices=json.loads((checks/'slicing.json').read_text())
    result={'method':'All placed faces mapped to rotated, translated STL vertices. Cyclic permutations allowed. Winding preserved.',
            'vertex_tolerance_mm':TOL_MM,'plates':{},'sha256':{}}
    for job,group,plain,profile in PLATES:
        layout=geom[group]['layout']
        for filename in (plain,profile):
            rows={}
            with ZipFile(root/filename) as z:
                require(z.testzip() is None,filename+' CRC error')
                require(all('gcode' not in path.lower() for path in z.namelist()),'Contains G-code')
                for name,v,f in models(z):
                    require(name in layout and name not in rows,name+' unexpected')
                    rows[name]=compare(root,layout[name],name,v,f,geom)
            require(rows.keys()==layout.keys(),filename+' incomplete plate')
            total=sum(r['triangles'] for r in rows.values())
            if filename==profile:
                sliced=slices['jobs'][job]
                require(sliced['status']=='Success.' and total==sliced['triangles'],filename+' slice mismatch')
                require(sha256((root/filename).read_bytes()).hexdigest()==sliced['project_sha256'],filename+' changed since slicing')
            result['plates'][filename]={'objects':rows,'triangles':total}
            print(filename,len(rows),total,max(row['max_xyz_error_mm'] for row in rows.values()))
    for pattern in ('cad/*.step','print/*.stl','fit/*.stl','print/*.3mf','fit/*.3mf','checks/*.json'):
        for path in sorted(root.glob(pattern)):
            if path.name!='mesh-match.json':
                result['sha256'][path.relative_to(root).as_posix()]=sha256(path.read_bytes()).hexdigest()
    (checks/'mesh-match.json').write_text(json.dumps(result,indent=2)+'\n')


if __name__=='__main__':
    ap=ArgumentParser(description=__doc__)
    ap.add_argument('--root',type=Path,default=Path('build'))
    main(ap.parse_args().root.resolve())
