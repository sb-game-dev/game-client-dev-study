"""샌드백 틈 / 컨테이너 내부 네비메쉬 자동 수정 도구.

사용: python fix_navmesh.py <맵파일> <네비메쉬> <출력파일>
  예) python fix_navmesh.py NewZeroZone.map ZeroZone_NavMesh.data ZeroZone_NavMesh.data
  경로가 상대경로이고 현재 폴더에 없으면 Resource/SceneData 기준으로 찾는다.

하는 일
 1) floor_containerground 의 바닥 사각형(OBB) 영역을 같은 높이의 셀에서 잘라낸다 -> 컨테이너 안으로 못 들어감
 2) prop_sandbagwall_break(CSandBag) 의 OBB 끝(1.5 이하)과 긴 옆면(0.6 이하)에 남는 걸을 수 있는 틈을 잘라낸다.
    샌드백이 런타임에 비활성화하는 셀(CNavigation::Get_CollisionCellIndices 와 같은 판정)은 막힌 것으로 본다.
 3) 잘린 경계의 T자 접점을 나누고, 손대지 않은 셀의 이웃은 유지한 채 새 셀의 이웃을 다시 연결한다.
틈이 남지 않을 때까지 두 번 정도 돌리면 된다(verify_navmesh.py 로 확인).
"""
import sys,struct,math,json
import os
S=os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0,S)
from mapfile import load; from modelbox import aabb
RES=os.path.normpath(os.path.join(S,'..','..','Resource')).replace('\\','/')+'/'
def _res(p):
    if os.path.exists(p) or os.path.isabs(p): return p
    return os.path.join(RES,'SceneData',p)
MAP,NAV,OUT=_res(sys.argv[1]),_res(sys.argv[2]),sys.argv[3]
EPS=1e-6
# ---------- io ----------
def read_nav(p):
    d=open(p,'rb').read();n=struct.unpack_from('<I',d,0)[0];o=4;C=[]
    for i in range(n):
        pts=[struct.unpack_from('<3f',d,o+12*k) for k in range(3)];o+=36
        C.append([pts,list(struct.unpack_from('<3i',d,o))]);o+=12
    return C
def write_nav(p,C):
    with open(p,'wb') as f:
        f.write(struct.pack('<I',len(C)))
        for pts,nb in C:
            for q in pts: f.write(struct.pack('<3f',*q))
            f.write(struct.pack('<3i',*nb))
# ---------- geometry ----------
def area2(P): return sum(P[i][0]*P[(i+1)%len(P)][1]-P[(i+1)%len(P)][0]*P[i][1] for i in range(len(P)))
def clip_half(P,a,b,keep_left=True):
    # keep points with cross(b-a,p-a)>=0 (left) or <=0
    def s(p):
        v=(b[0]-a[0])*(p[1]-a[1])-(b[1]-a[1])*(p[0]-a[0]); return v if keep_left else -v
    out=[]
    for i in range(len(P)):
        p,q=P[i],P[(i+1)%len(P)]; sp,sq=s(p),s(q)
        if sp>=0: out.append(p)
        if (sp>=0)!=(sq>=0):
            t=sp/(sp-sq); out.append((p[0]+(q[0]-p[0])*t,p[1]+(q[1]-p[1])*t))
    return out
def subtract(P,Q):  # P convex, Q convex CCW -> list of convex pieces of P\Q
    pieces=[];rest=P
    for i in range(len(Q)):
        a,b=Q[i],Q[(i+1)%len(Q)]
        o=clip_half(rest,a,b,False)
        if len(o)>=3 and abs(area2(o))>1e-5: pieces.append(o)
        rest=clip_half(rest,a,b,True)
        if len(rest)<3 or abs(area2(rest))<1e-9: return pieces, False
    return pieces, True
def inter_area(P,Q):
    r=P
    for i in range(len(Q)):
        r=clip_half(r,Q[i],Q[(i+1)%len(Q)],True)
        if len(r)<3: return 0
    return abs(area2(r))/2
