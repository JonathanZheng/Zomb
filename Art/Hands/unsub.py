import numpy as np, collections
z=np.load('src/q.npz'); U,q,quv,UV,inv=z['U'],z['q'],z['quv'],z['UV'],z['inv']
def coarser(q,n):
    e2f=collections.defaultdict(list)
    for f,x in enumerate(q):
        for i in range(4): e2f[frozenset((x[i],x[(i+1)%4]))].append(f)
    val=collections.Counter(); 
    for e in e2f:
        for v in e: val[v]+=1
    bd={v for e,f in e2f.items() if len(f)==1 for v in e}
    seed=[v for v in val if val[v]!=4 and v not in bd]
    # extraordinary points are always coarse vertices
    lab=np.full(n,-1,np.int8); vf=collections.defaultdict(list)
    for f,x in enumerate(q):
        for v in x: vf[v].append(f)
    s=seed[0]; todo=[]; done=np.zeros(len(q),bool); bad=0
    def put(f,i):   # vertex i of f is coarse
        nonlocal bad
        x=q[f]
        for k,l in ((i,0),((i+1)%4,1),((i+2)%4,2),((i+3)%4,1)):
            if lab[x[k]]<0: lab[x[k]]=l
            elif lab[x[k]]!=l: bad+=1
    for f in vf[s]: put(f,list(q[f]).index(s)); done[f]=1; todo.append(f)
    while todo:
        f=todo.pop(); x=q[f]
        for i in range(4):
            for g in e2f[frozenset((x[i],x[(i+1)%4]))]:
                if done[g]: continue
                y=list(q[g]); c=[k for k in range(4) if lab[y[k]]==0]; h=[k for k in range(4) if lab[y[k]]==2]
                put(g,c[0] if c else (h[0]+2)%4); done[g]=1; todo.append(g)
    print('labels',np.bincount(lab[lab>=0]),'conflicts',bad,'extraordinary labels',collections.Counter(int(lab[v]) for v in seed),'visited',done.all())
    # coarse faces around each face point; keep the uv corner of each fine quad's coarse vertex
    out=[];corner=[]
    for v in np.where(lab==2)[0]:
        fs=vf[v]; assert len(fs)==4
        nxt={}
        for f in fs:
            x=list(q[f]); i=x.index(v); nxt[x[(i+1)%4]]=(x[(i-1)%4],x[(i+2)%4],f,(i+2)%4)
        k=next(iter(nxt)); o=[];cc=[]
        for _ in range(4): a,c,f,ci=nxt[k]; o.append(c); cc.append((f,ci)); k=a
        out.append(o);corner.append(cc)
    return np.array(out),np.array(corner)
lv=[(q,quv)]
for l in range(2):
    a,b=lv[-1]; o,c=coarser(a,len(U)); lv.append((o,b[c[...,0],c[...,1]])); print(l+1,len(o))
np.savez('src/lod.npz',U=U,UV=UV,**{f'q{i}':a for i,(a,b) in enumerate(lv)},**{f'c{i}':b for i,(a,b) in enumerate(lv)})
