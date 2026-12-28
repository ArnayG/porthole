"""Create an Apple Quick Look scale model. Geometry in cm, Y up, front +Z."""
from pathlib import Path
from math import radians,sin,cos
import numpy as np
import trimesh as tm
from pxr import Usd, UsdGeom, UsdShade, UsdUtils, Sdf, Gf, Vt, Kind, UsdValidation

import json, shutil
pine=Path(__file__).resolve().parents[1]
from paths import BASE, ART
base=BASE
src=base/'scene'
data=json.loads((src/'model.json').read_text())
wd=base/'quicklook'
wd.mkdir(exist_ok=True)
shutil.copyfile(ART/'orbit.png',wd/'display.png')
output=pine/'preview/Pine-Snap.usdz'
output.parent.mkdir(exist_ok=True)
stage=Usd.Stage.CreateNew(str(wd/'Porthole.usdc'))
UsdGeom.SetStageMetersPerUnit(stage,.01)
UsdGeom.SetStageUpAxis(stage,UsdGeom.Tokens.y)
root=UsdGeom.Xform.Define(stage,'/Porthole')
stage.SetDefaultPrim(root.GetPrim())
Usd.ModelAPI(root.GetPrim()).SetKind(Kind.Tokens.component)
UsdGeom.Scope.Define(stage,'/Porthole/Materials')
a=radians(data['lean'])
rot=np.array([[1,0,0],[0,-cos(a),-sin(a)],[0,sin(a),-cos(a)]],np.float64)
offset=np.array((0,data['floor']*cos(a),data['depth']/2))
def material(name,color,rough=.42,metal=0.,art=False):
    p='/Porthole/Materials/'+name
    mat=UsdShade.Material.Define(stage,p)
    surf=UsdShade.Shader.Define(stage,p+'/Surface')
    surf.CreateIdAttr('UsdPreviewSurface')
    diffuse=surf.CreateInput('diffuseColor',Sdf.ValueTypeNames.Color3f)
    diffuse.Set(Gf.Vec3f(*color))
    surf.CreateInput('roughness',Sdf.ValueTypeNames.Float).Set(rough)
    surf.CreateInput('metallic',Sdf.ValueTypeNames.Float).Set(metal)
    if art:
        prim=UsdShade.Shader.Define(stage,p+'/UVs')
        prim.CreateIdAttr('UsdPrimvarReader_float2')
        prim.CreateInput('varname',Sdf.ValueTypeNames.String).Set('st')
        pic=UsdShade.Shader.Define(stage,p+'/Display')
        pic.CreateIdAttr('UsdUVTexture')
        pic.CreateInput('file',Sdf.ValueTypeNames.Asset).Set(Sdf.AssetPath('display.png'))
        pic.CreateInput('sourceColorSpace',Sdf.ValueTypeNames.Token).Set('sRGB')
        pic.CreateInput('st',Sdf.ValueTypeNames.Float2).ConnectToSource(prim.ConnectableAPI(),'result')
        pic.CreateOutput('rgb',Sdf.ValueTypeNames.Float3)
        diffuse.ConnectToSource(pic.ConnectableAPI(),'rgb')
    mat.CreateSurfaceOutput().ConnectToSource(surf.ConnectableAPI(),'surface')
    return mat

plastic=material('PinePETG',(.00091,.06125,.03955),.36)
glass=material('BlackGlass',(.004,.006,.008),.19)
pcb=material('Board',(.005,.012,.018),.48)
speaker=material('Speaker',(.005,.006,.007),.7)