def ccw(Q): return Q if area2(Q)>0 else Q[::-1]
def in_tri2(t,x,z):
    s=[]
    for k in range(3):
        a,b=t[k],t[(k+1)%3]; s.append((x-a[0])*(b[1]-a[1])-(b[0]-a[0])*(z-a[1]))
    return all(v<=1e-9 for v in s) or all(v>=-1e-9 for v in s)
def plane_y(tri3):
    (x1,y1,z1),(x2,y2,z2),(x3,y3,z3)=tri3
    det=(x2-x1)*(z3-z1)-(x3-x1)*(z2-z1)
    def f(x,z):
        if abs(det)<1e-12: return y1
        u=((x-x1)*(z3-z1)-(x3-x1)*(z-z1))/det; v=((x2-x1)*(z-z1)-(x-x1)*(z2-z1))/det
        return y1+u*(y2-y1)+v*(y3-y1)
    return f
# ---------- objects ----------
def rot(x,z,a): c,s=math.cos(a),math.sin(a); return (x*c+z*s,-x*s+z*c)
def yaw(q): return 2*math.atan2(q[1],q[3])
def obb(e,mn,mx,center_xz=True):
    a=yaw(e[1]);sx,sz=e[2][0],e[2][2]
    cx=(mn[0]+mx[0])/2*sx if center_xz else 0; cz=(mn[2]+mx[2])/2*sz if center_xz else 0
    ox,oz=rot(cx,cz,a)
    return dict(c=(e[0][0]+ox,e[0][2]+oz),u=[rot(1,0,a),rot(0,1,a)],h=[(mx[0]-mn[0])/2*sx,(mx[2]-mn[2])/2*sz],pos=e[0])
def corners(b,mx=0,mz=0):
    (cx,cz),(ux,uz),(hx,hz)=b['c'],b['u'],b['h']; hx+=mx;hz+=mz
    return ccw([(cx+sx*hx*ux[0]+sz*hz*uz[0], cz+sx*hx*ux[1]+sz*hz*uz[1]) for sx,sz in [(1,1),(-1,1),(-1,-1),(1,-1)]])
def in_obb(b,x,z,m=0):
    dx,dz=x-b['c'][0],z-b['c'][1]
    return abs(dx*b['u'][0][0]+dz*b['u'][0][1])<=b['h'][0]+m and abs(dx*b['u'][1][0]+dz*b['u'][1][1])<=b['h'][1]+m
E=load(MAP)
import os
NOCUT=os.environ.get('NOCUT')
sb_mn,sb_mx=aabb(RES+'mapprops/base/main/prop_sandbagwall_break.bin')[1:]
fl_mn,fl_mx=aabb(RES+'mapprops/zerozone/floor_containerground.bin')[1:]
SB=[obb(e,sb_mn,sb_mx,False)|{'base':e[0][1],'top':e[0][1]+sb_mx[1]*e[2][1]} for e in E if e[3].endswith('prop_sandbagwall_break.bin')]
CT=[obb(e,fl_mn,fl_mx)|{'base':e[0][1]+fl_mn[1]*e[2][1]} for e in E if e[3].endswith('floor_containerground.bin')]
if NOCUT: SB=[];CT=[]
# ---------- mesh structure ----------
C=read_nav(NAV)
N_ORIG=len(C)
orig_sign=sum(1 if area2([(q[0],q[2]) for q in p])>0 else -1 for p,_ in C)
SIGN=1 if orig_sign>0 else -1
print('cells',len(C),'winding sign',SIGN,'(majority)')
class Grid:
    def __init__(s,cells): s.c=cells; s.build()
    def build(s):
        s.g={}
        for i,(p,_) in enumerate(s.c):
            if p is None: continue
            xs=[q[0] for q in p];zs=[q[2] for q in p]
            for gx in range(math.floor(min(xs)/4),math.floor(max(xs)/4)+1):
                for gz in range(math.floor(min(zs)/4),math.floor(max(zs)/4)+1): s.g.setdefault((gx,gz),[]).append(i)
    def near(s,x0,z0,x1,z1):
        r=set()
        for gx in range(math.floor(x0/4),math.floor(x1/4)+1):
            for gz in range(math.floor(z0/4),math.floor(z1/4)+1): r|=set(s.g.get((gx,gz),[]))
        return r
    def at(s,x,z,y=None,tol=1.5):
        best=-1;bd=1e9
        for i in s.g.get((math.floor(x/4),math.floor(z/4)),[]):
            p=s.c[i][0]
            if p is not None and in_tri2([(q[0],q[2]) for q in p],x,z):
                if y is None: return i
                dy=abs(plane_y(p)(x,z)-y)
                if dy<tol and dy<bd: best=i;bd=dy
        return best
