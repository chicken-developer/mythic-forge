"""Kingdom blockout generator: Map.jpg segmentation -> terrain / fortification / prop meshes + layout JSON.
Frame used here (right-handed, metres): x = east, y = north, z = up, origin = central fountain.
Unreal frame written to the layout JSON: X = north, Y = east, Z = up (centimetres are applied in Unreal)."""
import numpy as np, cv2, json, math, pickle
from scipy import ndimage as ndi
S=0.5                     # metres per pixel of Map.jpg (Map_Overview scale bar: city ~ 480 m across)
OX,OY=684,470             # fountain pixel
SEA_Z=-4.0
seg=np.load('seg.npz'); D=json.load(open('digit.json'))
cls=seg['cls']; plot=seg['plot']; city=seg['city']; stair=seg['stair']; tree=seg['tree']
H,W=cls.shape
cls=cls.copy(); plot=plot.copy()
# cleanup: fill number holes in plots, keep wood only for the NW bridge, drop tiny land specks
for d in np.unique(plot):
    if d: plot[ndi.binary_fill_holes(plot==d)&(plot==0)]=d
uu=np.arange(W)[None,:]; vv=np.arange(H)[:,None]
bridge=(cls==9)&(uu<420)&(vv<300)
bad=(cls==9)&~bridge
cls[bad&city]=3; cls[bad&~city&(uu>850)&(vv>780)]=1
if (cls==9).sum()!=bridge.sum():
    m=(cls==9)&~bridge; ii=ndi.distance_transform_edt(m,return_distances=False,return_indices=True); cls[m]=cls[ii[0],ii[1]][m]
pz_=(uu>930)&(vv>872)&~seg['harbor']&(cls==3); cls[pz_]=1
# rock drawn right outside the wall (wall / gate artwork) is not terrain: take the neighbouring ground instead
band=cv2.dilate(city.astype(np.uint8),np.ones((41,41),np.uint8)).astype(bool)&~city
far_sea=ndi.distance_transform_edt(cls!=1)>24
m=band&(cls==4)&far_sea
ii=ndi.distance_transform_edt(m|(cls==4),return_distances=False,return_indices=True); cls[m]=np.where(cls[ii[0],ii[1]][m]==1,2,cls[ii[0],ii[1]][m])
# a paved strip through every gate so the entrances are never blocked
for gx,gy in D['gates'].values():
    r_=np.hypot(uu-gx,vv-gy); dx_,dy_=gx-684,gy-470; nn=math.hypot(dx_,dy_); dx_,dy_=dx_/nn,dy_/nn
    along=(uu-gx)*dx_+(vv-gy)*dy_; across=np.abs(-(uu-gx)*dy_+(vv-gy)*dx_)
    cls[(np.abs(along)<50)&(across<9)&(cls!=1)]=3
# open water around the piers (keep the lighthouse island)
pz2=(uu>936)&(uu<1250)&(vv>878)&(vv<1030)&~seg['harbor']&(np.hypot(uu-1187,vv-1012)>46); cls[pz2]=1
lab_,n_=ndi.label(cls!=1); sz_=ndi.sum(cls!=1,lab_,range(1,n_+1)); small=np.isin(lab_,1+np.nonzero(sz_<80)[0]); cls[small]=1
lab_,n_=ndi.label(cls==1); sz_=ndi.sum(cls==1,lab_,range(1,n_+1)); small=np.isin(lab_,1+np.nonzero(sz_<60)[0])
ii=ndi.distance_transform_edt(small,return_distances=False,return_indices=True); cls[small]=cls[ii[0],ii[1]][small]
ZONE={int(k):v for k,v in D['zone'].items()}; TIER=D['tier']
def p2m(u,v): return ((u-OX)*S,(OY-v)*S)
rng=np.random.RandomState(7)
# ---------------------------------------------------------------- height field (per pixel)
sea=cls==1; rock=cls==4; land=~sea
known=np.zeros((H,W),bool); val=np.zeros((H,W),np.float32)
for d,z in ZONE.items():
    m=plot==d; known|=m; val[m]=TIER[z]
