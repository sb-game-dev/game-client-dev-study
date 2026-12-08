"""Build the ZeroZone boss (CharacterModel_Duck_Boss_1) model .bin with the player duck's
skeleton and animation set, plus its textures.

Input
  - player duck bin : Resource/Characters/S12_DuckV2_2/S12_DuckV2_2.bin
  - boss raw bin    : ModelConverter_Anim.exe output of CharacterModel_Duck_Boss_1.fbx
Output (Resource/Characters/CharacterModel_Duck_Boss_1/)
  - CharacterModel_Duck_Boss_1.bin
      bones : player duck bones (same names, order, hierarchy) with the boss rest transforms
      meshes: boss body (bone indices remapped to player bones) + axe skinned to "Head"
      anims : player duck clips in the same order (PLAYER_ANIM), scale keys multiplied by
              the boss rest scale so the boss proportions (big chest, small head) survive
  - textures: tinted albedo (+ baked eye emission), smoothness, normal, emission, axe maps

Usage: python make_duck_boss_bin.py <boss_raw.bin>
"""
import math
import os
import shutil
import struct
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from anim_bin import read_bin, write_bin, KEYFRAME_SIZE  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
PLAYER_BIN = os.path.join(ROOT, 'Resource', 'Characters', 'S12_DuckV2_2', 'S12_DuckV2_2.bin')
PLAYER_DIR = os.path.dirname(PLAYER_BIN)
TEX_SRC = os.path.join(ROOT, 'Extract', 'Extract', 'Textures')
OUT_NAME = 'CharacterModel_Duck_Boss_1'
OUT_DIR = os.path.join(ROOT, 'Resource', 'Characters', OUT_NAME)

# Unity material "Duck Boss": _AlphaMaskTint
BOSS_TINT = (1.0, 0.6564005613327026, 0.41981130838394165)
TEX_ALBEDO = 'Duck_Boss_1_AlbedoTint__TFFA76B.png'
TEX_SMOOTH = 'Player_Duck_Tex_Smoothness.png'
TEX_NORMAL = 'Player_Duck_Tex_Normal.png'
TEX_EMISSIVE = 'Duck_Boss_1_Emissive.png'
TEX_AXE = {0: 'T_AxeKnife_C.png', 2: 'T_AxeKnife_MMOR.png', 1: 'T_AxeKnife_N.png'}
TEX_AXE_SRC = {0: 'T_Axe&Knife_C.png', 2: 'T_Axe&Knife_MMOR.png', 1: 'T_Axe&Knife_N.png'}

DIFFUSE, NORMALS, SPECULAR, EMISSIVE = 0, 1, 2, 3
VTX_BLEND_INDEX_OFS = 56  # VERTEX_ANIM: pos,normal,tangent,binormal(4*12)+uv(8) = 56
VTX_BLEND_WEIGHT_OFS = 72


def mat_scale(m):
    """Uniform-ish scale of an assimp row-major 4x4 (basis vectors are the columns)."""
    f = struct.unpack('<16f', m)
    return tuple(math.sqrt(f[c] ** 2 + f[4 + c] ** 2 + f[8 + c] ** 2) for c in range(3))