def cut(cells,Q,tag,log,base=None):
    Q=ccw(Q); g=Grid(cells)
    xs=[q[0] for q in Q];zs=[q[1] for q in Q]; new=[];changed=0;removed_area=0
    for i in sorted(g.near(min(xs),min(zs),max(xs),max(zs))):
        p=cells[i][0]
        if p is None: continue
        P=ccw([(q[0],q[2]) for q in p])
        ia=inter_area(P,Q)
        if ia<1e-5: continue
        fy=plane_y(p)
        if base is not None:
            r=P
            for qi in range(len(Q)): r=clip_half(r,Q[qi],Q[(qi+1)%len(Q)],True)
            if len(r)>=3:
                mx=sum(v[0] for v in r)/len(r); mz=sum(v[1] for v in r)/len(r)
                if abs(fy(mx,mz)-base)>=1.5: continue
        pieces,_=subtract(P,Q)
        cells[i][0]=None; changed+=1; removed_area+=ia
        for pc in pieces:
            # fan-triangulate convex piece (ear clip skipping degenerate)
            poly=list(pc)
            while len(poly)>=3:
                done=False
                for k in range(len(poly)):
                    a,b,c=poly[k-1],poly[k],poly[(k+1)%len(poly)]
                    if abs(area2([a,b,c]))>1e-7:
                        t=[a,b,c]
                        if (area2(t)>0)!=(SIGN>0): t=t[::-1]
                        new.append([[ (x,fy(x,z),z) for x,z in t],[-1,-1,-1]]); poly.pop(k); done=True; break
                if not done: break
    cells.extend(new)
    if changed: log.append((tag,changed,round(removed_area,3)))
    return changed
# ---------- 1) containers ----------
log=[]
for i,b in enumerate(CT): cut(C,corners(b),'container#%d (%.2f,%.2f)'%(i,*b['c']),log,b['base'])
# ---------- 2) sandbag gaps (iterative, runtime-deactivation aware) ----------
GEND,GSIDE,STEP=1.5,0.6,0.05
# 일부러 지나갈 수 있게 남겨 두는 샌드백 끝 틈 (x,z): 이 점을 덮는 틈막이는 만들지 않는다
KEEP_OPEN=[(-107.2,-51.0)]
def _in_quad(Q,x,z):
    s=[(Q[(k+1)%4][0]-Q[k][0])*(z-Q[k][1])-(Q[(k+1)%4][1]-Q[k][1])*(x-Q[k][0]) for k in range(4)]
    return all(v>=0 for v in s) or all(v<=0 for v in s)
def sat(b,tri):
    P=corners(b); T=[(q[0],q[2]) for q in tri]; axes=list(b['u'])
    for i in range(3):
        a_,c_=T[i],T[(i+1)%3]; axes.append((-(c_[1]-a_[1]),c_[0]-a_[0]))
    for ax in axes:
        p1=[x*ax[0]+z*ax[1] for x,z in P]; p2=[x*ax[0]+z*ax[1] for x,z in T]
        if max(p1)<min(p2) or max(p2)<min(p1): return False
    return True
