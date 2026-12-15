"""지정한 모델이 놓인 자리를 네비메쉬에서 잘라낸다 (차량처럼 안으로 걸어 들어가지는 오브젝트용).

사용: python cut_model.py <맵파일> <네비메쉬> <출력파일> <모델파일명[,모델파일명...]> [--near x z 반경] [--margin m]
  예) python cut_model.py NewZeroZone.map ZeroZone_NavMesh.data ZeroZone_NavMesh.data vehicle_car_c.bin,vehicle_car_d.bin,vehicle_car_e.bin --near 8.7 -80.2 3

- 같은 위치(0.5 이내)에 놓인 부품들은 한 오브젝트로 묶는다.
- 오브젝트 바닥 높이 ~ +2.0 사이에 있는 모델 정점의 xz 볼록 껍질(+margin, 기본 0.1)을 잘라낸다.
- 오브젝트 높이와 1.5 이상 차이 나는 셀(다른 층)은 건드리지 않는다.
- 잘린 경계 정리와 이웃 재연결은 fix_navmesh.py 와 같은 코드를 쓴다.
"""
import sys,os,math,struct
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
args=sys.argv[1:]
near=None;margin=0.1
if '--near' in args:
    i=args.index('--near');near=tuple(map(float,args[i+1:i+4]));del args[i:i+4]
if '--margin' in args:
    i=args.index('--margin');margin=float(args[i+1]);del args[i:i+2]
MAPA,NAVA,OUTA,MODELS=args[0],args[1],args[2],[m.strip() for m in args[3].split(',')]
src=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
os.environ.pop('NOCUT',None)
sys.argv=[sys.argv[0],MAPA,NAVA,OUTA]
g=globals();g['__file__']=os.path.join(S,'fix_navmesh.py')
exec(src[:src.index('# ---------- 1) containers')],g)

def model_verts(p):
    d=open(p,'rb').read();typ=struct.unpack_from('<I',d,8)[0];o=12;Vs=[]
    if typ!=0:
        nb=struct.unpack_from('<I',d,o)[0];o+=4
        for _ in range(nb):
            L=struct.unpack_from('<I',d,o)[0];o+=4+L+4+64
    nm=struct.unpack_from('<I',d,o)[0];o+=4
    for _ in range(nm):
        mat,stride,nv=struct.unpack_from('<3I',d,o);o+=12
        for v in range(nv): Vs.append(struct.unpack_from('<3f',d,o+v*stride))
        o+=stride*nv;ni=struct.unpack_from('<I',d,o)[0];o+=4+4*ni
        if typ!=0:
            nbn=struct.unpack_from('<I',d,o)[0];o+=4+nbn*68
    return Vs
def qrot(q,v):
    x,y,z,w=q;n=math.sqrt(x*x+y*y+z*z+w*w);x,y,z,w=x/n,y/n,z/n,w/n
    tx=2*(y*v[2]-z*v[1]);ty=2*(z*v[0]-x*v[2]);tz=2*(x*v[1]-y*v[0])
    return (v[0]+w*tx+(y*tz-z*ty),v[1]+w*ty+(z*tx-x*tz),v[2]+w*tz+(x*ty-y*tx))
def hull2(P):
    P=sorted(set(P))
    if len(P)<3: return P
    cr=lambda o,a,b:(a[0]-o[0])*(b[1]-o[1])-(a[1]-o[1])*(b[0]-o[0])
    lo=[];up=[]
    for p in P:
        while len(lo)>=2 and cr(lo[-2],lo[-1],p)<=0: lo.pop()
        lo.append(p)
    for p in reversed(P):
        while len(up)>=2 and cr(up[-2],up[-1],p)<=0: up.pop()
        up.append(p)
    return lo[:-1]+up[:-1]
def grow(H,m):
    cx=sum(p[0] for p in H)/len(H);cz=sum(p[1] for p in H)/len(H);out=[]
    for x,z in H:
        dx,dz=x-cx,z-cz;L=math.hypot(dx,dz) or 1
        out.append((x+dx/L*m,z+dz/L*m))
    return out

groups=[]
for e in E:
    if e[3].split('/')[-1] not in MODELS: continue
    if near and math.hypot(e[0][0]-near[0],e[0][2]-near[1])>near[2]: continue
    for gr in groups:
        if math.hypot(gr[0][0][0]-e[0][0],gr[0][0][2]-e[0][2])<0.5 and abs(gr[0][0][1]-e[0][1])<0.5: gr.append(e);break
    else: groups.append([e])
log=[]
cache={}
for gi,gr in enumerate(groups):
    base=min(e[0][1] for e in gr);pts=[]
    for e in gr:
        if e[3] not in cache: cache[e[3]]=model_verts(RES+e[3])
        for v in cache[e[3]]:
            r=qrot(e[1],(v[0]*e[2][0],v[1]*e[2][1],v[2]*e[2][2]))
            wy=r[1]+e[0][1]
            if base-0.5<=wy<=base+2.0: pts.append((r[0]+e[0][0],r[2]+e[0][2]))
    if len(pts)<3: continue
    Q=grow(hull2(pts),margin)
    n=cut(C,Q,'%s @(%.2f,%.2f)'%('+'.join(sorted({e[3].split('/')[-1] for e in gr})),gr[0][0][0],gr[0][0][2]),log,base)
print('objects',len(groups))
exec(src[src.index('# ---------- 3)'):],g)