def build_bin(boss_raw_path):
    P = read_bin(PLAYER_BIN)
    B = read_bin(boss_raw_path)
    pnames = [b['name'] for b in P['bones']]
    bnames = [b['name'] for b in B['bones']]
    bidx = {n: i for i, n in enumerate(bnames)}

    missing = [n for n in pnames if n not in bidx and n != pnames[0]]
    if missing:
        raise SystemExit(f'boss is missing player bones: {missing}')

    # 1) bones: player hierarchy/names, boss rest transforms (root node kept as player's)
    bones = []
    for i, pb in enumerate(P['bones']):
        tr = B['bones'][bidx[pb['name']]]['transform'] if pb['name'] in bidx and i > 0 else pb['transform']
        bones.append({'name': pb['name'], 'parent': pb['parent'], 'transform': tr})

    # per-bone scale ratio boss rest / player rest (used to keep proportions in the anims)
    ratio = {}
    for i, pb in enumerate(P['bones']):
        ps, bs = mat_scale(pb['transform']), mat_scale(bones[i]['transform'])
        r = tuple(b / p if p > 1e-6 else 1.0 for p, b in zip(ps, bs))
        if max(abs(v - 1.0) for v in r) > 1e-3:
            ratio[i] = r

    # 2) meshes
    meshes, mat_remap = [], {}
    body = next(m for m in B['meshes'] if m['bones'])
    axe_mat = None
    for i, mat in enumerate(B['materials']):
        if any(n.startswith('T_Axe') for _, n in mat):
            axe_mat = i
    axe = next((m for m in B['meshes'] if not m['bones'] and m['mat'] == axe_mat), None)

    body = dict(body)
    body['bones'] = [{'index': pnames.index(bnames[b['index']]), 'offset': b['offset']} for b in body['bones']]
    body['mat'] = 0
    meshes.append(body)

    if axe is not None:
        # rigid mesh under node Pfb_Axe (child of Head): skin every vertex to Head with
        # offset = Pfb_Axe local transform, so Head * offset * v == Pfb_Axe global * v
        axe_node = B['bones'][bidx['Pfb_Axe']]
        if bnames[axe_node['parent']] != 'Head':
            raise SystemExit('Pfb_Axe is not a child of Head')
        verts = bytearray(axe['verts'])
        for v in range(axe['num_verts']):
            o = v * axe['stride']
            struct.pack_into('<4I', verts, o + VTX_BLEND_INDEX_OFS, 0, 0, 0, 0)
            struct.pack_into('<4f', verts, o + VTX_BLEND_WEIGHT_OFS, 1.0, 0.0, 0.0, 0.0)
        axe = dict(axe)
        axe['verts'] = bytes(verts)
        axe['bones'] = [{'index': pnames.index('Head'), 'offset': axe_node['transform']}]
        axe['mat'] = 1
        meshes.append(axe)

    materials = [
        [(DIFFUSE, TEX_ALBEDO), (SPECULAR, TEX_SMOOTH), (EMISSIVE, TEX_EMISSIVE), (NORMALS, TEX_NORMAL)],
    ]
    if axe is not None:
        materials.append([(t, n) for t, n in TEX_AXE.items()])

    # 3) anims: player clips, scale keys * boss rest scale ratio
    anims = []
    for a in P['anims']:
        chans = []
        for c in a['channels']:
            keys = c['keys']
            r = ratio.get(c['bone'])
            if r is not None:
                kb = bytearray(keys)
                for k in range(c['num_keys']):
                    s = struct.unpack_from('<3f', kb, k * KEYFRAME_SIZE)
                    struct.pack_into('<3f', kb, k * KEYFRAME_SIZE, s[0] * r[0], s[1] * r[1], s[2] * r[2])
                keys = bytes(kb)
            chans.append({'bone': c['bone'], 'num_keys': c['num_keys'], 'keys': keys})
        anims.append({'name': a['name'], 'duration': a['duration'], 'tps': a['tps'], 'channels': chans})

    out = {'magic': P['magic'], 'version': P['version'], 'type': P['type'],
           'bones': bones, 'meshes': meshes, 'materials': materials, 'anims': anims}
    return out, {pnames[i]: r for i, r in ratio.items()}, axe is not None


def build_textures():
    # albedo: same bake as the player (__TFFB33B): rgb = lerp(rgb, rgb * tint, alpha)
    A = Image.open(os.path.join(TEX_SRC, 'Player_Duck_Tex_AlbedoTint.png')).convert('RGBA')
    E = Image.open(os.path.join(TEX_SRC, 'Material.001_E.png')).convert('L').resize(A.size, Image.BILINEAR)
    src, emi = A.getdata(), E.getdata()
    out = []
    for (r, g, b, a), e in zip(src, emi):
        m = a / 255.0
        c = [r * (1 - m) + r * BOSS_TINT[0] * m,
             g * (1 - m) + g * BOSS_TINT[1] * m,
             b * (1 - m) + b * BOSS_TINT[2] * m]
        # bake the (HDR x21) eye emission as white, since the model shader only samples diffuse
        w = e / 255.0
        out.append(tuple(int(round(v * (1 - w) + 255 * w)) for v in c))
    img = Image.new('RGB', A.size)
    img.putdata(out)
    img.save(os.path.join(OUT_DIR, TEX_ALBEDO))

    shutil.copyfile(os.path.join(PLAYER_DIR, TEX_SMOOTH), os.path.join(OUT_DIR, TEX_SMOOTH))
    shutil.copyfile(os.path.join(PLAYER_DIR, TEX_NORMAL), os.path.join(OUT_DIR, TEX_NORMAL))
    shutil.copyfile(os.path.join(TEX_SRC, 'Material.001_E.png'), os.path.join(OUT_DIR, TEX_EMISSIVE))
    for t, name in TEX_AXE.items():
        shutil.copyfile(os.path.join(TEX_SRC, TEX_AXE_SRC[t]), os.path.join(OUT_DIR, name))


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    os.makedirs(OUT_DIR, exist_ok=True)
    model, ratio, has_axe = build_bin(sys.argv[1])
    out_bin = os.path.join(OUT_DIR, OUT_NAME + '.bin')
    write_bin(model, out_bin)
    build_textures()
    print('wrote', out_bin, os.path.getsize(out_bin), 'bytes')
    print('bones', len(model['bones']), 'meshes', len(model['meshes']), 'anims', len(model['anims']), 'axe', has_axe)
    print('scale ratio kept:', {k: tuple(round(v, 3) for v in r) for k, r in ratio.items()})


if __name__ == '__main__':
    main()
