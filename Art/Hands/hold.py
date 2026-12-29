"""Grips for the axe handle and the carried board."""
import numpy as np, cv2, rast, wep, grip, scene, sys
Mi=np.array([1,-1,1.]); S=np.diag([1,-1,1.])
def views(n,h,c,objs,w=26,ex=((0,40,0),(0,-40,0),(40,0,6),(-30,-14,24)),up=(0,0,1)):
    im=[]; c=np.array(c,float)
    for e in ex: im.append(rast.render(objs+h,c+np.array(e),rast.look(c+np.array(e),c,up),ortho=w,size=(620,520),ss=2))
    cv2.imwrite(n,np.vstack([np.hstack(im[:2]),np.hstack(im[2:])]))
class Thin:
    """A thin board on edge. Fingers may only be beyond it and the thumb only in front of it."""
    tag=True
    def __init__(s,t,h): s.t,s.h=t,h
    def __call__(s,p,i):
        a=np.full(len(p),-s.t); b=np.full(len(p),s.t); a[grip.own[i,1:].sum(1)>.5]=-12; b[grip.own[i,0]>.5]=12
        q=np.c_[np.maximum(a-p[:,0],p[:,0]-b),np.maximum(p[:,2],-s.h-p[:,2])]; return np.linalg.norm(np.maximum(q,0),axis=1)+np.minimum(q.max(1),0)
FULL={'middle2':(-.05,1.5),'middle3':(-.05,1.5),'ring2':(-.05,1.5),'ring3':(-.05,1.5),'little2':(-.05,1.2),'little3':(-.05,1.2),'index2':(-.05,1.5),'index3':(-.05,1.5),'thumb3':(-.05,1.5),'thumb2':(-.03,.8),'palm':(-.05,2.)}
if __name__=='__main__':
    a=sys.argv[1]
    if a[0]=='a':
        o=wep.load('WoodenAxe'); P,N=wep.cloud(o,step=.08); k=P[:,2]<25; s=wep.SDF(P[k],N[k])
        p0=dict(thumb=[10,0,20,30,10],index=[40,0,50,28],middle=[42,0,55,30],ring=[40,0,55,30],little=[32,0,50,30])
        for side,z,x in (('r',6.,(.93,-.22,.28)),('l',-12.5,(.93,-.18,.24))):
            if side not in a[1:]: continue
            H=(grip.axes(x,(.22,.97,.0)),np.array([-7.6,2.6,z-2.2])); g=grip.solve(s,H,p0,FULL,pull=[('thumb3',np.array([1.8,-1.6,z+2.2]),.5)],wH=(8.,12.),iters=22); grip.save('axe_'+side,g); views(f'r/ax{side}.png',scene.hand(g,arm=False)[0],(0,0,z),o)
    if a[0]=='x':
        # the wrists straighten at the end of the swing and the handle lies across the palm
        o=wep.load('WoodenAxe'); P,N=wep.cloud(o,step=.08); k=P[:,2]<25; s=wep.SDF(P[k],N[k]); side=a[1]; q=grip.read('axe_'+side); z=dict(r=6.,l=-12.5)[side]
        c=np.radians(-38); T=np.array([[np.cos(c),0,np.sin(c)],[0,1,0],[-np.sin(c),0,np.cos(c)]]); H=(T@q['R'],T@(q['t']-[0,0,z])+[0,0,z])
        g=grip.solve(s,H,q['pose'],FULL,wH=(12.,10.),iters=22); grip.save('axe_'+side+'_strike',g); views(f'r/ax{side}.png',scene.hand(g,arm=False)[0],(0,0,z),o)
    if a[0]=='b':
        # a board on its edge: 2.8 thick (X), 10.8 tall (Z, top edge at 0), long in Y. Fingers down the far face, thumb down the near one.
        t,h,l=1.4,10.8,14.; st=.12; xs=np.arange(-t,t+.01,st); ys=np.arange(-l,l,st); zs=np.arange(-h,.01,st); P=[];N=[]
        for sg in (1,-1): q=np.stack(np.meshgrid(ys,zs),-1).reshape(-1,2); P.append(np.c_[np.full(len(q),sg*t),q]); N.append(np.tile([sg,0,0],(len(q),1)))
        q=np.stack(np.meshgrid(xs,ys),-1).reshape(-1,2); P.append(np.c_[q,np.zeros(len(q))]); N.append(np.tile([0,0,1],(len(q),1)))
        s=Thin(t,h)
        c=np.array([[x,y,z] for x in (-t,t) for y in (-40,40) for z in (-h,0)],float); F=np.vstack([[[a,b,d],[a,d,c_]] for a,b,d,c_ in ((0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3))]); q=c[F].reshape(-1,3); box=[dict(V=q,F=np.arange(len(q)).reshape(-1,3),color=(60,95,150))]
        H=(grip.axes((.95,-.24,-.16),(.16,.0,.98)),np.array([-5.1,1.9,2.9]))
        p0=dict(thumb=[10,10,0,5,10],index=[66,0,20,8],middle=[66,0,20,8],ring=[60,0,20,8],little=[52,0,20,8])
        g=grip.solve(s,H,p0,{'palm':(-.03,1.),'index3':(-.05,1.6),'middle3':(-.05,1.6),'ring3':(-.05,1.6),'little3':(-.05,1.4),'thumb2':(-.02,1.),'thumb3':(-.05,1.7)},pull=[('thumb3',np.array([-2.3,-2.6,-2.8]),1.),('thumb2',np.array([-2.6,-1.6,-.6]),.5),('index2',np.array([2.35,-2.8,-3.0]),1.),('middle2',np.array([2.35,-.9,-3.3]),1.),('ring2',np.array([2.3,1.0,-3.0]),1.),('little2',np.array([2.2,2.7,-2.2]),.8)],wH=(3.,3.),iters=25); grip.save('board',g); views('r/bd.png',scene.hand(g,arm=False)[0],(0,0,0),box,30,((40,-6,6),(-40,0,12),(0,0.1,40),(4,40,2)))