steel=material('Receptacle',(.725,.74,.76),.28,.83)
display=material('Display',(.78,.77,.75),.68,0.,True)
def put(name,mesh,mat,uv=None):
    geo=UsdGeom.Mesh.Define(stage,'/Porthole/'+name)
    geo.CreateSubdivisionSchemeAttr(UsdGeom.Tokens.none)
    meshpoints=((mesh.vertices@rot.T+offset)*.1).astype(np.float32)
    geo.CreatePointsAttr(Vt.Vec3fArray.FromNumpy(np.ascontiguousarray(meshpoints)))
    geo.CreateExtentAttr([Gf.Vec3f(*map(float,meshpoints.min(axis=0))),Gf.Vec3f(*map(float,meshpoints.max(axis=0)))])
    geo.CreateFaceVertexCountsAttr(Vt.IntArray.FromNumpy(np.full(len(mesh.faces),3,dtype=np.int32)))
    geo.CreateFaceVertexIndicesAttr(Vt.IntArray.FromNumpy(np.array(mesh.faces.flatten(),dtype=np.int32)))
    raw=tm.geometry.weighted_vertex_normals(len(mesh.vertices),mesh.faces,
            mesh.face_normals,mesh.face_angles,use_loop=True)
    normals=(raw@rot.T).astype(np.float32)
    geo.CreateNormalsAttr(Vt.Vec3fArray.FromNumpy(np.ascontiguousarray(normals)))
    geo.SetNormalsInterpolation(UsdGeom.Tokens.vertex)
    if uv is not None:
        st=UsdGeom.PrimvarsAPI(geo).CreatePrimvar('st',Sdf.ValueTypeNames.TexCoord2fArray,UsdGeom.Tokens.vertex)
        st.Set(uv)
    UsdShade.MaterialBindingAPI.Apply(geo.GetPrim()).Bind(mat)
def load(file,mat):
    m=tm.load_mesh(file,process=True)
    m=tm.graph.smooth_shade(m,angle=radians(31),facet_minarea=None)
    put('Model_'+file.stem,m,mat)

for file in sorted(src.glob("*.stl")):
    k=file.stem
    if k=="components":continue
    mat=plastic if k.startswith("0") else {"usb":steel,"speaker":speaker,"pad":speaker,"glass":glass}.get(k,pcb)
    load(file,mat)
load(base/"details/black_tongue.stl",pcb)
sx,sy=[i/2 for i in data["active"]]
x,z=data["display"],data["glass_z"]-.035
m=tm.Trimesh(vertices=np.array([(x-sx,-sy,z),(x-sx,sy,z),(x+sx,sy,z),(x+sx,-sy,z)]),
             faces=[[0,1,2],[0,2,3]],process=False)
put('Screen',m,display,[(0,1),(0,0),(1,0),(1,1)])
stage.GetRootLayer().Save()
assert UsdUtils.CreateNewARKitUsdzPackage(Sdf.AssetPath(str(wd/'Porthole.usdc')),str(output))
check=Usd.Stage.Open(str(output))
cache=UsdGeom.BBoxCache(Usd.TimeCode.Default(),[UsdGeom.Tokens.default_])
bounds=cache.ComputeWorldBound(check.GetDefaultPrim()).ComputeAlignedBox()
print(bounds, 'mm',np.asarray(bounds.GetSize())*10,flush=True)
parts=np.vstack([np.asarray(UsdGeom.Mesh(pr).GetPointsAttr().Get()) for pr in check.Traverse()
    if pr.IsA(UsdGeom.Mesh) and pr.GetName().startswith('Model_0')])
print('Prints alone',np.ptp(parts,axis=0)*10)

report=json.loads((pine/"checks/geometry.json").read_text())
assert np.allclose(np.ptp(parts,axis=0)*10,np.array(report["printed_W_D_H_mm"])[[0,2,1]],atol=.08)
assert np.allclose(np.asarray(bounds.GetSize())*10,np.array(report["assembled_W_D_H_mm"])[[0,2,1]],atol=.08)

validators=UsdValidation.ValidationRegistry().GetOrLoadAllValidators()
errors=UsdValidation.ValidationContext(validators).Validate(check)
assert not errors,[e.GetErrorAsString() for e in errors]
print('Passed',len(validators),'OpenUSD validators')
