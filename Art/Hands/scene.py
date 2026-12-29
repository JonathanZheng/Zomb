import numpy as np, cv2, rig, rast, canon, wep, grip
F=rast.tri(rig.Q1); FT=rast.tri(canon.C[1]); uv=np.load('src/atlas.npz')['uv']; tex=cv2.imread('src/A_BC.png'); keep=rig.V1[F][:,:,0].min(1)>-12.4
def rot(p,y,r):   # UE FRotator to matrix, columns are the axes
    p,y,r=np.radians([p,y,r]); sp,cp,sy,cy,sr,cr=np.sin(p),np.cos(p),np.sin(y),np.cos(y),np.sin(r),np.cos(r)
    return np.array([[cp*cy,cp*sy,sp],[sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp],[-(cr*sp*cy+sr*sy),cy*sr-cr*sp*sy,cr*cp]]).T
def sleeve(s='R'):
    P=np.load(f'src/sleeve{s}.npz')['P']; b,a,_=P.shape; i=np.arange(a); q=np.vstack([np.c_[j*a+i,j*a+(i+1)%a,(j+1)*a+(i+1)%a,(j+1)*a+i] for j in range(b-1)]); return P.reshape(-1,3),rast.tri(q)
SL={s:sleeve(s) for s in 'RL'}
def swing(a,b):
    a,b=rig.u(a),rig.u(b); v=np.cross(a,b); c=a@b; K=np.array([[0,-v[2],v[1]],[v[2],0,-v[0]],[-v[1],v[0],0]]); return np.eye(3)+K+K@K/(1+c)
def hand(g,elbow=None,mirror=False,M=(np.eye(3),np.zeros(3)),arm=True):
    """g in object space; M places the object; elbow: point in view space. mirror: the grip is stored for a mirrored right hand"""
    R,t=g['R'],g['t']; S=np.diag([1,-1,1.]) if mirror else np.eye(3)
    wr=np.eye(3)
    if elbow is not None:
        e=S@(M[0].T@(np.array(elbow,float)-M[1])); e=R.T@(e-t); Rf=swing(rig.ELB,e); wr=Rf.T
    D=rig.fk(g['pose'],wr); v=rig.skin(rig.V1,grip.W,D); f=F[keep]; ft=FT[keep]; out=[]
    P,sf=SL['L' if mirror else 'R']; p=P@D['forearm'][0].T+D['forearm'][1]
    for q,ff,ex in ((v,f,dict(UV=uv,FT=ft,tex=tex)),(p,sf,dict(color=(92,80,70)))):
        if ff is sf and not arm: continue
        n=rast.vnorm(q,F if ff is f else ff); q=(q@R.T+t)@S@M[0].T+M[1]; n=n@R.T@S@M[0].T; out.append(dict(V=q,F=ff,N=n,**ex))
    ang=np.degrees(np.arccos(np.clip((np.trace(wr)-1)/2,-1,1))) 
    return out,ang
