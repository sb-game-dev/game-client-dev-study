"""DKMP 맵 파일(.map) 읽기. load(path) -> [(pos, quat, scale, modelpath), ...]"""
import struct,sys,collections
def load(p):
    d=open(p,'rb').read(); assert d[:4]==b'DKMP'; n=struct.unpack_from('<I',d,8)[0]; o=12; E=[]
    for i in range(n):
        pos=struct.unpack_from('<3f',d,o);q=struct.unpack_from('<4f',d,o+12);s=struct.unpack_from('<3f',d,o+28);o+=40
        L=struct.unpack_from('<I',d,o)[0];o+=4;name=d[o:o+2*L].decode('utf-16le');o+=2*L
        E.append((pos,q,s,name))
    return E
