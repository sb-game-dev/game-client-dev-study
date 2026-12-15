"""네비메쉬 셀을 최대한 크게 합쳐 셀 개수를 줄인다. 걸을 수 있는 영역(경계)은 그대로 둔다.

사용: python decimate_navmesh.py <맵파일> <네비메쉬> <출력파일> [--tol 0.15] [--shrink-tol 0.2] [--expand-tol 0.08]
  예) python decimate_navmesh.py NewZeroZone.map ZeroZone_NavMesh.data ZeroZone_NavMesh.data

방법:
- 같은 위치 정점을 하나로 묶고, 정점을 하나씩 지운 뒤 그 둘레 다각형을 큰 삼각형으로 다시 채운다.
  · 안쪽 정점: 지운 정점(및 앞서 지운 정점들)의 높이와 새 삼각형 평면의 차가 --tol(기본 0.15m) 이하일 때만.
  · 경계 정점: 지웠을 때 경계가 옮겨지는 거리가 걸을 수 있는 영역이 줄어드는 쪽이면 --shrink-tol(기본 0.2m),
    늘어나는 쪽(구멍 쪽으로 펴짐)이면 --expand-tol(기본 0.08m) 이하일 때만. 늘어나는 곳은 다른 셀과 겹치지 않아야 함.
- 샌드백(부서지는 샌드백) 상자에 닿는 셀의 정점은 건드리지 않고, 새 셀이 샌드백 상자 +0.1m 에 닿으면 취소한다.
  (엔진이 샌드백 상자에 닿는 셀을 통째로 비활성화하므로, 큰 셀이 닿으면 넓은 영역이 막힘)
- 마지막에 모서리 뒤집기로 가는 삼각형을 줄이고, 이웃을 다시 계산한다.
- 정점이 어긋나 이어져 있던 이음매(T자)의 정점은 건드리지 않는다. 끝난 뒤 link_seams.py 를 돌릴 것.
"""
import sys,os,math
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
args=sys.argv[1:]
def opt(name,default,cast=str):
    if name in args:
        i=args.index(name);v=args[i+1];del args[i:i+2];return cast(v)
    return default
TOL=opt('--tol',0.15,float);STOL=opt('--shrink-tol',0.2,float);XTOL=opt('--expand-tol',0.08,float)
MAPA,NAVA,OUTA=args[0],args[1],args[2]
os.environ.pop('NOCUT',None)
fsrc=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
sys.argv=[sys.argv[0],MAPA,NAVA,OUTA]
g=globals();g['__file__']=os.path.join(S,'fix_navmesh.py')
exec(fsrc[:fsrc.index('# ---------- 1) containers')],g)

# ---------- 정점 용접 ----------
P=[];vidx={}
def vid(q):
    k=(round(q[0],3),round(q[2],3))
    for i in vidx.get(k,[]):
        if abs(P[i][1]-q[1])<0.05: return i
    P.append(tuple(q));vidx.setdefault(k,[]).append(len(P)-1);return len(P)-1
T=[];alive=[];wit=[]
seam_v=set()
for p,nb in C:
    if p is None: continue
    ids=[vid(q) for q in p]
    if len(set(ids))<3: continue
    T.append(ids);alive.append(True);wit.append([])
def a2(ids): return area2([(P[i][0],P[i][2]) for i in ids])
for t in T:
    if (a2(t)>0)!=(SIGN>0): t.reverse()
# ---------- T자 이음매 정리: 한쪽만 쓰이는 변 위에 놓인 다른 정점에서 삼각형을 쪼갠다 ----------
def _cnt_edges():
    em={}
    for ti,t in enumerate(T):
        if t is None: continue
        for k in range(3): em.setdefault(((t[k],t[(k+1)%3]) if t[k]<t[(k+1)%3] else (t[(k+1)%3],t[k])),[]).append(ti)
    return em