far=np.zeros((H,W),bool); far[:40,:]=True; far&=land&~rock; known|=far; val[far]=2.0
free=land&~rock
# harmonic-ish fill on free land
idx=ndi.distance_transform_edt(~known,return_distances=False,return_indices=True)
h=val[idx[0],idx[1]].copy()
for it in range(60):
    hb=cv2.GaussianBlur(h,(0,0),6); h=np.where(known,val,hb)
smooth=h.copy()
# terrace to the 0 / 2 / 4 m tiers with short banks; stairs get a full-length ramp
t=smooth/2.0; f=np.floor(t); fr=t-f
stair_d=cv2.dilate(stair.astype(np.uint8),np.ones((9,9),np.uint8))>0
w=np.where(stair_d,0.5,0.16)
s=np.clip((fr-0.5)/(2*w)+0.5,0,1)
ter=(f+s)*2.0
ter=cv2.GaussianBlur(ter.astype(np.float32),(0,0),1.2)
ter=np.where(known,val,ter)
# rock: from the land edge down to the sea bed, with bumps
d_sea=ndi.distance_transform_edt(~sea)*S            # metres from the sea, on land
idx2=ndi.distance_transform_edt(~free,return_distances=False,return_indices=True)
near=ter[idx2[0],idx2[1]]; d_free=ndi.distance_transform_edt(~free)*S
n1=cv2.GaussianBlur(rng.rand(H,W).astype(np.float32),(0,0),6); n1=(n1-n1.mean())/n1.std()
n2=cv2.GaussianBlur(rng.rand(H,W).astype(np.float32),(0,0),2.0); n2=(n2-n2.mean())/n2.std()
k=np.clip(d_sea/10.0,0,1); k=k*k*(3-2*k)
main_rock=d_free<60
rock_h=np.where(main_rock,(SEA_Z-1.0)+(near+1.5-(SEA_Z-1.0))*k,(SEA_Z-1.0)+np.minimum(d_sea*0.9,7.5))
rock_h=rock_h+np.clip(d_sea/6,0,1)*(1.3*n1+0.6*n2)
# islands are detached: lighthouse island gets a flat top
hf=np.where(rock,rock_h,ter).astype(np.float32)
d_land=ndi.distance_transform_edt(sea)*S
hf=np.where(sea,np.maximum(SEA_Z-1.0-d_land*0.5,SEA_Z-5.0),hf)
lh_px=(1187,1012)
isl=(cls==2)&(np.hypot(np.arange(W)[None,:]-lh_px[0],np.arange(H)[:,None]-lh_px[1])<60)
hf[isl]=3.0; known_flat=known|isl
hf=cv2.GaussianBlur(hf,(0,0),1.0); hf=np.where(known_flat,np.where(isl,3.0,val),hf)
np.save('height.npy',hf)
def hz(x,y):
    u=int(round(x/S+OX)); v=int(round(OY-y/S)); return float(hf[min(max(v,0),H-1),min(max(u,0),W-1)])
