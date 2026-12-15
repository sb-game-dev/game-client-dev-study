"""맵의 장애물 모델이 실제로 차지하는 바닥 영역에 걸을 수 있는 네비 셀이 있는지 전체 검사한다.

사용: python scan_obstacles.py <맵파일> <네비메쉬> [--include 패턴,...] [--exclude 패턴,...] [--min-area a] [--csv 파일] [--png 폴더] [--fix 출력파일]
  --fix: 걸린 오브젝트의 점유 영역(볼록 조각으로 분할)을 잘라내고 정점 용접/T자 분할/이웃 재연결 후 저장
  --png: 걸린 오브젝트마다 그림 저장 (초록=네비, 회색=점유, 빨강=침범, +Z 위)
  기본 제외: 나무/풀, 바닥판(floor_), 계단, 다리, 캐릭터, 부서지는 샌드백, 컨테이너/차량(check_models.py 담당), 천/간판 등

판정 방법 (볼록 껍질이 아니라 실제 모양):
- 0.1m 격자 칸마다 그 자리의 네비 셀 높이(지면)를 구하고, 모델 면이 지면+0.3~+1.8(무릎~머리 높이)에 있는 칸을 점유로 본다.
  (언덕에 묻힌 부분이나 머리 위로 튀어나온 부분 밑은 점유가 아님)
- 외곽선으로 완전히 둘러싸인 내부(바위 속 등)는 채우고, 입구가 열린 내부(문 있는 건물 등)는 비워 둔다.
- 점유 격자를 0.15m 깎아낸(가장자리 오차 무시) 영역에서, 같은 높이층의 셀 위에 있는 칸의 면적을 침범 면적으로 센다.
"""
import sys,os,math,struct
import numpy as np
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
args=sys.argv[1:]
def opt(name,default,cast=str):
    if name in args:
        i=args.index(name);v=args[i+1];del args[i:i+2];return cast(v)
    return default
