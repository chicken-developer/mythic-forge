"""Segment Assets/img_refs/Map.jpg into ground classes + district plots. Output: seg.npz, debug_seg.png"""
import numpy as np, cv2, json
from pathlib import Path
from scipy import ndimage as ndi
SRC=str(Path(__file__).resolve().parents[4]/'Assets'/'img_refs'/'Map.jpg')     # <repo>/Assets/img_refs/Map.jpg
im=cv2.cvtColor(cv2.imread(SRC),cv2.COLOR_BGR2RGB)
im=cv2.medianBlur(im,5)
H,W=im.shape[:2]
R,G,B=[im[...,i].astype(int) for i in range(3)]
# hand-digitised fortifications (pixel coords of Map.jpg)
TOWERS=[(403,243),(300,318),(228,430),(224,605),(347,775),(457,893),(803,938),(1120,745),(1172,612),(1170,428),(1075,312),(968,245)]
WALL=[(645,112),(585,130),(403,243),(300,318),(228,430),(224,605),(290,745),(347,775),(457,893),(598,958),(708,958),(803,938),(925,803),(1040,752),(1120,745),(1172,612),(1170,428),(1075,312),(968,245),(785,130),(722,112)]
GATES={'north':(684,112),'south':(653,960),'west_postern':(290,745),'harbor':(1040,752)}
DISTRICT_SEEDS={1:(643,168),2:(737,168),3:(636,247),4:(745,240),5:(845,240),6:(520,243),7:(612,352),8:(758,355),9:(420,315),10:(955,325),11:(297,428),12:(424,415),13:(540,459),14:(826,463),15:(921,495),16:(1038,449),17:(383,563),18:(549,552),19:(825,563),20:(1028,567),21:(425,645),22:(672,746),23:(1027,672),24:(442,799),25:(594,850),26:(765,852),27:(1010,815)}
ZONE={**{k:'park' for k in (1,2,3,4,5,6,24,25,26)},**{k:'commercial' for k in (7,8,13,14,15,18,19)},**{k:'residential' for k in (9,11,12,17,21)},**{k:'craft' for k in (10,16,20,23)},22:'palace',27:'harbor'}
TIER={'park':2.0,'commercial':4.0,'residential':0.0,'craft':0.0,'palace':4.0,'harbor':0.0}
dark=(R+G+B)<330                                   # outlines + numbers
sea=(R<118)&(B>205)&(G>170)
blue=(R>=118)&(R<170)&(G>195)&(B>225)
stair=(R>100)&(R<160)&(G>150)&(G<198)&(B>225)
yellow=(R>225)&(G>190)&(B<150)
purple=(R>195)&(R<240)&(G>160)&(G<205)&(B>205)
grass=(G>180)&(R>130)&(R<215)&(B<130)
tree=(G>140)&(R<140)&(B<110)&~dark
wood=(R>200)&(G>140)&(G<200)&(B<140)&~yellow       # piers / bridge
light=(R>225)&(G>205)&(B>180)&~purple              # paving, page cream, wall tops, rock highlights
page=light&(B>222)&(G>236)                          # page background is whiter than paving
cls=np.zeros((H,W),np.uint8)   # 0 unknown
NAMES=['unknown','sea','grass','road','rock','blue','yellow','purple','stair','wood','tree']
for i,m in ((1,sea),(2,grass),(3,light),(5,blue),(6,yellow),(7,purple),(8,stair),(9,wood),(10,tree)):
    cls[m&(cls==0)]=i
