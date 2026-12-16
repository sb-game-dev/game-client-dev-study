"""시작점에서 벽/물체에 막힐 때까지 퍼져 나가며 빈 곳을 네비메쉬로 채운다 (벽으로 둘러싸인 통로·마당용).

사용: python fill_flood.py <맵파일> <네비메쉬> <출력파일> --seed x,z --bbox x0,z0,x1,z1
        [--block "x0,z0,x1,z1;..."] [--y 높이] [--margin m] [--walkable 모델명,...] [--maxrect m] [--png 미리보기]
  예) python fill_flood.py NewZeroZone.map ZeroZone_NavMesh.data out.data --seed -111,-228 --bbox -145,-272,-100,-210

- bbox 안을 0.25m 격자로 나눠, 물체 윤곽(바닥 높이 -0.5 ~ +2.0 사이 정점의 xz 볼록 껍질 + margin)을 막힌 칸으로 칠한다.
  margin 기본 0.3 = 캐릭터 반지름. --walkable 로 준 모델은 막지 않는다 (기본: 부서지는 샌드백, 풀/데칼류).
- --block 사각형도 막힌 칸으로 친다 (넘쳐 나가면 안 되는 곳을 직접 막을 때).
- 기존 셀(같은 층) 자리에서는 퍼지지 않는다. 시작점에서 4방향으로 퍼진 칸만 채울 범위가 된다.
- 퍼진 칸을 사각형으로 묶고, 기존 셀과 물체 윤곽을 정확히 빼서 삼각형으로 채운다.
  기존 셀과 맞닿은 곳은 fix_navmesh.py 와 같은 코드로 T자 접점을 나누고 이웃을 연결한다.
- 높이는 --y (없으면 시작점 주변 기존 셀 정점 높이 중앙값). 평평한 땅용이다.
"""
import sys,os,math
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
args=sys.argv[1:]
def opt(name,default,cast=str):
    if name in args:
        i=args.index(name);v=args[i+1];del args[i:i+2];return cast(v)
    return default
Y=opt('--y',None,float);MARGIN=opt('--margin',0.3,float);MAXR=opt('--maxrect',8.0,float)
WALK=opt('--walkable','prop_sandbagwall_break.bin,grass,decal,flower',str).split(',')
SEED=tuple(map(float,opt('--seed',None).split(',')))
BX0,BZ0,BX1,BZ1=map(float,opt('--bbox',None).split(','))
BLOCK=[tuple(map(float,b.split(','))) for b in opt('--block','',str).split(';') if b.strip()]
PNG=opt('--png',None)
MAPA,NAVA,OUTA=args[0],args[1],args[2]
os.environ.pop('NOCUT',None)
fsrc=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
csrc=open(os.path.join(S,'cut_model.py'),encoding='utf-8').read()
sys.argv=[sys.argv[0],MAPA,NAVA,OUTA]
g=globals();g['__file__']=os.path.join(S,'fix_navmesh.py')
exec(fsrc[:fsrc.index('# ---------- 1) containers')],g)
exec(csrc[csrc.index('def model_verts'):csrc.index('groups=[]')],g)
from PIL import Image,ImageDraw

