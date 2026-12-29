"""Fit the rigged hand to a held object: pads touch, nothing sinks in, joints stay comfortable."""
import numpy as np, json, os, rig, rast, wep
from scipy.optimize import least_squares
from scipy.spatial.transform import Rotation as Rot
from scipy.spatial import cKDTree
W=rig.load(); V=rig.V1; N=rig.N1; B=rig.BI
KEYS=[(k,i) for k in rig.NAMES for i in range(5 if k=='thumb' else 4)]
# comfortable range of every angle, measured from the scanned relaxed pose
LO=dict(thumb=[-25,-35,-25,-35,-35],index=[-30,-12,-32,-18],middle=[-30,-10,-34,-20],ring=[-45,-10,-48,-28],little=[-55,-14,-48,-22])
HI=dict(thumb=[45,35,45,55,35],index=[62,12,78,48],middle=[62,10,76,48],ring=[50,10,62,40],little=[45,14,62,45])
lo=np.array([LO[k][i] for k,i in KEYS]); hi=np.array([HI[k][i] for k,i in KEYS])
def unpack(a):
    d={k:[] for k in rig.NAMES}
    for (k,i),x in zip(KEYS,a): d[k].append(float(x))
    return d
def pack(d): return np.array([d[k][i] for k,i in KEYS],float)
rng=np.random.default_rng(1)
sub=np.sort(rng.choice(np.where(V[:,0]>-3)[0],1500,replace=False))      # skin samples
own=np.array([ (W[:,[B[f'{k}{i}'] for i in (1,2,3)]+[B[f'{k}{i}h'] for i in (1,2,3)]]).sum(1) for k in rig.NAMES]).T
segw=lambda n:W[:,B[n]]
def pads(name):
    """palm side patches"""
    k=name[:-1]; i=int(name[-1]); c=(rig.J[k][i-1]+rig.J[k][i])/2; d=rig.u(rig.J[k][i]-rig.J[k][i-1]); up=np.cross(d,rig.AX[k][i-1]); 
    w=segw(name)+segw(name+'h')+(segw(f'{k}{i+1}h') if i<3 else 0); a=(V-rig.J[k][i-1])@d/np.linalg.norm(rig.J[k][i]-rig.J[k][i-1])
    m=(w>.7)&(N@up<-.6)&(a>.1)&(a<1.1); assert m.sum()>5,name; return np.where(m)[0]
