"""네비메쉬 가장자리가 물체보다 크게 비어 있는 곳을 맵 전체에서 찾아, 물체 자리만 남기고 메운다.

사용: python fill_holes.py <맵파일> <네비메쉬> <출력파일> [--reach 2.0] [--margin 0.3] [--min-area 0.3]
       [--box x0,z0,x1,z1] [--png 그림파일]
  예) python fill_holes.py NewZeroZone.map ZeroZone_NavMesh.data ZeroZone_NavMesh.data

판정 (0.2m 격자):
- 지형 높이맵(height_321x321_16bit.raw, Level_ZeroZone 과 같은 변환)으로 칸마다 지면 높이를 구한다.
- 걸을 수 있는 칸: 지면 높이와 0.5 안쪽인 셀이 덮는 칸 (컨테이너 위 같은 위층 셀은 상관없음).
- 막힌 칸: 물체 면이 지면+0.3~+1.8 에 걸치는 칸 + margin(기본 0.3m). 풀/데칼/꽃/부서지는 샌드백은 물체로 안 봄.
  컨테이너와 차량은 바닥 윤곽 전체를 막힌 칸으로 본다 (안에 들어가면 안 됨).
- 메울 칸: 걸을 수 있는 칸에서 reach(기본 2m) 안, 막히지 않음, 지면 높이가 이웃 걸을 수 있는 칸과 0.35 안쪽,
  지형 경사가 완만함(물가/절벽 제외), 기존 메쉬와 이어짐.
- 메울 칸 덩어리를 볼록 조각으로 나눠(막힌 칸을 포함하지 않을 때까지 분할) 기존 셀을 뺀 부분에 셀을 만든다.
  새 정점 높이는 지형 높이. 그 뒤 fix_navmesh.py 와 같은 정점 용접/T자 분할/이웃 재연결.
"""
import sys,os,math,struct
import numpy as np
from collections import deque
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
args=sys.argv[1:]
def opt(name,default,cast=str):
    if name in args:
        i=args.index(name);v=args[i+1];del args[i:i+2];return cast(v)
    return default
REACH=opt('--reach',2.0,float);MARGIN=opt('--margin',0.3,float);MINA=opt('--min-area',0.3,float)
BOX=opt('--box',None);PNG=opt('--png',None)
WALK=['grass','decal','flower','prop_sandbagwall_break','charactermodel']
SOLIDHULL=['building_container','floor_containerground','vehicle_','wall_containerwall']
MAPA,NAVA,OUTA=args[0],args[1],args[2]
os.environ.pop('NOCUT',None)
fsrc=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
csrc=open(os.path.join(S,'cut_model.py'),encoding='utf-8').read()
sys.argv=[sys.argv[0],MAPA,NAVA,OUTA]
g=globals();g['__file__']=os.path.join(S,'fix_navmesh.py')
exec(fsrc[:fsrc.index('# ---------- 1) containers')],g)
exec(csrc[csrc.index('def model_verts'):csrc.index('groups=[]')],g)
N_START=len(C)

# ---------- 지형 ----------
TR=os.path.join(RES,'Duckov_Extract/Terrain/Terrain_GroundZero_Crop/height_321x321_16bit.raw')
raw=np.fromfile(TR,dtype='<u2');TN=int(round(len(raw)**0.5));raw=raw.reshape(TN,TN)
TH=raw[::-1,:].astype(np.float64)/65535*600-30
TDX=2.0;THALF=(TN-1)*0.5*TDX
def theight(x,z):
    x=np.asarray(x,float);z=np.asarray(z,float)
    col=(x+THALF)/TDX;row=(THALF-z)/TDX
    j=np.clip(np.floor(col).astype(int),0,TN-2);i=np.clip(np.floor(row).astype(int),0,TN-2)
    s=col-j;t=row-i
    A=TH[i,j];B=TH[i,j+1];Cc=TH[i+1,j];D=TH[i+1,j+1]
    return np.where(s+t<=1,A+s*(B-A)+t*(Cc-A),D+(1-s)*(Cc-D)+(1-t)*(B-D))

