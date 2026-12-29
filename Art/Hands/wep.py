import json,numpy as np,cv2,os,rast
from scipy.spatial import cKDTree
S='wep/'
TEX={'MI_ShotgunBarrel':'T_ShotgunBarrel_BC','MI_ShotgunBody':'T_ShotgunBody_BC','MI_ShotgunBolt':'T_ShotgunBolt_BC','MI_ShotgunPump':'T_ShotgunPump_BC','MI_ShotgunStock':'T_ShotgunStock_BC','MI_ShotgunShell':'T_ShotgunShell_BC','M_Pistol':'T_Pistol_BC','M_Axe':'T_Axe_BC'}
_t={}
def tex(m):
    n=TEX.get(m)
    if n and n not in _t: _t[n]=cv2.resize(cv2.imread(f'{S}{n}.png')[...,:3],(1024,1024),interpolation=cv2.INTER_AREA)
    return _t.get(n)
def load(n,M=None):
    o=[]
    for s in json.load(open(f'{S}{n}.json')):
        V=np.array(s['v']); F=np.array(s['t']).reshape(-1,3)[:,::-1]; d=dict(V=V,F=F,UV=np.array(s['uv'])); t=tex(s['mat'])
        if t is not None: d['tex']=t
        else: d['color']=(70,95,130)
        o.append(d)
    return o
def move(objs,R,t): return [dict(o,V=o['V']@R.T+t,**({'N':o['N']@R.T} if 'N' in o else {})) for o in objs]
def cloud(objs,step=.06,n=40):
    """outer surface points with outward normals, seen from many sides"""
    V=np.vstack([o['V'] for o in objs]); k=0; F=[]
    for o in objs: F.append(o['F']+k); k+=len(o['V'])
    F=np.vstack(F).astype(np.int64); c=(V.max(0)+V.min(0))/2; r=np.linalg.norm(V-c,axis=1).max(); g=(1+5**.5)/2; P=[];N=[]
    fn=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]); fn/=np.linalg.norm(fn,axis=1,keepdims=True)+1e-12; w=int(2*r/step)
    for i in range(n):
        z=1-2*(i+.5)/n; a=2*np.pi*i/g; d=np.array([np.sqrt(1-z*z)*np.cos(a),np.sqrt(1-z*z)*np.sin(a),z]); R=rast.look(c-d*r*2,c,(0,0,1) if abs(z)<.9 else (1,0,0)); p=(V-c)@R
        Z=np.zeros((w,w));I=np.full((w,w),-1,np.int64);B=np.zeros((w,w,3)); rast._fill(np.c_[(p[:,1]+r)/step,(p[:,2]+r)/step],1/(p[:,0]+3*r),F,Z,I,B); m=I>=0; f=I[m]
        q=(V[F[f]]*B[m][...,None]).sum(1); nn=fn[f]*-np.sign(fn[f]@d)[:,None]; ok=abs(fn[f]@d)>.25; P.append(q[ok]);N.append(nn[ok])
    P=np.vstack(P);N=np.vstack(N); _,i=np.unique(np.round(P/step).astype(int),axis=0,return_index=True); return P[i],N[i]
class SDF:
    def __init__(s,P,N): s.P,s.N,s.t=P,N,cKDTree(P)
    def __call__(s,q):
        d,i=s.t.query(q,k=4); v=q[:,None]-s.P[i]; e=(v*s.N[i]).sum(2); near=d[:,0]
        a=e.mean(1); far=near>.25; return np.where(far,np.where(a>0,1,-1)*near,a)
if __name__=='__main__':
    for n in ['PistolFrame','PistolMagazine','PistolTrigger','ShotgunBody','ShotgunPump','ShotgunTrigger','ShotgunShell','WoodenAxe','OakBoard']:
        o=load(n); V=np.vstack([x['V'] for x in o]); print(n,sum(len(x['F']) for x in o),V.min(0).round(1),V.max(0).round(1))
