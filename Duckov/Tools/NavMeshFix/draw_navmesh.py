"""수정 전/후 네비메쉬를 나란히 PNG로 그린다 (Pillow 필요). +Z 가 위.
사용: python draw_navmesh.py <맵파일> <원본> <수정본> <출력.png> <중심x> <중심z> <반경>
색: 초록=걸을 수 있음, 분홍=샌드백이 막는 셀, 빨강=경계, 파랑=컨테이너 바닥, 노랑=샌드백 OBB"""
import sys,math
import os
S=os.path.dirname(os.path.abspath(__file__));sys.path.insert(0,S)
from PIL import Image,ImageDraw
src=open(os.path.join(S,'fix_navmesh.py'),encoding='utf-8').read()
g_={'__file__':os.path.join(S,'fix_navmesh.py')};FILES=(sys.argv[2],sys.argv[3]);OUTP=sys.argv[4];px,pz,R=map(float,sys.argv[5:8])
sys.argv=[sys.argv[0],sys.argv[1],sys.argv[2],'x']
exec(src[:src.index('# ---------- 1) containers')],g_)
exec(src[src.index('# ---------- 2)'):src.index('for it in range(')],g_)
W=700;sc=W/(2*R);T=lambda x,z:((x-px+R)*sc,(R-(z-pz))*sc)
ims=[]
for fn in FILES:
    C=g_['read_nav'](g_['_res'](fn));G=g_['Grid'](C);D=g_['deact_set'](C,G)
    im=Image.new('RGB',(W,W),(35,35,35));dr=ImageDraw.Draw(im)
    for i,(p,nb) in enumerate(C):
        if all(abs(q[0]-px)>R+8 or abs(q[2]-pz)>R+8 for q in p): continue
        dr.polygon([T(q[0],q[2]) for q in p],fill=(150,90,90) if i in D else (70,130,70),outline=(100,100,100))
    for i,(p,nb) in enumerate(C):
        if all(abs(q[0]-px)>R+8 or abs(q[2]-pz)>R+8 for q in p): continue
        for k in range(3):
            if nb[k]==-1:
                a,b=p[k],p[(k+1)%3];dr.line([T(a[0],a[2]),T(b[0],b[2])],fill=(255,60,60),width=2)
    for b in g_['CT']: dr.polygon([T(*c) for c in g_['corners'](b)],outline=(80,160,255),width=2)
    for b in g_['SB']: dr.polygon([T(*c) for c in g_['corners'](b)],outline=(255,230,0),width=2)
    dr.text((5,5),('BEFORE' if fn==FILES[0] else 'AFTER')+'  center(%.1f,%.1f) +Z up'%(px,pz),fill=(255,255,255))
    ims.append(im)
out=Image.new('RGB',(2*W+10,W),(0,0,0));out.paste(ims[0],(0,0));out.paste(ims[1],(W+10,0));out.save(OUTP)
