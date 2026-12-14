"""플레이어 모델(.bin)에 'Duck_Armature|Carry' 상체 포즈 클립을 추가한다.

원작 Carry 클립(MagicBlend_Carry: Spine/양팔만 덮어쓰는 정지 포즈)은 추출본에 없어서
Idle 포즈의 왼팔을 IK(랜덤 탐색)로 몸 앞 목표점까지 뻗고, 오른팔은 좌우 대칭으로 만든다.
채널은 Arm.Upper/Arm.Fore 4개뿐이라 엔진 상체 레이어에서 재생하면
다리·척추·머리는 하체 애니메이션(걷기/대기)을 그대로 따른다.

usage: python make_carry_anim.py [model.bin] [--x X --y Y --z Z]
  이미 Carry 클립이 있으면 교체하고, 없으면 맨 뒤(PLAYER_ANIM::CARRY 인덱스)에 추가한다.
"""
import argparse
import os
import shutil
import struct
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from anim_bin import read_bin, write_bin

CLIP_NAME = 'Duck_Armature|Carry'
DEFAULT_BIN = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                           '..', 'Resource', 'Characters', 'S12_DuckV2_2', 'S12_DuckV2_2.bin')


# ---------- 행렬/쿼터니언 (bin의 bone transform은 열벡터 기준 4x4, 키프레임 쿼터니언은 xyzw) ----------
def quat_to_mat(q):
    x, y, z, w = q
    return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
                     [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
                     [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]])


def mat_to_quat(R):
    w = np.sqrt(max(0.0, 1 + R[0, 0] + R[1, 1] + R[2, 2])) / 2
    x = np.copysign(np.sqrt(max(0.0, 1 + R[0, 0] - R[1, 1] - R[2, 2])) / 2, R[2, 1] - R[1, 2])
    y = np.copysign(np.sqrt(max(0.0, 1 - R[0, 0] + R[1, 1] - R[2, 2])) / 2, R[0, 2] - R[2, 0])
    z = np.copysign(np.sqrt(max(0.0, 1 - R[0, 0] - R[1, 1] + R[2, 2])) / 2, R[1, 0] - R[0, 1])
    q = np.array([x, y, z, w])
    return q / np.linalg.norm(q)


def rotvec_to_mat(v):
    a = np.linalg.norm(v)
    if a < 1e-9:
        return np.eye(3)
    k = v / a
    K = np.array([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]])
    return np.eye(3) + np.sin(a) * K + (1 - np.cos(a)) * K @ K


# ---------- 포즈 계산 ----------
def idle_locals(m):
    """바인드 포즈 위에 Idle 0프레임 키를 덮은 로컬 행렬 목록."""
    L = [np.array(struct.unpack('<16f', b['transform'])).reshape(4, 4) for b in m['bones']]
    for c in m['anims'][0]['channels']:
        k = struct.unpack('<11f', c['keys'][:44])
        M = np.eye(4)
        M[:3, :3] = quat_to_mat(k[3:7]) * np.array(k[0:3])
        M[:3, 3] = k[7:10]
        L[c['bone']] = M
    return L


def forward_kinematics(m, L):
    G = [None] * len(L)
    for i, b in enumerate(m['bones']):
        G[i] = L[i] if b['parent'] < 0 else G[b['parent']] @ L[i]
    return G


def solve_left_arm(m, idx, base, target, elbow_min_x=0.30):
    """왼손 가운뎃손가락 끝이 target(모델공간, +Z 앞 / +Y 위)에 닿도록 위팔·아래팔 회전을 찾는다."""
    iU, iF = idx['Arm.Upper.L'], idx['Arm.Fore.L']
    tip = idx['Finger.Middle.L.002']

    def pose(x):
        L = [M.copy() for M in base]
        L[iU][:3, :3] = base[iU][:3, :3] @ rotvec_to_mat(x[0:3])
        L[iF][:3, :3] = base[iF][:3, :3] @ rotvec_to_mat(x[3:6])
        return L

    def cost(x):
        G = forward_kinematics(m, pose(x))
        elbow = G[iF][:3, 3]
        c = 100 * np.sum((G[tip][:3, 3] - target) ** 2)
        c += 0.005 * np.sum(x[0:3] ** 2) + 0.02 * np.sum(x[3:6] ** 2)   # 덜 꺾인 해 선호
        c += 10 * max(0.0, elbow_min_x - abs(elbow[0])) ** 2            # 팔꿈치가 몸통 안으로 파고들지 않게
        return c

    rng = np.random.default_rng(0)
    x, c, step = np.zeros(6), cost(np.zeros(6)), 0.3
    while step > 1e-4:
        improved = False
        for _ in range(60):
            cand = x + rng.normal(size=6) * step
            cc = cost(cand)
            if cc < c:
                x, c, improved = cand, cc, True
        if not improved:
            step *= 0.5
    L = pose(x)
    reach = forward_kinematics(m, L)[tip][:3, 3]
    return L, reach


def make_keys(local):
    """정지 포즈 키프레임 2개(trackPos 0, 1). scale3 + rot4(xyzw) + pos3 + trackPos."""
    s = np.linalg.norm(local[:3, :3], axis=0)
    q = mat_to_quat(local[:3, :3] / s)
    p = local[:3, 3]
    return b''.join(struct.pack('<11f', *s, *q, *p, t) for t in (0.0, 1.0))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('bin', nargs='?', default=DEFAULT_BIN)
    ap.add_argument('--x', type=float, default=-0.16, help='왼손 목표 X (오른손은 대칭)')
    ap.add_argument('--y', type=float, default=0.45, help='손 높이')
    ap.add_argument('--z', type=float, default=0.33, help='몸 앞쪽 거리')
    args = ap.parse_args()

    path = os.path.abspath(args.bin)
    m = read_bin(path)
    idx = {b['name']: i for i, b in enumerate(m['bones'])}

    base = idle_locals(m)
    L, reach = solve_left_arm(m, idx, base, np.array([args.x, args.y, args.z]))

    # 오른팔 = 왼팔 대칭. Idle의 L/R 키가 (x, -y, -z, w) 관계라 같은 규칙을 쓴다.
    for l_name, r_name in (('Arm.Upper.L', 'Arm.Upper.R'), ('Arm.Fore.L', 'Arm.Fore.R')):
        q = mat_to_quat(L[idx[l_name]][:3, :3])
        R = base[idx[r_name]].copy()
        R[:3, :3] = quat_to_mat(np.array([q[0], -q[1], -q[2], q[3]]))
        L[idx[r_name]] = R

    channels = [{'bone': idx[n], 'num_keys': 2, 'keys': make_keys(L[idx[n]])}
                for n in ('Arm.Upper.L', 'Arm.Fore.L', 'Arm.Upper.R', 'Arm.Fore.R')]
    clip = {'name': CLIP_NAME, 'duration': 1.0, 'tps': 60.0, 'channels': channels}

    names = [a['name'] for a in m['anims']]
    if CLIP_NAME in names:
        m['anims'][names.index(CLIP_NAME)] = clip
        print(f'replaced {CLIP_NAME} at index {names.index(CLIP_NAME)}')
    else:
        backup = path + '.bak'
        if not os.path.exists(backup):
            shutil.copy2(path, backup)
            print(f'backup -> {backup}')
        m['anims'].append(clip)
        print(f'appended {CLIP_NAME} at index {len(m["anims"]) - 1}')

    write_bin(m, path)
    print('left hand reach (model space):', np.round(reach, 3))


if __name__ == '__main__':
    main()