_grid={}
for i,q in enumerate(P): _grid.setdefault((math.floor(q[0]),math.floor(q[2])),[]).append(i)
def _on_edge(a,b):
    ax,ay,az=P[a];bx,by,bz=P[b];L2=(bx-ax)**2+(bz-az)**2
    if L2<1e-8: return []
    res=[]
    for gx_ in range(math.floor(min(ax,bx))-1,math.floor(max(ax,bx))+1):
        for gz_ in range(math.floor(min(az,bz))-1,math.floor(max(az,bz))+1):
            for i in _grid.get((gx_,gz_),()):
                if i in (a,b): continue
                x,y,z=P[i];t_=((x-ax)*(bx-ax)+(z-az)*(bz-az))/L2
                if t_<=1e-4 or t_>=1-1e-4: continue
                d=abs((bx-ax)*(z-az)-(bz-az)*(x-ax))/math.sqrt(L2)
                if d<2e-3 and abs(ay+(by-ay)*t_-y)<0.1: res.append((t_,i))
    return [i for _,i in sorted(res)]
for _it in range(20):
    em=_cnt_edges();split=0
    for (a,b),ts in em.items():
        if len(ts)!=1: continue
        ti=ts[0];t=T[ti]
        if t is None: continue
        mids=_on_edge(a,b)
        if not mids: continue
        k=[(t[m],t[(m+1)%3]) for m in range(3)].index((a,b)) if (a,b) in [(t[m],t[(m+1)%3]) for m in range(3)] else [(t[m],t[(m+1)%3]) for m in range(3)].index((b,a))
        s_,e_=t[k],t[(k+1)%3];o_=t[(k+2)%3]
        if s_!=a: mids=mids[::-1]
        chain=[s_]+mids+[e_]
        T[ti]=None
        for m in range(len(chain)-1):
            nt=[chain[m],chain[m+1],o_]
            if abs(a2(nt))<1e-10: continue
            T.append(nt)
        split+=1
    T=[t for t in T if t is not None]
    if not split: break
print('T자 이음매 정리 후 셀',len(T))
alive=[True]*len(T);wit=[[] for _ in T]
EM={}
def ekey(a,b): return (a,b) if a<b else (b,a)
for ti,t in enumerate(T):
    for k in range(3): EM.setdefault(ekey(t[k],t[(k+1)%3]),set()).add(ti)
VT={}
for ti,t in enumerate(T):
    for v in t: VT.setdefault(v,set()).add(ti)
# 원본 이웃 정보로 이음매(T자) 찾기: 원본에서 이웃이 있던 변인데 지금 한쪽만 쓰이면 잠금
ci=0
for p,nb in C:
    if p is None: continue
    ids=[vid(q) for q in p]
    for k in range(3):
        e=ekey(ids[k],ids[(k+1)%3])
        if nb[k]!=-1 and len(EM.get(e,()))==1: seam_v|={ids[k],ids[(k+1)%3]}
for e,ts in EM.items():
    if len(ts)>2: seam_v|=set(e)
# ---------- 샌드백 ----------
def grown(b,m): return dict(b,h=(b['h'][0]+m,b['h'][1]+m))
def sat2(b,tri):
    Pc=corners(b);Tq=tri;axes=list(b['u'])
    for i in range(3):
        a_,c_=Tq[i],Tq[(i+1)%3];axes.append((-(c_[1]-a_[1]),c_[0]-a_[0]))
    for ax in axes:
        p1=[x*ax[0]+z*ax[1] for x,z in Pc];p2=[x*ax[0]+z*ax[1] for x,z in Tq]
        if max(p1)<min(p2) or max(p2)<min(p1): return False
    return True
SB1=[grown(b,0.05) for b in SB];SB03=[grown(b,0.1) for b in SB]
lock=set(seam_v)
def inside_sb(bi,tri2):
    return all(in_obb(SB[bi],x,z,0.05) for x,z in tri2)
# 샌드백 상자에 걸쳐 있는(일부만 안쪽인) 셀은 런타임에 비활성화되는 범위를 정하므로 그대로 둔다
for ti,t in enumerate(T):
    tri=[(P[i][0],P[i][2]) for i in t]
    for bi,b in enumerate(SB1):
        if abs(P[t[0]][1]-b['base'])<3 and sat2(b,tri) and not inside_sb(bi,tri): lock|=set(t);break