def deact_set(cells,g):
    D=set()
    for b in SB:
        xs=[c[0] for c in corners(b)];zs=[c[1] for c in corners(b)]
        for i in g.near(min(xs),min(zs),max(xs),max(zs)):
            if cells[i][0] is not None and sat(b,cells[i][0]):
                ys=[q[1] for q in cells[i][0]]
                if min(ys)<=b['top']+1 and max(ys)>=b['base']-1: D.add(i)
    return D
def find_closers(cells):
    g=Grid(cells); D=deact_set(cells,g); out=[]
    def blocked(x,z,y):
        i=g.at(x,z,y); return i<0 or i in D
    for si,b in enumerate(SB):
        (cx,cz)=b['c']
        for axis,gmax in ((0,GEND),(1,GSIDE)):
            n=b['u'][axis]; t=b['u'][1-axis]; hn=b['h'][axis]; ht=b['h'][1-axis]
            for sgn in (1,-1):
                K=max(5,int(2*ht/0.2)+1); smp=[]
                for k in range(K):
                    lt=-ht+2*ht*k/(K-1)
                    bx=cx+sgn*hn*n[0]+lt*t[0]; bz=cz+sgn*hn*n[1]+lt*t[1]; d=None
                    for s_ in range(0,int(gmax/STEP)+1):
                        dd=s_*STEP+0.02
                        if blocked(bx+sgn*dd*n[0],bz+sgn*dd*n[1],b['base']): d=dd; break
                    smp.append((lt,d))
                # runs of finite d with at least one d>0.03 ; split when depth spread>0.3
                runs=[];cur=[]
                for lt,d in smp:
                    if d is None:
                        if cur: runs.append(cur); cur=[]
                        continue
                    if cur and (max(x[1] for x in cur+[(lt,d)])-min(x[1] for x in cur+[(lt,d)]))>0.3:
                        runs.append(cur); cur=[cur[-1]]
                    cur.append((lt,d))
                if cur: runs.append(cur)
                for r in runs:
                    if len(r)<2 or max(d for _,d in r)<=0.03: continue
                    l0,l1=r[0][0],r[-1][0]; dep=max(d for _,d in r)+0.1
                    def P(lt,dn): return (cx+sgn*(hn+dn)*n[0]+lt*t[0], cz+sgn*(hn+dn)*n[1]+lt*t[1])
                    l0-=0.04; l1+=0.04
                    Q=[P(l0,-0.02),P(l1,-0.02),P(l1,dep),P(l0,dep)]
                    if any(_in_quad(Q,kx,kz) for kx,kz in KEEP_OPEN): continue
                    out.append((si,axis,sgn,Q))
    return out
for it in range(8):
    cl=find_closers(C)
    print('pass',it,'closers',len(cl), [(c[0],c[1],c[2]) for c in cl] if len(cl)<5 else '')
    if not cl: break
    for si,axis,sgn,Q in cl:
        cut(C,Q,'sandbag#%d %s%+d (%.2f,%.2f)'%(si,'end' if axis==0 else 'side',sgn,SB[si]['pos'][0],SB[si]['pos'][2]),log,SB[si]['base'])
# ---------- 3) weld vertices, resolve T-junctions, relink ----------
N0=N_ORIG
WELD=3e-3
def tri_area_xz(P): return abs(area2([(q[0],q[2]) for q in P]))/2
# collect vertices
V=[];VI={}
def vid_raw(q):
    V.append(q); return len(V)-1
cellsV=[]   # (ids, src)
for i,c in enumerate(C):
    if c[0] is None: continue
    cellsV.append([[vid_raw(q) for q in c[0]],i])
# union-find weld within WELD (prefer old-vertex representative)
par=list(range(len(V)))
def find(x):
    while par[x]!=x: par[x]=par[par[x]]; x=par[x]
    return x