# ---------------------------------------------------------------- mesh container
class Mesh:
    def __init__(s,name): s.name=name; s.v=[]; s.f=[]; s.m=[]; s.mats=[]
    def mat(s,n):
        if n not in s.mats: s.mats.append(n)
        return s.mats.index(n)
    def add(s,verts,faces,mat):
        o=len(s.v); s.v.extend(map(tuple,verts)); mi=s.mat(mat)
        for a in faces: s.f.append(tuple(o+i for i in a)); s.m.append(mi)
    def box(s,c,size,yaw,mat):
        cx,cy,cz=c; sx,sy,sz=[q/2 for q in size]; co,si=math.cos(yaw),math.sin(yaw)
        P=[]
        for dz in(-sz,sz):
            for dx,dy in((-sx,-sy),(sx,-sy),(sx,sy),(-sx,sy)): P.append((cx+dx*co-dy*si,cy+dx*si+dy*co,cz+dz))
        F=[(0,3,2),(0,2,1),(4,5,6),(4,6,7),(0,1,5),(0,5,4),(1,2,6),(1,6,5),(2,3,7),(2,7,6),(3,0,4),(3,4,7)]
        s.add(P,F,mat)
    def cyl(s,c,r0,r1,z0,z1,mat,n=20,cap=True):
        cx,cy=c; P=[]; F=[]
        for k in range(n):
            a=2*math.pi*k/n; P.append((cx+r0*math.cos(a),cy+r0*math.sin(a),z0)); P.append((cx+r1*math.cos(a),cy+r1*math.sin(a),z1))
        for k in range(n):
            a,b,c2,d=2*k,2*((k+1)%n),2*((k+1)%n)+1,2*k+1; F+= [(a,b,c2),(a,c2,d)]
        if cap:
            P.append((cx,cy,z1)); P.append((cx,cy,z0)); t=len(P)-2
            for k in range(n): F.append((t,2*k+1,2*((k+1)%n)+1)); F.append((t+1,2*((k+1)%n),2*k))
        s.add(P,F,mat)
    def gable(s,c,size,yaw,z0,rise,mat):       # prism roof, ridge along local x
        cx,cy=c; sx,sy=size[0]/2,size[1]/2; co,si=math.cos(yaw),math.sin(yaw)
        L=[(-sx,-sy,z0),(sx,-sy,z0),(sx,sy,z0),(-sx,sy,z0),(-sx,0,z0+rise),(sx,0,z0+rise)]
        P=[(cx+x*co-y*si,cy+x*si+y*co,z) for x,y,z in L]
        s.add(P,[(0,1,5),(0,5,4),(2,3,4),(2,4,5),(3,0,4),(1,2,5),(0,3,2),(0,2,1)],mat)
meshes={}
# ---------------------------------------------------------------- terrain grid (1 m cells = 2 px)
STEP=2
us=np.arange(0,W,STEP); vs=np.arange(0,H,STEP)
gh=hf[np.ix_(vs,us)]
nv,nu=gh.shape
cu=np.minimum(us[:-1]+1,W-1); cv_=np.minimum(vs[:-1]+1,H-1)
fc=cls[np.ix_(cv_,cu)]; fp=plot[np.ix_(cv_,cu)]; fs=stair[np.ix_(cv_,cu)]; fd=d_land[np.ix_(cv_,cu)]
MAT_OF={2:'grass',3:'road',4:'rock',9:'wood',1:'seabed',5:'road',6:'road',7:'road',8:'stairs',10:'grass',0:'road'}
terrain=Mesh('SM_KD_Terrain')
X=(us-OX)*S; Y=(OY-vs)*S
vid=-np.ones((nv,nu),np.int64)
def V(j,i):
    if vid[j,i]<0: vid[j,i]=len(terrain.v); terrain.v.append((float(X[i]),float(Y[j]),float(gh[j,i])))
    return vid[j,i]
for j in range(nv-1):
    for i in range(nu-1):
        c=int(fc[j,i])
        if c==1 and fd[j,i]>5: continue
        p=int(fp[j,i])
        m='plot_'+ZONE[p] if p else ('stairs' if fs[j,i] and c!=1 else MAT_OF[c])
        a,b,c2,d=V(j+1,i),V(j+1,i+1),V(j,i+1),V(j,i)      # j+1 is further south
        mi=terrain.mat(m); terrain.f.append((a,b,c2)); terrain.m.append(mi); terrain.f.append((a,c2,d)); terrain.m.append(mi)
meshes['terrain']=terrain
# ---------------------------------------------------------------- blockout props = basic shapes (one Unreal actor each)
# A prop is a unit shape from /Engine/BasicShapes scaled to `size` (metres) around its centre `c` (east, north, up).
PROPS=[]
def prop(shape,label,folder,c,size,mat,ang=0.0):
    # ang: direction of the shape's local x in this frame (radians, from east towards north) -> Unreal yaw = 90 - ang
    PROPS.append({'shape':shape,'label':label,'folder':folder,'loc':[round(c[1],3),round(c[0],3),round(c[2],3)],
                  'size':[round(q,3) for q in size],'yaw':round(90.0-math.degrees(ang),3),'mat':mat})