def hits_sb(tri2,y):
    # 새 셀은 샌드백 상자 안에 완전히 들어가거나(어차피 비활성), 상자 +0.1m 에 닿지 않아야 한다
    for bi,b in enumerate(SB03):
        if abs(y-b['base'])<3 and sat2(b,tri2) and not inside_sb(bi,tri2): return True
    return False
print('정점 %d, 셀 %d, 잠근 정점 %d (이음매 %d)'%(len(P),len(T),len(lock),len(seam_v)))
# ---------- 기하 ----------
def xz(i): return (P[i][0],P[i][2])
def in_tri_pt(t,x,z,eps=1e-9):
    (ax,az),(bx,bz),(cx,cz)=[xz(i) for i in t]
    d1=(x-ax)*(bz-az)-(bx-ax)*(z-az);d2=(x-bx)*(cz-bz)-(cx-bx)*(z-bz);d3=(x-cx)*(az-cz)-(ax-cx)*(z-cz)
    return (d1>=-eps and d2>=-eps and d3>=-eps) or (d1<=eps and d2<=eps and d3<=eps)
def plane_h(t,x,z):
    (ax,ay,az),(bx,by,bz),(cx,cy,cz)=[P[i] for i in t]
    det=(bx-ax)*(cz-az)-(cx-ax)*(bz-az)
    if abs(det)<1e-12: return None
    u=((x-ax)*(cz-az)-(cx-ax)*(z-az))/det;v=((bx-ax)*(z-az)-(x-ax)*(bz-az))/det
    return ay+u*(by-ay)+v*(cy-ay)
def min_angle(t):
    pts=[xz(i) for i in t];best=180
    for k in range(3):
        a,b,c=pts[k-1],pts[k],pts[(k+1)%3]
        v1=(a[0]-b[0],a[1]-b[1]);v2=(c[0]-b[0],c[1]-b[1])
        l=math.hypot(*v1)*math.hypot(*v2)
        if l<1e-12: return 0
        best=min(best,math.degrees(math.acos(max(-1,min(1,(v1[0]*v2[0]+v1[1]*v2[1])/l)))))
    return best
def good_sign(t):
    s=a2(t);return abs(s)>1e-8 and (s>0)==(SIGN>0)
def ear_clip(poly):
    poly=list(poly);out=[]
    while len(poly)>3:
        best=None
        n=len(poly)
        for k in range(n):
            a,b,c=poly[k-1],poly[k],poly[(k+1)%n]
            t=[a,b,c]
            if not good_sign(t): continue
            ok=True
            for q in poly:
                if q in (a,b,c): continue
                if in_tri_pt(t,*xz(q),eps=-1e-9) and not (xz(q) in (xz(a),xz(b),xz(c))): ok=False;break
            if not ok: continue
            sc=min_angle(t)
            if best is None or sc>best[0]: best=(sc,k)
        if best is None: return None
        k=best[1];out.append([poly[k-1],poly[k],poly[(k+1)%len(poly)]]);poly.pop(k)
    if not good_sign(poly): return None
    out.append(poly);return out
def check_new(newt,W):
    # 높이 오차, 샌드백
    for t in newt:
        tri2=[xz(i) for i in t]
        if hits_sb(tri2,P[t[0]][1]): return None
    assign=[[] for _ in newt]
    for w in W:
        found=False
        for n,t in enumerate(newt):
            if in_tri_pt(t,w[0],w[2],1e-7):
                h=plane_h(t,w[0],w[2])
                if h is None or abs(h-w[1])>TOL: return None
                assign[n].append(w);found=True;break
        if not found: pass   # 경계를 일직선으로 펴면서 밖으로 나간 점: 버림
    return assign
SH={}
def _cells_of(t):
    xs=[P[i][0] for i in t];zs=[P[i][2] for i in t]
    return [(gx_,gz_) for gx_ in range(math.floor(min(xs)/2),math.floor(max(xs)/2)+1) for gz_ in range(math.floor(min(zs)/2),math.floor(max(zs)/2)+1)]
