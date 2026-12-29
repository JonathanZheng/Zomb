"""Meshes (npz) and textures (png) for both arms, ready for Blender."""
import numpy as np, cv2, rig, rast, canon, atlas
from scipy.ndimage import gaussian_filter as gf, distance_transform_edt as edt, map_coordinates
T=2048; O='stage/'; import os; os.makedirs(O,exist_ok=True)
u=rig.u; lin=lambda x:np.power(np.clip(x,0,255)/255.,2.2); srgb=lambda x:np.clip(np.power(np.clip(x,0,1),1/2.2)*255+.5,0,255).astype(np.uint8)
def noise(seed,s,shape=(T,T),wrap=False):
    n=gf(np.random.default_rng(seed).normal(size=shape).astype(np.float32),s,mode='wrap' if wrap else 'reflect'); return (n-n.mean())/n.std()
step=lambda a,b,x:rig.sm((x-a)/(b-a))
def skin():
    bc=np.load('src/bc_lin.npy'); inside=cv2.imread('src/A_mask.png',0)>0; uv=np.load('src/atlas.npz')['uv']; tri=rast.tri(canon.C[0][atlas.islands()[0]])
    # where every texel sits on the hand
    pos,m=atlas.raster(uv*T,tri,atlas.vert_to_corner(canon.V),T); nrm,_=atlas.raster(uv*T,tri,atlas.vert_to_corner(rast.vnorm(canon.V,canon.F0)),T)
    near=np.stack([atlas.raster(uv*T,tri,atlas.vert_to_corner(canon.geo[k][:,None]),T)[0][...,0] for k in rig.NAMES],-1); ws=2.2/2.2
    fill=lambda x:atlas.fill(x,m)
    pos,nrm,near=fill(pos),fill(nrm),fill(near); bc=atlas.fill(bc,m); rough=atlas.fill(cv2.imread('src/A_R.png',0).astype(np.float32)/255,m); ao=atlas.fill(cv2.imread('src/A_AO.png',0).astype(np.float32)/255,m); N=atlas.fill(cv2.imread('src/A_N.png').astype(np.float32),m)
    tip=near.min(-1); who=near.argmin(-1)
    # tame saturated finger ends, warm the grey backs of the fingers a little
    L=(bc@np.array([.07,.72,.21]))[...,None]; ch=bc/np.maximum(L,1e-3); sat=np.clip(ch[...,2:3]-1.55,0,1); ch=1+(ch-1)*(1-.55*step(.0,.35,sat)); bc=L*ch
    dorsal=step(-.1,.45,nrm[...,2])[...,None]*0+step(.0,.5,(nrm*np.array([0,0,1.])).sum(-1))[...,None]
    fingers=(step(9.,6.,tip))[...,None]; bc=bc*(1+(np.array([.90,.985,1.05])-1)*fingers*dorsal)
    # an outdoor tan, darker than the studio light of the scan
    bc=bc*np.array([.77,.80,.82])
    # nail plate: pale, bluish and smooth near the tips of the backs
    lum=(bc@np.array([.07,.72,.21])); hp=lum-gf(lum,9); lowsat=(bc[...,2]/np.maximum(bc[...,0],1e-3))
    white=step(1.75,1.35,lowsat)*step(1.15,.75,tip)*step(.17,.25,lum)
    crease=step(.004,.028,-hp)*step(-.2,.1,pos[...,0]+3)
    dirt_n=noise(3,26)*.6+noise(4,7)*.5
    detail=noise(9,1.1)
    out={}
    for side,seed in (('Right',20),('Left',60)):
        a=noise(seed,40)*.7+noise(seed+1,12)*.45+noise(seed+2,3)*.18; c=bc.copy()
        grime=np.array([.030,.042,.060]); rub=np.zeros((T,T))
        k=np.clip(crease*(.45+.25*a),0,.75); rub=np.maximum(rub,k)
        rub=np.maximum(rub,white*np.clip(.62+.18*a,0,.85))                                           # under the nails
        edge=step(.1,2.1,a)*.26*(.6+.4*step(-1,1,detail)); rub=np.maximum(rub,edge)                  # smears
        contact=step(.3,-.4,nrm[...,2])*step(-.5,2.,a+.35)*.26; rub=np.maximum(rub,contact)           # palm and pads
        c=c*(1-rub[...,None])+grime*rub[...,None]
        # knuckles run redder on the working hand; veins cooler on the other
        kn=np.zeros((T,T))
        for f in rig.NAMES[1:]:
            for i in (0,1): kn=np.maximum(kn,np.exp(-((pos-(rig.J[f][i]+np.array([0,0,.9])))**2).sum(-1)/(.85 if i else 1.1)**2)*step(0,.5,nrm[...,2]))
        c=c*(1+kn[...,None]*np.array([-.13,-.10,.03])*(1.15 if side=='Right' else .75))
        rng=np.random.default_rng(seed+7); r2=rough.copy()*0
        def mark(p,sx,sy,ang,col,amt,jag=.0):
            """a small mark on the skin at hand space p"""
            d=pos-np.array(p); facing=(nrm@u(np.array(p)-np.array([p[0],p[1]*.4,-1.6])))>.1; q=np.array([np.cos(ang),np.sin(ang),0]); s=d@q; t=d@np.array([-np.sin(ang),np.cos(ang),0]); w=np.exp(-((s/sx)**2)**1.5-(((t+jag*noise(seed+30,14)*.1)/sy)**2)); w=w*facing*(np.abs(d[...,2])<1.6)*amt
            c[:]=c*(1-w[...,None])+c*np.array(col)*w[...,None]; return w
        if side=='Left':
            mark((4.6,.9,1.),1.05,.085,.55,(.80,.72,.98),.75,.5); mark((4.6,.9,1.),1.0,.035,.55,(.35,.32,.62),.6,.5)     # healing graze
            mark((8.9,-2.6,1.),.32,.22,.2,(.45,.42,.85),.7,.8)
            for p,s in (((2.4,-1.2,1.),.07),((5.9,2.3,1.),.05),((-3.2,.6,1.2),.09),((-5.4,-1.1,1.),.06)): mark(p,s,s,0,(.30,.36,.45),.85)
            c*=np.array([1.03,1.0,.965])
        else:
            mark((6.9,1.5,1.),.75,.05,-.9,(.62,.55,.95),.7,.6); mark((3.1,-2.2,.6),.5,.045,1.2,(.72,.66,1.),.6,.5); mark((12.2,-3.1,.4),.28,.18,.3,(.55,.5,.95),.6,.8)
            for p,s in (((3.6,1.7,1.),.06),((-4.2,-.7,1.2),.07)): mark(p,s,s,0,(.32,.38,.46),.8)
        out[side]=(c,rub)
        cv2.imwrite(f'{O}T_HandSkin{side}_BC.png',srgb(c))
    # shared maps: occlusion, roughness, how much light passes through
    R=.50+(rough-gf(rough,30))*1.2+(noise(5,18)*.03); R=R-.10*step(1.0,.6,tip)*step(1.6,1.35,lowsat)-.05*step(.2,-.4,nrm[...,2]); R=np.clip(R,.27,.8)
    A=np.clip(1-(1-ao)*.45-crease*.35,0,1); thin=np.clip(.35+.65*step(4.,.5,tip),0,1)
    cv2.imwrite(O+'T_HandSkin_M.png',(np.stack([thin,R,A],-1)*255+.5).astype(np.uint8))
    n=N/127.5-1; n[...,1:]*=1.25; n/=np.linalg.norm(n,axis=-1,keepdims=True); cv2.imwrite(O+'T_HandSkin_N.png',np.clip(n*127.5+127.5+.5,0,255).astype(np.uint8))
