# 2층 벽(wall.json)을 위로 한 번 더 쌓아 4층 벽 json을 만든다.
# python make_wall4_json.py wall.json 4F/wall4.json
# - 위 2층은 원본을 Y축 180도 돌려(지루한 반복 방지) 2층 높이만큼 올린 복사본
# - 층 간격은 원본 1층->2층 중심 차이(0.258)를 그대로 써서 같은 맞물림 유지
import json, sys
import numpy as np

src, dst = sys.argv[1], sys.argv[2]
D = json.load(open(src))
P, N, L = np.array(D["pos"]), np.array(D["nrm"]), np.array(D["lab"])
nb = L.max() + 1

cy = [P[L == k][:, 1].mean() for k in range(nb)]
lower = [k for k in range(nb) if cy[k] < 0.3]
upper = [k for k in range(nb) if cy[k] >= 0.3]
step = np.mean([cy[k] for k in upper]) - np.mean([cy[k] for k in lower])
lift = 2.0 * step

P2, N2 = P.copy(), N.copy()
P2[:, 0], P2[:, 2] = -P[:, 0], -P[:, 2]       # Y축 180도 회전
N2[:, 0], N2[:, 2] = -N[:, 0], -N[:, 2]
P2[:, 1] += lift

nv = len(P)
out = {
    "pos": np.vstack([P, P2]).tolist(),
    "nrm": np.vstack([N, N2]).tolist(),
    "uv": D["uv"] + D["uv"],
    "idx": D["idx"] + [[a + nv, b + nv, c + nv] for a, b, c in D["idx"]],
    "lab": L.tolist() + (L + nb).tolist(),
}
json.dump(out, open(dst, "w"))
Q = np.array(out["pos"])
print("bags", 2 * nb, "verts", len(Q), "tris", len(out["idx"]), "step", round(step, 3),
      "bbox", Q.min(0).round(3), Q.max(0).round(3))