# ---------- 격자 ----------
RS=0.2
allx=[q[0] for p,_ in C if p for q in p];allz=[q[2] for p,_ in C if p for q in p]
if BOX: X0,Z0,X1,Z1=map(float,BOX.split(','))
else: X0,Z0,X1,Z1=min(allx)-3,min(allz)-3,max(allx)+3,max(allz)+3
NX,NZ=int((X1-X0)/RS)+1,int((Z1-Z0)/RS)+1
gx=X0+(np.arange(NX)+0.5)*RS;gz=Z0+(np.arange(NZ)+0.5)*RS
GX,GZ=np.meshgrid(gx,gz)
TG=theight(GX,GZ)
print('격자 %dx%d'%(NX,NZ))
def bary(t,X,Z):
    (ax,ay,az),(bx,by,bz),(cx,cy,cz)=t
    det=(bx-ax)*(cz-az)-(cx-ax)*(bz-az)
    if abs(det)<1e-12: return None,None
    u=((X-ax)*(cz-az)-(cx-ax)*(Z-az))/det;v=((bx-ax)*(Z-az)-(X-ax)*(bz-az))/det
    return u,v
def win(xs,zs,pad=0):
    i0=max(int((min(xs)-X0)/RS)-pad,0);i1=min(int((max(xs)-X0)/RS)+pad+2,NX)
    j0=max(int((min(zs)-Z0)/RS)-pad,0);j1=min(int((max(zs)-Z0)/RS)+pad+2,NZ)
    return i0,i1,j0,j1
walk=np.zeros((NZ,NX),bool)
for p,_ in C:
    if p is None: continue
    xs=[q[0] for q in p];zs=[q[2] for q in p]
    if max(xs)<X0 or min(xs)>X1 or max(zs)<Z0 or min(zs)>Z1: continue
    i0,i1,j0,j1=win(xs,zs)
    if i0>=i1 or j0>=j1: continue
    u,v=bary(p,GX[j0:j1,i0:i1],GZ[j0:j1,i0:i1])
    if u is None: continue
    ins=(u>=-1e-6)&(v>=-1e-6)&(u+v<=1+1e-6)
    h=p[0][1]+u*(p[1][1]-p[0][1])+v*(p[2][1]-p[0][1])
    walk[j0:j1,i0:i1]|=ins&(np.abs(h-TG[j0:j1,i0:i1])<0.5)
print('걸을 수 있는 칸 %.0f m2'%(walk.sum()*RS*RS))

