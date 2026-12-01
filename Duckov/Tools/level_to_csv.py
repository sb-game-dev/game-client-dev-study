# 원작 씬 파일(levelN) -> 배치 CSV (fbx, 위치, 쿼터니언, 스케일)
#
# 사용법
#   python level_to_csv.py 14                         -> level14_props.csv
#   python level_to_csv.py 14 --out ZeroZone.csv
#   python level_to_csv.py 14 --all                   -> 꺼져 있던 오브젝트까지
#
# 출력 열 : fbx, px, py, pz, qx, qy, qz, qw, sx, sy, sz
#   - fbx      : 추출본(Extract/Meshes/...) 의 FBX 경로. 추출 인덱스가 없으면 유니티 메시 이름
#   - p / q / s: 유니티 월드 좌표 그대로 (왼손, Y-up, m). 쿼터니언은 x, y, z, w 순서
#   - 한 줄 = MeshRenderer 하나 (기본은 켜져 있는 것만)
#
# 필요한 것 : Python 3 + UnityPy (pip install UnityPy) + numpy
import argparse, csv, json, math, os, pickle
import numpy as np
import UnityPy

GAME_DATA = r"D:\STEAM\steamapps\common\Escape from Duckov\Duckov_Data"
EXTRACT   = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Extract")


# ---------------------------------------------------------------- 행렬
def local_matrix(t):
    """Transform 의 로컬 T * R * S (유니티 열벡터 규약 : p' = M * p)"""
    p, r, s = t.m_LocalPosition, t.m_LocalRotation, t.m_LocalScale
    x, y, z, w = r.x, r.y, r.z, r.w
    R = np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w),     2 * (x * z + y * w)],
                  [2 * (x * y + z * w),     1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                  [2 * (x * z - y * w),     2 * (y * z + x * w),     1 - 2 * (x * x + y * y)]])
    M = np.eye(4)
    M[:3, :3] = R * np.array([s.x, s.y, s.z])
    M[:3, 3] = [p.x, p.y, p.z]
    return M


def decompose(M):
    """월드 행렬 -> 위치, 쿼터니언(x, y, z, w), 스케일. 거울이면 x 스케일을 음수로"""
    t = M[:3, 3].copy()
    R = M[:3, :3].copy()
    s = np.linalg.norm(R, axis=0)                 # 열 길이 = 축별 스케일
    if np.linalg.det(R) < 0:
        s[0] = -s[0]
    s[s == 0] = 1e-12
    R = R / s
    tr = R[0, 0] + R[1, 1] + R[2, 2]
    if tr > 0:
        S = math.sqrt(tr + 1.0) * 2
        q = ((R[2, 1] - R[1, 2]) / S, (R[0, 2] - R[2, 0]) / S, (R[1, 0] - R[0, 1]) / S, 0.25 * S)
    elif R[0, 0] > R[1, 1] and R[0, 0] > R[2, 2]:
        S = math.sqrt(1.0 + R[0, 0] - R[1, 1] - R[2, 2]) * 2
        q = (0.25 * S, (R[0, 1] + R[1, 0]) / S, (R[0, 2] + R[2, 0]) / S, (R[2, 1] - R[1, 2]) / S)
    elif R[1, 1] > R[2, 2]:
        S = math.sqrt(1.0 + R[1, 1] - R[0, 0] - R[2, 2]) * 2
        q = ((R[0, 1] + R[1, 0]) / S, 0.25 * S, (R[1, 2] + R[2, 1]) / S, (R[0, 2] - R[2, 0]) / S)
    else:
        S = math.sqrt(1.0 + R[2, 2] - R[0, 0] - R[1, 1]) * 2
        q = ((R[0, 2] + R[2, 0]) / S, (R[1, 2] + R[2, 1]) / S, 0.25 * S, (R[1, 0] - R[0, 1]) / S)
    return t, q, s


