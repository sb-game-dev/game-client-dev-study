# 맵에 따로 놓인 두 정적 모델(DKMD, 애니메이션 없음)을 하나의 모델로 합친다.
#   기준 모델(문짝 등)의 로컬 공간에 붙일 모델의 정점을 옮겨 넣고, 메시와 재질을 뒤에 붙인다.
#   -> 맵에서 기준 모델 하나만 움직이면 붙은 모델도 같이 움직인다.
#
# 사용 (Duckov/Resource 에서):
#   python ../Tools/ModelMerge/merge_models.py <씬.map> <기준 항목 번호> <붙일 항목 번호> <출력.bin>
#   예) python ../Tools/ModelMerge/merge_models.py SceneData/NewZeroZone.map 515 5572 MapProps/ZeroZone/fence_barbedwire_h_fabric.bin
#
# 상대 위치 = 기준^-1 * 붙일 것 (위치·쿼터니언·스케일, 엔진 Compute_WorldMatrix 와 같은 S*R*T)
# 두 모델의 텍스처는 모델 폴더 기준 상대 경로라서 출력 .bin 도 같은 폴더에 둬야 한다.
# 출력 파일이 이미 있으면 멈춘다 (--force 로 덮어쓰기).
import sys, os, struct, math

FORCE = '--force' in sys.argv
if FORCE: sys.argv.remove('--force')


def read_map(path):
    d = open(path, 'rb').read()
    assert d[:4] == b'DKMP' and struct.unpack_from('<I', d, 4)[0] == 1
    n = struct.unpack_from('<I', d, 8)[0]; p = 12; out = []
    for _ in range(n):
        f = struct.unpack_from('<10f', d, p); p += 40
        L = struct.unpack_from('<I', d, p)[0]; m = d[p + 4:p + 4 + 2 * L].decode('utf-16le'); p += 4 + 2 * L
        out.append((f[0:3], f[3:7], f[7:10], m))
    return out


def read_model(path):
    """-> [(verts(list of 14 floats), indices, material_index)], [materials(list of (type, name bytes))]"""
    d = open(path, 'rb').read()
    assert d[:4] == b'DKMD'
    ver, typ = struct.unpack_from('<2I', d, 4)
    assert typ == 0, f'{path}: 애니메이션 모델은 지원하지 않음'
    p = 12; nm = struct.unpack_from('<I', d, p)[0]; p += 4; meshes = []
    for _ in range(nm):
        mat, stride, nv = struct.unpack_from('<3I', d, p); p += 12
        assert stride == 56, f'{path}: VTXMESH(56바이트)가 아님'
        V = [list(struct.unpack_from('<14f', d, p + i * 56)) for i in range(nv)]; p += 56 * nv
        ni = struct.unpack_from('<I', d, p)[0]; I = list(struct.unpack_from('<%dI' % ni, d, p + 4)); p += 4 + 4 * ni
        meshes.append((V, I, mat))
    nmat = struct.unpack_from('<I', d, p)[0]; p += 4; mats = []
    for _ in range(nmat):
        nt = struct.unpack_from('<I', d, p)[0]; p += 4; tex = []
        for _ in range(nt):
            ty, L = struct.unpack_from('<2I', d, p); p += 8; tex.append((ty, d[p:p + L])); p += L
        mats.append(tex)
    assert p == len(d), f'{path}: 파일 끝이 맞지 않음'
    return ver, meshes, mats


def write_model(path, ver, meshes, mats):
    out = bytearray(b'DKMD' + struct.pack('<3I', ver, 0, len(meshes)))
    for V, I, mat in meshes:
        out += struct.pack('<3I', mat, 56, len(V))
        for v in V: out += struct.pack('<14f', *v)
        out += struct.pack('<I', len(I)) + struct.pack('<%dI' % len(I), *I)
    out += struct.pack('<I', len(mats))
    for tex in mats:
        out += struct.pack('<I', len(tex))
        for ty, name in tex: out += struct.pack('<2I', ty, len(name)) + name
    open(path, 'wb').write(out)


def q_rot(q, v):
    x, y, z, w = q; vx, vy, vz = v
    tx, ty, tz = 2 * (y * vz - z * vy), 2 * (z * vx - x * vz), 2 * (x * vy - y * vx)
    return (vx + w * tx + y * tz - z * ty, vy + w * ty + z * tx - x * tz, vz + w * tz + x * ty - y * tx)


def q_norm(q):
    l = math.sqrt(sum(c * c for c in q)); return tuple(c / l for c in q)


def to_base_local(base, part):
    """붙일 모델의 로컬 점/방향 -> 기준 모델 로컬 (월드 = S*R*T 규약)"""
    bp, bq, bs, _ = base; pp, pq, ps, _ = part
    bq = q_norm(bq); pq = q_norm(pq); bqi = (-bq[0], -bq[1], -bq[2], bq[3])

    def point(v):
        w = q_rot(pq, (v[0] * ps[0], v[1] * ps[1], v[2] * ps[2]))
        w = (w[0] + pp[0] - bp[0], w[1] + pp[1] - bp[1], w[2] + pp[2] - bp[2])
        l = q_rot(bqi, w)
        return (l[0] / bs[0], l[1] / bs[1], l[2] / bs[2])

    def direction(v, inverse_scale):  # 법선은 역전치(스케일 역수), 접선/종법선은 스케일 그대로
        if inverse_scale:
            a = (v[0] / ps[0], v[1] / ps[1], v[2] / ps[2])
        else:
            a = (v[0] * ps[0], v[1] * ps[1], v[2] * ps[2])
        w = q_rot(bqi, q_rot(pq, a))
        w = (w[0] * bs[0], w[1] * bs[1], w[2] * bs[2]) if inverse_scale else (w[0] / bs[0], w[1] / bs[1], w[2] / bs[2])
        l = math.sqrt(sum(c * c for c in w)) or 1.0
        return tuple(c / l for c in w)

    return point, direction


def main():
    scene, bi, pi, out = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]
    if os.path.exists(out) and not FORCE:
        sys.exit(f'[중단] {out} 가 이미 있습니다 (덮어쓰려면 --force)')
    E = read_map(scene); base, part = E[bi], E[pi]
    res = os.path.dirname(os.path.abspath(scene)).rsplit(os.sep, 1)[0]  # Resource 폴더 (씬이 SceneData/ 아래라고 가정)
    bpath = os.path.join(res, base[3]); ppath = os.path.join(res, part[3])
    if os.path.dirname(os.path.abspath(bpath)).lower() != os.path.dirname(os.path.abspath(out)).lower() or \
       os.path.dirname(os.path.abspath(ppath)).lower() != os.path.dirname(os.path.abspath(out)).lower():
        print('[주의] 세 모델이 같은 폴더가 아니면 텍스처 상대 경로가 깨질 수 있습니다')
    ver, bm, bmat = read_model(bpath)
    _, pm, pmat = read_model(ppath)
    point, direction = to_base_local(base, part)
    merged = list(bm)
    for V, I, mat in pm:
        NV = []
        for v in V:
            p = point(v[0:3]); n = direction(v[3:6], True); t = direction(v[6:9], False); b = direction(v[9:12], False)
            NV.append([*p, *n, *t, *b, v[12], v[13]])
        merged.append((NV, I, mat + len(bmat)))  # 붙인 메시의 재질 번호는 기준 재질 뒤로
    write_model(out, ver, merged, bmat + pmat)
    print(f'base #{bi} {base[3]}  +  part #{pi} {part[3]}  ->  {out}')
    print(f'meshes {len(merged)}, materials {len(bmat) + len(pmat)}')


if __name__ == '__main__':
    main()
