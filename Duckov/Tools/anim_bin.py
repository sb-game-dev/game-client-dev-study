"""Engine animated-model .bin reader/writer (ModelConverter_Anim format).

Layout (ANIM):
  header : magic[4], u32 version, u32 type
  bones  : u32 count, { u32 len, name, i32 parent, float4x4 transform }
  meshes : u32 count, { u32 matIdx, u32 stride, u32 numVerts, verts,
                        u32 numIndices, u32 indices[], u32 numBones,
                        { i32 boneIdx, float4x4 offset } }
  mats   : u32 count, { u32 numTex, { u32 type, u32 len, name } }
  anims  : u32 count, { u32 len, name, f32 duration, f32 tps, u32 numChannels,
                        { i32 boneIdx, u32 numKeys, KEYFRAME(44 bytes)[] } }
"""
import struct

KEYFRAME_SIZE = 44  # scale3 + rot4 + pos3 + trackPos


class Reader:
    def __init__(self, data):
        self.d, self.p = data, 0

    def take(self, n):
        b = self.d[self.p:self.p + n]
        if len(b) != n:
            raise EOFError(f"need {n} bytes at {self.p}")
        self.p += n
        return b

    def u32(self):
        return struct.unpack('<I', self.take(4))[0]

    def i32(self):
        return struct.unpack('<i', self.take(4))[0]

    def f32(self):
        return struct.unpack('<f', self.take(4))[0]

    def string(self):
        return self.take(self.u32()).decode('latin-1')


def read_bin(path):
    with open(path, 'rb') as f:
        r = Reader(f.read())
    m = {'magic': r.take(4), 'version': r.u32(), 'type': r.u32()}

    m['bones'] = []
    for _ in range(r.u32()):
        name = r.string()
        parent = r.i32()
        m['bones'].append({'name': name, 'parent': parent, 'transform': r.take(64)})

    m['meshes'] = []
    for _ in range(r.u32()):
        mat, stride, nv = r.u32(), r.u32(), r.u32()
        verts = r.take(stride * nv)
        ni = r.u32()
        indices = r.take(4 * ni)
        bones = []
        for _ in range(r.u32()):
            bones.append({'index': r.i32(), 'offset': r.take(64)})
        m['meshes'].append({'mat': mat, 'stride': stride, 'num_verts': nv, 'verts': verts,
                            'num_indices': ni, 'indices': indices, 'bones': bones})

    m['materials'] = []
    for _ in range(r.u32()):
        texs = []
        for _ in range(r.u32()):
            t = r.u32()
            texs.append((t, r.string()))
        m['materials'].append(texs)

    m['anims'] = []
    for _ in range(r.u32()):
        name = r.string()
        dur, tps = r.f32(), r.f32()
        chans = []
        for _ in range(r.u32()):
            bi = r.i32()
            nk = r.u32()
            chans.append({'bone': bi, 'num_keys': nk, 'keys': r.take(nk * KEYFRAME_SIZE)})
        m['anims'].append({'name': name, 'duration': dur, 'tps': tps, 'channels': chans})

    if r.p != len(r.d):
        raise ValueError(f"{path}: {len(r.d) - r.p} trailing bytes")
    return m


def write_bin(m, path):
    out = bytearray()
    w = out.extend
    u32 = lambda v: w(struct.pack('<I', v))
    i32 = lambda v: w(struct.pack('<i', v))
    f32 = lambda v: w(struct.pack('<f', v))

    def string(s):
        b = s.encode('latin-1')
        u32(len(b))
        w(b)

    w(m['magic']); u32(m['version']); u32(m['type'])

    u32(len(m['bones']))
    for b in m['bones']:
        string(b['name']); i32(b['parent']); w(b['transform'])

    u32(len(m['meshes']))
    for me in m['meshes']:
        u32(me['mat']); u32(me['stride']); u32(me['num_verts']); w(me['verts'])
        u32(me['num_indices']); w(me['indices'])
        u32(len(me['bones']))
        for b in me['bones']:
            i32(b['index']); w(b['offset'])

    u32(len(m['materials']))
    for texs in m['materials']:
        u32(len(texs))
        for t, name in texs:
            u32(t); string(name)

    u32(len(m['anims']))
    for a in m['anims']:
        string(a['name']); f32(a['duration']); f32(a['tps'])
        u32(len(a['channels']))
        for c in a['channels']:
            i32(c['bone']); u32(c['num_keys']); w(c['keys'])

    with open(path, 'wb') as f:
        f.write(out)
