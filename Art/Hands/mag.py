import numpy as np, cv2, rast, wep, grip, scene
from pistol import o,views
m=wep.load('PistolMagazine'); Mi=np.array([1,-1,1.]); P,N=wep.cloud(m,step=.05)
k=P[:,2]<-1.6; s=wep.SDF(P*Mi,N*Mi)
H=(grip.axes((.30,-.10,.95),(-.45,1,.12)),np.array([-3.6,2.6,-12.6]))
p0=dict(thumb=[10,0,5,0,0],index=[20,0,20,10],middle=[35,0,40,20],ring=[45,0,55,30],little=[40,0,60,35])
g=grip.solve(s,H,p0,{'index2':(-.03,1.),'index3':(-.04,1.6),'middle3':(-.04,1.4),'thumb3':(-.04,1.6),'palm':(.3,.4)},pull=[('index3',np.array([1.4,-1.5,-3.4]),.5),('thumb3',np.array([-1.4,1.9,-3.6]),.5)],iters=20); grip.save('mag_l',g)
h=scene.hand(g,mirror=True,arm=False)[0]; views('r/mag.png',h,c=(0,0,-5),objs=m)
