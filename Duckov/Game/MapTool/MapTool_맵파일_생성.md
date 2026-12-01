# 원작 배치 데이터로 .map 파일 만들기

> 원작(유니티) 씬에 놓여 있던 장식 배치를 읽어서, 맵툴과 클라이언트가 쓰는 **`.map`(DKMP v1)** 파일로 바꾸는 방법을 정리한다.
> 지금까지 만든 `Base.map`, `Lab2.map`, `ZeroZone.map`이 모두 이 방법으로 만들어졌다.
>
> 원본은 두 종류다.
> - **실내 레벨** (베이스, 연구실): 추출 스크립트가 만든 `<씬>_Scene.bin`
> - **지형 레벨** (제로존): 추출한 씬의 `props.csv`

---

## 목차

- [0. 전체 흐름](#0-전체-흐름)
- [1. 필요한 파일](#1-필요한-파일)
- [2. 입력 형식](#2-입력-형식)
- [3. 출력 형식 (.map v1)](#3-출력-형식-map-v1)
- [4. 변환 규칙](#4-변환-규칙)
- [5. 변환 스크립트](#5-변환-스크립트)
- [6. 사용 예](#6-사용-예)
- [7. 검증](#7-검증)
- [8. 주의](#8-주의)
- [9. 원작 게임에서 csv / json / _Scene.bin 이 만들어진 과정](#9-원작-게임에서-csv--json--_scenebin-이-만들어진-과정)
- [부록. C++로 직접 만들기](#부록-c로-직접-만들기)

---

## 0. 전체 흐름

```
[실내 레벨]
Resource/Levels/<NN_씬>/<NN_씬>_Scene.bin   (v0: 태그 + 트랜스폼 + levels/.../structures/x.bin)
   └ 트랜스폼은 그대로, 모델 경로만 mapprops/... 로 바꿈, 지형(_Map.bin) 항목은 뺌
        → Resource/SceneData/<이름>.map

[지형 레벨]
Extract/Scenes/<NN_씬>/props.csv            (렌더러 한 줄 = 위치·쿼터니언·스케일 + 메시 FBX)
   └ 꺼진 것 제외, 유니티 → 엔진 좌표로 평행이동, 잘린 지형 밖 제외, 모델 경로를 mapprops/... 로
        → Resource/SceneData/<이름>.map
```

**`.map`에는 모델 "경로"만 들어간다.** 그래서 `.map`을 만들기 **전에** 그 경로에 모델(`.bin` + 텍스처)이 있어야 한다. 모델 폴더(`Resource/MapProps/...`)를 먼저 만들고, 그 폴더 이름으로 경로를 적는다.

---

## 1. 필요한 파일

### 1-1. 공통 — 모델 폴더 (먼저 준비)

| 파일 | 위치 | 쓰임 |
|---|---|---|
| 장식 모델 `.bin` + 텍스처 | `Resource/MapProps/<레벨>/` | `.map`의 모델 경로가 가리키는 대상. 맵툴은 `s_ModelFolders`로 등록, 클라이언트는 로더가 `.map`을 읽고 자동 등록 |

지금 있는 폴더: `MapProps/Base/Main`(베이스1), `MapProps/Base/Sub_01`(베이스2), `MapProps/ZeroZone`, `MapProps/Lab/Lab2`

### 1-2. 실내 레벨 (베이스, 연구실)

| 파일 | 위치 | 쓰임 |
|---|---|---|
| **`<NN_씬>_Scene.bin`** | `Resource/Levels/<NN_씬>/` | **배치 원본.** 원작에서 켜져 있던 오브젝트 |
| `<NN_씬>_Scene_Inactive.bin` | 같은 곳 | 원작에서 꺼져 있던 오브젝트 (상점, NPC 등). 보통 쓰지 않음 |
| `Structures/*.bin` | 같은 곳 | 모델 원본. `MapProps`로 복사해서 씀 |
| `<NN_씬>_Map.bin` | 같은 곳 | 바닥·벽 (지형 모델). `.map`에는 넣지 않고 지형 객체로 따로 만든다 |

### 1-3. 지형 레벨 (제로존)

| 파일 | 위치 | 쓰임 |
|---|---|---|
| **`props.csv`** | `Extract/Scenes/14_Level_GroundZero_1/` | **배치 원본.** 씬의 모든 MeshRenderer |
| `info.json` | `Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/` | 잘라 쓴 지형이 원작 월드 어디에 있는지 → **좌표 변환 값**을 구한다 |
| `height_321x321_16bit.raw` | 같은 곳 | 검증용 (소품이 지형 위에 올라가는지) |
| `Meshes/**/*.fbx` | `Extract/` | 모델 원본. `ModelConverter.exe`로 `.bin` 변환해서 `MapProps/ZeroZone`에 둠 |

> `Extract/`는 로컬 전용(git 제외)이다. 다른 PC에서는 `props.csv`가 없으니 원본 추출부터 해야 한다.

---

## 2. 입력 형식

### 2-1. `<씬>_Scene.bin` (헤더 없는 v0)

추출 스크립트(`Extract/_scripts/build_level_split.py`)가 **예전 맵툴 저장 형식**으로 만든 파일이다. 지금 엔진(`CMapFile`)은 v0을 읽지 않으므로 반드시 변환해야 한다.

```
uint32 개수
반복 {
    uint32 길이 + wchar_t[길이]   프로토타입 태그  ("Prototype_GameObject_StaticProp" — 버린다)
    float3 위치
    float4 쿼터니언 (x, y, z, w)
    float3 크기
    uint32 길이 + wchar_t[길이]   모델 경로        (예: levels/32_level_jlab_2/structures/pfb_box.bin)
}
```

- **첫 항목은 바닥·벽 모델**(`..._map.bin`, 원점)이다. 지형이라 `.map`에서 뺀다.
- 위치·회전·크기는 **유니티 월드 좌표 그대로**다. 실내 레벨은 지형 모델도 원점에 그대로 놓이므로 변환이 필요 없다.

### 2-2. `props.csv`

한 줄 = MeshRenderer 하나. 쓰는 열만 정리:

| 열 | 뜻 | 쓰는 법 |
|---|---|---|
| `fbx` | 메시 FBX 경로 (`Meshes/Shared/SM_Wall_01_3.fbx`) | 파일 이름 → 모델 이름 |
| `enabled`, `active` | 렌더러 켜짐 / 게임오브젝트 활성 | 둘 다 `1`인 것만 |
| `px, py, pz` | 위치 (유니티 월드) | 좌표 변환 후 위치 |
| `qx, qy, qz, qw` | 쿼터니언 | 그대로 |
| `sx, sy, sz` | 크기 | 그대로 (음수 = 거울 반전) |
| `m00 ~ m23` | 월드 행렬 3x4 | 검증용 (위 TRS로 다시 만든 행렬과 같은지) |

- `materials`, `lod`, `under_animator` 등 다른 열도 있지만 `.map`에는 쓰지 않는다.

---

## 3. 출력 형식 (.map v1)

`CMapFile::Save_Entries`가 쓰는 것과 똑같다.

```
char[4] "DKMP"
uint32  버전 = 1
uint32  개수
반복 {
    float3 위치
    float4 쿼터니언 (x, y, z, w)
    float3 크기
    uint32 길이 + wchar_t[길이]   모델 경로 (Normalize_AssetPath 결과)
}
```

- **트랜스폼 40바이트**(float 10개)는 v0과 순서가 같다. 그래서 실내 레벨은 바이트를 그대로 복사하면 된다.
- **모델 경로 규칙** = `Normalize_AssetPath`의 결과와 같아야 한다.
  - `Resource/` 아래 상대 경로, **소문자**, `/` 구분자
  - 예: `mapprops/lab/lab2/pfb_box.bin`
  - 이 문자열이 그대로 **모델 원형 태그**가 된다. 맵툴 폴더 탐색으로 등록한 태그와 같아야 `Change_Model`이 찾는다.

---

## 4. 변환 규칙

### 4-1. 실내 레벨

| 단계 | 규칙 |
|---|---|
| 항목 고르기 | 모델 경로에 `/structures/`가 있는 것만 (= 첫 항목 지형 제외) |
| 트랜스폼 | 40바이트 그대로 |
| 모델 경로 | `<폴더 태그>/<파일 이름 소문자>` — 예: `levels/.../structures/Pfb_Box.bin` → `mapprops/lab/lab2/pfb_box.bin` |
| 비활성 | `_Scene_Inactive.bin`은 쓰지 않는다 (필요하면 같은 방식으로 따로 변환) |

### 4-2. 지형 레벨 — 좌표 변환 구하기

엔진의 `CVIBuffer_Terrain`은 높이맵을 **원점 중심**으로 만든다 (`x = -320 + 2j`, `z = 320 - 2i`, 높이 = `raw/65535*600 - 30`).
유니티 지형은 `worldPosition_unity`에서 시작해서 `+x, +z` 방향으로 `terrainSize_m`만큼 펼쳐진다. 그래서

```
엔진 x = 유니티 x - (worldPosition.x + terrainSize.x / 2)
엔진 y = 유니티 y                       (높이맵이 이미 -30을 빼서 유니티 높이와 같음)
엔진 z = 유니티 z - (worldPosition.z + terrainSize.z / 2)
```

제로존 `info.json`: `worldPosition_unity = (80.088, -30, 0.005)`, `terrainSize_m = (640, 600, 640)`

```
OX = 80.088 + 320 = 400.088
OZ =  0.005 + 320 = 320.005
```

- **회전·반전 없이 평행이동만** 한다. 쿼터니언과 크기는 그대로 쓴다.
- 잘린 지형 밖(`|엔진 x| > 320` 또는 `|엔진 z| > 320`)은 뺀다. 원작 씬은 지형보다 넓다.

### 4-3. 지형 레벨 — 항목 고르기

| 규칙 | 이유 |
|---|---|
| `enabled == 1` 그리고 `active == 1` | 원작에서 꺼져 있던 것 제외 |
| 변환한 x, z가 ±320 안 | 잘린 지형 밖 제외 |
| 모델 경로 = `<폴더 태그>/<FBX 파일 이름 소문자>.bin` | FBX를 같은 이름의 `.bin`으로 변환해 두었으므로 |

---

## 5. 변환 스크립트

`make_map.py` 하나로 두 경우를 다 처리한다. (Python 3, 표준 라이브러리만 사용)

```python
# 원작 배치 데이터 -> 맵툴/클라이언트용 .map (v1) 변환
#   python make_map.py level  <씬.bin>     <모델 폴더 태그> <출력.map>
#   python make_map.py props  <props.csv>  <모델 폴더 태그> <출력.map> <OX> <OZ> <반폭>
# 모델 폴더 태그 = Resource 기준 소문자 경로 (예: mapprops/lab/lab2)
# 출력 파일이 이미 있으면 멈춘다 (맵툴에서 편집한 맵 보호). 정말 덮어쓰려면 맨 끝에 --force
import sys, os, csv, struct

FORCE = '--force' in sys.argv
if FORCE: sys.argv.remove('--force')

def read_level_scene(path):
    """build_level_split.py 가 만든 <씬>_Scene.bin (헤더 없는 v0) -> [(트랜스폼 40바이트, 모델 경로)]"""
    d = open(path, 'rb').read(); p = 0
    def u32():
        nonlocal p; v = struct.unpack_from('<I', d, p)[0]; p += 4; return v
    def wstr():
        nonlocal p; n = u32(); v = d[p:p + 2 * n].decode('utf-16le'); p += 2 * n; return v
    out = []
    for _ in range(u32()):
        wstr()                                  # 프로토타입 태그 (버림)
        tr = d[p:p + 40]; p += 40               # 위치 float3 + 쿼터니언 float4 + 스케일 float3
        out.append((tr, wstr()))                # 모델 경로 (levels/.../structures/x.bin)
    return out

def write_map(path, entries):
    """[(트랜스폼 40바이트, 모델 경로)] -> DKMP v1"""
    if os.path.exists(path) and not FORCE:
        sys.exit(f'[중단] {path} 가 이미 있습니다. 편집한 맵일 수 있으니 다른 이름으로 출력하세요 (덮어쓰려면 --force)')
    out = bytearray(b'DKMP' + struct.pack('<II', 1, len(entries)))
    for tr, model in entries:
        out += tr + struct.pack('<I', len(model)) + model.encode('utf-16le')
    open(path, 'wb').write(out)

def level_to_map(scene_bin, folder_tag, out_map):
    entries = [(tr, folder_tag + '/' + os.path.basename(m).lower())
               for tr, m in read_level_scene(scene_bin)
               if '/structures/' in m]          # 첫 항목(바닥·벽 _Map.bin)은 지형이라 뺀다
    write_map(out_map, entries); return len(entries)

def props_to_map(props_csv, folder_tag, out_map, ox, oz, half):
    entries = []
    for r in csv.DictReader(open(props_csv, encoding='utf-8-sig')):
        if r['active'] != '1' or r['enabled'] != '1':
            continue                            # 원작에서 꺼져 있던 렌더러
        x, z = float(r['px']) - ox, float(r['pz']) - oz
        if not (-half <= x <= half and -half <= z <= half):
            continue                            # 잘라 쓴 지형 밖
        f = lambda k: float(r[k])
        tr = struct.pack('<3f4f3f', x, f('py'), z,
                         f('qx'), f('qy'), f('qz'), f('qw'),
                         f('sx'), f('sy'), f('sz'))
        model = folder_tag + '/' + os.path.splitext(os.path.basename(r['fbx']))[0].lower() + '.bin'
        entries.append((tr, model))
    write_map(out_map, entries); return len(entries)

if __name__ == '__main__':
    mode = sys.argv[1]
    if mode == 'level':
        print(level_to_map(sys.argv[2], sys.argv[3], sys.argv[4]), 'entries')
    elif mode == 'props':
        print(props_to_map(sys.argv[2], sys.argv[3], sys.argv[4],
                           float(sys.argv[5]), float(sys.argv[6]), float(sys.argv[7])), 'entries')
```

- **CSV는 `utf-8-sig`로 연다.** 파일 맨 앞에 BOM이 있어서 그냥 열면 첫 열 이름이 `﻿mesh`가 된다.
- 문자열은 **UTF-16LE**로 쓴다. 엔진의 `wchar_t`(Windows 2바이트)와 같다.
- `struct.pack('<3f4f3f', ...)` = 리틀 엔디언 float 10개 = 엔진 `float3_t, float4_t, float3_t`와 같은 배치.

---

## 6. 사용 예

`Duckov/Resource` 폴더에서 실행한다.

```bash
# 연구실2 (실내 레벨)
python make_map.py level Levels/32_Level_JLab_2/32_Level_JLab_2_Scene.bin mapprops/lab/lab2 SceneData/Lab2.map
# → 2996 entries
```

```bash
# 베이스1 (실내 레벨) — 지금 Base.map은 이것과 달리 "나무 방 34개 + 나머지" 순서로 만들었다
python make_map.py level Levels/05_Base_SceneV2/05_Base_SceneV2_Scene.bin mapprops/base/main SceneData/Base.map
```

```bash
# 제로존 (지형 레벨): OX=400.088, OZ=320.005, 반폭=320
python make_map.py props ../Extract/Scenes/14_Level_GroundZero_1/props.csv mapprops/zerozone SceneData/ZeroZone.map 400.088 320.005 320
# → 3788 entries
```

> **출력 파일이 이미 있으면 스크립트가 멈춘다.** 위 예시 경로(`Lab2.map`, `ZeroZone.map`, `Base.map`)는 이미 있고 맵툴에서 편집 중인 파일이므로, 다시 만들어 볼 때는 `SceneData/ZeroZone_원본.map`처럼 **다른 이름으로 출력**한다. 정말 원본으로 되돌리고 싶을 때만 맨 끝에 `--force`를 붙인다.

새 레벨을 추가할 때 순서:
1. 모델 폴더 만들기 (`MapProps/<레벨>/`에 `.bin` + 텍스처)
2. `make_map.py`로 `.map` 만들기 (폴더 태그 = 1의 경로 소문자)
3. 7장으로 검증
4. 맵툴: `Loader_MapTool.cpp`의 `s_ModelFolders`에 폴더 추가 → Open Scene
5. 클라이언트: `Client_Defines.h`의 `Get_MapFilePath`에 레벨 → `.map` 경로 추가, 레벨 `Initialize`에서 `Load_Scene_Instanced`

---

## 7. 검증

### 7-1. 파일이 끝까지 읽히고 모델이 다 있는지

```python
import struct, os
def verify(map_path, model_dir):
    d = open(map_path, 'rb').read()
    assert d[:4] == b'DKMP' and struct.unpack_from('<I', d, 4)[0] == 1
    n = struct.unpack_from('<I', d, 8)[0]; p = 12; models = set()
    for _ in range(n):
        p += 40
        ln = struct.unpack_from('<I', d, p)[0]
        models.add(d[p + 4:p + 4 + 2 * ln].decode('utf-16le')); p += 4 + 2 * ln
    have = {f.lower() for f in os.listdir(model_dir)}
    missing = [m for m in models if m.split('/')[-1] not in have]
    print(n, 'entries,', len(models), 'models, end ok =', p == len(d), ', missing =', missing)

verify('SceneData/Lab2.map', 'MapProps/Lab/Lab2')
```

- `end ok = True`: 개수와 실제 내용이 맞다.
- `missing = []`: 모델 폴더에 다 있다. 하나라도 있으면 맵툴/클라이언트에서 그 객체가 `Change_Model` 실패로 생성되지 않는다.

### 7-2. (지형 레벨) 좌표 변환이 맞는지 — 지형 높이 대조

땅에 놓인 소품은 `y == 그 자리의 지형 높이`여야 한다. 변환이 틀리면 대부분 어긋난다.

```python
import csv, struct, collections
N = 321
H = struct.unpack('<%dH' % (N * N), open('Duckov_Extract/Terrain/Terrain_GroundZero_Crop/height_321x321_16bit.raw', 'rb').read())
def eng_h(x, z):                  # CVIBuffer_Terrain 과 같은 규칙
    j, i = (x + 320) / 2, (320 - z) / 2
    if not (0 <= j < N - 1 and 0 <= i < N - 1): return None
    j0, i0 = int(j), int(i); fj, fi = j - j0, i - i0
    g = lambda ii, jj: H[(N - 1 - ii) * N + jj] / 65535 * 600 - 30
    return (g(i0, j0) * (1 - fj) + g(i0, j0 + 1) * fj) * (1 - fi) + (g(i0 + 1, j0) * (1 - fj) + g(i0 + 1, j0 + 1) * fj) * fi

c = collections.Counter()
for r in csv.DictReader(open('../Extract/Scenes/14_Level_GroundZero_1/props.csv', encoding='utf-8-sig')):
    if r['active'] != '1' or r['enabled'] != '1': continue
    h = eng_h(float(r['px']) - 400.088, float(r['pz']) - 320.005)
    if h is not None: c[round(float(r['py']) - h)] += 1
print(c.most_common(5))           # 제로존: [(0, 2627), (1, 425), ...] → 70%가 지형에 딱 붙음
```

### 7-3. TRS가 원래 행렬과 같은지 (지형 레벨)

`.map`은 위치·쿼터니언·크기만 저장하므로 **기울임(shear)** 이 있는 변환은 표현할 수 없다. `R(q) · diag(s)`와 `m00..m22`를 비교해서 오차가 작으면 된다. 제로존 3,788개는 상대 오차 최대 5e-6이었다.

### 7-4. 실제로 열어 보기

- 맵툴: `s_ModelFolders` 주석을 풀고 → File → Open Scene
- 클라이언트: `Get_MapFilePath`에 연결 → 실행해서 Debug Assertion / MSG_BOX가 없는지

---

## 8. 주의

- **모델 이름을 바꿨다 (2026-12-01)**: `MapProps`의 모델은 `분류_이름_변형`(예: `Furniture_Bed`, `Fence_BarbedWire_C`)으로 이름이 바뀌어 있다. 원작 파일(`_Scene.bin`, `props.csv`)에는 옛 이름(`Prfb_Indoors_Bedroom_Bed`)이 들어 있으므로, 다시 만들 때는 각 폴더의 **`_rename.csv`(new_bin, old_bin)** 로 옛 이름 → 새 이름을 바꿔 적어야 한다. `make_map.py`의 모델 경로를 만드는 줄에서 이 표를 거치면 된다.
- **덮어쓰기 방지**: 스크립트는 출력 파일이 이미 있으면 멈춘다 (`--force`일 때만 덮어씀). 맵툴에서 편집한 `.map`(예: `ZeroZone.map`, 생성 후 편집해서 3,788개 → 3,764개)을 지키기 위해서다. 다시 만들어 비교하고 싶으면 다른 이름으로 출력한다.
- **모델 폴더가 먼저**: `.map`에 적은 경로에 모델이 없으면 그 항목은 생성되지 않는다 (맵툴은 `Change_Model` 실패, 클라이언트는 로더 등록 건너뜀).
- **비균등 스케일**: 원작 데이터에 많다 (베이스1 338개 중 96개). `Is_BoxInFrustum`을 "박스를 월드로 변환" 방식으로 고쳐 둔 상태여야 Debug Assertion이 안 난다.
- **음수 스케일(거울 반전)**: 제로존 3개. 뒷면 컬링 때문에 안팎이 뒤집혀 보일 수 있다.
- **머티리얼 변형**: 제로존 메시 FBX는 그 메시가 가장 많이 쓴 머티리얼 조합 하나로만 구워져 있다. 같은 메시를 다른 색 머티리얼로 쓴 배치는 색이 다를 수 있다 (`props.csv`의 `materials` 열로 확인 가능).
- **지형 나무는 별도**: 제로존 Terrain Tree(9,955그루, `trees.csv`)는 `props.csv`에 없다. 지금 `exData.bin`이 나무 배치다.
- **v0 파일은 엔진에서 못 연다**: `_Scene.bin`을 맵툴에서 바로 Open 하면 실패한다. 반드시 `make_map.py`로 변환한다.

---

## 9. 원작 게임에서 csv / json / _Scene.bin 이 만들어진 과정

1장의 입력 파일들은 손으로 만든 것이 아니라, **원작 게임 폴더를 Python 스크립트로 읽어서 뽑은 것**이다.

### 9-1. 원본과 도구

| 항목 | 값 |
|---|---|
| 원작 데이터 | `D:\STEAM\steamapps\common\Escape from Duckov\Duckov_Data` (Unity 2022.3.62f2) |
| 씬 파일 | `Duckov_Data/levelN` (N = 씬 번호. 05 = 베이스1, 14 = 제로존, 32 = 연구실2) |
| 공유 에셋 | `sharedassetsN.assets`, `resources.assets` (메시·텍스처·머티리얼 실체) |
| 읽는 도구 | Python + **UnityPy** (1.25.4). 유니티 직렬화 파일을 직접 파싱 |
| 스크립트 | `Duckov/Extract/_scripts/` — 원작 경로는 `ucommon.py`의 `D = r"D:\STEAM\..."` 한 곳에 있다 |
| 결과물 | `Duckov/Extract/` (로컬 전용, git 제외) → 게임이 쓰는 것만 `Duckov/Resource/`로 복사 |

> 게임 저작권 자산이다. 개인 학습용으로만 쓰고 저장소에 올리는 범위를 주의한다.

모든 스크립트의 시작점은 같다.

```python
import UnityPy
env = UnityPy.load(r"D:\STEAM\steamapps\common\Escape from Duckov\Duckov_Data")   # ucommon.env()
for name, f in env.files.items():          # levelN, sharedassetsN.assets ...
    for path_id, obj in f.objects.items():  # Transform, MeshRenderer, Mesh, Material, Texture2D ...
        data = obj.read()
```

### 9-2. 추출 단계 (순서대로)

`Extract/README.md`의 "재실행" 순서다. `.map`과 관련된 것만 자세히 적는다.

| 순서 | 스크립트 | 만드는 것 | `.map`과의 관계 |
|---|---|---|---|
| 1 | `step1_index.py` | `_work/index.pkl` — 텍스처·메시 고유 이름(중복 제거), 메시 사용처 | 이후 단계가 쓰는 이름표 |
| 2 | `step2_textures.py` | `Textures/*.png` (4,321장). 노멀맵은 유니티 패킹 → 일반 RGB 노멀 | 모델 텍스처 원본 |
| 3 | `step3_meshes.py` | `Meshes/<그룹>/<메시>.fbx` (메시 로컬 공간, **가장 많이 쓰인 머티리얼 조합 하나**) + `_work/meshes_meta.json` | **제로존 모델 원본** |
| 4 | `step4_prefabs.py` | `Characters/`, `Prefabs/` (FBX + JSON) | — |
| 5 | **`step5_scenes.py`** | `Scenes/<NN_씬>/props.csv`, `scene.json`, 지형 `Terrain_*/terrain.json`·`height_*.raw`·`trees.csv` 등 | **제로존 배치 원본** |
| 6~8 | `step6_misc.py` 등 | `Data/`(머티리얼·셰이더 정보 `shaders.json` 포함), 오디오, 이펙트 | — |
| 후처리 | `material_sidecars.py` → `bake_tint.py` | 메시별 머티리얼 JSON 사이드카, `_Tint`를 디퓨즈에 구운 `__T<색>.png` | 모델 색 |
| 실내 | `build_level_fbx.py 5,6,31,32` | `Levels/<NN>/<NN>.fbx` + `<NN>.json`(머티리얼별 원본 이름·범위) | — |
| 실내 | **`build_level_split.py 5,6,31,32`** | `<NN>_Map.fbx`, `Structures/*.fbx`, `_structures.json`, **`<NN>_Scene.bin`**, `_Scene_Inactive.bin`, `_Split.json` | **실내 레벨 배치·모델 원본** |
| 변환 | `Game/ModelConverter/Bin/ModelConverter.exe` | 위 FBX 옆에 같은 이름 `.bin` | 엔진이 읽는 모델 |

```bash
cd Duckov/Extract/_scripts
py step1_index.py
py step2_textures.py
py step3_meshes.py
py step5_scenes.py 14              # 씬 번호만 골라서 (생략하면 전체)
py build_level_split.py 5,6,31,32
```

### 9-3. `props.csv` 가 만들어지는 방법 (`step5_scenes.py`)

`levelN` 하나를 열어서 **MeshRenderer 하나당 한 줄**을 쓴다.

1. **월드 행렬**: 모든 `Transform`의 로컬 TRS(`m_LocalPosition/Rotation/Scale`)를 부모(`m_Father`)를 따라 곱해서 월드 행렬을 만든다.
   ```python
   def world(pid):
       t = trs[pid]; L = local_of(t)               # T * R * S (유니티 열벡터 규약)
       return world(t.m_Father.path_id) @ L if t.m_Father.path_id in trs else L
   ```
2. **켜짐 여부**: `enabled` = 렌더러의 `m_Enabled`, `active` = 자기부터 루트까지 **모든 GameObject의 `m_IsActive`가 참**인지.
3. **메시 / FBX**: `MeshFilter.m_Mesh`가 가리키는 메시 → 1단계 이름표로 고유 이름 → 3단계 `meshes_meta.json`에서 FBX 경로(`fbx` 열).
4. **머티리얼**: 렌더러의 `m_Materials` 이름을 `|`로 이어 붙임 (`materials` 열).
5. **TRS 분해** (`decompose`): 월드 행렬 3x3의 **열 길이 = 스케일**, 행렬식이 음수면 x 스케일을 음수로(거울), 나눈 나머지 회전 행렬 → 쿼터니언. 이게 `px..pz, qx..qw, sx..sz`이고, 원래 행렬은 `m00..m23`에 그대로 남긴다.
6. 그 밖에 `lod`(LODGroup 몇 단계), `under_animator`(Animator 하위면 그 경로 — `Animated/*.fbx`에 이미 포함돼 중복 주의), 라이트맵 정보, 계층 경로(`path`).
7. `utf-8-sig`(BOM 포함)로 저장 — 엑셀에서 한글이 안 깨지게.

좌표는 **유니티 월드 좌표 그대로**다. 추출 FBX를 Assimp `ConvertToLeftHanded`로 읽으면 같은 공간이 되도록 기록해 두었기 때문에, 엔진에서는 행렬을 그대로 곱하면 된다 (유니티와 DirectX 둘 다 왼손, Y-up).

### 9-4. 지형 파일 (`terrain.json`, `.raw`, `trees.csv`)

`step5_scenes.py`의 `export_terrain`이 씬의 `Terrain` 컴포넌트에서 뽑는다.

| 파일 | 내용 |
|---|---|
| `terrain.json` | `world_position`(지형 시작점), `size_m`, `heightmap_resolution`, 레이어 텍스처·타일 |
| `height_RxR_u16.raw` | 높이맵. `[z][x]` 행 우선, **0행 = z 최소(남쪽)**, `값/65535 × size_m[1]` = 높이 |
| `splat_i.png` | 레이어 4개 가중치 (PNG는 0행 = 북쪽이라 raw와 상하 반대) |
| `trees.csv` | 지형 나무: 위치·회전(라디안)·크기 |

제로존 원본: `Extract/Scenes/14_Level_GroundZero_1/Terrain_GroundZero/` — **1024m × 1024m, 513×513**, `world_position = (0.088, -30, 0.005)`.

### 9-5. 잘린 지형 `Terrain_GroundZero_Crop` (엔진이 쓰는 것)

`Resource/Duckov_Extract/Terrain/Terrain_GroundZero_Crop/`은 **예전 추출본**(`Extract/_legacy/Duckov_Extract`)에서 만든 것이라 지금 `_scripts`에는 이걸 만드는 스크립트가 없다. 하지만 지금 추출본과 대조하면 정확히 이렇다 (오차 0 확인):

```python
import numpy as np
full = np.fromfile('Extract/Scenes/14_Level_GroundZero_1/Terrain_GroundZero/height_513x513_u16.raw', '<u2').reshape(513, 513)
crop = full[0:321, 40:361]          # z 0~320행, x 40~360열  (321 x 321)
crop.tofile('height_321x321_16bit.raw')
```

- x 방향으로 **40칸 = 80m** 밀린 곳부터 640m × 640m를 잘랐다 → `info.json`의 `cropOffset_m = (80, 0, 0)`
- `worldPosition_unity = world_position + cropOffset = (80.088, -30, 0.005)`
- 그래서 4-2장의 변환값 `OX = 80.088 + 320 = 400.088`, `OZ = 0.005 + 320 = 320.005`가 나온다.

### 9-6. 실내 레벨 `_Scene.bin` 이 만들어지는 방법 (`build_level_split.py`)

`props.csv`를 거치지 않고 `levelN`을 직접 읽는다 (렌더러마다 실제 머티리얼이 정확하도록).

1. **켜진 MeshRenderer만**: `enabled` + 계층 전체 active, LOD0만, 그림자 전용·조명 볼륨 제외.
2. **맵 / 구조물 나누기**: 씬별 맵 계층(05 = `BaseSkin/ Main/ Fowblocks/` 등) 아래와 WorldTile·DarkQuad 머티리얼은 **맵**(바닥·벽) → 월드 좌표로 합쳐서 `<NN>_Map.fbx` 하나. 나머지는 **구조물**.
3. **구조물 묶음 단위** = 계층 경로에서 가장 바깥의 프리팹 노드(`Pfb_`/`Prfb_`). 묶음 하나 = 구조물 FBX 하나(프리팹 루트 기준 로컬 좌표). 모양이 같으면 FBX를 공유하고, 다르면 `__2` 접미사.
4. **배치** = 프리팹 루트의 월드 행렬을 위치·쿼터니언·스케일로 극분해. 거울·기울임처럼 TRS로 표현 못 하는 부분은 **구조물 FBX 정점에 구워 넣어서** `T·R·S·로컬 = 원작 월드 행렬`이 정확히 성립한다 (그래서 `.map`의 TRS만으로 충분).
5. **기록**: 켜진 것 → `_Scene.bin`, 꺼져 있던 것 → `_Scene_Inactive.bin`. 형식은 당시 맵툴 `Save_Scene`(v0, 2-1장). 첫 항목 = 맵 모델(원점).
6. `_structures.json`(종류별 원본 경로·배치 수), `_Split.json`(통계) 함께 저장.
7. 마지막으로 모든 `_Map.fbx`, `Structures/*.fbx`를 `ModelConverter.exe`로 `.bin` 변환.

### 9-7. 이번 작업에서 추가로 한 처리

| 처리 | 입력 | 출력 |
|---|---|---|
| 지형 나무 → `exData.bin` | `Terrain_GroundZero_Crop/trees.csv` | `Tools/make_tree_scene.py` (크롭 로컬 → 엔진: x−320, z−320, y−30). v0으로 만들어져서 v1으로 한 번 변환함 |
| 장식 폴더 | `Levels/<NN>/Structures/*.bin` (실내), `Extract/Meshes/**/*.fbx` → `ModelConverter` (제로존) | `Resource/MapProps/<레벨>/` — 활성 씬에 놓인 모델 + 텍스처만 |
| `_MaskTint` 굽기 | 모델 머티리얼 이름(FBX) + 원작 Material(UnityPy로 직접 읽음) + MMOR 텍스처 G 채널 | `<디퓨즈>__MT<색>.png`, `.bin`의 디퓨즈 이름 교체. `bake_tint.py`는 `_Tint`만 굽고 `_MaskTint`는 안 구워서 회색으로 나오던 것을 보완 |
| `.map` | 9-3, 9-6의 결과 | 5장 `make_map.py` |

---

## 부록. C++로 직접 만들기

엔진 코드로 만들고 싶다면 `CMapFile::Save_Entries`를 그대로 쓰면 된다. 형식을 두 군데서 관리하지 않아도 된다.

```cpp
// 실내 레벨 v0 -> v1 (맵툴에 "Import Level Scene" 메뉴로 붙이는 식)
HRESULT Convert_LevelScene(const wstring_t& strSceneBin, const wstring_t& strFolderTag, const wstring_t& strOutMap)
{
    FILE* pFile = nullptr;
    if (0 != _wfopen_s(&pFile, strSceneBin.c_str(), L"rb") || nullptr == pFile)
        return E_FAIL;

    auto Read_WString = [pFile](wstring_t& strOut) {
        uint32_t iLength = {};
        fread(&iLength, sizeof(uint32_t), 1, pFile);
        strOut.resize(iLength);
        fread(strOut.data(), sizeof(wchar_t), iLength, pFile);
    };

    uint32_t iNumObject = {};
    fread(&iNumObject, sizeof(uint32_t), 1, pFile);

    vector<MAPFILE_ENTRY> Entries;
    for (uint32_t i = 0; i < iNumObject; ++i)
    {
        wstring_t strTag, strModel;
        MAPFILE_ENTRY Entry = {};
        Read_WString(strTag);                                       // 버림
        fread(&Entry.vPosition,   sizeof(float3_t), 1, pFile);
        fread(&Entry.vQuaternion, sizeof(float4_t), 1, pFile);
        fread(&Entry.vScale,      sizeof(float3_t), 1, pFile);
        Read_WString(strModel);

        if (wstring_t::npos == strModel.find(L"/structures/"))
            continue;                                               // 지형(_Map.bin) 제외

        fs::path Path(strModel);
        Entry.strModelPath = Normalize_AssetPath(strFolderTag + L"/" + Path.filename().wstring());
        Entries.push_back(move(Entry));
    }
    fclose(pFile);

    return CMapFile::Save_Entries(strOutMap, Entries);
}
```

- `props.csv`는 C++에서 파싱하기 번거롭다 (열 37개, BOM). 지형 레벨은 Python 스크립트를 쓰는 편이 낫다.
