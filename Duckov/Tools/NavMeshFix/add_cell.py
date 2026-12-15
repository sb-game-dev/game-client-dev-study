"""네비메쉬에 삼각형 셀 하나를 추가하고, 꼭짓점이 일치하는 기존 셀의 경계 변(-1)과 이웃으로 연결한다.
사용: python add_cell.py <navmesh.data> x1 z1 x2 z2 x3 z3 [--out 출력파일]
꼭짓점 y는 같은 xz의 기존 정점에서 가져온다(없으면 가장 가까운 정점의 y)."""
import sys,struct,math
def read_nav(p):
    d=open(p,'rb').read();n=struct.unpack_from('<I',d,0)[0];o=4;C=[]
    for i in range(n):
        pts=[list(struct.unpack_from('<3f',d,o+12*k)) for k in range(3)];o+=36
        C.append([pts,list(struct.unpack_from('<3i',d,o))]);o+=12
    return C
def write_nav(p,C):
    with open(p,'wb') as f:
        f.write(struct.pack('<I',len(C)))
        for pts,nb in C:
            for q in pts: f.write(struct.pack('<3f',*q))
            f.write(struct.pack('<3i',*nb))
def main():
    a=sys.argv[1:];out=None
    if '--out' in a: i=a.index('--out');out=a[i+1];del a[i:i+2]
    nav=a[0];xs=list(map(float,a[1:7]));out=out or nav
    C=read_nav(nav)
    allv=[q for p,_ in C for q in p]
    def snap(x,z):
        best=min(allv,key=lambda q:(q[0]-x)**2+(q[2]-z)**2)
        if math.hypot(best[0]-x,best[2]-z)<5e-3: return list(best)
        return [x,best[1],z]
    P=[snap(xs[0],xs[1]),snap(xs[2],xs[3]),snap(xs[4],xs[5])]
    # 기존 셀과 같은 감김 방향(xz 부호 음수)으로 맞춘다
    ar=(P[1][0]-P[0][0])*(P[2][2]-P[0][2])-(P[2][0]-P[0][0])*(P[1][2]-P[0][2])
    if ar>0: P=[P[0],P[2],P[1]]
    new=len(C);nb=[-1,-1,-1]
    def same(u,v): return abs(u[0]-v[0])<5e-3 and abs(u[2]-v[2])<5e-3
    for k in range(3):
        a_,b_=P[k],P[(k+1)%3]
        for j,(p,n) in enumerate(C):
            for m in range(3):
                if n[m]==-1 and same(p[m],b_) and same(p[(m+1)%3],a_):
                    nb[k]=j;C[j][1][m]=new;break
            if nb[k]!=-1: break
    C.append([P,nb])
    write_nav(out,C)
    print('추가 셀',new,'꼭짓점',[(round(q[0],3),round(q[1],3),round(q[2],3)) for q in P],'이웃',nb)
if __name__=='__main__': main()