gr=Grid(C)
cand=[i for i in gr.near(BX0,BZ0,BX1,BZ1) if C[i][0] is not None]
if Y is None:
    ys=sorted(q[1] for i in cand for q in C[i][0] if abs(q[0]-SEED[0])<10 and abs(q[2]-SEED[1])<10)
    Y=ys[len(ys)//2] if ys else 0.0
print('기준 높이 y=%.3f'%Y)
same=[i for i in cand if abs(sum(q[1] for q in C[i][0])/3-Y)<1.5]

# 물체 윤곽
obstQ=[];obstN=[];cache={}
for e in E:
    name=e[3].split('/')[-1]
    if any(w and w in name for w in WALK): continue
    if abs(e[0][1]-Y)>3: continue
    if not (BX0-15<=e[0][0]<=BX1+15 and BZ0-15<=e[0][2]<=BZ1+15): continue
    try:
        if e[3] not in cache: cache[e[3]]=model_verts(RES+e[3])
    except Exception: continue
    pts=[]
    for v in cache[e[3]]:
        r=qrot(e[1],(v[0]*e[2][0],v[1]*e[2][1],v[2]*e[2][2]))
        if Y-0.5<=r[1]+e[0][1]<=Y+2.0: pts.append((r[0]+e[0][0],r[2]+e[0][2]))
    if len(pts)<3: continue
    H=hull2(pts)
    if len(H)<3: continue
    obstQ.append(ccw(grow(H,MARGIN)));obstN.append(name)

# 격자: 0 빈칸, 1 막힘, 2 기존 셀
PX=4.0
W=int(math.ceil((BX1-BX0)*PX));Hh=int(math.ceil((BZ1-BZ0)*PX))
mask=Image.new('L',(W,Hh),0);md=ImageDraw.Draw(mask)
G=lambda x,z:((x-BX0)*PX,(BZ1-z)*PX)
for i in same: md.polygon([G(q[0],q[2]) for q in C[i][0]],fill=2)
for Q in obstQ: md.polygon([G(*q) for q in Q],fill=1)
for b in BLOCK: md.rectangle([G(b[0],b[3]),G(b[2],b[1])],fill=1)
M=mask.load()
sx,sz=int((SEED[0]-BX0)*PX),int((BZ1-SEED[1])*PX)
if M[sx,sz]!=0: sys.exit('[중단] 시작점이 막힌 칸/기존 셀 위입니다 (%d)'%M[sx,sz])
reg=set([(sx,sz)]);st=[(sx,sz)]
while st:
    x,z=st.pop()
    for dx,dz in ((1,0),(-1,0),(0,1),(0,-1)):
        a,b=x+dx,z+dz
        if 0<=a<W and 0<=b<Hh and (a,b) not in reg and M[a,b]==0: reg.add((a,b));st.append((a,b))
touch=sum(1 for (x,z) in reg if x in (0,W-1) or z in (0,Hh-1))
print('퍼진 칸 %d개 (%.1f m2), bbox 가장자리에 닿은 칸 %d개'%(len(reg),len(reg)/PX/PX,touch))
# 기존 셀 쪽으로 2칸 넓혀서 맞닿게 (정확한 경계는 아래에서 기존 셀을 빼서 맞춘다)
for _ in range(2):
    add=set()
    for x,z in reg:
        for dx,dz in ((1,0),(-1,0),(0,1),(0,-1)):
            a,b=x+dx,z+dz
            if 0<=a<W and 0<=b<Hh and (a,b) not in reg and M[a,b]==2: add.add((a,b))
    reg|=add
if PNG:
    im=Image.new('RGB',(W,Hh),(25,25,25));pp=im.load()
    for x in range(W):
        for z in range(Hh):
            v=M[x,z];pp[x,z]=(90,90,90) if v==1 else ((60,110,80) if v==2 else (25,25,25))
    for x,z in reg: pp[x,z]=(230,200,60)
    im.save(PNG)
# 사각형으로 묶기
K=int(MAXR*PX);used=set();rects=[]
for z in range(Hh):
    for x in range(W):
        if (x,z) not in reg or (x,z) in used: continue
        x1=x
        while x1+1<W and (x1+1,z) in reg and (x1+1,z) not in used and x1+1-x<K: x1+=1
        z1=z
        while z1+1<Hh and z1+1-z<K and all((k,z1+1) in reg and (k,z1+1) not in used for k in range(x,x1+1)): z1+=1
        for k in range(x,x1+1):
            for j in range(z,z1+1): used.add((k,j))
        wx0,wx1=BX0+x/PX,BX0+(x1+1)/PX;wz1,wz0=BZ1-z/PX,BZ1-(z1+1)/PX
        rects.append(ccw([(wx0,wz0),(wx1,wz0),(wx1,wz1),(wx0,wz1)]))
print('사각형 %d개'%len(rects))
def sub_all(pieces,Q):
    out=[]
    for P in pieces:
        if inter_area(P,Q)<1e-7: out.append(P); continue
        ps,_=subtract(P,Q); out+=[p for p in ps if abs(area2(p))/2>1e-4]
    return out
pieces=rects
for i in same:
    pieces=sub_all(pieces,ccw([(q[0],q[2]) for q in C[i][0]]))
for Q in obstQ:
    pieces=sub_all(pieces,Q)
allv=[q for i in same for q in C[i][0]]
def ynear(x,z):
    if not allv: return Y
    b=min(allv,key=lambda q:(q[0]-x)**2+(q[2]-z)**2)
    return b[1] if abs(b[1]-Y)<1.5 and math.hypot(b[0]-x,b[2]-z)<0.05 else Y
added=0;area=0
for P in pieces:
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
        C.append([[(x,ynear(x,z),z) for x,z in t],[-1,-1,-1]]);added+=1;area+=abs(area2(t))/2
print('채운 삼각형 %d개, 면적 %.2f'%(added,area))
log=[]
exec(fsrc[fsrc.index('# ---------- 3)'):],g)

# 채운 범위(bbox) 안만 정리: 한쪽만 이어진 이웃을 맞추고, 아무 데도 안 이어진 외톨이 셀을 버린다
R2=read_nav(OUT)
inb=lambda i:all(BX0-0.5<=q[0]<=BX1+0.5 and BZ0-0.5<=q[2]<=BZ1+0.5 for q in R2[i][0])
same_pt=lambda u,v:abs(u[0]-v[0])<1e-3 and abs(u[2]-v[2])<1e-3
fixed=cut=0
for i in range(len(R2)):
    if not inb(i): continue
    for k in range(3):
        j=R2[i][1][k]
        if j<0 or i in R2[j][1]: continue
        a,b=R2[i][0][k],R2[i][0][(k+1)%3];m=next((m for m in range(3) if same_pt(R2[j][0][m],b) and same_pt(R2[j][0][(m+1)%3],a)),None)
        if m is not None and R2[j][1][m]==-1: R2[j][1][m]=i;fixed+=1
        else: R2[i][1][k]=-1;cut+=1
lone=[i for i in range(len(R2)) if inb(i) and all(x==-1 for x in R2[i][1])]
if lone:
    ls=set(lone);keep=[i for i in range(len(R2)) if i not in ls];rm={o:n for n,o in enumerate(keep)}
    R2=[[R2[i][0],[rm.get(x,-1) if x!=-1 else -1 for x in R2[i][1]]] for i in keep]
write_nav(OUT,R2)
print('정리: 이웃 맞춤 %d, 끊음 %d, 외톨이 셀 제거 %d -> 최종 %d셀'%(fixed,cut,len(lone),len(R2)))