INC=[p for p in opt('--include','',str).split(',') if p]
EXC=[p for p in opt('--exclude','nature_tree,grass,floor_,stairs,bridge,charactermodel,sandbagwall_break,container,vehicle_,prop_fabric,sign_,light,misc_tentshadowcaster,building_house,building_ceiling,building_manhole,prop_canvas,furniture_quilt,office_pen,prop_food,prop_garbage,prop_hammer,prop_gogglea,prop_wd40,prop_lid,furniture_books,frame.bin,misc_default',str).split(',') if p]
MINA=opt('--min-area',0.2,float);CSV=opt('--csv',None);PNG=opt('--png',None);FIX=opt('--fix',None)
MAPA,NAVA=args[0],args[1]
os.environ.pop('NOCUT',None)
fsrc=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
FIXOUT=FIX or 'unused'
sys.argv=[sys.argv[0],MAPA,NAVA,FIXOUT]
g=globals();g['__file__']=os.path.join(S,'fix_navmesh.py')
exec(fsrc[:fsrc.index('# ---------- 1) containers')],g)
RESO=0.1
def model_tris(p):
    d=open(p,'rb').read();typ=struct.unpack_from('<I',d,8)[0];o=12;out=[]
    if typ!=0:
        nb=struct.unpack_from('<I',d,o)[0];o+=4
        for _ in range(nb):
            L=struct.unpack_from('<I',d,o)[0];o+=4+L+4+64
    nm=struct.unpack_from('<I',d,o)[0];o+=4
    for _ in range(nm):
        mat,stride,nv=struct.unpack_from('<3I',d,o);o+=12
        raw=np.frombuffer(d,dtype=np.float32,count=nv*stride//4,offset=o).reshape(nv,stride//4)[:,:3].copy()
        o+=stride*nv;ni=struct.unpack_from('<I',d,o)[0];o+=4
        idx=np.frombuffer(d,dtype=np.uint32,count=ni,offset=o).reshape(-1,3).copy();o+=4*ni
        if typ!=0:
            nbn=struct.unpack_from('<I',d,o)[0];o+=4+nbn*68
        out.append(raw[idx])          # (ntri,3,3)
    return np.concatenate(out) if out else np.zeros((0,3,3),np.float32)
def qmat(q):
    x,y,z,w=q;n=math.sqrt(x*x+y*y+z*z+w*w);x,y,z,w=x/n,y/n,z/n,w/n
    return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
G=Grid(C)
cache={}
parts=[]
for e in E:
    name=e[3].split('/')[-1]
    if INC and not any(p in name for p in INC): continue
    if any(p in name for p in EXC): continue
    try:
        if e[3] not in cache: cache[e[3]]=model_tris(RES+e[3])
    except Exception: continue
    T=cache[e[3]]
    if len(T)==0: continue
    W=(T*np.array(e[2],np.float32))@qmat(e[1]).T.astype(np.float32)+np.array(e[0],np.float32)
    parts.append((e,name,W))
G=Grid(C)
print('검사 대상 부품',len(parts))
results=[]
from collections import deque
def bary_h(t,X,Z):
    (ax,ay,az),(bx,by,bz),(cx,cy,cz)=t
    det=(bx-ax)*(cz-az)-(cx-ax)*(bz-az)
    if abs(det)<1e-12: return None,None
    u=((X-ax)*(cz-az)-(cx-ax)*(Z-az))/det;v=((bx-ax)*(Z-az)-(X-ax)*(bz-az))/det
    return u,v
def hull_pts(P):
    P=sorted(set(P))
    if len(P)<3: return P
    def cr(o,a,b): return (a[0]-o[0])*(b[1]-o[1])-(a[1]-o[1])*(b[0]-o[0])
    lo=[];up=[]
    for q in P:
        while len(lo)>=2 and cr(lo[-2],lo[-1],q)<=0: lo.pop()
        lo.append(q)
    for q in reversed(P):
        while len(up)>=2 and cr(up[-2],up[-1],q)<=0: up.pop()
        up.append(q)
    return lo[:-1]+up[:-1]
def convex_pieces(solid,hitm,gmap,gx,gz):
    """점유 칸을 볼록 조각들로 나눈다. 껍질이 실제 점유보다 20% 넘게 크거나 지면 높이차가 1.5 넘으면 반으로 쪼갠다."""
    lab=np.zeros(solid.shape,int);n=0;out=[]
    for j0,i0 in zip(*np.nonzero(solid)):
        if lab[j0,i0]: continue
        n+=1;st=[(j0,i0)];lab[j0,i0]=n;cells_=[]
        while st:
            j,i=st.pop();cells_.append((j,i))
            for dj,di in ((1,0),(-1,0),(0,1),(0,-1)):
                jj,ii=j+dj,i+di
                if 0<=jj<solid.shape[0] and 0<=ii<solid.shape[1] and solid[jj,ii] and not lab[jj,ii]: lab[jj,ii]=n;st.append((jj,ii))
        if not any(hitm[j,i] for j,i in cells_): continue
        stack=[cells_]
        while stack:
            cs=stack.pop()
            hs=[gmap[j,i] for j,i in cs if not np.isnan(gmap[j,i])]
            if not hs: continue
            corners_=[(gx[i]+dx,gz[j]+dz) for j,i in cs for dx in (-RESO/2,RESO/2) for dz in (-RESO/2,RESO/2)]
            H=hull_pts(corners_)
            if len(H)<3: continue
            ha=abs(area2(H))/2;ca=len(cs)*RESO*RESO
            if len(cs)>12 and (ca<0.8*ha or max(hs)-min(hs)>1.5):
                js_=[c[0] for c in cs];is2=[c[1] for c in cs]
                if max(js_)-min(js_)>=max(is2)-min(is2): m=sorted(js_)[len(js_)//2];a=[c for c in cs if c[0]<m];b=[c for c in cs if c[0]>=m]
                else: m=sorted(is2)[len(is2)//2];a=[c for c in cs if c[1]<m];b=[c for c in cs if c[1]>=m]
                if a and b: stack+= [a,b];continue
            out.append((H,float(np.median(hs))))
    return out
for e,name,W in parts:
    ys=W[:,:,1]; ymin=float(ys.min()); ymax=float(ys.max())
    x0,z0=float(W[:,:,0].min())-0.3,float(W[:,:,2].min())-0.3;x1,z1=float(W[:,:,0].max())+0.3,float(W[:,:,2].max())+0.3
    nx,nz=int((x1-x0)/RESO)+1,int((z1-z0)/RESO)+1
    if nx*nz>4e6: continue
    gx=x0+(np.arange(nx)+0.5)*RESO;gz=z0+(np.arange(nz)+0.5)*RESO
    X,Z=np.meshgrid(gx,gz)
    # 칸별 지면 높이: 오브젝트 높이 범위(ymin-1.5 ~ ymax)에 드는 네비 셀 중 가장 높은 층
    gmap=np.full((nz,nx),np.nan)
    for i in G.near(x0,z0,x1,z1):
        p=C[i][0]
        if p is None: continue
        t=np.array(p)
        if t[:,1].max()<ymin-1.5 or t[:,1].min()>ymax: continue
        u,v=bary_h(t,X,Z)
        if u is None: continue
        ins=(u>=-1e-6)&(v>=-1e-6)&(u+v<=1+1e-6)
        h=t[0,1]+u*(t[1,1]-t[0,1])+v*(t[2,1]-t[0,1])
        upd=ins&(np.isnan(gmap)|(h>gmap))&(h>=ymin-1.5)&(h<=ymax)
        gmap[upd]=h[upd]
    valid=~np.isnan(gmap)
    if not valid.any(): continue
    g0=np.where(valid,gmap,-1e9)
    occ=np.zeros((nz,nx),bool)
    for t in W:
        mnx,mxx=t[:,0].min(),t[:,0].max();mnz,mxz=t[:,2].min(),t[:,2].max()
        i0,i1=max(int((mnx-x0)/RESO)-1,0),min(int((mxx-x0)/RESO)+2,nx)
        j0,j1=max(int((mnz-z0)/RESO)-1,0),min(int((mxz-z0)/RESO)+2,nz)
        if i0>=i1 or j0>=j1: continue
        Xs,Zs=X[j0:j1,i0:i1],Z[j0:j1,i0:i1]
        u,v=bary_h(t,Xs,Zs)
        if u is None:   # 수직 삼각형: xz 선분 근처 칸을 높이 범위로 판정
            continue
        tol=0.5*RESO/max(math.hypot(t[1,0]-t[0,0],t[1,2]-t[0,2]),math.hypot(t[2,0]-t[0,0],t[2,2]-t[0,2]),RESO)
        ins=(u>=-tol)&(v>=-tol)&(u+v<=1+tol)
        h=t[0,1]+u*(t[1,1]-t[0,1])+v*(t[2,1]-t[0,1])
        gg=g0[j0:j1,i0:i1]
        occ[j0:j1,i0:i1]|=ins&(h>gg+0.3)&(h<gg+1.8)
    # 수직(xz 면적 0) 삼각형: 변을 따라 찍기
    for t in W:
        if bary_h(t,np.zeros(1),np.zeros(1))[0] is not None: continue
        if t[:,1].max()-t[:,1].min()<1e-4: continue
        for k in range(3):
            pa,pb=t[k],t[(k+1)%3];L=math.hypot(pb[0]-pa[0],pb[2]-pa[2]);n=max(2,int(L/(RESO*0.5))+1)
            for s_ in np.linspace(0,1,n):
                xx,zz=pa[0]+(pb[0]-pa[0])*s_,pa[2]+(pb[2]-pa[2])*s_
                i,j=int((xx-x0)/RESO),int((zz-z0)/RESO)
                if 0<=i<nx and 0<=j<nz and valid[j,i]:
                    lo,hi=t[:,1].min(),t[:,1].max()
                    if hi>gmap[j,i]+0.3 and lo<gmap[j,i]+1.8: occ[j,i]=True
    # 둘러싸인 내부 채우기
    outside=np.zeros_like(occ);q=deque()
    for j in range(nz):
        for i in (0,nx-1):
            if not occ[j,i] and not outside[j,i]: outside[j,i]=True;q.append((j,i))
    for i in range(nx):
        for j in (0,nz-1):
            if not occ[j,i] and not outside[j,i]: outside[j,i]=True;q.append((j,i))
    while q:
        j,i=q.popleft()
        for dj,di in ((1,0),(-1,0),(0,1),(0,-1)):
            jj,ii=j+dj,i+di
            if 0<=jj<nz and 0<=ii<nx and not occ[jj,ii] and not outside[jj,ii]: outside[jj,ii]=True;q.append((jj,ii))
    solid=~outside
    er=solid.copy()
    for _ in range(2):
        e2=er.copy();e2[1:,:]&=er[:-1,:];e2[:-1,:]&=er[1:,:];e2[:,1:]&=er[:,:-1];e2[:,:-1]&=er[:,1:];er=e2
    hitm=er&valid
    a_=float(hitm.sum())*RESO*RESO
    if PNG and a_>=MINA:
        from PIL import Image
        img=np.zeros((nz,nx,3),np.uint8);img[valid]=(60,120,60);img[solid]=(120,120,120);img[solid&valid]=(150,150,90);img[hitm]=(230,60,60)
        os.makedirs(PNG,exist_ok=True)
        Image.fromarray(img[::-1]).resize((nx*4,nz*4),0).save(os.path.join(PNG,'%s_%.1f_%.1f.png'%(name.replace('.bin',''),e[0][0],e[0][2])))
    if a_>=MINA and a_>0:
        js,is_=np.nonzero(hitm)
        base=float(np.nanmedian(gmap[hitm]))
        pieces=convex_pieces(solid,hitm,gmap,gx,gz) if FIX else []
        results.append((a_,float(solid.sum())*RESO*RESO,e[0],base,name,(gx[is_].min(),gz[js].min(),gx[is_].max(),gz[js].max()),pieces))
results.sort(key=lambda r:-r[0])
print('침범 면적 %.2f㎡ 이상: %d개'%(MINA,len(results)))
for a_,sa,p,base,name,bb,_ in results:
    print('  %-34s (%7.2f,%7.2f) y%6.2f  침범 %5.2f / 점유 %6.2f m2'%(name,p[0],p[2],base,a_,sa))
if CSV:
    with open(CSV,'w',encoding='utf-8-sig') as f:
        f.write('model,x,y,z,base,intrusion_m2,occupied_m2\n')
        for a_,sa,p,base,name,bb,_ in results: f.write('%s,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f\n'%(name,p[0],p[1],p[2],base,a_,sa))
if FIX:
    log=[];npc=0
    for r in results:
        for H,b in r[6]:
            cut(C,ccw(H),'(%.2f,%.2f)'%(r[2][0],r[2][2]),log,b);npc+=1
    print('잘라낸 조각',npc,'바뀐 셀',sum(l[1] for l in log),'잘라낸 면적 %.2f'%sum(l[2] for l in log))
    exec(fsrc[fsrc.index('# ---------- 3)'):],g)