H={}
for i,q in enumerate(V):
    H.setdefault((math.floor(q[0]/WELD),math.floor(q[2]/WELD)),[]).append(i)
isold=[False]*len(V)
for ids,src in cellsV:
    if src<N0:
        for v in ids: isold[v]=True
for (gx,gz),lst in H.items():
    for dx in (-1,0,1):
        for dz in (-1,0,1):
            for j in H.get((gx+dx,gz+dz),[]):
                for i in lst:
                    if i<j and (V[i][0]-V[j][0])**2+(V[i][2]-V[j][2])**2<=WELD*WELD and abs(V[i][1]-V[j][1])<0.3:
                        ri,rj=find(i),find(j)
                        if ri==rj: continue
                        # old vertices with distinct positions must not merge with each other
                        if isold[ri] and isold[rj] and tuple(V[ri])!=tuple(V[rj]): continue
                        if isold[rj] and not isold[ri]: ri,rj=rj,ri
                        par[rj]=ri
for ids,src in cellsV:
    for k in range(3): ids[k]=find(ids[k])
def min_alt(P):
    A=tri_area_xz(P)*2; L=max(math.hypot(P[i][0]-P[(i+1)%3][0],P[i][2]-P[(i+1)%3][2]) for i in range(3))
    return A/L if L>0 else 0
cellsV=[c for c in cellsV if len(set(c[0]))==3 and (c[1]<N0 or min_alt([V[v] for v in c[0]])>WELD)]
reps=sorted({v for c in cellsV for v in c[0]})
newreps=[v for v in reps if not isold[v]]
VG={}
for v in newreps: VG.setdefault((math.floor(V[v][0]),math.floor(V[v][2])),[]).append(v)
VGALL={}
for v in reps: VGALL.setdefault((math.floor(V[v][0]),math.floor(V[v][2])),[]).append(v)
def on_edge(a,b,skip=(),grid=None):
    grid=VG if grid is None else grid
    A,B=V[a],V[b];L2=(B[0]-A[0])**2+(B[2]-A[2])**2
    if L2<1e-10: return []
    L=math.sqrt(L2);res=[]
    x0,x1=sorted((A[0],B[0]));z0,z1=sorted((A[2],B[2]))
    for gx in range(math.floor(x0),math.floor(x1)+1):
        for gz in range(math.floor(z0),math.floor(z1)+1):
            for v in grid.get((gx,gz),[]):
                if v==a or v==b or v in skip: continue
                P=V[v]; t=((P[0]-A[0])*(B[0]-A[0])+(P[2]-A[2])*(B[2]-A[2]))/L2
                if t*L<=WELD*2 or (1-t)*L<=WELD*2: continue
                px,pz=A[0]+t*(B[0]-A[0]),A[2]+t*(B[2]-A[2])
                py=A[1]+t*(B[1]-A[1])
                if (P[0]-px)**2+(P[2]-pz)**2<WELD*WELD and abs(P[1]-py)<0.3: res.append((t,v))
    return [v for t,v in sorted(res)]
def split_ids(poly):
    tris=[]
    poly=list(poly)
    while len(poly)>3:
        best=None
        for k in range(len(poly)):
            a,b,c=poly[k-1],poly[k],poly[(k+1)%len(poly)]
            ar=tri_area_xz([V[a],V[b],V[c]])
            if ar>1e-7 and (best is None or ar>best[0]): best=(ar,k)
        if best is None: return tris
        k=best[1]; tris.append([poly[k-1],poly[k],poly[(k+1)%len(poly)]]); poly.pop(k)
    if tri_area_xz([V[v] for v in poly])>1e-7: tris.append(poly)
    return tris
def orient(ids):
    P=[(V[v][0],V[v][2]) for v in ids]
    return ids if (area2(P)>0)==(SIGN>0) else [ids[0],ids[2],ids[1]]
