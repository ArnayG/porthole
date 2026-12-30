"""In-plane spring screening on the *printed* profile of the two flexible parts.

The constant-strain triangular elements use plane stress and a nominal PLA
modulus. This is an elastic comparison, not a load or service-life rating.
The model omits layer texture, chamfered skins, friction, stress relaxation,
anisotropy, residual strain and large rotations. Dimensions mm, forces N.
"""
from argparse import ArgumentParser
from dataclasses import replace
import json
from pathlib import Path
import numpy as np
import scipy.sparse as sp
from scipy.sparse.linalg import spsolve
from scipy.spatial import Delaunay
import shapely as sh
import trimesh as tm
from pine import P

E=2800.   # nominal in-plane flexural modulus, used only to scale reaction forces
NU=.36    # assumed transverse contraction ratio


def outline(filename,p,key):
    m=tm.load_mesh(filename)
    section=m.section(plane_origin=m.bounds.mean(0),plane_normal=[0,0,1])
    contours=[]
    for q in section.discrete:
        if key:
            poly=sh.Polygon(q[:,:2]+np.array([1.45,p.key_ctr]))
        else:
            mid=p.speaker_rear-p.bow_t-1.92
            poly=sh.Polygon(np.c_[q[:,1],mid+m.extents[0]/2-q[:,0]])
        contours.append(poly.simplify(.009))
    contours.sort(key=lambda c:-c.area)
    if key:assert len(contours)==3,"Check the two independent spring windows"
    shape=contours[0].difference(sh.union_all(contours[1:]))
    assert shape.is_valid and shape.geom_type=="Polygon"
    return shape


def triangulate(poly,h):
    # Sample both fillets and the straight edges. Only retain triangles lying
    # inside the material. No stiffness is allowed across a slot.
    a,b,c,d=poly.bounds
    lines=sh.segmentize(poly,h)
    loop=np.vstack([np.asarray(t.coords)[:-1] for t in [lines.exterior,*lines.interiors]])
    u,v=np.meshgrid(np.arange(a,c,h),np.arange(b,d,h*.8660254))
    u[1::2]+=h/2.
    interior=sh.contains_xy(poly.buffer(-h*.53),u,v)
    pts=np.vstack((loop,np.c_[u[interior],v[interior]]))
    pts=np.unique(np.round(pts,7),axis=0)
    faces=Delaunay(pts).simplices
    mask=sh.contains_xy(poly,*pts[faces].mean(axis=1).T)
    faces=faces[mask]
    e,f=(pts[faces[:,i]]-pts[faces[:,0]] for i in (1,2))
    area=(e[:,0]*f[:,1]-e[:,1]*f[:,0])/2.
    # Delaunay may close nearly collinear points on the STL boundary with
    # zero-area slivers. Remove only triangles below one ppm of h squared.
    keep=area>h*h*1.e-6
    faces,area=faces[keep],area[keep]
    assert np.all(area>0.) and abs(area.sum()-poly.area)/poly.area<.0003
    idx,rev=np.unique(faces,return_inverse=True)
    return pts[idx],rev.reshape(-1,3),area


