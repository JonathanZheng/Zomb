"""Scan -> UE axes in cm. Origin at the wrist, X toward the knuckles, Z out of the back of the hand."""
import numpy as np, cv2, rast
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import dijkstra
z=np.load('src/lod.npz'); K=23.5
U=z['U']*K*[1,-1,1]; Q=[z['q%d'%i][:,::-1] for i in range(3)]; C=[z['c%d'%i][:,::-1] for i in range(3)]; UV=z['UV'].astype(float)
def b(p): return np.array(p)*K*[1,-1,1]
tips=dict(thumb=35095,index=19754,middle=8914,ring=2527,little=320)
wr=b((.062,3.085,.455))
km=b((-.018,2.905,.80)); ki=b((.088,2.90,.80)); kl=b((-.145,2.965,.70))
X=km-wr; X/=np.linalg.norm(X); Y=kl-ki; Y-=X*(Y@X); Y/=np.linalg.norm(Y); Z=np.cross(X,Y); R=np.c_[X,Y,Z]
V=(U-wr)@R
F0=rast.tri(Q[0])
E=np.vstack([Q[0][:,[i,(i+1)%4]] for i in range(4)]); L=np.linalg.norm(V[E[:,0]]-V[E[:,1]],axis=1)
W=coo_matrix((L,(E[:,0],E[:,1])),(len(V),len(V))).tocsr()
geo={k:dijkstra(W,False,indices=i) for k,i in tips.items()}
def centre(k,a,w=.25):   # middle of the ring a cm (along the skin) from the tip
    i=np.where(abs(geo[k]-a)<w)[0]; return V[i].mean(0)
if __name__=='__main__':
    print('det',np.linalg.det(R),V.min(0),V.max(0)); N=rast.vnorm(V,F0); print('dorsal?',N[abs(V-[4,0,0]).max(1)<2.5][:,2].mean())
    for k in tips: print(k,V[tips[k]].round(2),[centre(k,a).round(2).tolist() for a in (2.4,4.9,8)])
    tex=cv2.imread('src/map0.png'); FT=rast.tri(C[0]); o=dict(V=V,F=F0,N=N,UV=UV,FT=FT,tex=tex)
    ims=[]
    for n,e in dict(dorsal=(0,0,60),palm=(0,0,-60),radial=(0,-60,0),ulnar=(0,60,0)).items():
        c=np.array([7.,0,0]); RR=rast.look(c+np.array(e),c,(1,0,0))
        im=rast.render([o],c+np.array(e),RR,ortho=30,size=(1000,800),lights=((RR.T[0]*0+[-1,-.5,.7],1.),)); 
        for k in tips:
            for a in np.arange(1,12,1.):
                p=(centre(k,a)-c)@RR; x,y=500+p[1]*1000/30,400-p[2]*1000/30; cv2.circle(im,(int(x),int(y)),3,(0,0,255),-1); rast.text(im,'%d'%a,(x+4,y),k=.4)
        ims.append(im)
    cv2.imwrite('r/land.png',np.vstack([np.hstack(ims[:2]),np.hstack(ims[2:])]))
