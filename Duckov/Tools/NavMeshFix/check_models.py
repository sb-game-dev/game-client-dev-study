"""모델 이름 패턴으로 오브젝트를 모아, 실제 바닥 윤곽 안에 걸을 수 있는 네비 셀이 있는지 검사한다(옵션으로 잘라냄).

사용: python check_models.py <맵파일> <네비메쉬> <패턴[,패턴...]> [--fix 출력파일] [--min-area a] [--margin m]
  예) python check_models.py NewZeroZone.map ZeroZone_NavMesh.data vehicle_,container
      python check_models.py NewZeroZone.map ZeroZone_NavMesh.data vehicle_,container --fix ZeroZone_NavMesh.data

- 패턴은 모델 파일명에 포함되는 문자열이다.
- 패턴에 맞는 부품 중 xz 범위가 0.3 이내로 붙어 있는 것들은 한 오브젝트로 묶는다
  (컨테이너 벽/천장/바닥, 차량 부품, 쌓인 컨테이너 등).
- 묶음의 가장 낮은 정점 높이를 base 로 하고, 부품마다 base+2.5 아래 정점의 xz 볼록 껍질을 바닥 윤곽으로 본다
  (부품별로 따로 잡으므로 나란히 놓인 컨테이너/차량 사이 통로는 막지 않는다).
  바닥이 base+2.5 보다 높은 부품(쌓인 컨테이너 등) 밑은 지나갈 수 있는 것으로 본다.
  바닥에 눕혀진 납작한 부품(높이 0.4 미만)은 위로 걸어갈 수 있는 것으로 보고 제외한다.
- base 와 1.5 이상 높이가 다른 셀(다른 층)은 무시한다.
- 윤곽 안에 들어간 셀 면적이 --min-area(기본 0.05) 이상이면 보고하고, --fix 면 윤곽+margin(기본 0.1)을 잘라낸다.
"""
import sys,os,math
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
args=sys.argv[1:]
def opt(name,default,cast=str):
    if name in args:
        i=args.index(name);v=args[i+1];del args[i:i+2];return cast(v)
    return default
FIX=opt('--fix',None);MINA=opt('--min-area',0.05,float);MARGIN=opt('--margin',0.1,float)
MAPA,NAVA,PATS=args[0],args[1],[p for p in args[2].split(',') if p]
os.environ.pop('NOCUT',None)
fsrc=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
csrc=open(os.path.join(S,'cut_model.py'),encoding='utf-8').read()
sys.argv=[sys.argv[0],MAPA,NAVA,FIX or 'unused']
g=globals();g['__file__']=os.path.join(S,'fix_navmesh.py')
exec(fsrc[:fsrc.index('# ---------- 1) containers')],g)
exec(csrc[csrc.index('def model_verts'):csrc.index('groups=[]')],g)

parts=[];cache={}
for e in E:
    name=e[3].split('/')[-1]
    if not any(p in name for p in PATS): continue
    try:
        if e[3] not in cache: cache[e[3]]=model_verts(RES+e[3])
    except Exception as ex:
        print('모델 읽기 실패',e[3],ex);continue
    W=[]
    for v in cache[e[3]]:
        r=qrot(e[1],(v[0]*e[2][0],v[1]*e[2][1],v[2]*e[2][2]))
        W.append((r[0]+e[0][0],r[1]+e[0][1],r[2]+e[0][2]))
    xs=[w[0] for w in W];ys=[w[1] for w in W];zs=[w[2] for w in W]
    parts.append(dict(e=e,name=name,W=W,box=(min(xs),min(zs),max(xs),max(zs)),y=(min(ys),max(ys))))
# 묶기 (xz 박스 0.3 이내 + 높이 범위가 겹치거나 맞닿음)
par=list(range(len(parts)))
def find(x):
    while par[x]!=x: par[x]=par[par[x]];x=par[x]
    return x
for i in range(len(parts)):
    a=parts[i]
    for j in range(i+1,len(parts)):
        b=parts[j]
        if a['box'][0]-0.3>b['box'][2] or b['box'][0]-0.3>a['box'][2] or a['box'][1]-0.3>b['box'][3] or b['box'][1]-0.3>a['box'][3]: continue
        if a['y'][0]-0.5>b['y'][1] or b['y'][0]-0.5>a['y'][1]: continue
        par[find(i)]=find(j)
groups={}
for i in range(len(parts)): groups.setdefault(find(i),[]).append(parts[i])
G=Grid(C)
report=[];cuts=[]
for gl in groups.values():
    base=min(p['y'][0] for p in gl)
    hulls=[]
    for p in gl:
        if p['y'][0]>base+2.5: continue      # 쌓인 컨테이너/돌출부: 밑으로 지나갈 수 있음
        if p['y'][1]-p['y'][0]<0.4 and p['y'][0]<base+0.5: continue   # 바닥에 눕힌 판: 위로 걸어갈 수 있음
        H=hull2([(w[0],w[2]) for w in p['W'] if w[1]<=base+2.5])
        if len(H)>=3: hulls.append(ccw(H))
    if not hulls: continue
    area=0
    for H in hulls:
        xs=[h[0] for h in H];zs=[h[1] for h in H]
        for i in G.near(min(xs),min(zs),max(xs),max(zs)):
            p=C[i][0]
            if p is None: continue
            P=ccw([(q[0],q[2]) for q in p]);ia=inter_area(P,H)
            if ia<1e-6: continue
            r=P
            for k in range(len(H)): r=clip_half(r,H[k],H[(k+1)%len(H)],True)
            if len(r)<3: continue
            mx=sum(v[0] for v in r)/len(r);mz=sum(v[1] for v in r)/len(r)
            if abs(plane_y(p)(mx,mz)-base)>=1.5: continue
            area+=ia
    allp=[h for H in hulls for h in H]
    cx=sum(h[0] for h in allp)/len(allp);cz=sum(h[1] for h in allp)/len(allp)
    names=sorted({p['name'] for p in gl})
    if area>=MINA:
        report.append((area,sum(abs(area2(H))/2 for H in hulls),cx,cz,base,names,len(gl)))
        cuts.append((hulls,base,names,cx,cz))
print('오브젝트 %d개(부품 %d개) 검사'%(len(groups),len(parts)))
print('윤곽 안에 걸을 수 있는 셀이 있는 오브젝트: %d개'%len(report))
for area,ha,cx,cz,base,names,n in sorted(report,reverse=True):
    short=','.join(n.replace('.bin','') for n in names)
    print('  (%7.2f,%7.2f) y%6.2f  침범 약%5.2f / 부품윤곽합 %5.2f m2  부품%2d  %s'%(cx,cz,base,area,ha,n,short[:90]))
if FIX:
    log=[]
    for hulls,base,names,cx,cz in cuts:
        for H in hulls: cut(C,grow(H,MARGIN),'(%.2f,%.2f)'%(cx,cz),log,base)
    exec(fsrc[fsrc.index('# ---------- 3)'):],g)
