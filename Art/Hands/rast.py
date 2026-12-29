"""Tiny textured z-buffer renderer in UE axes (X forward, Y right, Z up, cm)."""
import numpy as np, numba as nb, cv2
@nb.njit(cache=True)
def _fill(S,W,F,Zb,Ib,Bb):
    h,w=Zb.shape
    for f in range(len(F)):
        a,b,c=F[f]; 
        if W[a]<=0 or W[b]<=0 or W[c]<=0: continue
        ax,ay=S[a];bx,by=S[b];cx,cy=S[c]
        d=(bx-ax)*(cy-ay)-(by-ay)*(cx-ax)
        if d==0: continue
        x0=max(int(min(ax,bx,cx)),0);x1=min(int(max(ax,bx,cx))+1,w-1);y0=max(int(min(ay,by,cy)),0);y1=min(int(max(ay,by,cy))+1,h-1)
        for y in range(y0,y1+1):
            for x in range(x0,x1+1):
                px=x+.5;py=y+.5
                u=((bx-px)*(cy-py)-(by-py)*(cx-px))/d; v=((cx-px)*(ay-py)-(cy-py)*(ax-px))/d; t=1-u-v
                if u<0 or v<0 or t<0: continue
                iz=u*W[a]+v*W[b]+t*W[c]
                if iz>Zb[y,x]:
                    Zb[y,x]=iz;Ib[y,x]=f;Bb[y,x,0]=u*W[a]/iz;Bb[y,x,1]=v*W[b]/iz;Bb[y,x,2]=t*W[c]/iz
def vnorm(V,F):
    n=np.cross(V[F[:,1]]-V[F[:,0]],V[F[:,2]]-V[F[:,0]]); N=np.zeros_like(V)
    for i in range(3): np.add.at(N,F[:,i],n)
    return N/np.maximum(np.linalg.norm(N,axis=1,keepdims=True),1e-12)
def samp(t,uv):
    h,w=t.shape[:2]; x=uv[:,0]*w-.5; y=uv[:,1]*h-.5; x0=np.floor(x).astype(int); y0=np.floor(y).astype(int); fx=(x-x0)[:,None]; fy=(y-y0)[:,None]
    g=lambda i,j: t[np.clip(j,0,h-1),np.clip(i,0,w-1)].astype(np.float32)
    return (g(x0,y0)*(1-fx)+g(x0+1,y0)*fx)*(1-fy)+(g(x0,y0+1)*(1-fx)+g(x0+1,y0+1)*fx)*fy
def tri(Q): return np.vstack([Q[:,[0,1,2]],Q[:,[0,2,3]]])
def render(objs,eye=(0,0,0),R=np.eye(3),fov=90,size=(1280,720),near=1.,ortho=None,lights=(((-.35,-.5,.8),1.),((.6,.5,.2),.25)),amb=.28,bg=(120,120,120),ss=1):
    """objs: dicts V,F[,N,UV,FT(uv faces),tex,color]. R columns = forward,right,up."""
    w,h=size[0]*ss,size[1]*ss; Zb=np.zeros((h,w)); img=np.full((h,w,3),bg,np.float32); 
    for o in objs:
        V,F=o['V'],o['F']; P=(V-np.asarray(eye))@R
        if ortho: k=w/ortho; Wv=1/(P[:,0]+1e4); S=np.c_[w/2+P[:,1]*k,h/2-P[:,2]*k]
        else:
            k=w/2/np.tan(np.radians(fov/2)); X=P[:,0]; Wv=np.where(X>near,1/np.maximum(X,1e-6),0); S=np.c_[w/2+P[:,1]*Wv*k,h/2-P[:,2]*Wv*k]
        Ib=np.full((h,w),-1,np.int64); Bb=np.zeros((h,w,3)); _fill(S,Wv,F.astype(np.int64),Zb,Ib,Bb); m=Ib>=0
        if not m.any(): continue
        f=Ib[m]; b=Bb[m][...,None]; N=o.get('N'); N=vnorm(V,F) if N is None else N
        n=(N[F[f]]*b).sum(1); n/=np.linalg.norm(n,axis=1,keepdims=True)+1e-9
        if 'tex' in o:
            uv=(o['UV'][o.get('FT',F)[f]]*b).sum(1); c=samp(o['tex'],uv)
        elif 'vc' in o: c=(o['vc'][F[f]]*b).sum(1)
        else: c=np.broadcast_to(np.float32(o.get('color',(150,150,150))),(len(f),3))
        l=np.full(len(f),amb)
        for d,e in lights: d=np.array(d)/np.linalg.norm(d); d=R@np.array(d); l+=e*np.clip(n@d*.85+.15,0,None)
        img[m]=c*l[:,None]
    img=np.clip(img,0,255).astype(np.uint8)
    return cv2.resize(img,size,interpolation=cv2.INTER_AREA) if ss>1 else img
def look(eye,at,up=(0,0,1)):
    f=np.array(at,float)-eye; f/=np.linalg.norm(f); r=np.cross(up,f); r/=np.linalg.norm(r); return np.c_[f,r,np.cross(f,r)]   # left handed
def text(i,s,p,c=(255,255,255),k=.45): cv2.putText(i,s,(int(p[0]),int(p[1])),0,k,(0,0,0),3,cv2.LINE_AA); cv2.putText(i,s,(int(p[0]),int(p[1])),0,k,c,1,cv2.LINE_AA)
