import numpy as np, cv2, rig, rast, wep, grip, scene, sys, os
B=[]; [B.extend(wep.load(n)) for n in ['ShotgunBody','ShotgunCarrier','ShotgunTrigger']]; PU=wep.load('ShotgunPump'); SH=wep.load('ShotgunShell'); o=B+PU; Mi=np.array([1,-1,1.])
def views(n,h,c,w=26,objs=o,ex=((0,40,0),(0,-40,0),(40,0,6),(-30,-14,24))):
    im=[]; c=np.array(c,float)
    for e in ex: im.append(rast.render(objs+h,c+np.array(e),rast.look(c+np.array(e),c,(0,0,1)),ortho=w,size=(620,520),ss=2))
    cv2.imwrite(n,np.vstack([np.hstack(im[:2]),np.hstack(im[2:])]))
if __name__=='__main__':
    a=sys.argv[1]
    if a=='r':
        P,N=wep.cloud(B,step=.08); k=P[:,0]<0; s=wep.SDF(P[k],N[k]); 
        i=(abs(P[:,0]+24)<1); print('wrist of stock at x=-24 z',P[i][:,2].min(),P[i][:,2].max(),'y',P[i][:,1].max()); i=(abs(P[:,0]+20)<1); print('x=-20 z',P[i][:,2].min(),P[i][:,2].max())
        H=(grip.axes((.90,-.10,-.42),(.14,.97,.10)),np.array([-30.6,2.6,3.2]))
        p0=dict(thumb=[15,0,25,20,10],index=[0,0,25,15],middle=[40,0,55,30],ring=[35,0,50,30],little=[25,0,45,30])
        g=grip.solve(s,H,p0,{'palm':(-.05,2.),'middle2':(-.05,1.5),'middle3':(-.05,1.5),'ring2':(-.05,1.5),'ring3':(-.05,1.5),'little2':(-.05,1.2),'little3':(-.05,1.2),'thumb2':(-.03,1.2),'thumb3':(-.05,1.4),'index3':(-.03,1.)},trigger=True,
          pull=[('index3',np.array([-15.1,.0,-.95]),1.4),('index2',np.array([-15.8,1.9,-.6]),.8),('thumb3',np.array([-20.6,-2.0,2.6]),.7),('middle1',np.array([-21.2,2.3,-1.6]),.6),('middle2',np.array([-19.9,.9,-3.2]),.4)],wH=(14.,12.),iters=24); grip.save('shotgun_r',g); views('r/sg.png',scene.hand(g,arm=False)[0],(-22,0,0))
    if a=='l':
        P,N=wep.cloud(PU+B,step=.1); k=(P[:,0]>-12)&(P[:,0]<34); s=wep.SDF(P[k]*Mi,N[k]*Mi)
        v=np.vstack([x['V'] for x in PU]); 
        for x in (0,4,8,12,16,20,24): m=abs(v[:,0]-x)<1.5; print(x,v[m][:,1].max().round(2),v[m][:,2].min().round(2),v[m][:,2].max().round(2)) if m.any() else 0
        # palm up under the fore end, fingers up the far side, thumb along the near side
        H=(grip.axes((.62,-.70,.05),(-.10,-.02,-1.)),np.array([2.5,6.6,-3.4]))
        p0=dict(thumb=[0,5,10,5,0],index=[38,0,45,25],middle=[38,0,48,25],ring=[32,0,42,25],little=[22,0,38,25])
        g=grip.solve(s,H,p0,{'palm':(-.03,2.),'index2':(-.03,1.),'index3':(-.05,1.5),'middle2':(-.03,1.),'middle3':(-.05,1.5),'ring3':(-.05,1.5),'little3':(-.05,1.2),'thumb2':(-.02,1.),'thumb3':(-.05,1.5)},pull=[('thumb3',np.array([12.,2.6,2.6]),.6),('index3',np.array([15.,-2.4,2.4]),.35),('little3',np.array([8.5,-2.4,2.2]),.35)],iters=25); grip.save('pump_l',g); views('r/sg.png',scene.hand(g,mirror=True,arm=False)[0],(14,0,0))
    if a=='s':
        P,N=wep.cloud(SH,step=.04); s=wep.SDF(P*Mi,N*Mi); T=scene.rot(25,-22,150)@scene.rot(16,0,0)     # the rolled gun as the player sees it
        # in view: the hand comes from the lower left, back of the hand toward the eye
        X=Mi*(T.T@np.array([.78,.45,.42])); Z=Mi*(T.T@np.array([.10,-.72,-.62])); R=grip.axes(X,Z)
        p0=dict(thumb=[15,0,20,10,0],index=[35,0,35,18],middle=[42,0,40,20],ring=[45,0,48,25],little=[35,0,45,25]); D=rig.fk(p0); c=lambda n:D[n][0]@((rig.J[n[:-1]][2]+rig.J[n[:-1]][3])/2)+D[n][1]; mid=(c('thumb3')+c('index3')+c('middle3'))/3; H=(R,np.array([1.2,0,0])-R@mid)
        g=grip.solve(s,H,p0,{'index3':(-.05,2.),'middle3':(-.05,1.6),'thumb3':(-.05,2.)},wH=(4.,4.),iters=25); grip.save('shell_l',g); views('r/sh.png',scene.hand(g,mirror=True,arm=False)[0],(0,0,-2),objs=SH)
    if a=='v':
        # through the player's eyes, at the hip and aimed
        M=dict(hip=(scene.rot(1,-4,0),np.array([28,14,-16.])),aim=(scene.rot(5.54,0,0),np.array([33.65,0,-10.3]))); E=dict(hip=((-14,30,-30),(20,-16,-34)),aim=((-8,26,-24),(24,-18,-28))); im=[]
        for k,fov in (('hip',90),('aim',65)):
            a,ar=scene.hand(grip.read('shotgun_r'),E[k][0],M=M[k]); b,al=scene.hand(grip.read('pump_l'),E[k][1],True,M[k]); print(k,'wrist bend',round(ar),round(al)); im.append(rast.render(wep.move(o,*M[k])+a+b,fov=fov,size=(1100,688),near=11.1,ss=2,bg=(38,40,44)))
        cv2.imwrite('r/sgfp.png',np.vstack(im))