def sleeve_maps():
    """u runs round the arm, v from the hem up. 27 x 42 cm of cloth."""
    WU,WV=27.,42.; y,x=np.mgrid[0:T,0:T].astype(np.float32); cu=(x+.5)/T*WU; cv=(y+.5)/T*WV
    # plain duck canvas: whole threads round the sleeve so the seam closes
    nu,nv=11*27,11*42; pu,pv=(x+.5)/T*nu,(y+.5)/T*nv; jit=noise(1,9)*.10; a=np.cos(np.pi*(pu+jit))**2; b=np.cos(np.pi*(pv+jit))**2; over=((np.floor(pu+.5+jit)+np.floor(pv+.5+jit))%2)
    slub=noise(2,(1.2,60))*.10+noise(3,(60,1.2))*.10; h=np.where(over>0,a*.6+b*.4+.12,b*.6+a*.4)+slub; h=gf(h,.7)*.010
    def bump(d,w): return np.exp(-(d/w)**2)
    hem=np.zeros((T,T),np.float32); st=np.zeros((T,T),np.float32)
    def line(d,along,w=.045):
        k=bump(d,w)*(.5+.5*np.tanh(6*(np.cos(2*np.pi*along/.34)+.45))); st[:]=np.maximum(st,k); hem[:]-=bump(d,.09)*.022
    for v in (.45,.75,4.55,4.85): line(cv-v,cu)
    hem+=.045*step(5.15,5.05,cv); 
    edge=cu-9.4; plack=(cv<5.1); hem+=np.where(plack,.05*step(-.05,.05,edge)*step(3.2,3.1,edge),0); 
    k=np.zeros((T,T),np.float32); line_=bump(edge-.35,.045)*(.5+.5*np.tanh(6*(np.cos(2*np.pi*cv/.34)+.45)))*plack; st=np.maximum(st,line_)
    hem+=.03*step(-.3,-.2,cu-22)*step(1.1,1.,cu-22)*(cv>5.1); 
    for d in (.0,.75): st=np.maximum(st,bump(cu-22.1-d,.04)*(.5+.5*np.tanh(6*(np.cos(2*np.pi*cv/.34)+.45)))*(cv>5.1))
    h=h+gf(hem,1.5)+gf(st,.8)*.02+noise(8,5)*.002
    px=T/WU; py=T/WV; gx=np.gradient(h,axis=1)*px; gy=np.gradient(h,axis=0)*py; n=np.stack([np.ones_like(gx),-gy,-gx],-1); n/=np.linalg.norm(n,axis=-1,keepdims=True)   # BGR = Z,Y,X with green down the image
    # a horn button lives in the hidden strip past the elbow
    bx,by=60.,T-34.; rr=np.hypot(x-bx,y-by)/26.; strip=(y>T-70)&(x<130); n[strip]=[1,0,0]; holes=np.max([bump(np.hypot(x-bx-dx,y-by-dy),3.2) for dx in (-6,6) for dy in (-6,6)],0)
    cv2.imwrite(O+'T_HandSleeve_N.png',np.clip(n*127.5+128,0,255).astype(np.uint8))
    base=np.array([.105,.088,.066]); warp=np.array([.150,.130,.100]); mix=np.clip(over*.55+noise(11,(1.,40))*.12+noise(12,(40,1.))*.12,0,1)[...,None]; c=base*(1-mix)+warp*mix
    fade=noise(13,60)*.5+noise(14,16)*.35; c=c*(1+.14*fade[...,None]); ed=np.maximum(step(.22,.0,cv),.6*bump(cv-5.08,.10)+.6*bump(edge,.10)*plack); c=c*(1-.5*ed[...,None])+np.array([.26,.24,.21])*.5*ed[...,None]
    dirt=np.clip(step(5.,0.,cv)*.35*(1+.5*noise(15,22))+step(.9,1.9,noise(16,34)+.4*noise(17,6))*.45,0,.7)[...,None]; c=c*(1-dirt)+np.array([.028,.036,.048])*dirt
    c=c*(1-.55*st[...,None])+np.array([.21,.24,.27])*.55*st[...,None]; c*=(1-.18*bump(cv-.6,.05)-.10*bump(cv-4.7,.05))[...,None]
    c[strip]=(np.array([.030,.038,.050])*(1+.25*noise(21,5))[...,None]*(1-.8*holes[...,None])+np.array([.09,.09,.09])*(bump(rr-.8,.12))[...,None])[strip]
    cv2.imwrite(O+'T_HandSleeve_BC.png',srgb(c))
