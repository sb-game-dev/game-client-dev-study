"""DKMD 모델(.bin)의 정점으로 로컬 AABB 계산 (엔진 CModel::m_tLocalBox 와 같은 값). aabb(path) -> (type, min, max)"""
import struct,sys
def aabb(p):
    d=open(p,'rb').read(); assert d[:4]==b'DKMD',d[:4]
    ver,typ=struct.unpack_from('<2I',d,4); o=12
    anim = typ!=0
    if anim:
        nb=struct.unpack_from('<I',d,o)[0];o+=4
        for i in range(nb):
            L=struct.unpack_from('<I',d,o)[0];o+=4+L+4+64
    nm=struct.unpack_from('<I',d,o)[0];o+=4
    mn=[1e9]*3;mx=[-1e9]*3
    for m in range(nm):
        mat,stride,nv=struct.unpack_from('<3I',d,o);o+=12
        for v in range(nv):
            p=struct.unpack_from('<3f',d,o+v*stride)
            for k in range(3): mn[k]=min(mn[k],p[k]);mx[k]=max(mx[k],p[k])
        o+=stride*nv
        ni=struct.unpack_from('<I',d,o)[0];o+=4+4*ni
        if anim:
            nbn=struct.unpack_from('<I',d,o)[0];o+=4+nbn*68
    return typ,mn,mx
