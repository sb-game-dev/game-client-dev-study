# UnityPy로 원작 씬(levelN)에서 배치 CSV 만들기

> 원작 게임의 씬 파일 `levelN`을 Python 라이브러리 **UnityPy**로 직접 읽어서,
> 장식 배치에 필요한 정보 **(모델 FBX, 위치, 쿼터니언, 스케일)** 만 CSV로 뽑는 방법을 정리한다.
>
> 프로그램: `Duckov/Tools/level_to_csv.py`
> 이 CSV는 [MapTool_맵파일_생성.md](MapTool_맵파일_생성.md)의 `props.csv` 대신 쓸 수 있다 (열 이름이 같다).

---

## 목차

- [0. 한눈에 보기](#0-한눈에-보기)
- [1. 준비](#1-준비)
- [2. levelN 파일 구조](#2-leveln-파일-구조)
- [3. UnityPy 기본 사용법](#3-unitypy-기본-사용법)
- [4. 프로그램이 하는 일 (단계별)](#4-프로그램이-하는-일-단계별)
- [5. 사용법](#5-사용법)
- [6. 검증 결과](#6-검증-결과)
- [7. CSV에서 .map으로](#7-csv에서-map으로)
- [8. 한계와 주의](#8-한계와-주의)

---

## 0. 한눈에 보기

```
D:\STEAM\steamapps\common\Escape from Duckov\Duckov_Data\level14
   │  UnityPy.load()
   ▼
Transform / GameObject / MeshFilter / MeshRenderer 오브젝트
   │  부모 체인을 따라 월드 행렬 계산 → 위치·쿼터니언·스케일로 분해
   │  MeshFilter 의 메시 → 추출 인덱스로 FBX 경로
   ▼
level14_props.csv      fbx, px, py, pz, qx, qy, qz, qw, sx, sy, sz
```

---

## 1. 준비

| 항목 | 내용 |
|---|---|
| Python | 3.x (지금 PC: 3.14) |
| 라이브러리 | `pip install UnityPy numpy` (지금 PC: UnityPy 1.25.4) |
| 원작 데이터 | `D:\STEAM\steamapps\common\Escape from Duckov\Duckov_Data` (프로그램의 `GAME_DATA`, 바꾸려면 `--data`) |
| (선택) 추출 인덱스 | `Duckov/Extract/_work/index.pkl`, `meshes_meta.json` — 있으면 FBX 경로, 없으면 유니티 메시 이름이 나온다 |

**UnityPy는 외부 프로그램이 아니라 Python 라이브러리다.** 설치하면 `import UnityPy`로 쓴다. AssetStudio(C# GUI 도구)와 같은 일을 코드로 할 수 있게 해 준다.

> 원작 데이터는 게임 저작권 자산이다. 개인 학습용으로만 쓴다.

---

## 2. levelN 파일 구조

`Duckov_Data`에는 씬마다 `levelN`(확장자 없음)이 있다. Unity **SerializedFile** 형식이다.

| 항목 | level14 (제로존) 값 |
|---|---|
| Unity 버전 | 2022.3.62f2 (SerializedFile 포맷 22) |
| 타입 트리 | **없음** (빌드에서 제거됨) → 필드 배치를 읽는 쪽이 알아야 한다. UnityPy는 버전별 배치를 내장하고 있다 |
| 오브젝트 | 46,091개 — GameObject 13,141 / Transform 13,113 / MeshRenderer 5,212 / MeshFilter 5,212 … |
| 외부 파일 | 13개 (`sharedassets14.assets`, `resources.assets` …) — 메시·머티리얼 실체는 여기에 있다 |

배치에 필요한 클래스 4개:

| 클래스 | 쓰는 필드 |
|---|---|
| `GameObject` | `m_Name`, `m_IsActive` |
| `Transform` | `m_GameObject`, `m_LocalPosition`, `m_LocalRotation`, `m_LocalScale`, `m_Father` (부모) |
| `MeshFilter` | `m_GameObject`, `m_Mesh` (어떤 메시) |
| `MeshRenderer` | `m_GameObject`, `m_Enabled` |

**PPtr (오브젝트 참조)**: 다른 오브젝트를 가리킬 때 `(file_id, path_id)` 두 값을 쓴다.
- `file_id = 0`: 같은 파일 안
- `file_id = k`: 외부 파일 목록의 `k-1`번째 (`externals[k-1]`)
- `path_id`: 그 파일 안의 오브젝트 번호 (64비트)

**`levelN.resS`** 는 큰 원시 데이터(메시 정점, 텍스처 픽셀) 덩어리다. 배치 정보는 `levelN`에만 있다. 05, 14, 32는 `.resS`가 아예 없다.

---

## 3. UnityPy 기본 사용법

```python
import UnityPy

env = UnityPy.load(r"D:\...\Duckov_Data\level14")      # 파일 하나 (폴더를 주면 폴더 전체)
sf  = list(env.files.values())[0]                       # SerializedFile

print(sf.unity_version)                                 # 2022.3.62f2
print([e.path for e in sf.externals])                   # 참조하는 외부 파일들

for path_id, obj in sf.objects.items():                 # 모든 오브젝트
    if obj.type.name == "Transform":                    # 클래스 이름
        t = obj.read()                                  # 필드를 파이썬 객체로
        print(t.m_LocalPosition.x, t.m_LocalRotation.w, t.m_Father.path_id)
```

| 할 일 | 코드 |
|---|---|
| 파일 열기 | `UnityPy.load(경로)` / 여러 개 `env.load_files([...])` |
| 오브젝트 순회 | `sf.objects.items()` → `(path_id, ObjectReader)` |
| 클래스 확인 | `obj.type.name` (`"Transform"`, `"MeshRenderer"` …) |
| 내용 읽기 | `obj.read()` |
| 참조 따라가기 | `pptr.path_id`, `pptr.file_id`, `pptr.read()` (외부 파일이면 그 파일도 `env`에 열려 있어야 함) |
| 원시 바이트 | `obj.get_raw_data()` |

- `obj.read()`는 **필요할 때만** 부른다. 46,091개를 다 읽으면 느리다. 클래스 이름으로 먼저 거른다.
- `UnityPy.load(폴더)`는 게임 전체(수 GB)를 연다. 배치만 필요하면 `levelN` 하나만 연다.

---

## 4. 프로그램이 하는 일 (단계별)

### 4-1. 필요한 오브젝트만 모으기

```python
for pid, obj in sf.objects.items():
    name = obj.type.name
    if name == "Transform":
        t = obj.read(); transforms[pid] = t
        go_to_tr[t.m_GameObject.path_id] = pid          # GameObject -> 자기 Transform
    elif name == "MeshFilter":
        mf = obj.read(); go_mesh[mf.m_GameObject.path_id] = mf.m_Mesh   # GameObject -> 메시
    elif name == "MeshRenderer":
        renderers.append(obj.read())
```

컴포넌트끼리는 **같은 GameObject**로 연결된다. 렌더러의 GameObject → Transform(위치), MeshFilter(메시)를 찾는다.

### 4-2. 월드 행렬 — 부모를 따라 곱하기

유니티 Transform의 위치·회전·크기는 **부모 기준(로컬)** 이다. 루트까지 곱해야 월드 값이 된다.

```python
def world(pid):
    t = transforms[pid]
    L = local_matrix(t)                                 # T * R * S
    parent = t.m_Father.path_id
    return world(parent) @ L if parent in transforms else L
```

- 유니티는 **열벡터 규약** (`p' = M * p`) 이라 `부모 @ 자식` 순서로 곱한다.
- 결과는 계산해 두고 재사용한다 (`world_cache`). 같은 부모가 수천 번 쓰인다.

### 4-3. 켜져 있는지

```python
def hierarchy_active(pid):                              # 자기부터 루트까지 전부 켜져 있어야 보인다
    while pid in transforms:
        t = transforms[pid]
        if not t.m_GameObject.read().m_IsActive: return False
        pid = t.m_Father.path_id
    return True

visible = renderer.m_Enabled and hierarchy_active(tr_pid)
```

### 4-4. 월드 행렬 → 위치, 쿼터니언, 스케일

```python
t = M[:3, 3]                                            # 위치 = 4번째 열
s = np.linalg.norm(M[:3, :3], axis=0)                   # 스케일 = 회전·스케일 부분의 열 길이
if np.linalg.det(M[:3, :3]) < 0: s[0] = -s[0]           # 거울(음수 스케일)이면 x를 음수로
R = M[:3, :3] / s                                       # 순수 회전 행렬
q = 회전행렬 → 쿼터니언 (x, y, z, w)
```

- 기울임(shear)이 있으면 TRS로 정확히 표현할 수 없다. 원작 14번 씬은 3,788개 모두 오차 1e-5 이하였다.
- 쿼터니언은 **유니티 값 그대로** 엔진에서 쓰면 된다 (유니티와 DirectX 둘 다 왼손 좌표계, `XMMatrixRotationQuaternion`이 같은 회전을 만든다).

### 4-5. 메시 → FBX 경로

`MeshFilter.m_Mesh`는 `(file_id, path_id)`만 갖고 있다. 이것을 추출본의 FBX 파일 이름으로 바꾼다.

```python
file = "level14" if fid == 0 else externals[fid - 1]    # 예: sharedassets14.assets
fbx  = mesh_table[(file, path_id)]                      # 예: Meshes/Shared/SM_Wall_01_3.fbx
```

- `mesh_table` = 추출 인덱스(`index.pkl`의 `mesh_name`) + `meshes_meta.json`.
- 유니티 메시 이름은 중복이 많다 (`SM_Wall_01`이 여러 개). 추출할 때 `_3` 같은 번호를 붙여 고유하게 만들었기 때문에, **이름이 아니라 `(파일, pathID)`로 찾아야** 정확하다.
- 인덱스가 없으면 외부 파일을 열어서 `pptr.read().m_Name`(유니티 메시 이름)을 쓴다. 이때는 같은 이름의 다른 메시를 구분할 수 없다.

---

## 5. 사용법

`Duckov/Tools` 폴더에서:

```bash
python level_to_csv.py 14
```

```bash
python level_to_csv.py 14 --out ZeroZone_props.csv
```

```bash
python level_to_csv.py 32 --all
```

| 옵션 | 뜻 |
|---|---|
| `N` (필수) | 씬 번호 (`levelN`). 05 = 베이스1, 06 = 베이스2, 14 = 제로존, 31/32 = 연구실1/2 |
| `--out` | 출력 파일 (기본 `levelN_props.csv`) |
| `--all` | 꺼져 있던 렌더러까지 (기본은 켜진 것만) |
| `--data` | `Duckov_Data` 폴더 위치 |

출력 예 (`level14`):

```
fbx,px,py,pz,qx,qy,qz,qw,sx,sy,sz
Meshes/Shared/RoundConnerBox_Scaled__24.fbx,265.306132,7.271374,52.813937,-0.550174,0.550174,0.444195,-0.444195,3.449653,16.482325,17.337401
Meshes/Shared/tower.fbx,500.79068,9.621334,320.441505,0.0,-0.264533,0.0,0.964377,0.5839,0.5839,0.5839
...
```

- 좌표는 **유니티 월드 좌표 그대로**다. 엔진 좌표로 바꾸는 건 `.map`을 만들 때 한다 (7장).
- UTF-8로 저장한다 (BOM 없음). `CCsvReader`는 BOM이 있어도 없어도 읽는다.

---

## 6. 검증 결과

| 씬 | 결과 |
|---|---|
| level14 (제로존) | 3,788줄. 기존 `Extract/Scenes/14_Level_GroundZero_1/props.csv`의 켜진 행과 **3,788줄 모두 일치** (fbx + 위치·쿼터니언·스케일, 소수 셋째 자리까지). 한쪽에만 있는 줄 0 |
| level32 (연구실2), 인덱스 없이 | 7,892줄, `fbx` 열에 유니티 메시 이름 (예: `RoundConnerBox_Scaled`) |

---

## 7. CSV에서 .map으로

이 CSV는 `props.csv`와 열 이름이 같으므로 [MapTool_맵파일_생성.md](MapTool_맵파일_생성.md)의 `make_map.py props`나 C++ `Import_Props`(`CCsvReader`)로 그대로 읽힌다. 단 `enabled`/`active` 열이 없으므로 (이미 켜진 것만 들어 있음) 그 검사 줄은 빼야 한다.

| 레벨 종류 | 이 CSV를 쓸 수 있나 |
|---|---|
| **지형 레벨 (제로존)** | ✔ 그대로. 위치에서 `(400.088, 0, 320.005)`을 빼면 엔진 좌표 (`terrain.csv`의 `engine_offset_x/z`) |
| **실내 레벨 (베이스, 연구실)** | △ 한 줄 = **메시 조각 하나**라서, 지금 쓰는 `Structures/`(프리팹 하나 = 모델 하나)와 단위가 다르다. 실내 레벨은 지금처럼 `_Scene.bin`을 쓰는 게 낫다. CSV를 쓰려면 모델도 `Meshes/` FBX를 변환해서 써야 한다 |

모델 준비: CSV의 `fbx` 경로(`Extract/` 기준)를 `ModelConverter.exe`로 `.bin` 변환 → `Resource/MapProps/<레벨>/`에 텍스처와 함께 둔다.

---

## 8. 한계와 주의

- **MeshRenderer만** 뽑는다. `SkinnedMeshRenderer`(애니메이션 메시), 파티클, 데칼, 조명은 없다.
- **지형 나무는 없다.** 나무는 오브젝트가 아니라 지형(TerrainData) 안의 배열이다 → `trees.csv`를 따로 쓴다.
- **LOD**: LODGroup이 있는 씬은 같은 자리에 LOD0, LOD1… 메시가 모두 나온다 (14번은 LOD 없음). 필요하면 `LODGroup`을 읽어서 LOD0만 남기는 처리를 추가한다.
- **Animator 아래 오브젝트**(문, 탈것)도 렌더러라서 나온다. 움직이는 물체라면 장식으로 고정 배치하는 게 맞는지 확인한다.
- **머티리얼은 없다.** 같은 메시를 다른 색 머티리얼로 쓴 배치도 같은 `fbx`로 나온다 (추출 FBX는 가장 많이 쓴 머티리얼 하나로 구워져 있음). 필요하면 `MeshRenderer.m_Materials`를 읽어 열을 추가한다.
- **게임이 업데이트되면** 유니티 버전이 바뀔 수 있다. UnityPy를 최신으로 올리고 다시 뽑는다. 추출 인덱스(`index.pkl`)의 `pathID`도 바뀔 수 있으니 그때는 추출(step1~3)부터 다시 한다.
