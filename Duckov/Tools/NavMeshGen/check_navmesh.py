"""네비메쉬(.data) 무결성 검사: 이웃 상호 연결, 이웃끼리 같은 선분 공유, 감기 방향, 퇴화 셀, 연결 영역 수.
사용: python check_navmesh.py <네비메쉬.data>"""
import sys, struct
d = open(sys.argv[1], 'rb').read(); n = struct.unpack_from('<I', d, 0)[0]; o = 4; C = []
for i in range(n):
    P = [struct.unpack_from('<3f', d, o + 12 * k) for k in range(3)]; o += 36
    C.append((P, struct.unpack_from('<3i', d, o))); o += 12
assert o == len(d), 'size mismatch'
def a2(P): return sum(P[k][0] * P[(k + 1) % 3][2] - P[(k + 1) % 3][0] * P[k][2] for k in range(3))
neg = sum(1 for P, _ in C if a2(P) < 0); degen = sum(1 for P, _ in C if abs(a2(P)) < 1e-6)
bad_range = nonrecip = noshare = 0; dy = 0
same = lambda p, q: abs(p[0] - q[0]) < 1e-3 and abs(p[2] - q[2]) < 1e-3
for i, (P, nb) in enumerate(C):
    for k in range(3):
        j = nb[k]
        if j == -1: continue
        if not (0 <= j < n): bad_range += 1; continue
        if i not in C[j][1]: nonrecip += 1
        a, b = P[k], P[(k + 1) % 3]; Q = C[j][0]
        if not any(same(a, Q[(m + 1) % 3]) and same(b, Q[m]) for m in range(3)): noshare += 1
        else: dy = max(dy, abs(a[1] - next(Q[(m + 1) % 3][1] for m in range(3) if same(a, Q[(m + 1) % 3]))))
# 연결 영역
seen = [False] * n; comps = []
for s in range(n):
    if seen[s]: continue
    st = [s]; seen[s] = True; c = 0
    while st:
        x = st.pop(); c += 1
        for j in C[x][1]:
            if j >= 0 and not seen[j]: seen[j] = True; st.append(j)
    comps.append(c)
comps.sort(reverse=True)
area = sum(abs(a2(P)) / 2 for P, _ in C)
ys = [q[1] for P, _ in C for q in P]
print(f'cells {n}, area {area:.0f} m2, y {min(ys):.2f}..{max(ys):.2f}')
print(f'clockwise(XZ) {neg}/{n}, degenerate {degen}, bad index {bad_range}, non-reciprocal {nonrecip}, neighbor not sharing edge {noshare}, max seam dy {dy:.3f}')
print('components (cells):', comps[:8], '... total', len(comps))
