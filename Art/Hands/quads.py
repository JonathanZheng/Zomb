import numpy as np, collections
exec(open('an.py').read().split("# finger tips")[0].replace("print(","(lambda *a:None)("))
T=inv[F]  # tri, welded
ok=0; Q=[]
for k in range(0,len(T),2):
    a,c=set(T[k]),set(T[k+1]); s=a&c
    ok+=len(s)==2
print('consecutive pairs sharing an edge',ok,len(T)//2)
# valence histogram on quads (drop shared diagonal)
q=[]
for k in range(0,len(T),2):
    a,c=T[k],T[k+1]; s=[x for x in a if x in c]; ua=[x for x in a if x not in c][0]; uc=[x for x in c if x not in a][0]
    i=list(a).index(ua); q.append([ua,a[(i+1)%3],uc,a[(i+2)%3]])
q=np.array(q); e=np.sort(np.vstack([q[:,[i,(i+1)%4]] for i in range(4)]),1); eu,ec=np.unique(e,axis=0,return_counts=True)
val=np.bincount(eu.ravel(),minlength=len(U)); print('quad valence',np.bincount(val),'edge use',np.bincount(ec), 'V',len(U),'E',len(eu),'F',len(q),'chi',len(U)-len(eu)+len(q))
# corner-uv version
quv=[]
for k in range(0,len(F),2):
    a,c=F[k],F[k+1]; wa,wc=inv[a],inv[c]; ia=[x for x in range(3) if wa[x] not in wc][0]; ic=[x for x in range(3) if wc[x] not in wa][0]
    quv.append([a[ia],a[(ia+1)%3],c[ic],a[(ia+2)%3]])
np.savez('src/q.npz',U=U,q=q,quv=np.array(quv),UV=UV,P=P,inv=inv)
