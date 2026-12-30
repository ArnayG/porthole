"""Generate the two-plate Willow X1 Carbon project. Never launches a slicer.
All models come from the current STL export. A Bambu project uses a build
space with the origin of plate 2 at X = 1.2 times the plate width.
"""
from argparse import ArgumentParser
import json, zipfile
from pathlib import Path
import xml.etree.ElementTree as ET
import numpy as np
import trimesh as tm

HERE=Path(__file__).resolve().parent
TITLE='Willow-X1C-PLA-0.6.3mf'
SERIAL='02.06.00.51'
CORE='http://schemas.microsoft.com/3dmanufacturing/core/2015/02'
PROD='http://schemas.microsoft.com/3dmanufacturing/production/2015/06'
BBS='http://schemas.bambulab.com/package/2021'
OPC='http://schemas.openxmlformats.org/package/2006'
REL=OPC+'/relationships'
MODEL='http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel'
IDENTITY='1 0 0 0 1 0 0 0 1 0 0 0'
HEAD='<?xml version="1.0" encoding="UTF-8"?>\n'
MHEAD=f'<model unit="millimeter" xml:lang="en-US" xmlns="{CORE}" xmlns:BambuStudio="{BBS}" xmlns:p="{PROD}" requiredextensions="p">'
def xml(root):
    ET.indent(root,space='  ')
    return (HEAD+ET.tostring(root,encoding='unicode')+'\n').encode('utf-8')

def metadata(parent,key,val):
    ET.SubElement(parent,'metadata',key=key,value=str(val))

def attrs(parent,pairs):
    for key,val in pairs.items():metadata(parent,key,val)

def relationships(pairs):
    rs=ET.Element('Relationships',xmlns=REL)
    for i,(target,t) in enumerate(pairs,1):
        ET.SubElement(rs,'Relationship',Target='/'+target,Id=f'rel-{i}',Type=t)
    return xml(rs)

def content_types():
    root=ET.Element('Types',xmlns=OPC+'/content-types')
    types={'rels':'application/vnd.openxmlformats-package.relationships+xml',
        'model':'application/vnd.ms-package.3dmanufacturing-3dmodel+xml','png':'image/png',
        'json':'application/json','config':'application/xml','xml':'application/xml'}
    for ext,s in types.items():ET.SubElement(root,'Default',Extension=ext,ContentType=s)
    ET.SubElement(root,'Override',PartName='/Metadata/project_settings.config',ContentType='application/json')
    return xml(root)

def body(k,m):
    chunks=[HEAD,MHEAD,'<metadata name="BambuStudio:3mfVersion">1</metadata>',
            '<resources>',f'<object id="{2*k-1}" p:UUID="{k:04x}0000-81cb-4c03-9d28-80fed5dfa1dc" type="model">',
            '<mesh><vertices>']
    chunks.extend(f'<vertex x="{x:.12g}" y="{y:.12g}" z="{z:.12g}"/>' for x,y,z in m.vertices)
    chunks.append('</vertices><triangles>')
    chunks.extend(f'<triangle v1="{a}" v2="{b}" v3="{c}"/>' for a,b,c in m.faces)
    chunks.append('</triangles></mesh></object></resources><build/></model>\n')
    return '\n'.join(chunks).encode('utf-8')