cls[dark]=0
# rock = remaining tan/brown
rock=(cls==0)&~dark&(R>140)&(B>100)
cls[rock]=4
# fill unknown (outlines, numbers) with nearest known class
unk=cls==0
idx=ndi.distance_transform_edt(unk,return_distances=False,return_indices=True)
cls=cls[idx[0],idx[1]]
# page cream touching the left/top-left border -> sea
lab,n=ndi.label(cv2.morphologyEx(page.astype(np.uint8),cv2.MORPH_OPEN,np.ones((5,5),np.uint8))>0)
edge=set(np.unique(lab[:,0:3]))|set(np.unique(lab[0:3,0:330]))
edge.discard(0)
pg=np.isin(lab,list(edge)); pg=cv2.dilate(pg.astype(np.uint8),np.ones((9,9),np.uint8))>0
cls[pg&(cls==3)]=1
# city polygon
city=np.zeros((H,W),np.uint8); cv2.fillPoly(city,[np.array(WALL,np.int32)],1); city=city.astype(bool)
north=np.zeros((H,W),bool); north[:340,:]=True        # countryside band outside the north wall
# outside the wall: light pixels are rock highlights unless countryside roads / harbour
harbor=np.zeros((H,W),np.uint8)
cv2.fillPoly(harbor,[np.array([(925,803),(1040,752),(1120,745),(1108,792),(1135,822),(1075,828),(1090,860),(960,888),(915,862)],np.int32)],1)
harbor=harbor.astype(bool)
out_light=(cls==3)&~city&~north&~harbor
cls[out_light]=4
cls[harbor&(cls!=1)|harbor&(cls==1)]=3
# trees -> grass (trees are placed as props), stairs remembered separately
treemask=cls==10; cls[treemask]=2
stairmask=cls==8
# rock inside the city (wall / tower drawings) -> road ; grass stays
cls[city&(cls==4)]=3
cls[city&(cls==1)]=3            # fountain water etc.
# small speckle cleanup by majority filter
def majority(c,k=5):
    best=np.zeros(c.shape,np.float32); out=c.copy()
    for v in np.unique(c):
        f=cv2.blur((c==v).astype(np.float32),(k,k)); m=f>best; out[m]=v; best[m]=f[m]
    return out
cls=majority(cls,7)
# district plots: connected coloured regions (blue/yellow/purple) or grass plots, picked by seed
plot=np.zeros((H,W),np.uint8)
for d,(x,y) in DISTRICT_SEEDS.items():
    z=ZONE[d]
    if z=='harbor':
        plot[harbor]=d; continue
    want={'commercial':6,'residential':5,'craft':5,'palace':7,'park':2}[z]
    m=(cls==want)
    if z=='park': m=m&city
    lab,n=ndi.label(m)
    l=lab[y,x]
    if l==0:
        # nearest labelled pixel within 12 px
        ys,xs=np.nonzero(lab[y-12:y+13,x-12:x+13]); 
        if len(ys)==0: print('seed miss',d); continue
        l=lab[y-12+ys[0],x-12+xs[0]]
    reg=lab==l
    print(d,z,int(reg.sum()),'px')
    plot[reg&(plot==0)]=d
np.savez_compressed('seg.npz',cls=cls,plot=plot,city=city,stair=stairmask,tree=treemask,harbor=harbor)
json.dump({'towers':TOWERS,'wall':WALL,'gates':GATES,'zone':ZONE,'tier':TIER,'seeds':DISTRICT_SEEDS,'size':[W,H]},open('digit.json','w'))
pal=np.array([[0,0,0],[60,150,220],[150,200,80],[240,225,200],[150,130,120],[130,200,240],[250,215,100],[210,170,220],[90,120,250],[200,140,70],[40,120,40]],np.uint8)
dbg=pal[cls].copy()
rng=np.random.RandomState(1)
for d in np.unique(plot):
    if d: 
        e=cv2.morphologyEx((plot==d).astype(np.uint8),cv2.MORPH_GRADIENT,np.ones((3,3),np.uint8))>0
        dbg[e]=(255,0,0); x,y=DISTRICT_SEEDS[d]; cv2.putText(dbg,str(d),(x-10,y+6),cv2.FONT_HERSHEY_SIMPLEX,0.6,(0,0,0),2)
cv2.polylines(dbg,[np.array(WALL,np.int32)],False,(0,0,0),3)
for t in TOWERS: cv2.circle(dbg,t,16,(255,0,255),3)
for g in GATES.values(): cv2.drawMarker(dbg,g,(255,0,0),cv2.MARKER_CROSS,24,3)
side=np.hstack([cv2.cvtColor(cv2.imread(SRC),cv2.COLOR_BGR2RGB),dbg])
cv2.imwrite('debug_seg.png',cv2.cvtColor(side,cv2.COLOR_RGB2BGR))
