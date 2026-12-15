"""경계(-1)로 남았지만 바로 바깥에 같은 높이의 셀이 있는 변(보이지 않는 벽)을 그 셀로 이어 준다.

사용: python link_seams.py <네비메쉬> <출력파일>
- 변의 1/4, 1/2, 3/4 지점에서 바깥쪽으로 1cm 나간 점을 덮는 셀(높이 차 0.3 안)을 찾아 가장 많이 나온 셀을 이웃으로 넣는다.
- 정점이 어긋난(T자) 이음매도 엔진의 Can_Move 가 이웃을 따라가며 처리한다.
"""
import sys,os,math
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
NAVA,OUTA=sys.argv[1],sys.argv[2]
fsrc=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
import struct
g={'sys':sys,'os':os,'math':math,'struct':struct}
exec(fsrc[fsrc.index('# ---------- io ----------'):fsrc.index('# ---------- objects ----------')],g)
RES=os.path.normpath(os.path.join(S,'..','..','Resource','SceneData'))
if not os.path.exists(NAVA) and not os.path.isabs(NAVA): NAVA=os.path.join(RES,NAVA)
C=g['read_nav'](NAVA)
SIGN=-1 if sum(1 if g['area2']([(q[0],q[2]) for q in p])>0 else -1 for p,_ in C)<0 else 1
class Grid:
    def __init__(s,c):
        s.c=c;s.g={}
        for i,(p,_) in enumerate(c):
            xs=[q[0] for q in p];zs=[q[2] for q in p]
            for gx in range(math.floor(min(xs)/4),math.floor(max(xs)/4)+1):
                for gz in range(math.floor(min(zs)/4),math.floor(max(zs)/4)+1): s.g.setdefault((gx,gz),[]).append(i)
    def at(s,x,z,y,tol):
        best=-1;bd=1e9
        for i in s.g.get((math.floor(x/4),math.floor(z/4)),[]):
            p=s.c[i][0]
            if g['in_tri2']([(q[0],q[2]) for q in p],x,z):
                dy=abs(g['plane_y'](p)(x,z)-y)
                if dy<tol and dy<bd: best=i;bd=dy
        return best
G=Grid(C);n=0
for j,(p,nb) in enumerate(C):
    cx=sum(q[0] for q in p)/3;cz=sum(q[2] for q in p)/3
    for k in range(3):
        if nb[k]!=-1: continue
        a,b=p[k],p[(k+1)%3];ex,ez=b[0]-a[0],b[2]-a[2];L=math.hypot(ex,ez)
        if L<1e-4: continue
        nx,nz=ez/L,-ex/L
        if (a[0]+b[0])/2*nx+(a[2]+b[2])/2*nz < cx*nx+cz*nz: nx,nz=-nx,-nz
        votes={}
        for t in (0.25,0.5,0.75):
            x=a[0]+ex*t+nx*0.01;z=a[2]+ez*t+nz*0.01;y=a[1]+(b[1]-a[1])*t
            o=G.at(x,z,y,0.3)
            if o>=0 and o!=j: votes[o]=votes.get(o,0)+1
        if votes:
            nb=list(nb);nb[k]=max(votes,key=votes.get);C[j][1]=nb;n+=1
print('이어 준 변',n)
g['write_nav'](OUTA,C)