# ---------- 물체 ----------
def model_tris(p):
    d=open(p,'rb').read();typ=struct.unpack_from('<I',d,8)[0];o=12;out=[]
    if typ!=0:
        nb=struct.unpack_from('<I',d,o)[0];o+=4
        for _ in range(nb):
            L=struct.unpack_from('<I',d,o)[0];o+=4+L+4+64
    nm=struct.unpack_from('<I',d,o)[0];o+=4
    for _ in range(nm):
        mat,stride,nv=struct.unpack_from('<3I',d,o);o+=12
        rw=np.frombuffer(d,dtype=np.float32,count=nv*stride//4,offset=o).reshape(nv,stride//4)[:,:3].copy()
        o+=stride*nv;ni=struct.unpack_from('<I',d,o)[0];o+=4
        idx=np.frombuffer(d,dtype=np.uint32,count=ni,offset=o).reshape(-1,3).copy();o+=4*ni
        if typ!=0:
            nbn=struct.unpack_from('<I',d,o)[0];o+=4+nbn*68
        out.append(rw[idx])
    return np.concatenate(out) if out else np.zeros((0,3,3),np.float32)
def qmat(q):
    x,y,z,w=q;n=math.sqrt(x*x+y*y+z*z+w*w);x,y,z,w=x/n,y/n,z/n,w/n
    return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
BARY={}
def bary_grid(n):
    if n not in BARY:
        a=[];b=[]
        for i in range(n+1):
            for j in range(n+1-i): a.append(i/n);b.append(j/n)
        BARY[n]=(np.array(a),np.array(b))
    return BARY[n]
occ=np.zeros((NZ,NX),bool);hard=np.zeros((NZ,NX),bool)
cache={};nobj=0
def poly_mask(H,i0,i1,j0,j1):
    X=GX[j0:j1,i0:i1];Z=GZ[j0:j1,i0:i1];m=np.ones(X.shape,bool)
    for k in range(len(H)):
        a,b=H[k],H[(k+1)%len(H)]
        m&=((b[0]-a[0])*(Z-a[1])-(b[1]-a[1])*(X-a[0]))>=-1e-9
    return m
for e in E:
    name=e[3].split('/')[-1]
    if any(w in name for w in WALK): continue
    if not (X0-10<=e[0][0]<=X1+10 and Z0-10<=e[0][2]<=Z1+10): continue
    try:
        if e[3] not in cache: cache[e[3]]=model_tris(RES+e[3])
    except Exception: continue
    T=cache[e[3]]
    if len(T)==0: continue
    W=(T*np.array(e[2],np.float32))@qmat(e[1]).T.astype(np.float32)+np.array(e[0],np.float32)
    if W[:,:,0].max()<X0 or W[:,:,0].min()>X1 or W[:,:,2].max()<Z0 or W[:,:,2].min()>Z1: continue
    nobj+=1
    if any(s in name for s in SOLIDHULL):
        tg=float(theight(e[0][0],e[0][2]))
        V=W.reshape(-1,3);V=V[V[:,1]<=max(tg,float(V[:,1].min()))+2.5]
        if len(V)>=3:
            H=ccw(hull2([(float(a),float(b)) for a,b in V[:,[0,2]]]))
            if len(H)>=3:
                i0,i1,j0,j1=win([h[0] for h in H],[h[1] for h in H])
                if i0<i1 and j0<j1: hard[j0:j1,i0:i1]|=poly_mask(H,i0,i1,j0,j1)
        continue
    L=np.max(np.linalg.norm(W-np.roll(W,1,axis=1),axis=2),axis=1)
    ns=np.clip(np.ceil(L/0.08).astype(int),1,200)
    for n in np.unique(ns):
        Tn=W[ns==n];a,b=bary_grid(int(n))
        P=Tn[:,0][:,None,:]+a[None,:,None]*(Tn[:,1]-Tn[:,0])[:,None,:]+b[None,:,None]*(Tn[:,2]-Tn[:,0])[:,None,:]
        P=P.reshape(-1,3)
        ii=((P[:,0]-X0)/RS).astype(int);jj=((P[:,2]-Z0)/RS).astype(int)
        ok=(ii>=0)&(ii<NX)&(jj>=0)&(jj<NZ)
        P,ii,jj=P[ok],ii[ok],jj[ok]
        hh=P[:,1]-TG[jj,ii]
        sel=(hh>0.3)&(hh<1.8)
        occ[jj[sel],ii[sel]]=True
print('물체 %d개'%nobj)
def dilate(m,r):
    k=int(math.ceil(r/RS));out=m.copy()
    for dj in range(-k,k+1):
        for di in range(-k,k+1):
            if dj*dj+di*di>k*k+0.01: continue
            sh=np.zeros_like(m)
            sj0,sj1=max(dj,0),NZ+min(dj,0);si0,si1=max(di,0),NX+min(di,0)
            sh[sj0:sj1,si0:si1]=m[sj0-dj:sj1-dj,si0-di:si1-di]
            out|=sh
    return out
blocked=dilate(occ|hard,MARGIN)
softblk=dilate(occ|hard,MARGIN*0.4)   # 조각 경계는 여유 폭 안쪽까지 비스듬히 지나가도 됨(계단 모양 방지)
# 기존 메쉬에서 걸을 수 있는 거리(reach) 안 + 높이 차/경사
dist=np.full((NZ,NX),1e9);href=np.full((NZ,NX),np.nan)
q=deque()
for j,i in zip(*np.nonzero(walk)): dist[j,i]=0;href[j,i]=TG[j,i];q.append((j,i))
kmax=REACH/RS
while q:
    j,i=q.popleft();d0=dist[j,i]
    if d0+1>kmax: continue
    for dj,di in ((1,0),(-1,0),(0,1),(0,-1)):
        jj,ii=j+dj,i+di
        if 0<=jj<NZ and 0<=ii<NX and dist[jj,ii]>d0+1 and not blocked[jj,ii]:
            if abs(TG[jj,ii]-TG[j,i])>0.12: continue            # 경사 0.6 이상(0.2m 에 0.12)
            if abs(TG[jj,ii]-href[j,i])>0.35: continue          # 물가/절벽
            dist[jj,ii]=d0+1;href[jj,ii]=href[j,i];q.append((jj,ii))
cand=(dist>0)&(dist<1e8)&~walk&~blocked
# 덩어리
lab=np.zeros((NZ,NX),np.int32);comps=[];nl=0
for j0,i0 in zip(*np.nonzero(cand)):
    if lab[j0,i0]: continue
    nl+=1;st=[(j0,i0)];lab[j0,i0]=nl;cs=[]
    while st:
        j,i=st.pop();cs.append((j,i))
        for dj,di in ((1,0),(-1,0),(0,1),(0,-1)):
            jj,ii=j+dj,i+di
            if 0<=jj<NZ and 0<=ii<NX and cand[jj,ii] and not lab[jj,ii]: lab[jj,ii]=nl;st.append((jj,ii))
    if len(cs)*RS*RS>=MINA: comps.append(cs)
print('메울 덩어리 %d개, %.0f m2'%(len(comps),sum(len(c) for c in comps)*RS*RS))
if PNG:
    from PIL import Image
    img=np.zeros((NZ,NX,3),np.uint8);img[walk]=(60,120,60);img[blocked]=(110,110,110);img[occ|hard]=(170,170,170)
    for cs in comps:
        for j,i in cs: img[j,i]=(230,80,60)
    Image.fromarray(img[::-1]).save(PNG)
# 볼록 조각
def hull_pts(P):
    P=sorted(set(P))
    if len(P)<3: return P
    def cr(o,a,b): return (a[0]-o[0])*(b[1]-o[1])-(a[1]-o[1])*(b[0]-o[0])
    lo=[];up=[]
    for p_ in P:
        while len(lo)>=2 and cr(lo[-2],lo[-1],p_)<=0: lo.pop()
        lo.append(p_)
    for p_ in reversed(P):
        while len(up)>=2 and cr(up[-2],up[-1],p_)<=0: up.pop()
        up.append(p_)
    return lo[:-1]+up[:-1]
pieces=[]
for cs in comps:
    stack=[cs]
    while stack:
        cc=stack.pop()
        H=hull_pts([(gx[i]+dx,gz[j]+dz) for j,i in cc for dx in (-RS/2,RS/2) for dz in (-RS/2,RS/2)])
        if len(H)<3: continue
        H=ccw(H)
        i0,i1,j0,j1=win([h[0] for h in H],[h[1] for h in H])
        m=poly_mask(H,i0,i1,j0,j1)
        bad=(m&softblk[j0:j1,i0:i1]).sum()
        ha=abs(area2(H))/2
        if len(cc)>4 and (bad>0 or (len(cc)>40 and len(cc)*RS*RS<0.8*ha)):
            js=[c[0] for c in cc];is_=[c[1] for c in cc]
            if max(js)-min(js)>=max(is_)-min(is_): mm=sorted(js)[len(js)//2];a=[c for c in cc if c[0]<mm];b=[c for c in cc if c[0]>=mm]
            else: mm=sorted(is_)[len(is_)//2];a=[c for c in cc if c[1]<mm];b=[c for c in cc if c[1]>=mm]
            if a and b: stack+=[a,b];continue
        if bad==0: pieces.append(H)
print('볼록 조각 %d개'%len(pieces))
# 조각에서 기존 셀(같은 층)을 빼고 삼각형 추가
gr=Grid(C)
def sub_all(ps,Q):
    out=[]
    for P in ps:
        if inter_area(P,Q)<1e-7: out.append(P);continue
        r,_=subtract(P,Q);out+=[x for x in r if abs(area2(x))/2>1e-4]
    return out
added=0;area=0
for H in pieces:
    xs=[h[0] for h in H];zs=[h[1] for h in H]
    Y=float(theight(sum(xs)/len(xs),sum(zs)/len(zs)))
    ps=[H]
    for i in gr.near(min(xs),min(zs),max(xs),max(zs)):
        p=C[i][0]
        if p is None or i>=N_START: continue
        if abs(sum(q_[1] for q_ in p)/3-Y)>=1.5: continue
        ps=sub_all(ps,ccw([(q_[0],q_[2]) for q_ in p]))
        if not ps: break
    for P in ps:
        poly=list(P)
        while len(poly)>=3:
            best=None
            for k in range(len(poly)):
                a,b,c=poly[k-1],poly[k],poly[(k+1)%len(poly)]
                ar=abs(area2([a,b,c]))
                if ar>1e-7 and (best is None or ar>best[0]): best=(ar,k)
            if best is None: break
            k=best[1];t=[poly[k-1],poly[k],poly[(k+1)%len(poly)]];poly.pop(k)
            if (area2(t)>0)!=(SIGN>0): t=t[::-1]
            C.append([[(x,float(theight(x,z)),z) for x,z in t],[-1,-1,-1]]);added+=1;area+=abs(area2(t))/2
print('추가 삼각형 %d개, 면적 %.1f m2'%(added,area))
log=[]
exec(fsrc[fsrc.index('# ---------- 3)'):],g)
seen=[False]*len(final);drop=set()
for s0 in range(len(final)):
    if seen[s0]: continue
    st=[s0];seen[s0]=True;comp=[]
    while st:
        i=st.pop();comp.append(i)
        for x in final[i][1]:
            if x!=-1 and not seen[x]: seen[x]=True;st.append(x)
    if all(final[i][2]>=N0 for i in comp): drop|=set(comp)
if drop:
    keep=[i for i in range(len(final)) if i not in drop];rm={o:n for n,o in enumerate(keep)}
    final=[[final[i][0],[rm.get(x,-1) if x!=-1 else -1 for x in final[i][1]],final[i][2]] for i in keep]
    write_nav(OUT,[[[V[v] for v in ids],nb] for ids,nb,src in final])
print('고립 조각 제거 %d셀 -> 최종 %d셀'%(len(drop),len(final)))

# ---------- 경계 안쪽 모서리 다듬기 ----------
# 짧은 변 두 개가 안쪽으로 꺾인 모서리(a->b->c)를 삼각형 하나로 메워 a-c 로 곧게 만든다.
# 계단 모양 경계에서 미끄러지며 걷다 걸리는 것을 막는다. 물체 자리, 샌드백 근처(틈막이)는 건드리지 않는다.
C2=read_nav(OUT)
occhard=occ|hard
def tri_hits_occ(t):
    xs=[q[0] for q in t];zs=[q[1] for q in t]
    i0,i1,j0,j1=win(xs,zs)
    if i0>=i1 or j0>=j1: return False
    return bool((poly_mask(ccw(t),i0,i1,j0,j1)&occhard[j0:j1,i0:i1]).any())
def near_sandbag(x,z):
    for b in SB:
        if math.hypot(x-b['c'][0],z-b['c'][1])<max(b['h'])+2.2: return True
    return False
def kk(q): return (round(q[0],4),round(q[1],3),round(q[2],4))
total=0
for it in range(6):
    gr2=Grid(C2);outs={}
    for j,(p,nb) in enumerate(C2):
        for k in range(3):
            if nb[k]==-1: outs.setdefault(kk(p[k]),[]).append((j,k))
    used=set();added_=0
    for j in range(len(C2)):
        p,nb=C2[j]
        for k in range(3):
            if nb[k]!=-1 or (j,k) in used: continue
            a,b=p[k],p[(k+1)%3]
            nx_=outs.get(kk(b),[])
            if len(nx_)!=1: continue
            j2,k2=nx_[0]
            if (j2,k2) in used or j2==j: continue
            c=C2[j2][0][(k2+1)%3]
            if kk(c)==kk(a): continue
            lab_=math.hypot(b[0]-a[0],b[2]-a[2]);lbc=math.hypot(c[0]-b[0],c[2]-b[2])
            if min(lab_,lbc)>0.9 or max(lab_,lbc)>4.0 or lab_<1e-3 or lbc<1e-3: continue
            if max(a[1],b[1],c[1])-min(a[1],b[1],c[1])>0.3: continue
            t2=[(a[0],a[2]),(b[0],b[2]),(c[0],c[2])];ar=abs(area2(t2))/2
            if ar<1e-4 or ar>0.25: continue
            cx_=sum(q[0] for q in t2)/3;cz_=sum(q[1] for q in t2)/3
            if gr2.at(cx_,cz_,(a[1]+b[1]+c[1])/3,0.6)>=0: continue      # 바깥(구멍) 쪽 모서리만
            # a-c 가 다른 셀을 가로지르지 않게: 변 위 몇 점이 구멍이거나 a/b/c 셀 안이어야 함
            okk=True
            for t_ in (0.25,0.5,0.75):
                x_=a[0]+(c[0]-a[0])*t_;z_=a[2]+(c[2]-a[2])*t_
                o_=gr2.at(x_,z_,(a[1]+c[1])/2,0.6)
                if o_>=0 and o_ not in (j,j2): okk=False;break
            if not okk: continue
            if near_sandbag(b[0],b[2]) or tri_hits_occ(t2): continue
            tri=[a,b,c]
            if (area2([(q[0],q[2]) for q in tri])>0)!=(SIGN>0): tri=[a,c,b]
            ni=len(C2);nbn=[-1,-1,-1]
            for m in range(3):
                e_={kk(tri[m]),kk(tri[(m+1)%3])}
                if e_=={kk(a),kk(b)}: nbn[m]=j
                elif e_=={kk(b),kk(c)}: nbn[m]=j2
            C2.append([tri,nbn]);C2[j][1][k]=ni;C2[j2][1][k2]=ni
            used|={(j,k),(j2,k2)};added_+=1
    total+=added_
    print('모서리 다듬기 %d회차: %d개'%(it,added_))
    if not added_: break
write_nav(OUT,C2)
print('모서리 다듬기 합계 %d개 -> %d셀'%(total,len(C2)))
