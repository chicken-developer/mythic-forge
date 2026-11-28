"""Write the generated meshes as binary glTF (one mesh, one primitive per material) + manifest.json."""
import numpy as np, pickle, json, struct, hashlib, os, shutil
from pathlib import Path
M=pickle.load(open('meshes.pkl','rb'))
OUT=str(Path(__file__).resolve().parents[3]/'SourceAssets'/'Kingdom')    # <project>/SourceAssets/Kingdom
os.makedirs(OUT,exist_ok=True)
PAL={'seabed':(196,178,140),'grass':(122,176,72),'road':(222,203,170),'rock':(142,128,118),'stairs':(176,178,196),'wood':(168,118,70),'wood_dark':(104,72,44),
'plot_park':(104,166,70),'plot_residential':(203,190,168),'plot_craft':(186,164,138),'plot_commercial':(233,213,150),'plot_palace':(200,182,216),'plot_harbor':(214,200,176),
'water':(48,128,196),'wall_stone':(190,184,172),'wall_trim':(226,221,210),'banner':(38,78,176),'accent_red':(186,52,44),'crystal_blue':(96,196,244),
'palace_wall':(214,214,224),'palace_roof':(58,78,150),'tree_trunk':(98,70,42),'tree_leaf':(58,128,56),'calib':(255,0,255)}
def lin(c): 
    c=np.array(c)/255.0; return [round(float(x),4) for x in np.where(c<=0.04045,c/12.92,((c+0.055)/1.055)**2.4)]
# calibration mesh: L shape, 100 m north x 50 m east, tells the importer's axis convention
def box(x0,x1,y0,y1,z0,z1):
    P=[(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
    F=[(0,3,2),(0,2,1),(4,5,6),(4,6,7),(0,1,5),(0,5,4),(1,2,6),(1,6,5),(2,3,7),(2,7,6),(3,0,4),(3,4,7)]
    return P,F
P1,F1=box(0,50,0,10,0,5); P2,F2=box(0,10,0,100,0,20)
M['calib']={'name':'SM_KD_Calib','v':np.array(P1+P2,np.float32),'f':np.array(F1+[tuple(i+8 for i in f) for f in F2],np.int32),'m':np.zeros(24,np.int16),'mats':['calib']}
def write(key,m,smooth):
    v=m['v'].astype(np.float64); f=m['f']; chunks=[]; prims=[]; acc=[]; views=[]; mats=[]
    blob=bytearray()
    def addview(data,target):
        nonlocal blob
        while len(blob)%4: blob+=b'\0'
        views.append({'buffer':0,'byteOffset':len(blob),'byteLength':len(data),'target':target}); blob+=data; return len(views)-1
    for mi,mat in enumerate(m['mats']):
        ff=f[m['m']==mi]
        if len(ff)==0: continue
        if smooth:
            ids,inv=np.unique(ff,return_inverse=True); pos=v[ids]; idx=inv.reshape(-1,3)
            fn=np.cross(pos[idx[:,1]]-pos[idx[:,0]],pos[idx[:,2]]-pos[idx[:,0]])
            nrm=np.zeros_like(pos)
            for k in range(3): np.add.at(nrm,idx[:,k],fn)
        else:
            pos=v[ff].reshape(-1,3); idx=np.arange(len(pos)).reshape(-1,3)
            fn=np.cross(pos[1::3]-pos[0::3],pos[2::3]-pos[0::3]); nrm=np.repeat(fn,3,axis=0)
        ln=np.linalg.norm(nrm,axis=1); bad=ln<1e-9; nrm[bad]=(0,0,1); ln[bad]=1; nrm=nrm/ln[:,None]
        uv=pos[:,:2]/4.0
        g=np.stack([pos[:,0],pos[:,2],-pos[:,1]],1).astype(np.float32)          # (east,north,up) -> glTF (X, Y up, Z)
        gn=np.stack([nrm[:,0],nrm[:,2],-nrm[:,1]],1).astype(np.float32)
        assert np.isfinite(g).all() and np.isfinite(gn).all()
        a0=len(acc)
        acc.append({'bufferView':addview(g.tobytes(),34962),'componentType':5126,'count':len(g),'type':'VEC3','min':g.min(0).tolist(),'max':g.max(0).tolist()})
        acc.append({'bufferView':addview(gn.tobytes(),34962),'componentType':5126,'count':len(gn),'type':'VEC3'})
        acc.append({'bufferView':addview(uv.astype(np.float32).tobytes(),34962),'componentType':5126,'count':len(uv),'type':'VEC2'})
        acc.append({'bufferView':addview(idx.astype(np.uint32).tobytes(),34963),'componentType':5125,'count':int(idx.size),'type':'SCALAR'})
        c=lin(PAL[mat])
        mats.append({'name':'M_KD_'+mat,'pbrMetallicRoughness':{'baseColorFactor':c+[1.0],'metallicFactor':0.0,'roughnessFactor':0.8}})
        prims.append({'attributes':{'POSITION':a0,'NORMAL':a0+1,'TEXCOORD_0':a0+2},'indices':a0+3,'material':len(mats)-1,'mode':4})
    while len(blob)%4: blob+=b'\0'
    js={'asset':{'version':'2.0','generator':'mythic-forge kingdom blockout'},'scene':0,'scenes':[{'nodes':[0]}],'nodes':[{'name':m['name'],'mesh':0}],
        'meshes':[{'name':m['name'],'primitives':prims}],'materials':mats,'accessors':acc,'bufferViews':views,'buffers':[{'byteLength':len(blob)}]}
    jb=json.dumps(js,separators=(',',':')).encode(); jb+=b' '*((4-len(jb)%4)%4)
    path=f"{OUT}/{m['name']}.glb"
    with open(path,'wb') as fh:
        fh.write(struct.pack('<4sII',b'glTF',2,12+8+len(jb)+8+len(blob))); fh.write(struct.pack('<I4s',len(jb),b'JSON')); fh.write(jb); fh.write(struct.pack('<I4s',len(blob),b'BIN\0')); fh.write(blob)
    ue_min=[float(v[:,1].min()),float(v[:,0].min()),float(v[:,2].min())]; ue_max=[float(v[:,1].max()),float(v[:,0].max()),float(v[:,2].max())]
    return {'file':os.path.basename(path),'asset':m['name'],'materials':[x['name'][5:] for x in mats],'triangles':int(len(f)),
            'bounds_min_m':[round(x,3) for x in ue_min],'bounds_max_m':[round(x,3) for x in ue_max],'bytes':os.path.getsize(path),
            'sha256':hashlib.sha256(open(path,'rb').read()).hexdigest()}
man={'version':1,'frame':'bounds in Unreal axes (X north, Y east, Z up), metres','meshes':{},'palette_linear':{k:lin(c) for k,c in PAL.items()}}
for key in ('calib','terrain'):
    man['meshes'][key]=write(key,M[key],smooth=(key=='terrain')); print(key,man['meshes'][key]['triangles'],man['meshes'][key]['bytes']//1024,'KB',man['meshes'][key]['materials'])
json.dump(man,open(f'{OUT}/manifest.json','w'),indent=1)
shutil.copyfile('kingdom_layout.json',OUT+'/kingdom_layout.json')
