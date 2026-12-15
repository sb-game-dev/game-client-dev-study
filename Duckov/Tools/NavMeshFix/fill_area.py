"""네비메쉬의 빈 곳(구멍)을 사각형 범위 안에서 채운다. 맵 오브젝트의 실제 바닥 윤곽은 피한다.

사용: python fill_area.py <맵파일> <네비메쉬> <출력파일> x0 z0 x1 z1 [--y 높이] [--margin m] [--walkable 모델명,...]
      python fill_area.py <맵파일> <네비메쉬> <출력파일> --poly "x,z;x,z;x,z;..."   (볼록 다각형 범위)
  예) python fill_area.py NewZeroZone.map ZeroZone_NavMesh.data ZeroZone_NavMesh.data 10.5 -81 15 -73.5

- 범위 안에서 기존 셀이 없는 부분만 새 셀로 채운다 (기존 셀과 겹치지 않음).
- 범위와 겹치는 맵 오브젝트마다, 바닥 높이 ~ +2.0 사이 모델 정점의 xz 볼록 껍질(+margin, 기본 0.15)은 채우지 않는다.
- --walkable 로 준 모델(기본: 부서지는 샌드백, 풀/데칼류)은 장애물로 보지 않는다.
  부서지는 샌드백 아래는 원래 셀이 있어야 하고, 런타임에 CSandBag 이 비활성화한다.
- --y 를 안 주면 범위 안 기존 셀 정점들의 높이 중앙값을 쓴다. 이 높이와 1.5 이상 다른 셀(다른 층)은 무시한다.
- 경계 정리와 이웃 재연결은 fix_navmesh.py 와 같은 코드를 쓴다.
"""
import sys,os,math,struct
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
args=sys.argv[1:]
def opt(name,default,cast=str):
    if name in args:
        i=args.index(name);v=args[i+1];del args[i:i+2];return cast(v)
    return default
Y=opt('--y',None,float);MARGIN=opt('--margin',0.15,float)
WALK=opt('--walkable','prop_sandbagwall_break.bin,grass,decal,flower',str).split(',')
POLY=opt('--poly',None)
MAPA,NAVA,OUTA=args[0],args[1],args[2]
if POLY:
    PP=[tuple(map(float,q.split(','))) for q in POLY.split(';')]
    X0,Z0,X1,Z1=min(q[0] for q in PP),min(q[1] for q in PP),max(q[0] for q in PP),max(q[1] for q in PP)
else: X0,Z0,X1,Z1=map(float,args[3:7])
if X0>X1: X0,X1=X1,X0
if Z0>Z1: Z0,Z1=Z1,Z0
os.environ.pop('NOCUT',None)
fsrc=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
csrc=open(os.path.join(S,'cut_model.py'),encoding='utf-8').read()
sys.argv=[sys.argv[0],MAPA,NAVA,OUTA]
g=globals();g['__file__']=os.path.join(S,'fix_navmesh.py')
exec(fsrc[:fsrc.index('# ---------- 1) containers')],g)
exec(csrc[csrc.index('def model_verts'):csrc.index('groups=[]')],g)

F=ccw(PP) if POLY else ccw([(X0,Z0),(X1,Z0),(X1,Z1),(X0,Z1)])
gr=Grid(C)
cand=[i for i in gr.near(X0,Z0,X1,Z1) if C[i][0] is not None]
if Y is None:
    ys=sorted(q[1] for i in cand for q in C[i][0] if X0-1<=q[0]<=X1+1 and Z0-1<=q[2]<=Z1+1)
    Y=ys[len(ys)//2] if ys else 0.0
print('기준 높이 y=%.3f'%Y)
pieces=[F]
def sub_all(pieces,Q):
    out=[]
    for P in pieces:
        if inter_area(P,Q)<1e-7: out.append(P); continue
        ps,_=subtract(P,Q); out+=[p for p in ps if abs(area2(p))/2>1e-4]
    return out
for i in cand:
    p=C[i][0]
    if abs(sum(q[1] for q in p)/3-Y)>=1.5: continue
    pieces=sub_all(pieces,ccw([(q[0],q[2]) for q in p]))
obst=[]
cache={}
for e in E:
    name=e[3].split('/')[-1]
    if any(w and w in name for w in WALK): continue
    if abs(e[0][1]-Y)>3: continue
    if not (X0-15<=e[0][0]<=X1+15 and Z0-15<=e[0][2]<=Z1+15): continue
    try:
        if e[3] not in cache: cache[e[3]]=model_verts(RES+e[3])
    except Exception: continue
    pts=[]
    for v in cache[e[3]]:
        r=qrot(e[1],(v[0]*e[2][0],v[1]*e[2][1],v[2]*e[2][2]))
        wy=r[1]+e[0][1]
        if Y-0.5<=wy<=Y+2.0: pts.append((r[0]+e[0][0],r[2]+e[0][2]))
    if len(pts)<3: continue
    H=hull2(pts)
    if len(H)<3: continue
    Q=ccw(grow(H,MARGIN))
    if inter_area(F,Q)>1e-6: obst.append(name); pieces=sub_all(pieces,Q)
print('피한 오브젝트:',sorted(set(obst)))
allv=[q for i in cand for q in C[i][0]]
def ynear(x,z):
    if not allv: return Y
    b=min(allv,key=lambda q:(q[0]-x)**2+(q[2]-z)**2)
    return b[1] if abs(b[1]-Y)<1.5 else Y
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
# 기존 메쉬와 이어지지 않은(새 셀로만 된) 고립 조각은 버린다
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