def palm(): return np.where((segw('hand')>.4)&(N[:,2]<-.6)&(V[:,0]>2)&(V[:,0]<9))[0]
SEG=[(k,i) for k in rig.NAMES for i in range(3)]; RAD=dict(thumb=.95,index=.82,middle=.84,ring=.8,little=.68)
def solve(sdf,H0,pose0,contact,free=(),fix={},wrist=True,iters=40,pull=None,wH=(3.,12.),wA=.018,avoid=None,verbose=True,tight=1.,trigger=False):
    """H0=(R,t) of the hand in object space. contact: {segment: (target depth, weight)}. pull: [(segment, point, weight)]"""
    a0=pack(pose0); C={s:(pads(s) if s!='palm' else palm()) for s in contact}
    sets=[sub]+list(C.values()); idx,inv=np.unique(np.concatenate(sets),return_inverse=True); parts=np.split(inv,np.cumsum([len(s) for s in sets])[:-1])
    Vi,Wi=V[idx],W[idx]; frozen=np.array([k in fix for k,_ in KEYS])
    def place(x):
        R=Rot.from_rotvec(x[:3]).as_matrix()@H0[0]; t=H0[1]+x[3:6]; D=rig.fk(unpack(x[6:])); return R,t,D
    def res(x):
        R,t,D=place(x); v=rig.skin(Vi,Wi,D)@R.T+t; d=sdf(v,idx) if hasattr(sdf,'tag') else sdf(v); o=[]
        o.append(np.minimum(d[parts[0]]+.04,0)*1.2)                                     # do not sink in
        for (s,(dep,w)),p in zip(contact.items(),parts[1:]):
            q=np.sort(np.clip(d[p]-dep,-.5,4.)); n=max(len(q)//3,1); o.append(np.r_[q[:n]].mean(keepdims=True)*w*3)      # its nearest third touches
        J=[(D[f'{k}{i+1}'][0]@rig.J[k][i]+D[f'{k}{i+1}'][1],D[f'{k}{i+1}'][0]@rig.J[k][i+1]+D[f'{k}{i+1}'][1]) for k,i in SEG]
        for f in range(1,4):                                                             # neighbours lie side by side
            tt=0 if trigger and f==1 else tight
            for i in range(1,3):
                p=J[f*3+i]; q=J[f*3+3+i]; e=np.linalg.norm((p[0]+p[1])/2-(q[0]+q[1])/2); g=np.linalg.norm(p[1]-q[1]); m=RAD[rig.NAMES[f]]+RAD[rig.NAMES[f+1]]
                o.append(np.array([min(e-m*.97,0)*3,min(g-m*.92,0)*3,max(e-m*1.02,0)*tt,max(g-m*1.05,0)*tt*.6]))
        for i in range(1,3):                                                             # thumb clear of the fingers
            for f in range(3,15): 
                p,q=J[i],J[f]; c=np.linalg.norm(np.subtract.outer(np.linspace(0,1,4),np.zeros(1))*(p[1]-p[0])[None]+p[0]-(q[0]+q[1])/2,axis=1).min(); o.append(np.array([min(c-1.5,0)*2]))
        if avoid is not None: 
            e=avoid(v[parts[0]]); o.append(np.minimum(e+.05,0)*1.2)
        for s,pt,w in (pull or ()):
            k=s[:-1]; i=int(s[-1]); r_,t_=D[s]; m=(rig.J[k][i-1]+rig.J[k][i])/2; o.append((R@(r_@m+t_)+t-pt)*w)
        a=x[6:]; o.append((a-a0)*np.where(frozen,3.,wA)); o.append(np.minimum(a-lo,0)*.3); o.append(np.maximum(a-hi,0)*.3); o.append(x[:3]*wH[0]); o.append(x[3:6]*wH[1]*.05)
        dip=np.array([a[KEYS.index((k,3))]-.62*a[KEYS.index((k,2))] for k in rig.NAMES[1:]]); o.append(dip*.012)
        return np.concatenate(o)
    x=np.r_[np.zeros(6),a0]; h=np.r_[np.full(3,.003),np.full(3,.02),np.full(21,.5)]
    def jac(x):
        r=res(x); J=np.empty((len(r),len(x)))
        for i in range(len(x)): y=x.copy(); y[i]+=h[i]; J[:,i]=(res(y)-r)/h[i]
        return J
    s=least_squares(res,x,jac=jac,method='trf',x_scale=np.r_[np.full(3,.1),np.full(3,.5),np.full(21,12.)],max_nfev=iters)
    R,t,D=place(s.x); v=rig.skin(V,W,D)@R.T+t; d=sdf(v,np.arange(len(V))) if hasattr(sdf,'tag') else sdf(v)
    if verbose: print('cost %.2f->%.2f'%(.5*(res(x)**2).sum(),s.cost),'deepest %.2f'%d[V[:,0]>-3].min(),{k:round(float(np.sort(d[C[k]])[:max(len(C[k])//3,1)].mean()),2) for k in C}); print({k:np.round(p).astype(int).tolist() for k,p in unpack(s.x[6:]).items()})
    return dict(R=R,t=t,pose=unpack(s.x[6:]))
def axes(x,z):
    x=rig.u(np.array(x,float)); z=np.array(z,float); z=rig.u(z-x*(z@x)); return np.c_[x,np.cross(z,x),z]
def save(n,g): json.dump(dict(R=np.round(g['R'],6).tolist(),t=np.round(g['t'],4).tolist(),pose=g['pose']),open(f'grips/{n}.json','w'))
def read(n): g=json.load(open(f'grips/{n}.json')); g['R']=np.array(g['R']); g['t']=np.array(g['t']); return g
os.makedirs('grips',exist_ok=True)