def sh_add(ti):
    for c in _cells_of(T[ti]): SH.setdefault(c,set()).add(ti)
def sh_del(ti):
    for c in _cells_of(T[ti]): SH.get(c,set()).discard(ti)
def overlaps_other(tri,excl):
    A=[xz(i) for i in tri];y=sum(P[i][1] for i in tri)/3
    if abs(area2(A))<1e-10: return False
    Ac=ccw(A);cand=set()
    for c in _cells_of(tri): cand|=SH.get(c,set())
    for ti in cand:
        if ti in excl or not alive[ti]: continue
        if abs(P[T[ti][0]][1]-y)>1.5: continue
        if inter_area(ccw([xz(i) for i in T[ti]]),Ac)>1e-6: return True
    return False
def replace(old,newt,assign):
    for ti in old:
        alive[ti]=False
        t=T[ti]
        for k in range(3):
            e=ekey(t[k],t[(k+1)%3]);EM[e].discard(ti)
            if not EM[e]: del EM[e]
        for v in t: VT[v].discard(ti)
        sh_del(ti)
    for t,wl in zip(newt,assign):
        ti=len(T);T.append(t);alive.append(True);wit.append(wl);sh_add(ti)
        for k in range(3): EM.setdefault(ekey(t[k],t[(k+1)%3]),set()).add(ti)
        for v in t: VT.setdefault(v,set()).add(ti)
def try_remove(v):
    if v in lock: return False
    star=[ti for ti in VT.get(v,()) if alive[ti]]
    if len(star)<1: return False
    # 둘레 방향 변 (v 반대편 변, 삼각형 감김 순서)
    nxt={};
    for ti in star:
        t=T[ti];k=t.index(v);a,b=t[(k+1)%3],t[(k+2)%3]
        if a in nxt: return False
        nxt[a]=b
    # v 에 붙은 경계 변 찾기
    nbrs=set(nxt)|set(nxt.values())
    open_=[u for u in nbrs if len(EM.get(ekey(v,u),()))==1]
    if not open_:
        # 안쪽 정점: 닫힌 고리
        start=next(iter(nxt));poly=[start];cur=nxt[start]
        while cur!=start:
            if cur in poly or cur not in nxt: return False
            poly.append(cur);cur=nxt[cur]
        if len(poly)!=len(star): return False
        W=[P[v]]+[w for ti in star for w in wit[ti]]
        newt=ear_clip(poly)
    else:
        if len(open_)!=2: return False
        # 열린 사슬: 시작점은 nxt 의 값으로 안 나오는 점
        vals=set(nxt.values());starts=[u for u in nxt if u not in vals]
        if len(starts)!=1: return False
        start=starts[0];poly=[start];cur=nxt[start]
        while cur in nxt:
            if cur in poly: return False
            poly.append(cur);cur=nxt[cur]
        poly.append(cur)
        if len(poly)!=len(star)+1 or set(open_)!={poly[0],poly[-1]}: return False
        u,w=poly[0],poly[-1]
        ux,uz=xz(u);wx,wz=xz(w);vx,vz=xz(v);L=math.hypot(wx-ux,wz-uz)
        if L<1e-6: return False
        def sd(x,z): return ((wx-ux)*(z-uz)-(wz-uz)*(x-ux))/L
        tt=((vx-ux)*(wx-ux)+(vz-uz)*(wz-uz))/L/L
        if tt<=0 or tt>=1: return False
        # 별 안쪽(셀들이 있는 쪽) 부호: 별 삼각형 무게중심들
        inner=sum(sd(sum(xz(i)[0] for i in T[ti])/3,sum(xz(i)[1] for i in T[ti])/3) for ti in star)
        sgn_in=1 if inner>0 else -1
        def dev_ok(x,z):
            d=sd(x,z)*sgn_in        # +: 점이 새 선보다 셀 쪽 -> 지우면 영역이 줄어듦(shrink)
            return (d<=STOL) if d>=0 else (-d<=XTOL)
        if not dev_ok(vx,vz): return False
        if abs(P[u][1]+(P[w][1]-P[u][1])*tt-P[v][1])>TOL: return False
        W=[w_ for ti in star for w_ in wit[ti]]
        for w_ in W:
            if len(w_)==4 and not dev_ok(w_[0],w_[2]): return False
        # 펴지는(늘어나는) 경우: 새로 덮는 삼각형이 다른 셀과 겹치면 안 됨
        if sd(vx,vz)*sgn_in<0:
            tri_new=[u,v,w]
            if overlaps_other(tri_new,set(star)): return False
        W=[(P[v][0],P[v][1],P[v][2],'b')]+W
        if len(poly)==2: return False
        newt=ear_clip(poly)
    if newt is None: return False
    pe={ekey(poly[k],poly[(k+1)%len(poly)]) for k in range(len(poly))}
    for t in newt:
        for k in range(3):
            e=ekey(t[k],t[(k+1)%3])
            if e in pe: continue
            if any(alive[x] and x not in star for x in EM.get(e,())): return False
    assign=check_new(newt,[w if len(w)==3 else w for w in W])
    if assign is None: return False
    replace(star,newt,assign);return True