def grid(P,su,sv):
    """resample the simulated cloth"""
    b,a,_=P.shape; from scipy.interpolate import RectBivariateSpline as S
    pad=8; Q=np.concatenate([P[:,-pad:],P,P[:,:pad+1]],1); jj=np.arange(b); ii=np.arange(-pad,a+pad+1); v=np.linspace(0,b-1,sv); w=np.linspace(0,a,su+1)
    return np.stack([S(jj,ii,gf(Q[...,k],(.8,.8)),s=0)(v,w) for k in range(3)],-1),v/(b-1)
def sleeve_mesh(side,su=92,sv=122):
    z=np.load(f'src/sleeve{side}.npz'); P,vv=grid(z['P'],su,sv); L=float(z['Lv'])*(z['P'].shape[0]-1)
    # crowd rows near the cuff is not needed: folds are even
    C=P[:,:-1].mean(1,keepdims=True); du=np.roll(P[:,:-1],-1,1)-np.roll(P[:,:-1],1,1); dv=np.gradient(P[:,:-1],axis=0); N=np.cross(du,dv); N/=np.linalg.norm(N,axis=2,keepdims=True)
    if ((P[:,:-1]-C)*N).sum(2).mean()<0: N=-N
    # occlusion from the folds: height against the local mean surface
    r=np.linalg.norm(P[:,:-1]-C,axis=2); loc=gf(r,(5,4),mode=('nearest','wrap')); ao=np.clip(.80+1.1*(r-loc),.30,1.); wear=np.clip((r-loc)*2.2,0,1)
    rows=[];nr=[];uvv=[];cl=[]
    def add(p,n,v,a,w): rows.append(np.concatenate([p,p[:1]]));nr.append(np.concatenate([n,n[:1]]));uvv.append(np.full(su+1,min(v,.96)));cl.append(np.concatenate([np.c_[a,w],np.c_[a,w][:1]]))
    th=.13; axd=u(rig.ELB); lipn=-axd
    for j,d in ((9,th),(5,th),(2,th),(0,th*.95)): add(P[j,:-1]-N[j]*d,-N[j],vv[j]*L/42.,np.full(su,.25+.05*(9-j)/9),np.zeros(su))
    add(P[0,:-1]-N[0]*th*.5+lipn*.05,np.tile(lipn,(su,1)),0.,np.full(su,.85),np.full(su,.6))
    for j in range(sv): add(P[j,:-1],N[j],vv[j]*L/42.,ao[j],wear[j])
    # the upper arm: the last fold eases into a loose tube that runs on to the shoulder
    last=P[-1,:-1]; cen=last.mean(0); e1=u(np.cross(axd,[0,0,1.])); e2=np.cross(axd,e1); q0=last-cen; al=q0@axd; ang=np.unwrap(np.arctan2(q0@e2,q0@e1)); r0=np.hypot(q0@e1,q0@e2)
    M=32; rip=gf(np.random.default_rng(5 if side=='R' else 8).normal(size=(M+1,su)),(1.6,7),mode=('nearest','wrap')); rip/=rip.std(); s_=np.arange(M+1)/M; k_=step(0,.35,s_)[:,None]
    rr=r0*(1-k_)+k_*(6.3+1.1*s_[:,None]+.32*rip); X=cen+(al*(1-k_)+30*s_[:,None])[...,None]*axd+rr[...,None]*(np.cos(ang)[:,None]*e1+np.sin(ang)[:,None]*e2)
    d1=np.roll(X,-1,1)-np.roll(X,1,1); d2=np.gradient(X,axis=0); XN=np.cross(d1,d2); XN/=np.linalg.norm(XN,axis=2,keepdims=True); XN*=np.sign((XN*(X-X.mean(1,keepdims=True))).sum(2).mean())
    vl=vv[-1]*L/42.
    for j in range(1,M+1): add(X[j],XN[j]*k_[j]+N[-1]*(1-k_[j]) if k_[j]<1 else XN[j],vl-abs((30*j/M)/42.) if vl-30*j/M/42.>.13 else .13+(.13-(vl-30*j/M/42.)),np.clip(.8+.16*rip[j],.35,1.),np.clip(.1*rip[j],0,.3))
    V=np.concatenate(rows);NN=np.concatenate(nr);U=np.tile(np.linspace(0,1,su+1),len(rows));UV=np.c_[U,np.concatenate(uvv)];K=np.concatenate(cl); m=len(rows); w=su+1
    i=np.arange(su); q=np.vstack([np.c_[j*w+i,j*w+i+1,(j+1)*w+i+1,(j+1)*w+i] for j in range(m-1)])
    c=V.mean(0); f=rast.tri(q); 
    fn=np.cross(V[q[:,1]]-V[q[:,0]],V[q[:,3]]-V[q[:,0]]); 
    if (fn*NN[q[:,0]]).sum(1).mean()<0: q=q[:,::-1]
    # weld the seam positions exactly; UVs stay split
    return dict(V=V,Q=q,N=NN,UV=UV,K=K,U=step(22.,36.,V@axd))