# ---------------------------------------------------------------- 메시 -> FBX 이름표
def load_mesh_table():
    """추출 인덱스: (에셋 파일 이름, pathID) -> FBX 경로. 없으면 None"""
    ix_path = os.path.join(EXTRACT, "_work", "index.pkl")
    meta_path = os.path.join(EXTRACT, "_work", "meshes_meta.json")
    if not (os.path.exists(ix_path) and os.path.exists(meta_path)):
        return None
    mesh_name = pickle.load(open(ix_path, "rb"))["mesh_name"]          # (파일, pathID) -> 고유 이름
    meta = json.load(open(meta_path, encoding="utf-8"))                 # 고유 이름 -> {"file": FBX 경로}
    return {k: meta.get(n, {}).get("file", "") for k, n in mesh_name.items()}


# ---------------------------------------------------------------- 본체
def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("level", type=int, help="씬 번호 N (levelN)")
    ap.add_argument("--out", default=None)
    ap.add_argument("--all", action="store_true", help="꺼져 있던 렌더러까지 포함")
    ap.add_argument("--data", default=GAME_DATA, help="Duckov_Data 폴더")
    args = ap.parse_args()

    # 1. levelN 열기 + 메시가 들어 있는 외부 파일(sharedassets 등)도 같이
    level_path = os.path.join(args.data, f"level{args.level}")
    env = UnityPy.load(level_path)
    sf = env.file if hasattr(env, "file") and env.file else list(env.files.values())[0]
    externals = [os.path.basename(e.path) for e in sf.externals]

    mesh_table = load_mesh_table()
    if mesh_table is None:                                              # 이름표가 없으면 메시 이름을 직접 읽어야 함
        env.load_files([os.path.join(args.data, e) for e in externals
                        if os.path.exists(os.path.join(args.data, e))])

    # 2. 필요한 오브젝트만 모은다 (Transform / GameObject / MeshFilter / MeshRenderer)
    transforms, go_to_tr, go_mesh, renderers = {}, {}, {}, []
    for pid, obj in sf.objects.items():
        name = obj.type.name
        if name == "Transform":
            t = obj.read()
            transforms[pid] = t
            go_to_tr[t.m_GameObject.path_id] = pid
        elif name == "MeshFilter":
            mf = obj.read()
            go_mesh[mf.m_GameObject.path_id] = mf.m_Mesh
        elif name == "MeshRenderer":
            renderers.append(obj.read())

    # 3. 월드 행렬 = 부모를 따라 로컬 행렬을 곱한다
    world_cache = {}
    def world(pid):
        if pid not in world_cache:
            t = transforms[pid]
            parent = t.m_Father.path_id
            L = local_matrix(t)
            world_cache[pid] = world(parent) @ L if parent in transforms else L
        return world_cache[pid]

    # 계층 전체가 켜져 있는지 (자기부터 루트까지 m_IsActive 가 모두 참)
    def hierarchy_active(pid):
        while pid in transforms:
            t = transforms[pid]
            if not t.m_GameObject.read().m_IsActive:
                return False
            pid = t.m_Father.path_id
        return True

    # 메시 PPtr -> FBX 경로 (없으면 메시 이름)
    def model_of(mesh_pptr):
        if mesh_pptr.path_id == 0:
            return ""
        fid = mesh_pptr.file_id
        file = f"level{args.level}" if fid == 0 else externals[fid - 1]
        if mesh_table is not None:
            return mesh_table.get((file, mesh_pptr.path_id), "")
        try:
            return mesh_pptr.read().m_Name
        except Exception:
            return ""

    # 4. 렌더러마다 한 줄
    rows = []
    for r in renderers:
        go_pid = r.m_GameObject.path_id
        tr_pid = go_to_tr.get(go_pid)
        mesh = go_mesh.get(go_pid)
        if tr_pid is None or mesh is None:
            continue
        if not args.all and not (r.m_Enabled and hierarchy_active(tr_pid)):
            continue
        model = model_of(mesh)
        if not model:
            continue
        t, q, s = decompose(world(tr_pid))
        rows.append([model] + [round(float(v), 6) for v in (*t, *q, *s)])

    out = args.out or f"level{args.level}_props.csv"
    with open(out, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["fbx", "px", "py", "pz", "qx", "qy", "qz", "qw", "sx", "sy", "sz"])
        w.writerows(rows)
    print(f"{len(rows)} rows -> {out}")


if __name__ == "__main__":
    main()