def pack(root):
    preset=(HERE/'x1c-pla.json').read_bytes()
    assert SERIAL==json.loads(preset)['version']
    geo=json.loads((root/'checks/geometry.json').read_text())
    model=ET.Element('model',unit='millimeter',xmlns=CORE,requiredextensions='p',
                    **{'xml:lang':'en-US','xmlns:BambuStudio':BBS,'xmlns:p':PROD})
    description=('X1 Carbon, PLA, 0.6 mm nozzle, 0.20 mm layers. Four walls, 5 top/bottom, 15% gyroid. '
        'Plate 1 tests speaker, slide latch, board pins and USB fit. '
        'Plate 2 is the complete screwless case. Print parts as arranged and remove the outer brims. '
        'USB-C left, MIC lower right. Place the speaker grille down, cable to the left. '
        'Seat the spring pad on its hard back. Fit the board glass up. Insert keys from the right, '
        'solid tip first, flat side toward the screen, lower key first. Eject from the two left holes.')
    for key,v in [('Application','BambuStudio-'+SERIAL),('BambuStudio:3mfVersion','1'),
        ('CreationDate','2026-12-30'),('ModificationDate','2026-12-30'),
        ('Title','Willow | ES3C35P desktop speaker'),('Description',description)]:
        ET.SubElement(model,'metadata',name=key).text=v
    R=ET.SubElement(model,'resources')
    build=ET.SubElement(model,'build',{'p:UUID':'2c7c17d8-22b5-4d84-8835-1976022ea369'})
    conf=ET.Element('config')
    cuts=ET.Element('objects')
    head=ET.Element('config')
    h=ET.SubElement(head,'header')
    for suffix,value in [('Type','slicer'),('Version',SERIAL)]:
        ET.SubElement(h,'header_item',key='X-BBL-Client-'+suffix,value=value)
    entries={'[Content_Types].xml':content_types(),'_rels/.rels':relationships([
        ('3D/3dmodel.model',MODEL),('Metadata/plate_1.png',REL+'/metadata/thumbnail'),
        ('Metadata/plate_1.png',BBS+'/cover-thumbnail-middle'),
        ('Metadata/plate_1_small.png',BBS+'/cover-thumbnail-small')]),
        'Metadata/project_settings.config':preset,'Metadata/slice_info.config':xml(head)}
    rels=[]; plates=[]; sequence={}; k=0
    for i,(title,group) in enumerate([('01 - Fit checks','test_3MF'),('02 - Willow case','3MF')],1):
        plate=ET.Element('plate')
        thumbs=f'plate_{i}'
        attrs(plate,dict(plater_id=i,plater_name=title,locked='false',filament_map_mode='Auto For Flush',
                         gcode_file='',thumbnail_file='Metadata/'+thumbs+'.png'))
        plates.append(plate)
        sequence[thumbs]={'nozzle_sequence':[],'optimal_assignment':[],'sequence':[]}
        for suffix in ['.png','_small.png']:
            entries['Metadata/'+thumbs+suffix]=(root/'preview'/(thumbs+suffix)).read_bytes()
        for name,record in geo[group]['layout'].items():
            k+=1
            src=record['source']
            filepath=root/('fit' if src.startswith('Test_') else 'print')/(src+'.stl')
            m=tm.load_mesh(filepath,process=True)
            assert m.is_volume and len(m.faces)>10
            center=m.bounds.mean(axis=0)
            assert np.allclose(center[:2],0,atol=.002) and abs(m.bounds[0,2])<.0001
            x,y=np.round(np.mean(record['bounds_xy_mm'],axis=0),3)
            x+=(i-1)*307.2
            z=center[2]
            mat={0:'1 0 0 0 1 0 0 0 1',90:'0 1 0 -1 0 0 0 0 1'}[record['angle']]
            xf=f'{mat} {x:.6f} {y:.6f} {z:.12g}'
            oid,mid=str(2*k),str(2*k-1)
            path=f'3D/Objects/object_{k}.model'
            rels.append((path,MODEL))
            m.apply_translation(-center)
            entries[path]=body(k,m)
            parent=ET.SubElement(R,'object',{'id':oid,'p:UUID':f'{k:08x}-61cb-4c03-9d28-80fed5dfa1dc','type':'model'})
            ET.SubElement(ET.SubElement(parent,'components'),'component',{
                   'p:path':'/'+path,'objectid':mid,'p:UUID':f'{k:04x}0000-b206-40ff-9872-83e8017abed1','transform':IDENTITY})
            ET.SubElement(build,'item',{'objectid':oid,'p:UUID':f'{2*k:08x}-b1ec-4553-aec9-835e5b724bb4',
                    'transform':xf})
            rec=ET.SubElement(conf,'object',id=oid)
            attrs(rec,dict(name=name,extruder=1))
            ET.SubElement(rec,'metadata',face_count=str(len(m.faces)))
            part=ET.SubElement(rec,'part',id=mid,subtype='normal_part')
            attrs(part,dict(name=name,matrix='1 0 0 0 0 1 0 0 0 0 1 0 0 0 0 1',
                 source_file=filepath.name,source_object_id=0,source_volume_id=0,
                 source_offset_x=center[0],source_offset_y=center[1],source_offset_z=center[2]))
            ET.SubElement(part,'mesh_stat',face_count=str(len(m.faces)),edges_fixed='0',degenerate_facets='0',
                   facets_removed='0',facets_reversed='0',backwards_edges='0')
            ET.SubElement(ET.SubElement(cuts,'object',id=str(k)),'cut_id',id='0',check_sum='1',connectors_cnt='0')
            attrs(ET.SubElement(plate,'model_instance'),dict(object_id=oid,instance_id=0,identify_id=100+k))
    conf.extend(plates)
    ET.SubElement(conf,'assemble')
    entries.update({'Metadata/model_settings.config':xml(conf),
        'Metadata/cut_information.xml':xml(cuts),'Metadata/filament_sequence.json':json.dumps(sequence).encode('utf-8'),
        '3D/3dmodel.model':xml(model),'3D/_rels/3dmodel.model.rels':relationships(rels)})
    assert len(rels)==15
    dst=root/TITLE
    with zipfile.ZipFile(dst,'w') as archive:
        for path,blob in entries.items():
            z=zipfile.ZipInfo(path,date_time=(2026,12,30,0,0,0))
            z.external_attr=0o100644<<16
            archive.writestr(z,blob,compress_type=zipfile.ZIP_DEFLATED,compresslevel=7)
    print(dst,len(rels),'instances,',dst.stat().st_size,'bytes')

if __name__=='__main__':
    ap=ArgumentParser(description=__doc__)
    ap.add_argument('--root',default=Path('build'),type=Path)
    pack(ap.parse_args().root)