def button(P,su=20):
    """one plain four hole button on the cuff placket"""
    b,a,_=P.shape; j=int(2.6/42.*b); i=int((9.4+1.2)/27.*a)%a; du=u(P[j,(i+2)%a]-P[j,i-2]); dv=u(P[j+2,i]-P[j-2,i]); n=u(np.cross(du,dv)); n=n if n@(P[j,i]-P[j].mean(0))>0 else -n; o=P[j,i]+n*.03; dv=np.cross(n,du)
    prof=[(.0,.10),(.30,.10),(.40,.145),(.50,.15),(.56,.10),(.55,.0)]; t=np.linspace(0,2*np.pi,su,endpoint=False); V=[o+n*prof[0][1]]; 
    for r,h in prof[1:]: V+=list(o+n*h+r*(np.cos(t)[:,None]*du+np.sin(t)[:,None]*dv))
    R=[0.]+[r for r,_ in prof[1:] for _ in t]; A=[0.]+[a for _ in prof[1:] for a in t]; BU=np.c_[(60+26*np.array(R)/.58*np.cos(A))/T,(T-34+26*np.array(R)/.58*np.sin(A))/T]
    F=[[0,1+k,1+(k+1)%su] for k in range(su)]
    for l in range(len(prof)-2): F+=[x for k in range(su) for x in ([1+l*su+k,1+(l+1)*su+k,1+(l+1)*su+(k+1)%su],[1+l*su+k,1+(l+1)*su+(k+1)%su,1+l*su+(k+1)%su])]
    V=np.array(V);F=np.array(F); fn=np.cross(V[F[0,1]]-V[F[0,0]],V[F[0,2]]-V[F[0,0]]); F=F if fn@n>0 else F[:,::-1]; return V,F,BU
def main():
    skin(); sleeve_maps(); W=rig.load(); uv=np.load('src/atlas.npz')['uv']
    keep=rig.V1[rig.Q1][:,:,0].min(1)>-11.6
    for side,s in (('Right','R'),('Left','L')):
        d=sleeve_mesh(s); bv,bf,bu=button(np.load(f'src/sleeve{s}.npz')['P'])
        np.savez(f'src/arm{side}.npz',V=rig.V1,N=rig.N1,Q=rig.Q1[keep],C=canon.C[1][keep],UV=uv,W=W,SV=d['V'],SN=d['N'],SQ=d['Q'],SUV=d['UV'],SK=d['K'],SU=d['U'],BV=bv,BF=bf,BU=bu,bones=np.array(rig.B+['upperarm']),bp=np.array([rig.JP[b] for b in rig.B]+[rig.ELB]),par=np.array([rig.PAR[b] or '' for b in rig.B]+['forearm']))
        print(side,'skin tris',keep.sum()*2,'sleeve tris',len(d['Q'])*2+len(bf))
if __name__=='__main__': main()