x0,x1,y0,y1=X[0]-400,X[-1]+400,Y[-1]-400,Y[0]+400
prop('plane','KD_Sea','Kingdom/Ground',((x0+x1)/2,(y0+y1)/2,SEA_Z),(x1-x0,y1-y0,1),'water')
wall=[p2m(*p) for p in D['wall']]; gates={k:p2m(*p) for k,p in D['gates'].items()}
GAP={'north':5.0,'south':5.0,'west_postern':3.0,'harbor':4.5}
WT,WH=4.0,9.0
pts=wall+[wall[0]]               # closed: the last span is the north gatehouse
spans=list(zip(pts[:-1],pts[1:]))
def span_z(p,q):
    n=max(2,int(math.hypot(q[0]-p[0],q[1]-p[1])/2)); zs=[hz(p[0]+(q[0]-p[0])*k/n,p[1]+(q[1]-p[1])*k/n) for k in range(n+1)]
    return min(zs),max(zs)
gate_on={}
for g,(gx,gy) in gates.items():
    best=None
    for i,(p,q) in enumerate(spans):
        L=math.hypot(q[0]-p[0],q[1]-p[1]); tx,ty=(q[0]-p[0])/L,(q[1]-p[1])/L
        t=(gx-p[0])*tx+(gy-p[1])*ty; tc=min(max(t,min(GAP[g]+10,L/2)),max(L-GAP[g]-10,L/2))
        dd=math.hypot(p[0]+tx*tc-gx,p[1]+ty*tc-gy)
        if best is None or dd<best[0]: best=(dd,i,tc)
    gate_on[g]=(best[1],best[2])
gate_info={}
for i,(p,q) in enumerate(spans):
    L=math.hypot(q[0]-p[0],q[1]-p[1]); tx,ty=(q[0]-p[0])/L,(q[1]-p[1])/L; ang=math.atan2(ty,tx)
    cuts=sorted((t,g) for g,(si,t) in gate_on.items() if si==i)
    pieces=[]; s0=0.0
    for t,g in cuts:
        pieces.append((s0,t-GAP[g])); s0=t+GAP[g]
        c=(p[0]+tx*t,p[1]+ty*t); zg=hz(*c); gates[g]=c; gate_info[g]={'c':c,'z':zg,'ang':ang}
        prop('cube','KD_Gate_%s_Lintel'%g,'Kingdom/Fortifications/Gates',(c[0],c[1],zg+7.0+2.5),(2*GAP[g],WT+2.0,5.0),'wall_stone',ang)
        for sgn,nm in((-1,'A'),(1,'B')):
            cc=(c[0]+tx*sgn*(GAP[g]+3.25),c[1]+ty*sgn*(GAP[g]+3.25)); z2=hz(*cc)
            prop('cube','KD_Gate_%s_Tower%s'%(g,nm),'Kingdom/Fortifications/Gates',(cc[0],cc[1],z2+5.5),(6.5,7.5,19.0),'wall_stone',ang)
            prop('cube','KD_Gate_%s_Tower%s_Top'%(g,nm),'Kingdom/Fortifications/Gates',(cc[0],cc[1],z2+15.6),(7.6,8.6,1.2),'wall_trim',ang)
            if g=='north':
                nx,ny=-ty,tx
                if nx*cc[0]+ny*cc[1]<0: nx,ny=-nx,-ny
                prop('cube','KD_Gate_north_Banner%s'%nm,'Kingdom/Fortifications/Gates',(cc[0]+nx*3.9,cc[1]+ny*3.9,z2+9.0),(2.4,0.3,7.0),'banner',ang)
    pieces.append((s0,L))
    for k,(sa,sb) in enumerate(pieces):
        if sb-sa<0.5: continue
        # long spans are cut every ~40 m so the wall top follows the tiers
        n=max(1,int(round((sb-sa)/40.0)))
        for j in range(n):
            ua=sa+(sb-sa)*j/n; ub=sa+(sb-sa)*(j+1)/n
            pa=(p[0]+tx*ua,p[1]+ty*ua); pb=(p[0]+tx*ub,p[1]+ty*ub); zl,zh=span_z(pa,pb)
            top=zh+WH; bot=zl-4.0; c=((pa[0]+pb[0])/2,(pa[1]+pb[1])/2)
            prop('cube','KD_Wall_%02d_%d_%d'%(i,k,j),'Kingdom/Fortifications/Walls',(c[0],c[1],(top+bot)/2),(ub-ua+0.3,WT,top-bot),'wall_stone',ang)
            nx,ny=-ty,tx
            if nx*c[0]+ny*c[1]<0: nx,ny=-nx,-ny
            prop('cube','KD_Wall_%02d_%d_%d_Parapet'%(i,k,j),'Kingdom/Fortifications/Walls',(c[0]+nx*(WT/2-0.3),c[1]+ny*(WT/2-0.3),top+0.6),(ub-ua+0.3,0.6,1.2),'wall_trim',ang)
