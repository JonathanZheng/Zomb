import json,struct,sys,numpy as np
from scipy.spatial import cKDTree
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import dijkstra,connected_components
S='.'
d=open(S+'/src/arm.glb','rb').read(); n=struct.unpack('<I',d[12:16])[0]; j=json.loads(d[20:20+n]); b=28+n
def acc(i):
    a=j['accessors'][i]; v=j['bufferViews'][a['bufferView']]; c={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}[a['type']]
    t={5126:'<f4',5125:'<u4'}[a['componentType']]; o=b+v.get('byteOffset',0)+a.get('byteOffset',0)
    st=v.get('byteStride') or 4*c
    return np.ndarray((a['count'],c),t,d,o,(st,4)).copy()
P=acc(0).astype(float); F=acc(4).reshape(-1,3); UV=acc(3)
# gltf y up -> z up as Blender: x, -z, y
P=np.c_[P[:,0],-P[:,2],P[:,1]]
key=np.round(P,6); U,inv=np.unique(key,axis=0,return_inverse=True); inv=inv.ravel(); G=inv[F]; G=G[(G[:,0]!=G[:,1])&(G[:,1]!=G[:,2])&(G[:,0]!=G[:,2])]
print('welded',len(U),'tris',len(G))
E=np.vstack([G[:,[0,1]],G[:,[1,2]],G[:,[2,0]]]); L=np.linalg.norm(U[E[:,0]]-U[E[:,1]],axis=1)
print('edge len pct',np.percentile(L,[1,10,50,90,99]))
W=coo_matrix((L,(E[:,0],E[:,1])),(len(U),len(U))).tocsr(); print('comps',connected_components(W,False)[0])
Es=np.sort(E,1); u,c=np.unique(Es,axis=0,return_counts=True); print('edge use',np.unique(c,return_counts=True)); bd=np.unique(u[c==1]); print('boundary',len(bd),U[bd].min(0),U[bd].max(0))
g=dijkstra(W,False,indices=bd,min_only=True); 
# finger tips : local maxima of geodesic from cut
nb=W+W.T; ip,ix=nb.indptr,nb.indices
tips=[i for i in np.argsort(-g)[:20000] if all(g[i]>=g[k] for k in ix[ip[i]:ip[i+1]])]
kept=[]
for i in tips:
    if all(np.linalg.norm(U[i]-U[k])>.08 for k in kept): kept.append(i)
    if len(kept)==6: break
for i in kept: print('tip',i,U[i].round(3),g[i].round(3))
np.savez(S+'/src/w.npz',U=U,G=G,bd=bd,g=g,tips=kept)