class Sheet:
    def __init__(self,shape,h,thickness):
        xy,self.el,self.area=triangulate(shape,h)
        self.x,self.y=xy.T
        self.size=len(self.x)*2
        # Three linear shape functions per element and two displacements at
        # each node. gamma_xy is the engineering shear strain.
        x,y=self.x[self.el],self.y[self.el]
        dx=(np.roll(y,-1,axis=1)-np.roll(y,1,axis=1))/(2*self.area[:,None])
        dy=(np.roll(x,1,axis=1)-np.roll(x,-1,axis=1))/(2*self.area[:,None])
        B=np.zeros((len(x),3,6))
        B[:,0,::2]=B[:,2,1::2]=dx
        B[:,1,1::2]=B[:,2,::2]=dy
        self.B=B
        D=E/(1-NU**2)*np.array([[1,NU,0],[NU,1,0],[0,0,(1-NU)/2]])
        Ke=(B.transpose((0,2,1))@D@B)*(thickness*self.area)[:,None,None]
        self.dof=np.stack((self.el*2,self.el*2+1),axis=2).reshape(-1,6)
        ii=np.repeat(self.dof,6,axis=1)
        jj=np.tile(self.dof,(1,6))
        self.K=sp.coo_matrix((Ke.ravel(),(ii.ravel(),jj.ravel())),
                             shape=(self.size,self.size)).tocsc()
        self.node_count=len(xy)
        self.area_error=round(100*abs(self.area.sum()-shape.area)/shape.area,6)

    def nearest(self,x,y):
        return np.argmin((self.x-x)**2+(self.y-y)**2)

    def solve(self,held,force=None):
        fixed=np.array(list(held),dtype=int)
        free=np.ones(self.size,dtype=bool)
        free[fixed]=False
        u=np.zeros(self.size)
        u[fixed]=list(held.values())
        F=np.zeros(self.size) if force is None else force
        rhs=F-self.K@u
        u[free]=spsolve(self.K[free,:][:,free],rhs[free])
        assert np.isfinite(u).all()
        return u,self.K@u-F

    def vertical_contact(self,lo,hi,zero,force=None):
        # Signorini contact with rigid flat obstacles. A zero-force node may
        # separate. Release any active node that would require a tensile force.
        active=np.where((lo>-1e3)|(hi<1e3))[0]
        f={2*zero:0.}
        lower=(lo>-1.e3)
        active=set(active)
        first=set(active)
        vals=np.where(lower,lo,hi)-self.y
        for itr in range(70):
            fixed={**f,**{2*k+1:vals[k] for k in active}}
            u,R=self.solve(fixed,force)
            yn=self.y+u[1::2]
            release={k for k in active if (1 if lower[k] else -1)*R[2*k+1]<-1.e-7}
            add=set(np.where((yn<lo-1.e-6)|(yn>hi+1.e-6))[0])-active
            if not release and not add:
                return u,R,len(active),itr
            active=(active-release)|add
        raise ValueError("Check contact convergence")

    def summary(self,u):
        e=np.einsum('ijk,ik->ij',self.B,u[self.dof])
        x,y,g=e.T
        principal=.5*(abs(x+y)+np.hypot(x-y,g))
        order=principal.argsort()
        cumulative=np.cumsum(self.area[order])/self.area.sum()
        percentile=lambda f:float(principal[order[np.searchsorted(cumulative,f)]])
        worst=self.el[np.argmax(principal)]
        return {"strain_percent_area_p99":round(100*percentile(.99),3),
                "strain_percent_area_p999":round(100*percentile(.999),3),
                "local_peak_percent":round(float(100*max(principal)),3),
                "peak_at_mm":np.round([self.x[worst].mean(),self.y[worst].mean()],2).tolist()}


def bow_test(sheet,p,lift1,lift2):
    a,b=sheet.x,sheet.y
    lo=np.full_like(a,-1.e4)
    hi=np.full_like(a,1.e4)
    # Rigid box bears against the pad. Two sliding rails press the end flats.
    sx,sy=p.speaker_xy
    mid=np.abs(a-sy)<=p.speaker_h/2
    hi[mid]=p.speaker_rear
    for cy,v in zip(p.rows,(lift1,lift2)):
        if v is not None:
            mask=np.abs(a-cy)<=p.rail_width/2
            lo[mask]=p.bearing-p.bow_preload+v
    i=sheet.nearest(sy,p.speaker_rear)
    u,R,n,it=sheet.vertical_contact(lo,hi,i)
    dz=u[1::2]
    dx=u[0::2]
    endZ=[float(min((b+dz)[np.abs(a-y)<p.rail_width/2])) for y in p.rows]
    reaction=R[1::2]
    F=-reaction[mid].sum()
    return {**sheet.summary(u),"end_contact_z_mm":np.round(endZ,3).tolist(),
            "lateral_travel_abs_mm":round(float(np.abs(dx).max()),3),
            "lateral_extreme_mm":np.round([(a+dx).min(),(a+dx).max()],3).tolist(),
            "rim_reaction_N_est":round(float(F),3),
            "rail_reactions_N_est":[round(float(reaction[np.abs(a-y)<p.rail_width/2].sum()),3)
                                   for y in p.rows],"active_nodes":n,"iterations":it}


def fork_test(sheet,p,squeeze):
    x,y=sheet.x,sheet.y
    # Test the tail in isolation, with its root held and the converging walls
    # acting on both teeth. This avoids assuming one barb pushes the other.
    lo=p.key_ctr-3.12+squeeze
    hi=p.key_ctr+3.12-squeeze
    right=x>47.
    held={i:0. for k in np.where(x<=32.)[0] for i in (2*k,2*k+1)}
    k1,k2=np.argmin(y),np.argmax(y)
    active=set(np.where(right & ((y<lo)|(y>hi)))[0])
    for _ in range(40):
        h={**held,**{2*k+1:(lo if y[k]<p.key_ctr else hi)-y[k] for k in active}}
        u,R=sheet.solve(h)
        ys=y+u[1::2]
        drop={k for k in active if R[2*k+1]*(1 if y[k]<p.key_ctr else -1)<-1.e-7}
        add=set(np.where(right&((ys<lo-1e-6)|(ys>hi+1e-6)))[0])-active
        if not add and not drop:break
        active=(active-drop)|add
    else: raise ValueError('Fork contact failed')
    g=R[1::2]
    y0=ys[(x>50)&(y<p.key_ctr)]
    y1=ys[(x>50)&(y>p.key_ctr)]
    return {**sheet.summary(u),"force_per_tooth_N_est":round(float(g[right&(y<p.key_ctr)].sum()),3),
            "min_tip_separation_mm":round(float(y1.min()-y0.max()),3),
            "tip_compression_mm":round(float(ys[k1]-y[k1]),3)}


