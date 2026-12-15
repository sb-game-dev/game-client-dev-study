"""수정 전/후 네비메쉬 비교 검사.
사용: python verify_navmesh.py <맵파일> <원본 네비메쉬> <수정 네비메쉬>
출력: 컨테이너 내부에 남은 셀 샘플 수, 샌드백 틈 개수, 연결 컴포넌트, 이웃 연결이 끊긴 경계 수, 고립 조각"""
import sys,struct,math,os
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
src=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
# reuse helpers from fix2 without running main: exec only defs up to '# ---------- 1)'
pre=src[:src.index('# ---------- 1) containers')]
os.environ.pop('NOCUT',None)
FILES=(sys.argv[2],sys.argv[3]); sys.argv=[sys.argv[0],sys.argv[1],sys.argv[2],'x']
g_={'__file__':os.path.join(S,'fix_navmesh.py')}
exec(pre,g_)
mid=src[src.index('# ---------- 2)'):src.index('for it in range(')]
exec(mid,g_)
def comps(C,skip=set()):
    seen=[False]*len(C);sizes=[]
    for s in range(len(C)):
        if seen[s] or s in skip: continue
        st=[s];seen[s]=True;a=0;n=0
        while st:
            i=st.pop();n+=1
            for x in C[i][1]:
                if x!=-1 and not seen[x] and x not in skip: seen[x]=True;st.append(x)
        sizes.append(n)
    return sorted(sizes,reverse=True)
for name in [g_['_res'](f) for f in FILES]:
    C=g_['read_nav'](name); g_['C']=C
    G=g_['Grid'](C); D=g_['deact_set'](C,G)
    # containers
    bad=0
    for b in g_['CT']:
        (cx,cz),(ux,uz),(hx,hz)=b['c'],b['u'],b['h']
        for i in range(13):
            for j in range(13):
                lx=(-1+2*i/12)*(hx-0.05);lz=(-1+2*j/12)*(hz-0.05)
                if G.at(cx+lx*ux[0]+lz*uz[0],cz+lx*ux[1]+lz*uz[1],b['base'])>=0: bad+=1
    cl=g_['find_closers'](C)
    ca=comps(C); cd=comps(C,D)
    print(name.split('/')[-1],'cells',len(C),'container-inside samples',bad,'gaps',len(cl),'| comps(all active) top',ca[:6],'count',len(ca),'| comps(sandbag alive) count',len(cd))
# --- diagnose wrongly unlinked edges in fixed mesh
DIAG="wrong=[]\nfor j,(p,nb) in enumerate(C):\n    for k in range(3):\n        if nb[k]!=-1: continue\n        a,b=p[k],p[(k+1)%3]; mx,mz=(a[0]+b[0])/2,(a[2]+b[2])/2\n        # outward = away from centroid\n        cx=sum(q[0] for q in p)/3;cz=sum(q[2] for q in p)/3\n        dx,dz=mx-cx,mz-cz;L=math.hypot(dx,dz) or 1\n        x,z=mx+dx/L*0.01,mz+dz/L*0.01\n        o=G.at(x,z,(a[1]+b[1])/2,0.3)\n        if o>=0 and o!=j: wrong.append((j,k,o,round(mx,2),round(mz,2),round(math.hypot(a[0]-b[0],a[2]-b[2]),3)))\nprint('border edges with walkable cell right across:',len(wrong))\nfor w in wrong[:25]: print(w)\n"
for FN in FILES:
 C=g_["read_nav"](g_["_res"](FN));G=g_["Grid"](C);g_["C"]=C
 exec(DIAG)
C=g_['read_nav'](g_['_res'](FILES[1]))
seen=[False]*len(C);comps_=[]
for s0 in range(len(C)):
    if seen[s0]: continue
    st=[s0];seen[s0]=True;m=[]
    while st:
        i=st.pop();m.append(i)
        for x in C[i][1]:
            if x!=-1 and not seen[x]: seen[x]=True;st.append(x)
    comps_.append(m)
comps_.sort(key=len,reverse=True)
tot=0
for m in comps_[1:]:
    ar=sum(abs(g_['area2']([(q[0],q[2]) for q in C[i][0]]))/2 for i in m); tot+=ar
    xs=[q[0] for i in m for q in C[i][0]];zs=[q[2] for i in m for q in C[i][0]]
    if ar>0.3: print('island cells %d area %.2f center (%.1f,%.1f)'%(len(m),ar,(min(xs)+max(xs))/2,(min(zs)+max(zs))/2))
print('islands',len(comps_)-1,'total area %.2f'%tot)
