import numpy as np, cv2, rig, rast, wep, grip, scene, time, sys, os
o=[]; [o.extend(wep.load(n)) for n in ['PistolFrame','PistolSlide','PistolMagazine','PistolHammer','PistolTrigger']]
def views(n,h,ex=((0,40,0),(0,-40,0),(40,0,4),(-30,-12,22)),c=(2.,0,1),objs=o,w=26):
    im=[]; c=np.array(c,float)
    for e in ex: im.append(rast.render(objs+h,c+np.array(e),rast.look(c+np.array(e),c,(0,0,1)),ortho=w,size=(620,520),ss=2))
    cv2.imwrite(n,np.vstack([np.hstack(im[:2]),np.hstack(im[2:])]))
def fp(n,h,objs,fov,size=(1100,688),near=7.4): cv2.imwrite(n,rast.render(objs+h,fov=fov,size=size,near=near,ss=2,bg=(38,40,44)))
if __name__=='__main__':
    P,N=wep.cloud(o); np.savez('src/pistol_cloud.npz',P=P,N=N); sdf=wep.SDF(P,N); t=time.time()
    if 'r' in sys.argv[1]:
        H=(grip.axes((.93,.03,-.29),(0.10,1,.10)),np.array([-9.0,1.2,-.4])); p0=dict(thumb=[8,10,5,-10,10],index=[0,-4,30,20],middle=[40,0,60,30],ring=[30,0,50,30],little=[20,0,45,30])
        g=grip.solve(sdf,H,p0,{'palm':(-.08,2.),'middle1':(0,.8),'middle2':(-.06,1.5),'middle3':(-.06,1.5),'ring1':(0,.8),'ring2':(-.06,1.5),'ring3':(-.06,1.5),'little2':(-.05,1.2),'little3':(-.05,1.),'thumb2':(-.02,1.2),'thumb3':(-.03,1.),'index3':(-.03,1.)},trigger=True,
          pull=[('index3',np.array([6.2,-.05,2.6]),1.6),('index2',np.array([5.9,1.95,2.7]),.8),('thumb3',np.array([4.6,-2.1,4.1]),.7),('middle2',np.array([4.9,1.4,-.7]),.5)],iters=22); grip.save('pistol_r',g); print('t',time.time()-t)
    if 'l' in sys.argv[1]:
        g=grip.read('pistol_r'); h=scene.hand(g,arm=False)[0]; P2,N2=wep.cloud(o+h[:1],step=.08); Mi=np.array([1,-1,1.]); s2=wep.SDF(P2*Mi,N2*Mi)   # mirrored world, same rig
        # support hand: heel fills the left panel, fingers wrap over the right hand's fingers
        H=(grip.axes((.86,-.04,-.42),(.10,.95,.20)),np.array([-4.6,4.6,-.6]))
        p0=dict(thumb=[0,10,0,-10,0],index=[25,0,35,20],middle=[25,0,35,20],ring=[20,0,30,20],little=[10,0,25,20])
        q=grip.solve(s2,H,p0,{'palm':(0,.7),'index2':(-.03,1.5),'index3':(-.03,1.5),'middle2':(-.03,1.5),'middle3':(-.03,1.5),'ring2':(-.03,1.5),'ring3':(-.03,1.5),'little2':(-.03,1.),'little3':(-.03,1.),'thumb2':(0,.8),'thumb3':(0,1.)},
          pull=[('thumb3',np.array([7.2,1.9,4.0]),.6),('index2',np.array([6.2,-1.0,-.2]),.35)],iters=22); grip.save('pistol_l',q); print('t',time.time()-t)
    a=scene.hand(grip.read('pistol_r'),arm=False)[0]; h=a+(scene.hand(grip.read('pistol_l'),mirror=True,arm=False)[0] if os.path.exists('grips/pistol_l.json') and 'l' in sys.argv[1] else []); views('r/pr.png',h)

    M=dict(aim=(scene.rot(.28,0,0),np.array([44,0,-7.85])),hip=(scene.rot(3,-5,0),np.array([32,13,-17.])))
    G=(grip.read('pistol_r'),grip.read('pistol_l')); E=dict(aim=((11,11,-19),(13,-14,-18)),hip=((-2,24,-24),(4,-9,-27)))
    im=[]
    for k,(m,fov) in zip(('hip','aim'),(('hip',90),('aim',65))):
        a,ar=scene.hand(G[0],E[k][0],M=M[k]); b,al=scene.hand(G[1],E[k][1],True,M[k]); print(k,'wrist bend',round(ar),round(al))
        im.append(rast.render(wep.move(o,*M[k])+a+b,fov=fov,size=(1100,688),near=7.4,ss=2,bg=(38,40,44)))
    cv2.imwrite('r/fp.png',np.vstack(im))