def key_test(sheet,p,loads,squeeze=0.):
    a,b=sheet.x,sheet.y
    lo=np.full_like(a,-1.e4)
    hi=np.full_like(a,1.e4)
    for x in p.keepers:
        rail=np.abs(a-x)<2.075
        lo[rail]=p.rail_z+squeeze/2
    for x in p.eyes:
        front=np.abs(a-x)<2.85
        hi[front]=p.stop_z-squeeze/2
    # Load from the speaker at the central section, applied to the top edge.
    at=(np.abs(a-p.speaker_xy[0])<p.bow_w/2)&(np.abs(b-p.bearing)<.015)
    force=np.zeros(sheet.size)
    force[1::2][at]=-loads/at.sum()
    u,R,n,it=sheet.vertical_contact(lo,hi,sheet.nearest(0,p.key_ctr),force)
    r=R[1::2]
    def centre(x):
        i=sheet.nearest(x,p.key_ctr)
        return round(float(u[1::2][i]),3)
    return {**sheet.summary(u),"movement":[centre(v) for v in p.eyes],
            "cam_end":[centre(v) for v in [-52.,50.3,54.9]],
            "shoulder":[round(float((b+u[1::2])[(a>51.81)].min()),3),
                        round(float((b+u[1::2])[(a>51.81)].max()),3)],
            "normal_force_at_lugs_N_est":
            [round(float(-r[abs(a-x)<2.85].sum()),3) for x in p.eyes],
            "center_movement_mm":round(float(u[1::2][at].mean()),3),
            "active_nodes":n,"iterations":it}


def calculate(root,p,h=.30):
    bow=Sheet(outline(root/"print/04_Speaker_spring.stl",p,False),h,p.bow_w)
    rail=Sheet(outline(root/"print/03_Key.stl",p,True),h,p.rail_width)
    print("mesh",h,rail.node_count,bow.node_count,flush=True)
    tests={}
    for name,d,e in [("speaker",0,0),("speaker_entry",p.spring_rise,0),("speaker_plus_0.3",.30,.30)]:
        tests[name]=bow_test(bow,p,p.bow_preload+d,p.bow_preload+e)
        print(name,tests[name],flush=True)
    for name,s in [("barbs",0.),("barbs_tight",.12)]:
        tests[name]=fork_test(rail,p,s)
        print(name,tests[name],flush=True)
    f=max(tests["speaker"]["rail_reactions_N_est"])
    for name,s in [("preload",0.),("tight",.20)]:
        tests[name]=key_test(rail,p,f,s)
        print(name,tests[name],flush=True)
    return {"nominal_mesh_mm":h,"key_nodes":rail.node_count,"spring_nodes":bow.node_count,
            "area_difference_percent":[rail.area_error,bow.area_error],"results":tests}


if __name__=="__main__":
    ap=ArgumentParser(description=__doc__)
    ap.add_argument("--root",default="build",type=Path)
    ap.add_argument("--pitch",nargs="+",type=float,default=[.30,.20])
    a=ap.parse_args()
    p=replace(P,**json.loads((a.root/"checks/geometry.json").read_text())["inputs_mm_except_angles"])
    data={"model":"Planar elastic CST. Vertical contact, sliding ends, no friction. Reactions are estimates only.",
          "limits":"A nominal isotropic material, a solid mid-plane profile and small deflections. Excludes layer texture, creep, fatigue, manufacturing tolerances and actual speaker stiffness. Try the fit plate first.",
          "E_MPa":E,"assumed_nu":NU,"source":"Illustrative PLA elastic modulus, not a measured property of this spool. Strain and travel are the relevant checks.",
          "meshes":[calculate(a.root,p,h) for h in a.pitch]}
    (a.root/"checks/flex.json").write_text(json.dumps(data,indent=2)+"\n")