tj=0
for tpass in range(10):
    splits=0;out=[]
    for ids,src in cellsV:
        poly=[];hit=False;apex=None
        for k in range(3):
            a,b=ids[k],ids[(k+1)%3]; poly.append(a); ex=on_edge(a,b,ids,VGALL if src>=N0 else None)
            if ex:
                hit=True; tj+=len(ex)
                if apex is None: apex=len(poly)+len(ex)//2
                poly+=ex
        if not hit: out.append([ids,src]); continue
        splits+=1
        n_=len(poly)
        for i in range(n_):
            p1,p2=poly[i],poly[(i+1)%n_]
            if i==apex or (i+1)%n_==apex: continue
            t=[poly[apex],p1,p2]
            if tri_area_xz([V[v] for v in t])>1e-9: out.append([orient(t),N0+1 if src<N0 else src])
    cellsV=out
    print('tjunction pass',tpass,'splits',splits)
    if splits==0: break
# final list: untouched old cells keep original neighbors when still valid
OLD=read_nav(NAV)
oldpos={}
final=[]
for ids,src in cellsV:
    final.append([ids,[-1,-1,-1],src])
idx_of_old={src:j for j,(ids,nb,src) in enumerate(final) if 0<=src<N0}
OPEN={}
for j,(ids,nb,src) in enumerate(final):
    for k in range(3):
        if 0<=src<N0:
            o=OLD[src][1][k]
            if o==-1: continue
            if o in idx_of_old: final[j][1][k]=idx_of_old[o]; continue
        OPEN.setdefault((ids[k],ids[(k+1)%3]),[]).append((j,k))
linked=0
for (a_,b_),lst in OPEN.items():
    opp=OPEN.get((b_,a_),[])
    for (j,k) in lst:
        if final[j][1][k]!=-1: continue
        for (x,m) in opp:
            if final[x][1][m]==-1 and x!=j:
                final[j][1][k]=x; final[x][1][m]=j; linked+=1; break
# geometric fallback: link open edges to the cell right across if it has a collinear open edge
FG=Grid([[[V[v] for v in ids],nb] for ids,nb,src in final])
def dline(P,A,B):
    L=math.hypot(B[0]-A[0],B[2]-A[2]) or 1
    return abs((B[0]-A[0])*(P[2]-A[2])-(B[2]-A[2])*(P[0]-A[0]))/L
geo=0;geo1=0
for lst in OPEN.values():
    for (j,k) in lst:
        if final[j][1][k]!=-1: continue
        ids=final[j][0];A,B=V[ids[k]],V[ids[(k+1)%3]]
        mx,mz=(A[0]+B[0])/2,(A[2]+B[2])/2
        cx=sum(V[v][0] for v in ids)/3;cz=sum(V[v][2] for v in ids)/3
        dx,dz=mx-cx,mz-cz;L=math.hypot(dx,dz) or 1
        o=FG.at(mx+dx/L*0.01,mz+dz/L*0.01,(A[1]+B[1])/2,0.3)
        if o<0 or o==j: continue
        oid=final[o][0]
        for m in range(3):
            C1,D1=V[oid[m]],V[oid[(m+1)%3]]
            if dline(A,C1,D1)<WELD*3 and dline(B,C1,D1)<WELD*3:
                final[j][1][k]=o; geo1+=1
                if final[o][1][m]==-1: final[o][1][m]=j; geo+=1
                break
print('geometric links',geo1,'(reciprocal',geo,')')
um=sum(1 for lst in OPEN.values() for (j,k) in lst if final[j][1][k]==-1)
bad=sum(1 for j,(p,nb,src) in enumerate(final) for k in range(3) if nb[k]!=-1 and j not in final[nb[k]][1])  # one-way allowed
print('tj',tj,'linked',linked,'unmatched open',um,'non-reciprocal',bad,'cells',N0,'->',len(final))
def yfix(v): return V[v]
write_nav(OUT,[[[V[v] for v in ids],nb] for ids,nb,src in final])
for l in log: print(*l)
