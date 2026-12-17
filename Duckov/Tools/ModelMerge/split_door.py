# 양쪽으로 열리는 문 모델(DKMD)을 고정 부분 / 왼쪽 문짝 / 오른쪽 문짝 세 모델로 나눈다.
#   문짝 메시(높이 y0~y1, 폭이 로컬 z 방향인 판)를 로컬 z=0 평면에서 잘라 반씩 나눈다.
#   잘린 삼각형은 평면에서 정점을 보간(위치·법선·접선·UV 모두)해서 빈틈 없이 나눈다.
#   왼쪽(_L) = z<0 쪽 → -Look 으로 밀면 열림, 오른쪽(_R) = z>0 쪽 → +Look 으로 밀면 열림.
#   문짝 메시 안에 틀이 같이 들어 있으면(연결 안 된 덩어리가 여럿) 가장 큰 덩어리를 틀로 보고 _Frame 에 넣는다.
#   세 모델 모두 원점이 원래 모델과 같아서 맵에서 같은 위치·회전·스케일로 놓으면 원래 모습 그대로다.
#
# 사용 (Duckov/Resource 에서):
#   python ../Tools/ModelMerge/split_door.py <원본.bin> <문짝 메시 번호>
#   -> 원본 옆에 <이름>_Frame.bin, <이름>_L.bin, <이름>_R.bin
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from merge_models import read_model, write_model

SRC, PANEL = sys.argv[1], int(sys.argv[2])
ver, meshes, mats = read_model(SRC)


def lerp(a, b, t):
    v = [a[k] + (b[k] - a[k]) * t for k in range(14)]
    for s in (3, 6, 9):  # 법선, 접선, 종법선 다시 정규화
        l = math.sqrt(sum(c * c for c in v[s:s + 3])) or 1
        v[s:s + 3] = [c / l for c in v[s:s + 3]]
    return v


def clip(tri, side):  # side=-1: z<=0 쪽, +1: z>=0 쪽을 남긴다 (Sutherland-Hodgman)
    out = []
    for i in range(3):
        a, b = tri[i], tri[(i + 1) % 3]
        da, db = side * a[2], side * b[2]
        if da >= 0: out.append(a)
        if (da >= 0) != (db >= 0): out.append(lerp(a, b, da / (da - db)))
    return out


def half(V, I, side):
    NV, NI = [], []
    for k in range(0, len(I), 3):
        poly = clip([V[j] for j in I[k:k + 3]], side)
        if len(poly) < 3: continue
        base = len(NV); NV += poly
        for m in range(1, len(poly) - 1): NI += [base, base + m, base + m + 1]
    return NV, NI


def components(V, I):  # 위치가 같은 정점끼리 이어진 삼각형 덩어리들 -> [삼각형 시작 인덱스 목록]
    key = lambda v: (round(v[0], 4), round(v[1], 4), round(v[2], 4))
    par = {}
    def find(a):
        while par.setdefault(a, a) != a: par[a] = par[par[a]]; a = par[a]
        return a
    for k in range(0, len(I), 3):
        ks = [key(V[j]) for j in I[k:k + 3]]
        for x in ks[1:]: par[find(x)] = find(ks[0])
    groups = {}
    for k in range(0, len(I), 3): groups.setdefault(find(key(V[I[k]])), []).append(k)
    return list(groups.values())


def extract(V, I, tris):  # 삼각형 목록만 남긴 (정점, 인덱스)
    remap, NV, NI = {}, [], []
    for k in tris:
        for j in I[k:k + 3]:
            if j not in remap: remap[j] = len(NV); NV.append(V[j])
            NI.append(remap[j])
    return NV, NI


def volume(V, I, tris):
    vs = [V[j] for k in tris for j in I[k:k + 3]]
    return math.prod(max(v[c] for v in vs) - min(v[c] for v in vs) for c in range(3))


V, I, mat = meshes[PANEL]
stem = os.path.splitext(SRC)[0]
frame = [m for n, m in enumerate(meshes) if n != PANEL]
# 문짝 메시 안에 틀이 같이 붙어 있는 모델(연구실 문)이 있다. 덩어리가 여럿이면
# 가장 큰 덩어리(문짝을 감싸는 틀)는 고정 부분으로 보내고, 나머지만 문짝으로 자른다.
comps = components(V, I)
if len(comps) > 1:
    comps.sort(key=lambda t: volume(V, I, t), reverse=True)
    FV, FI = extract(V, I, comps[0])
    frame.append((FV, FI, mat))
    V, I = extract(V, I, [k for t in comps[1:] for k in t])
    print(f'문짝 메시 덩어리 {len(comps)}개 -> 틀 삼각형 {len(FI) // 3}개를 _Frame 으로 분리')
write_model(stem + '_Frame.bin', ver, frame, mats)
for side, suf in ((-1, '_L'), (1, '_R')):
    NV, NI = half(V, I, side)
    write_model(stem + suf + '.bin', ver, [(NV, NI, mat)], mats)
    zs = [v[2] for v in NV]
    print(f'{suf}: 정점 {len(NV)}, 삼각형 {len(NI) // 3}, z {min(zs):.3f}..{max(zs):.3f}')
print(f'_Frame: 메시 {len(frame)}개')