towers=[p2m(*p) for p in D['towers']]
for i,c in enumerate(towers):
    zg=hz(*c)
    prop('cylinder','KD_Tower_%02d'%i,'Kingdom/Fortifications/Towers',(c[0],c[1],zg+5.0),(16,16,20),'wall_stone')
    prop('cylinder','KD_Tower_%02d_Top'%i,'Kingdom/Fortifications/Towers',(c[0],c[1],zg+15.8),(17,17,1.6),'wall_trim')
    if i in (4,5): prop('cylinder','KD_Tower_%02d_Band'%i,'Kingdom/Fortifications/Towers',(c[0],c[1],zg+10.2),(16.3,16.3,2.5),'accent_red')
# fountain (plaza centre)
z=hz(0,0); F='Kingdom/Landmarks/Fountain'
prop('cylinder','KD_Fountain_Basin',F,(0,0,z+0.2),(16,16,1.4),'wall_trim'); prop('cylinder','KD_Fountain_Water',F,(0,0,z+0.93),(14.4,14.4,0.1),'water')
prop('cylinder','KD_Fountain_Plinth',F,(0,0,z+1.85),(4.0,4.0,2.7),'wall_stone'); prop('cylinder','KD_Fountain_Bowl',F,(0,0,z+3.4),(6.8,6.8,0.4),'wall_trim')
prop('cone','KD_Fountain_Spire',F,(0,0,z+7.3),(1.8,1.8,7.4),'crystal_blue')
# palace stand-in on plot 22: spawned when kingdom_place.PALACE places no landmark building (see build_kingdom_map.py)
pm=plot==22; ys,xs=np.nonzero(pm); px,py=p2m(xs.mean(),ys.mean()); pz=TIER['palace']; PF='Kingdom/Landmarks/PalaceStandIn'
PAL0=len(PROPS)
prop('cube','KD_Palace_Hall',PF,(px,py+4,pz+8),(64,20,16),'palace_wall'); prop('cube','KD_Palace_HallRoof',PF,(px,py+4,pz+18),(66,14,4),'palace_roof')
for sx,nm in((-1,'W'),(1,'E')):
    prop('cube','KD_Palace_Wing'+nm,PF,(px+sx*40,py+2,pz+7),(16,26,14),'palace_wall'); prop('cube','KD_Palace_Wing%sRoof'%nm,PF,(px+sx*40,py+2,pz+15.5),(12,28,3),'palace_roof')
    for sy,nn in((-1,'S'),(1,'N')):
        c=(px+sx*31,py+4+sy*11); prop('cylinder','KD_Palace_Tower%s%s'%(nm,nn),PF,(c[0],c[1],pz+12),(7.2,7.2,24),'palace_wall'); prop('cone','KD_Palace_Tower%s%s_Roof'%(nm,nn),PF,(c[0],c[1],pz+29),(8.8,8.8,10),'palace_roof')
