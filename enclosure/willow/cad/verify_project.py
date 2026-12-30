"""Independent, strict 3MF readback with physical plate, preset and STL checks.
Requires the lib3mf reference SDK. No slicer or printer connection.
"""
from argparse import ArgumentParser
from pathlib import Path
import hashlib, io, json, zipfile
from itertools import combinations
import xml.etree.ElementTree as ET
import numpy as np
from scipy.spatial import cKDTree
import shapely as sh
import trimesh as tm
import lib3mf
from PIL import Image
from package import TITLE

def digest(f):return hashlib.sha256(f.read_bytes()).hexdigest()
def fields(n):return {v.get('key'):v.get('value') for v in n.findall('metadata') if 'key'in v.attrib}
def apply(T,points):
    matrix=np.array([tuple(x) for x in T.Fields],dtype=float)
    assert abs(np.linalg.det(matrix[:3,:])-1)<.0001
    return points@matrix[:3,:]+matrix[3,:]
def canonical(faces):
    # Accept a cyclic rotation of a face. Reject reversed winding.
    a=faces[np.arange(len(faces))[:,None],(np.argmin(faces,axis=1)[:,None]+np.arange(3)[None,:])%3]
    return a[np.lexsort(a.T[::-1])]

def verify(root):
    if not __debug__:raise RuntimeError('Run with Python assertions enabled')
    path=root/TITLE
    g=json.loads((root/'checks/geometry.json').read_text())
    w=lib3mf.Wrapper();model=w.CreateModel();reader=model.QueryReader('3mf')
    reader.SetStrictModeActive(True);reader.ReadFromFile(str(path.resolve()))
    assert reader.GetWarningCount()==0 and model.GetUnit()==lib3mf.ModelUnit.MilliMeter
    assert model.GetMeshObjects().Count()==model.GetComponentsObjects().Count()==model.GetBuildItems().Count()==15
    data={'filename':path.name,'sha256':digest(path),'unit':'mm',
          'reader':'lib3mf '+'.'.join(map(str,w.GetLibraryVersion())),
          'strict':True,'warnings':reader.GetWarningCount(),'sliced':False,
          'geometry_test':'Reconstruct through the reference 3MF SDK. Transform to physical plate coordinates. Match all vertices one-to-one with each STL, including winding and every triangle. Check Z contact, 8 mm optional outer brim plus brim gap and X1C keepouts with bounding rectangles.'}
    instances={}
    it=model.GetBuildItems()
    while it.MoveNext():
        item=it.GetCurrent()
        key=str(int(item.GetUUID()[1].split('-')[0],16))
        assert key not in instances
        parent=item.GetObjectResource()
        assert parent.GetComponentCount()==1
        node=parent.GetComponent(0)
        mesh=node.GetObjectResource()
        assert mesh.IsManifoldAndOriented()
        v=np.array([v.Coordinates[:] for v in mesh.GetVertices()])
        f=np.array([f.Indices[:] for f in mesh.GetTriangleIndices()])
        instances[key]=(apply(item.GetObjectTransform(),apply(node.GetTransform(),v)),f)
    seen=set(); ids=set(); total=0; worst=0.
    with zipfile.ZipFile(path) as z:
        names=z.namelist()
        assert len(names)==len(set(names)) and z.testzip() is None
        for n in names:
            assert '..' not in n and not n.startswith('/') and not n.lower().endswith(('.gcode','.bgcode','.g','.bin','.exe','.command'))
            if n.endswith('.rels'):
                for link in ET.fromstring(z.read(n)):
                    assert link.get('TargetMode')!='External'
                    assert link.get('Target').lstrip('/') in names
            if n.endswith(('.xml','.model','.config','.json')):
                assert b'/Users/' not in z.read(n) and b'/private/tmp/' not in z.read(n)
        p=json.loads(z.read('Metadata/project_settings.config'))
        check={'printer_settings_id':'Bambu Lab X1 Carbon 0.6 nozzle','nozzle_diameter':['0.6'],
               'printer_variant':'0.6','filament_settings_id':['Generic PLA'],'filament_type':['PLA'],
               'filament_ids':['GFL99'],'filament_colour':['#0D4939'],'filament_density':['1.24'],
               'nozzle_temperature':['220'],'nozzle_temperature_initial_layer':['220'],
               'textured_plate_temp':['55'],'textured_plate_temp_initial_layer':['55'],
               'curr_bed_type':'Textured PEI Plate','wall_loops':'4','top_shell_layers':'5',
               'bottom_shell_layers':'5','layer_height':'0.2','initial_layer_print_height':'0.2',
               'sparse_infill_density':'15%','sparse_infill_pattern':'gyroid','brim_type':'outer_only',
               'brim_width':'5','brim_object_gap':'0.18','enable_prime_tower':'0','skirt_loops':'0',
               'enable_support':'0','wall_generator':'arachne','elefant_foot_compensation':'0.15',
               'print_sequence':'by layer','printable_area':['0x0','256x0','256x256','0x256'],
               'bed_exclude_area':['0x0','18x0','18x28','0x28']}
        for k,v in check.items():assert p[k]==v,(k,p[k],v)
        widths={k for k in p if k.endswith('line_width')}
        assert len(widths)>=8 and all(p[k]=='0.62'for k in widths)
        overrides=set(p['different_settings_to_system'][0].split(';'))
        assert {'wall_loops','layer_height','initial_layer_print_height','sparse_infill_density',
             'sparse_infill_pattern','top_shell_layers','bottom_shell_layers','brim_width','enable_support'}|widths<=overrides
        assert p['print_settings_id'].startswith('0.20mm Willow PLA') and p['inherits_group'][0].endswith('X1C 0.6 nozzle')
        assert all('PETG' not in str(v)for k,v in p.items() if not k.endswith('gcode'))
        data['profile']=check|{'line_width':p['line_width'],'print_settings_id':p['print_settings_id']}
        conf=ET.fromstring(z.read('Metadata/model_settings.config'))
        meta={q.attrib['id']:q for q in conf.findall('object')}
        assert len(meta)==15 and len(conf.findall('plate'))==2
        assert set(json.loads(z.read('Metadata/filament_sequence.json')))=={'plate_1','plate_2'}
        assert set(meta)==set(instances)
        data['plates']=[]
        for i,plate in enumerate(conf.findall('plate'),1):
            cfg=fields(plate)
            assert int(cfg['plater_id'])==i and not cfg['gcode_file']
            layout=g['test_3MF' if i==1 else '3MF']['layout']
            for pixels,suffix in [(512,''),(128,'_small')]:
                fn=f'plate_{i}{suffix}.png'
                img=z.read('Metadata/'+fn)
                assert img==(root/'preview'/fn).read_bytes()
                image=Image.open(io.BytesIO(img))
                assert image.mode=='RGBA' and image.size==(pixels,pixels) and image.getbbox()
                image.load()
            assert cfg['thumbnail_file']==f'Metadata/plate_{i}.png'
            boxes=[];objects={}; zmax=0.
            for rec in plate.findall('model_instance'):
                fields_inst=fields(rec);oid=fields_inst['object_id']
                assert oid not in seen and fields_inst['instance_id']=='0'
                assert fields_inst['identify_id'] not in ids
                ids.add(fields_inst['identify_id']);seen.add(oid)
                top=fields(meta[oid]);sub=fields(meta[oid].find('part'))
                name=top['name'];details=layout[name];kind=details['source']
                assert top['extruder']=='1' and sub['source_file']==kind+'.stl'
                stl=root/('fit' if kind.startswith('Test_')else 'print')/sub['source_file']
                ref=tm.load_mesh(stl,process=True)
                assert ref.is_volume and ref.body_count==1
                angle=np.radians(details['angle'])
                ref.apply_transform(tm.transformations.rotation_matrix(angle,[0,0,1]))
                x,y=np.round(np.mean(details['bounds_xy_mm'],axis=0),3)
                ref.apply_translation([x,y,0])
                vert,faces=instances[oid]
                vert=vert.copy();vert[:,0]-=307.2*(i-1)
                err,index=cKDTree(ref.vertices).query(vert)
                assert len(np.unique(index))==len(vert)==len(ref.vertices)
                assert err.max()<.002,(name,err.max())
                assert np.array_equal(canonical(index[faces]),canonical(ref.faces)),name
                assert g['STL'][kind]['triangles']==len(faces)==int(meta[oid].find('part/mesh_stat').get('face_count'))
                lo=vert.min(axis=0);hi=vert.max(axis=0)
                assert abs(lo[2])<.0002 and hi[2]<float(p['printable_height'])
                assert np.allclose([lo[:2],hi[:2]],details['bounds_xy_mm'],atol=.001)
                boxes.append(sh.box(*lo[:2],*hi[:2]))
                zmax=max(zmax,hi[2]);worst=max(worst,err.max());total+=len(faces)
                objects[name]={'source':stl.name,'stl_sha256':digest(stl),'oriented_triangles':len(faces),
                     'max_vertex_error_mm':round(float(err.max()),7),'height_mm':round(float(hi[2]),4),
                     'bed_xy_mm':[list(np.round(lo[:2],3)),list(np.round(hi[:2],3))]}
            assert set(layout)==set(objects)
            d=min(a.distance(b) for a,b in combinations(boxes,2))
            # Reserve 8 mm for the widest requested brim and its air gap.
            pad=8+float(p['brim_object_gap'])
            assert d>2*pad,d
            keepout=sh.box(0,0,18,28)
            bed=sh.box(0,20,256,256)
            for b in boxes:
                buffered=b.buffer(pad,join_style='mitre')
                assert bed.contains(buffered) and buffered.disjoint(keepout)
            min_gap=min(b.distance(bed.boundary)-pad for b in boxes)
            data['plates'].append({'id':i,'title':cfg['plater_name'],'count':len(objects),'objects':objects,
               'height_mm':round(float(zmax),3),'minimum_bbox_separation_mm':round(d,3),
               'remaining_between_5mm_brims_mm':round(d-2*(5+.18),3),
               'remaining_between_8mm_brims_mm':round(d-2*pad,3),
               'edge_margin_after_8mm_brim_and_front_strip_mm':round(min_gap,3)})
    assert len(seen)==len(ids)==len(instances)==15
    data.update(all_triangles_equal=True,total_placed_triangles=total,largest_error_mm=round(float(worst),7))
    out=root/'checks/project.json'
    out.write_text(json.dumps(data,indent=2)+'\n')
    print('PASS',data['reader'],len(ids),'placed parts,',total,'matching oriented triangles,',
          round(float(worst),7),'mm worst vertex error')
    for p in data['plates']:print(p['title'],p['count'],'objects;',p['minimum_bbox_separation_mm'],'mm bounding box separation')
    print(data['sha256'])

if __name__=='__main__':
    a=ArgumentParser(description=__doc__)
    a.add_argument('--root',type=Path,default=Path('build'))
    verify(a.parse_args().root)