for ti in range(len(T)):
    if alive[ti]: sh_add(ti)
# ---------- 반복 ----------
for it in range(30):
    rem=0
    order=sorted(VT.keys(),key=lambda v:len(VT[v]))
    for v in order:
        if v in lock or not VT.get(v): continue
        if try_remove(v): rem+=1
    na=sum(alive)
    print('%d회차: 정점 %d개 지움, 셀 %d'%(it,rem,na))
    if rem==0: break
_vs=set(v for ti in range(len(T)) if alive[ti] for v in T[ti]);_b=set()
for e,ts in EM.items():
    if len([x for x in ts if alive[x]])==1: _b|=set(e)
print('남은 정점 %d: 경계 %d (잠금 %d), 안쪽 %d (잠금 %d)'%(len(_vs),len(_vs&_b),len(_vs&_b&lock),len(_vs-_b),len((_vs-_b)&lock)))
# ---------- 모서리 뒤집기 ----------
for it in range(10):
    fl=0
    for e in list(EM.keys()):
        ts=[t for t in EM.get(e,()) if alive[t]]
        if len(ts)!=2: continue
        a,b=e
        if a in seam_v and b in seam_v: continue
        t1,t2=T[ts[0]],T[ts[1]]
        c=[x for x in t1 if x not in e][0];d=[x for x in t2 if x not in e][0]
        if c==d or ekey(c,d) in EM: continue
        n1=[a,b,c];n2=[b,a,d]
        n1=n1 if good_sign(n1) else n1[::-1];n2=n2 if good_sign(n2) else n2[::-1]
        m1=[c,d,a];m2=[d,c,b]
        if not good_sign(m1): m1=m1[::-1]
        if not good_sign(m2): m2=m2[::-1]
        if not (good_sign(m1) and good_sign(m2)): continue
        # 볼록 사각형인지: 새 두 삼각형 면적 합 = 기존 합
        if abs(abs(a2(m1))+abs(a2(m2))-abs(a2(t1))-abs(a2(t2)))>1e-6: continue
        if min(min_angle(m1),min_angle(m2))<=min(min_angle(t1),min_angle(t2))+1: continue
        W=wit[ts[0]]+wit[ts[1]]
        assign=check_new([m1,m2],W)
        if assign is None: continue
        replace(ts,[m1,m2],assign);fl+=1
    print('뒤집기 %d회차: %d개'%(it,fl))
    if fl==0: break
# ---------- 출력 ----------
live=[ti for ti in range(len(T)) if alive[ti]];ren={ti:n for n,ti in enumerate(live)}
out=[]
for ti in live:
    t=T[ti];nb=[]
    for k in range(3):
        o=[x for x in EM.get(ekey(t[k],t[(k+1)%3]),()) if alive[x] and x!=ti]
        nb.append(ren[o[0]] if len(o)==1 else -1)
    out.append([[P[i] for i in t],nb])
write_nav(OUT,out)
print('셀 %d -> %d'%(len(C),len(out)))