prop('cube','KD_Palace_Porch',PF,(px,py-8,pz+5),(12,6,10),'palace_wall')
for q in PROPS[PAL0:]: q['only_if_missing']='palace_buildings'
# lighthouse
lh=p2m(*lh_px); LF='Kingdom/Landmarks/Lighthouse'
prop('cylinder','KD_Lighthouse_Shaft',LF,(lh[0],lh[1],10.0),(5.6,5.6,14),'wall_trim'); prop('cylinder','KD_Lighthouse_Band',LF,(lh[0],lh[1],8.5),(5.8,5.8,3),'accent_red')
prop('cylinder','KD_Lighthouse_Gallery',LF,(lh[0],lh[1],17.25),(7,7,0.5),'wall_stone'); prop('cylinder','KD_Lighthouse_Lantern',LF,(lh[0],lh[1],18.75),(3.6,3.6,2.5),'crystal_blue')
prop('cone','KD_Lighthouse_Cap',LF,(lh[0],lh[1],21.75),(5.6,5.6,3.5),'accent_red')
# harbour piers
a=np.array(p2m(962,902)); b=np.array(p2m(1222,864)); L=np.linalg.norm(b-a); t=(b-a)/L; ang=math.atan2(t[1],t[0]); nrm=np.array([t[1],-t[0]])   # points south
HF='Kingdom/Landmarks/Harbor'
def deck(label,c,size,an):
    prop('cube',label,HF,(c[0],c[1],-0.25),(size[0],size[1],0.5),'wood',an)
    co,si=math.cos(an),math.sin(an); k=0
    for q in np.arange(-size[0]/2+2,size[0]/2,12.0):
        k+=1; prop('cylinder','%s_Pile%d'%(label,k),HF,(c[0]+q*co,c[1]+q*si,-4.0),(0.8,0.8,9.0),'wood_dark')
deck('KD_Pier_Quay',(a+b)/2,(L,6.0),ang)
piers=[]
for k,(fr,ln) in enumerate(((0.22,46),(0.55,52),(0.86,36))):
    p0=a+t*L*fr; deck('KD_Pier_%d'%k,p0+nrm*(ln/2+3),(ln,5.0),ang-math.pi/2); e=p0+nrm*(ln+3); deck('KD_Pier_%d_Head'%k,e,(20,5.0),ang); piers.append(e)
# trees: trunk cylinder + cone crown
lab,n=ndi.label(tree); cms=ndi.center_of_mass(tree,lab,range(1,n+1)); sizes=ndi.sum(tree,lab,range(1,n+1))
tree_pts=[]
for (cy_,cx_),sz in zip(cms,sizes):
    if sz<25: continue
    k=max(1,int(round(sz/260)))
    for q in range(k):
        u=cx_+(rng.rand()-0.5)*(0 if k==1 else math.sqrt(sz)); v=cy_+(rng.rand()-0.5)*(0 if k==1 else math.sqrt(sz))
        if not(0<=int(v)<H and 0<=int(u)<W) or cls[int(v),int(u)]!=2 or hf[int(v),int(u)]<0.3 or d_sea[int(v),int(u)]<6: continue
        tree_pts.append(p2m(u,v))
for d,zn in ZONE.items():
    if zn!='park': continue
    ys,xs=np.nonzero(cv2.erode((plot==d).astype(np.uint8),np.ones((13,13),np.uint8)))
    for q in rng.choice(len(ys),min(len(ys),max(2,len(ys)//420)),replace=False): tree_pts.append(p2m(xs[q],ys[q]))
tree_plot=[]
for i,(x,y) in enumerate(tree_pts):
    zg=hz(x,y); r=rng.uniform(2.2,3.6); hh=rng.uniform(5.5,9.0)
    u_=int(round(x/S+OX)); v_=int(round(OY-y/S)); tree_plot.append(int(plot[min(max(v_,0),H-1),min(max(u_,0),W-1)]))
    prop('cylinder','KD_Tree_%03d_Trunk'%i,'Kingdom/Trees',(x,y,zg+hh*0.2-0.15),(0.6,0.6,hh*0.4+0.3),'tree_trunk')
    prop('cone','KD_Tree_%03d_Crown'%i,'Kingdom/Trees',(x,y,zg+hh*0.65),(2*r,2*r,hh*0.7),'tree_leaf')
    PROPS[-1]['plot']=tree_plot[-1]; PROPS[-2]['plot']=tree_plot[-1]
# preview meshes built from the same props (not exported)
pv=Mesh('preview')
for q in PROPS:
    if q['shape']=='plane' or q.get('only_if_missing'): continue
    c=(q['loc'][1],q['loc'][0],q['loc'][2]); an=math.radians(90.0-q['yaw']); sx,sy,sz=q['size']
    if q['shape']=='cube': pv.box(c,(sx,sy,sz),an,q['mat'])
    elif q['shape']=='cylinder': pv.cyl(c[:2],sx/2,sx/2,c[2]-sz/2,c[2]+sz/2,q['mat'],12)
    else: pv.cyl(c[:2],sx/2,0.02,c[2]-sz/2,c[2]+sz/2,q['mat'],10)
meshes['preview']=pv
# ---------------------------------------------------------------- layout for Unreal
def ue(x,y,z=0.0): return [round(y,3),round(x,3),round(z,3)]          # (east,north) -> Unreal X=north, Y=east
plots={}
for d,zn in ZONE.items():
    m=(plot==d).astype(np.uint8)
    if m.sum()==0: continue
    rings=[]
    for er in (0,26,52):
        mm=m if er==0 else cv2.erode(m,cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(int(2*er/S)+1,)*2))
        cs,_=cv2.findContours(mm,cv2.RETR_EXTERNAL,cv2.CHAIN_APPROX_NONE)
        for c in cs:
            if cv2.contourArea(c)*S*S<(150 if er==0 else 500): continue
            c=cv2.approxPolyDP(c,2.0,True)[:,0,:]
            rings.append({'inset_m':er,'poly':[ue(*p2m(u,v))[:2] for u,v in c]})
    ys,xs=np.nonzero(m); cx,cy=p2m(xs.mean(),ys.mean())
    plots[d]={'zone':zn,'z':TIER[zn],'area_m2':round(float(m.sum())*S*S),'center':ue(cx,cy,TIER[zn]),'rings':rings}
layout={'version':1,'source':['Assets/img_refs/Map.jpg','Assets/img_refs/Map_Overview.png'],'metres_per_pixel':S,
 'frame':'Unreal: X north, Y east, Z up, metres; origin = central fountain','sea_z':SEA_Z,
 'tiers_m':{'lower':0,'middle':2,'upper':4},
 'bounds_m':{'x':[float(Y[-1]),float(Y[0])],'y':[float(X[0]),float(X[-1])]},
 'plots':plots,
 'gates':{g:ue(c[0],c[1],hz(*c)) for g,c in gates.items()},
 'towers':[ue(c[0],c[1],hz(*c)) for c in towers],
 'landmarks':{'fountain':ue(0,0,hz(0,0)),'palace_center':ue(px,py,pz),'lighthouse':ue(lh[0],lh[1],3.0)},
 'props':PROPS,
 'pier_ends':[ue(e[0],e[1],0.0) for e in piers],'trees':len(tree_pts)}
json.dump(layout,open('kingdom_layout.json','w'),indent=1)
pickle.dump({k:{'name':m.name,'v':np.array(m.v,np.float32),'f':np.array(m.f,np.int32),'m':np.array(m.m,np.int16),'mats':m.mats} for k,m in meshes.items()},open('meshes.pkl','wb'))
for k,m in meshes.items(): print(k,m.name,len(m.v),'verts',len(m.f),'tris',m.mats)
tm=np.array(terrain.v); print('terrain bounds',tm.min(0),tm.max(0)); print('gates',layout['gates']); print('trees',len(tree_pts))
