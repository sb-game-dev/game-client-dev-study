# Funnel 알고리즘 정리 (String Pulling)

## 0. 문제 상황
- 네비메시를 만들 때 삼각형을 최대한 크게 만들었더니 **몬스터 움직임이 어색하다.**
- 몬스터가 **삼각형 중점을 하나씩 찍으면서** 지그재그로 플레이어를 따라온다.

| 원인 | 설명 | 위치 |
|---|---|---|
| 셀 중점을 경유점으로 사용 | A* 결과 셀들의 `Get_Center()`를 그대로 `m_Route`에 넣는다. 셀이 클수록 중점끼리 멀어져서 크게 꺾인다. | `Navigation.cpp` `Make_Route` |
| 같은 셀이어도 중점으로 감 | `iStartIndex == iGoalIndex`면 셀 중점 하나만 넣는다. 플레이어와 같은 큰 삼각형 안에 있어도 중점으로 걸어간다. | `Navigation.cpp` `Make_Route` |
| 마지막 목적지가 플레이어가 아님 | 경로 끝이 목표 셀 중점이고, 플레이어가 **다른 셀로 넘어갈 때만** 경로를 다시 만든다. | `Transform.cpp` `Follow_Route` |

```
   지금 방식 (셀 중점 연결)          원하는 방식 (Funnel)
   
   시작 ●                           시작 ●
         \                                \
          ● 중점                           \
         /                                  \
        ● 중점                               ● 모서리 (꺾이는 점만)
         \                                    \
          ● 중점                               \
           \                                    \
            ★ 플레이어                           ★ 플레이어
```

> 삼각형을 잘게 쪼개면 덜 티가 나지만 근본 해결은 아니다. **A*가 찾은 셀 순서는 그대로 쓰고, 그 통로 안에서 최단 직선 경로만 다시 계산**하는 것이 Funnel 알고리즘이다.

---

## 1. 개념: 실 당기기
- A*가 주는 것은 "이 삼각형들을 순서대로 지나가라"는 **통로**다.
- 통로 양 끝(시작점, 목표점)에 실을 묶고 **팽팽하게 당기면** 실이 꺾이는 곳은 **벽 모서리(삼각형 꼭짓점)** 뿐이다.
- Funnel 알고리즘은 이 **꺾이는 꼭짓점만** 골라서 경로로 만든다. 그래서 String Pulling이라고도 부른다.

---

## 2. 준비물: 포탈(Portal)
- 연속된 두 삼각형이 **맞닿은 변**을 포탈(문)이라고 한다.
- 몬스터는 반드시 이 문들을 순서대로 통과해야 한다.
- 각 문은 진행 방향 기준으로 **왼쪽 끝점(Left)** 과 **오른쪽 끝점(Right)** 을 가진다.

```
포탈0 = (시작점, 시작점)      ← 크기 0짜리 문
포탈1 = (L1, R1)
포탈2 = (L2, R2)
...
포탈N = (목표점, 목표점)      ← 크기 0짜리 문
```

### 공유 변 찾기
`Cell.h`의 `LINE`과 `POINT` 순서가 대응한다.

| LINE | 인덱스 | 양 끝점 |
|---|---|---|
| AB | 0 | A(0), B(1) |
| BC | 1 | B(1), C(2) |
| CA | 2 | C(2), A(0) |

→ `LINE l`의 끝점은 `POINT(l)`, `POINT((l + 1) % 3)` 이다.
현재 셀에서 `Get_NeighborIndex(l) == 다음 셀 인덱스`인 `l`이 공유 변이다.

### 포탈의 왼쪽/오른쪽
셀의 점은 위에서 내려다볼 때 **시계방향(A→B→C)** 으로 저장되어 있다.
그래서 어느 변이든 **진행 방향의 오른쪽이 삼각형 안쪽**이다.

```
   z
   ↑
   B
   |  \
   |   ● 중심      ← 셀 안쪽에서 변 AB를 바라보며 나간다
   |     \
   A ───── C → x
```

- 셀 안에서 나가는 변을 바라보면 **변의 시작점이 왼쪽, 끝점이 오른쪽**이다.
- 따라서 변 `l`로 다음 셀에 넘어갈 때 포탈은 항상 다음과 같다.

```
Left  = POINT(l)
Right = POINT((l + 1) % 3)
```

---

## 3. 깔때기(Funnel)
| 구성 | 의미 |
|---|---|
| **Apex (꼭대기)** | 마지막으로 확정된 위치. 처음엔 시작점 |
| **왼쪽 다리** | Apex → 지금까지 본 문들의 왼쪽 끝 중 하나 |
| **오른쪽 다리** | Apex → 지금까지 본 문들의 오른쪽 끝 중 하나 |

두 다리 사이가 "**Apex에서 직선으로 갈 수 있는 방향 범위**"다.

```
        L2   R2          문을 하나씩 볼 때마다
         \   /           다리를 안쪽으로 좁힌다
      L1  \ /  R1
        \  V  /
         \   /
          \ /
         Apex
```

---

## 4. 문 하나를 볼 때마다 하는 일
오른쪽 기준으로 설명한다. 왼쪽은 좌우만 바꾸면 된다. 새 문의 오른쪽 끝을 `R`이라 하자.

1. **R이 오른쪽 다리보다 바깥(더 오른쪽)** → 깔때기가 넓어지는 쪽이므로 **무시**한다. 이미 더 좁은 범위가 정해져 있다.
2. **R이 오른쪽 다리보다 안쪽**
   - **R이 아직 왼쪽 다리의 오른쪽에 있다** → 오른쪽 다리를 R로 **좁힌다.** 여전히 직선으로 갈 수 있다.
   - **R이 왼쪽 다리를 넘어갔다 (다리 교차)** → Apex에서 직선으로 더는 못 간다. **왼쪽 다리 끝 꼭짓점을 돌아가야** 한다.
     - 왼쪽 다리 끝점을 **경로에 추가**한다. (꺾이는 점 확정)
     - 그 점을 **새 Apex**로 삼는다.
     - 그 점이 있던 문의 **다음 문부터 다시** 검사한다.

```
  다리 교차 상황:
        R (새 오른쪽 끝이 왼쪽 다리를 넘어감)
         \
    L ----\----  ← 왼쪽 다리 끝 L
     \     \
      \     \
       Apex
  → Apex에서 R로 바로 못 감. L 모서리를 돌아야 함 → L을 경로에 추가
```

- 마지막 문은 `(목표점, 목표점)`이므로 끝까지 돌면 꺾이는 점이 모두 확정된다.
- 마지막에 목표점을 넣으면 경로 완성이다.

---

## 5. 왼쪽/오른쪽 판정: 2D 외적
XZ 평면에서 외적 하나로 판정한다.

```cpp
// c가 a→b 선의 오른쪽이면 +, 왼쪽이면 - (위에서 내려다본 XZ 평면)
static f32_t Side(const float3_t& a, const float3_t& b, const float3_t& c)
{
    return (c.x - a.x) * (b.z - a.z) - (b.x - a.x) * (c.z - a.z);
}
```

### Side 식 풀어보기
두 벡터를 만든다.
- `AB = b - a` : 기준선 방향
- `AC = c - a` : 판정할 점 방향

```
Side = AC.x * AB.z - AB.x * AC.z
     = (c.x - a.x)(b.z - a.z) - (b.x - a.x)(c.z - a.z)
```

- 2D 외적(`AB.x * AC.z - AB.z * AC.x`)의 **부호를 뒤집은 값**이다. 일반적인 외적은 "왼쪽이면 +"인데, 여기서는 **오른쪽이면 +** 가 되도록 순서를 바꿨다.
- **Y(높이)는 쓰지 않는다.** 위에서 내려다본 평면(XZ)에서의 좌/우만 필요하기 때문이다.
- 값의 크기는 세 점이 이루는 삼각형 넓이의 2배다. 원본 코드에서 `triarea2`라고 부르는 이유다. Funnel에서는 **부호만** 쓴다.

#### 숫자로 확인 (a = (0,0), b = (0,1) → z+ 방향을 보고 있음)
| c | 계산 | 결과 | 의미 |
|---|---|---|---|
| (1, 1) | `1×1 - 0×1` | **+1** | 오른쪽 |
| (-1, 1) | `-1×1 - 0×1` | **-1** | 왼쪽 |
| (0, 2) | `0×1 - 0×2` | **0** | 선 위 |

```
        z
        ↑   b(0,1)
  (-1,1)●   ●   ●(1,1)
   왼쪽 -   |   + 오른쪽
            ● a(0,0) ───→ x
```

| 식 | 의미 |
|---|---|
| `Side(Apex, 오른다리끝, 새R) <= 0` | 새 R이 오른쪽 다리보다 **안쪽(왼쪽)** → 좁힐 후보 |
| `Side(Apex, 왼다리끝, 새R) > 0` | 새 R이 아직 왼쪽 다리의 **오른쪽** → 교차 없음, 그냥 좁힘 |
| `Side(Apex, 왼다리끝, 새L) >= 0` | 새 L이 왼쪽 다리보다 **안쪽(오른쪽)** → 좁힐 후보 |
| `Side(Apex, 오른다리끝, 새L) < 0` | 새 L이 아직 오른쪽 다리의 **왼쪽** → 교차 없음, 그냥 좁힘 |

### Side가 필요한 이유
셀이 시계방향이라 **문 하나의 두 끝점 중 어느 쪽이 왼쪽/오른쪽인지**는 고정이다. 하지만 Funnel은 **서로 다른 문의 점들 사이의 관계**를 계속 비교해야 한다.

| 질문 | 답을 주는 것 |
|---|---|
| 이 문의 두 끝점 중 어느 쪽이 왼쪽인가? | 시계방향 감김 (고정) |
| 새 문의 R이 **Apex에서 본** 지금 오른쪽 다리보다 안쪽인가 바깥쪽인가? | `Side` |
| 새 문의 R이 왼쪽 다리를 **넘어갔나**? | `Side` |

- 기준점이 같은 삼각형의 점이 아니라 **Apex**(시작점 또는 앞에서 꺾인 점)다.
- 비교하는 점들은 **여러 삼각형 앞뒤의 문**에서 온다.
- 통로가 어느 쪽으로 휘느냐에 따라 결과가 매번 달라지므로 직접 계산해야 한다.

```
            L2 ─── R2        ← 통로가 왼쪽으로 휨
           /
   L1 ──────── R1
         \   /
          Apex
```

- 포탈1: `L1 = 왼쪽`, `R1 = 오른쪽` → 감김 방향으로 바로 안다.
- 포탈2의 `R2`: "Apex 기준으로 R1보다 왼쪽(안쪽)인가? L1보다도 왼쪽인가(교차)?"를 물어야 한다.
- 그림에서 R2는 L1 다리보다 왼쪽이다 → 다리 교차 → **L1 모서리에서 꺾는다.**
- 이건 Apex, L1, R2라는 서로 다른 위치의 세 점의 관계라서 `Side(Apex, L1, R2) < 0`으로만 알 수 있다.

> **감김 방향**은 문 하나 안의 좌/우를 정해서 포탈 생성에 쓰이고, **`Side`** 는 Apex에서 본 다리와 새 점의 관계를 판정해서 깔때기를 좁힐지 꺾을지 정한다. `Side`가 Funnel의 핵심 판정이다.

---

## 6. 구현

### 6-1. 바뀌는 선언 모음
| 파일 | 바뀌는 것 |
|---|---|
| `Navigation.h` | `Make_Route`가 시작 위치, 목표 위치를 추가로 받는다 |
| `Transform.h` | `Follow_Route`가 플레이어 위치를 받는다 + 멤버 `m_vLastRouteTarget` 추가 (6-4) |
| `Wolf.cpp` | `Follow_Route` 호출할 때 플레이어 위치를 넘긴다 (6-4) |

#### Navigation.h
```cpp
public:
    bool_t  Make_Route(int32_t iGoalIndex, fvector_t vStartPos, fvector_t vGoalPos);
```

| 매개변수 | 의미 | 왜 필요한가 |
|---|---|---|
| `iGoalIndex` | 목표(플레이어)가 있는 셀 인덱스 | A*의 도착 셀. 기존과 같다 |
| `vStartPos` | 몬스터의 **현재 위치** | Funnel의 첫 Apex. 셀 중점이 아니라 실제 위치에서 출발해야 직선 경로가 맞다 |
| `vGoalPos` | 플레이어의 **현재 위치** | 경로의 마지막 점. 셀 중점이 아니라 플레이어에게 직접 가기 위해 |

- 기존에는 셀 인덱스만 받아서 **셀 중점**밖에 알 수 없었다. Funnel은 실제 시작점과 끝점이 있어야 그 사이를 실로 당길 수 있다.
- `fvector_t`(= `FXMVECTOR`)는 DirectXMath 호출 규약이다. 함수의 **앞쪽 3개까지**의 벡터 매개변수는 레지스터로 넘어가도록 이 타입을 쓴다.
- 반환값 `bool_t`: 경로를 만들었으면 `true`, 시작 셀이 -1이거나 목표에 도달할 수 없으면 `false`.

### 6-2. Navigation.cpp — 같은 셀일 때
셀 중점 대신 **목표 위치로 바로** 간다.
```cpp
if (iStartIndex == iGoalIndex)
{
    float3_t vGoal; XMStoreFloat3(&vGoal, vGoalPos);
    m_Route.push_back(vGoal);
    return true;
}
```

| 줄 | 설명 |
|---|---|
| `if (iStartIndex == iGoalIndex)` | 몬스터와 플레이어가 **같은 삼각형** 안에 있다. A*를 돌릴 필요가 없다 |
| `XMStoreFloat3(&vGoal, vGoalPos)` | `m_Route`는 `list<float3_t>`라서 `vector_t`(SIMD 레지스터 타입)를 그대로 못 넣는다. `float3_t`로 꺼내서 저장한다 |
| `m_Route.push_back(vGoal)` | 경유점 하나 = 플레이어 위치 |
| `return true` | A*와 Funnel을 건너뛰고 끝낸다 |

- **왜 바로 가도 되는가:** 삼각형은 **볼록 도형**이다. 볼록 도형 안의 두 점을 이은 직선은 항상 도형 안에 있다. 그래서 같은 삼각형이면 벽에 막힐 일이 없다.
- 이 코드는 `m_Route.clear()`, 인덱스 유효성 검사 **뒤**, A* **앞**에 있어야 한다.

### 6-3. Navigation.cpp — A* 이후 (기존 부모 추적 루프를 교체)
A*가 끝난 뒤 하는 일은 세 단계다.

| 단계 | 입력 | 출력 | 하는 일 |
|---|---|---|---|
| ① 셀 경로 복원 | `m_ParentIndices` | `Path` (셀 인덱스 배열) | 목표 → 시작으로 부모를 타고 올라간 뒤 뒤집는다 |
| ② 포탈 만들기 | `Path` | `Lefts`, `Rights` (문 배열) | 연속된 두 셀의 공유 변을 찾아 왼쪽/오른쪽 끝점으로 저장 |
| ③ Funnel | `Lefts`, `Rights` | `m_Route` (경유점 리스트) | 깔때기를 좁혀가며 꺾이는 꼭짓점만 경로에 넣는다 |

#### 미리 필요한 함수 (cpp 상단 static)
```cpp
// c가 a→b 선의 오른쪽이면 +, 왼쪽이면 - (XZ 평면)   ← 5장
static f32_t Side(const float3_t& a, const float3_t& b, const float3_t& c)
{
    return (c.x - a.x) * (b.z - a.z) - (b.x - a.x) * (c.z - a.z);
}

// 두 점이 (XZ 기준) 같은 점인가
static bool_t Same(const float3_t& a, const float3_t& b)
{
    return fabsf(a.x - b.x) < 1e-4f && fabsf(a.z - b.z) < 1e-4f;
}
```

| 함수 | 설명 |
|---|---|
| `static` | 이 cpp 안에서만 쓰는 함수. 헤더에 선언할 필요 없고, 다른 파일의 같은 이름 함수와 충돌하지 않는다 |
| `const float3_t&` | 복사하지 않고 참조로 받는다. 값은 안 바꾼다 |
| `Side` | 5장 참고. Funnel의 모든 좌/우 판정에 쓴다 |
| `Same` | 두 점이 같은 위치인지. **다리 길이가 0인지**(다리 끝 == Apex) 확인하는 데 쓴다 |
| `fabsf(...) < 1e-4f` | float은 계산 오차가 있어서 `==`로 비교하면 같은 점도 다르다고 나올 수 있다. 차이가 0.0001보다 작으면 같은 점으로 본다 |
| X, Z만 비교 | `Side`와 마찬가지로 높이는 보지 않는다 |

---

#### ① 셀 경로 복원
```cpp
if (false == m_Visited[iGoalIndex])
    return false;

vector<int32_t> Path;
for (int32_t i = iGoalIndex; i != iStartIndex; i = m_ParentIndices[i])
    Path.push_back(i);
Path.push_back(iStartIndex);
reverse(Path.begin(), Path.end());
```

| 줄 | 설명 |
|---|---|
| `if (false == m_Visited[iGoalIndex]) return false;` | A*가 OpenList를 다 비웠는데 목표 셀을 꺼낸 적이 없다 = **갈 수 없는 곳**. 경로 없이 끝낸다 |
| `vector<int32_t> Path;` | 지나갈 셀 인덱스를 순서대로 담을 배열 |
| `for (i = iGoalIndex; i != iStartIndex; i = m_ParentIndices[i])` | 목표 셀에서 출발해서 "어디서 왔는지"를 따라 시작 셀까지 거슬러 올라간다 |
| `Path.push_back(i);` | 거슬러 오면서 만난 셀을 넣는다. 이때 순서는 **목표 → 시작 방향**이다 |
| `Path.push_back(iStartIndex);` | 루프가 시작 셀에 닿는 순간 멈춰서 시작 셀은 빠진다. 따로 넣는다 |
| `reverse(...)` | 뒤집어서 **시작 → 목표** 순서로 만든다. 포탈을 앞에서부터 만들어야 하기 때문이다 |

- **시작 셀을 빼먹으면:** 시작 셀 → 다음 셀로 넘어가는 **첫 번째 문이 안 만들어진다.** 첫 구간에서 모서리를 가로지르는 경로가 나온다.
- `m_ParentIndices[i]`는 "i번 셀에 **어느 셀에서 왔는지**"다. 목표에서 시작하면 거꾸로만 따라갈 수 있다.
- 루프 조건이 `i != iStartIndex`라서 시작 셀은 안 들어간다. 그래서 루프 뒤에 따로 넣는다.
- 기존 코드는 셀 중점을 바로 `m_Route`에 `push_front` 했지만, Funnel은 **셀 순서 자체**가 필요하므로 `Path`에 인덱스만 모은 뒤 뒤집는다.

```
m_ParentIndices:  7 → 4,  4 → 2,  2 → 0(시작)
루프 결과       :  [7, 4, 2]  + 시작 0  =  [7, 4, 2, 0]
reverse        :  [0, 2, 4, 7]   ← 시작 → 목표 순서
```

---

#### ② 포탈 만들기
```cpp
vector<float3_t> Lefts, Rights;
float3_t vStart, vGoal;
XMStoreFloat3(&vStart, vStartPos);
XMStoreFloat3(&vGoal, vGoalPos);

Lefts.push_back(vStart);  Rights.push_back(vStart);        // 0번 문: 시작점
for (size_t i = 0; i + 1 < Path.size(); ++i)
{
    const auto& pCell = m_Cells[Path[i]];
    for (int32_t l = 0; l < ETOUI(CCell::LINE::END); ++l)
    {
        if (pCell->Get_NeighborIndex(l) != Path[i + 1])    // 다음 셀과 맞닿은 변인가?
            continue;

        // 시계방향 셀: 나가는 변의 시작점이 왼쪽, 끝점이 오른쪽
        float3_t vLeft, vRight;
        XMStoreFloat3(&vLeft,  pCell->Get_Point(CCell::POINT(l)));
        XMStoreFloat3(&vRight, pCell->Get_Point(CCell::POINT((l + 1) % 3)));

        Lefts.push_back(vLeft);  Rights.push_back(vRight);
        break;
    }
}
Lefts.push_back(vGoal);  Rights.push_back(vGoal);          // 마지막 문: 목표점
```

| 줄 | 설명 |
|---|---|
| `vector<float3_t> Lefts, Rights;` | 문의 왼쪽 끝점들, 오른쪽 끝점들. **같은 인덱스 = 같은 문**이다. `Lefts[3]`, `Rights[3]`이 3번 문 |
| `XMStoreFloat3(&vStart, vStartPos)` | 매개변수는 `vector_t`라서 `.x`, `.z`로 바로 못 읽는다. `Side`, `Same`에 쓰려고 `float3_t`로 바꿔둔다 |
| `Lefts.push_back(vStart); Rights.push_back(vStart);` | 0번 문 = (시작점, 시작점). **양쪽 다 vStart**여야 한다 |
| `for (i = 0; i + 1 < Path.size(); ++i)` | 셀 i와 셀 i+1 사이의 문을 만든다. 마지막 셀은 "다음 셀"이 없으므로 `i + 1 < size`까지만 돈다 |
| `const auto& pCell = m_Cells[Path[i]];` | 지금 셀. `shared_ptr` 복사(참조 카운트 증가)를 피하려고 참조로 받는다 |
| `for (l = 0; l < LINE::END; ++l)` | 삼각형의 변 3개(AB, BC, CA)를 하나씩 본다 |
| `if (Get_NeighborIndex(l) != Path[i + 1]) continue;` | 변 l 너머의 이웃이 다음 셀이 아니면 넘어간다. 맞으면 이 변이 **문**이다 |
| `Get_Point(CCell::POINT(l))` | 변 l의 시작점. 정수 l을 `POINT` enum으로 바꿔서 넘긴다 (AB→A, BC→B, CA→C) |
| `Get_Point(CCell::POINT((l + 1) % 3))` | 변 l의 끝점. `% 3`은 CA(2)의 끝점이 A(0)로 돌아오게 하려는 것 |
| `XMStoreFloat3(&vLeft, ...)` | `Get_Point`는 `vector_t`를 돌려주므로 `float3_t`로 꺼낸다 |
| `Lefts.push_back(vLeft); Rights.push_back(vRight);` | 문 하나 추가 |
| `break;` | 이웃은 한 변에서만 맞닿는다. 찾았으면 나머지 변은 볼 필요 없다 |
| `Lefts.push_back(vGoal); Rights.push_back(vGoal);` | 마지막 문 = (목표점, 목표점) |

```
Path    = [  0,      2,      4,      7  ]
            셀0 ─문1─ 셀2 ─문2─ 셀4 ─문3─ 셀7
문 배열 = [ 문0(시작), 문1, 문2, 문3, 문4(목표) ]   ← 셀 4개 → 문 5개
```
- `Path`의 **현재 셀(i)과 다음 셀(i+1)** 사이의 변이 문이다. 셀이 N개면 문은 N-1개, 여기에 시작/목표 문을 더해 **N+1개**가 된다.
- `Get_NeighborIndex(l) == Path[i+1]`인 `l`이 공유 변이다. `LINE l`의 끝점은 `POINT(l)`, `POINT((l+1)%3)`이다. (2장 표)
- **왜 시작점이 왼쪽인가:** 셀이 시계방향(A→B→C)이면 셀 내부는 각 변 진행 방향의 **오른쪽**에 있다. 셀 안에서 그 변을 바라보고 서면 변의 시작점은 왼손, 끝점은 오른손 쪽이 된다.

```
      A ────────► B      (위에서 내려다본 시계방향 셀, 변 AB로 나감)
        ↖       ↙
          ↖   ↙          셀 안에서 AB를 바라보면
            C            A = 왼쪽,  B = 오른쪽
```
- 시작/목표를 **크기 0짜리 문**(왼쪽 = 오른쪽 = 같은 점)으로 넣는 이유: Funnel 루프가 첫 문과 마지막 문을 특별 취급하지 않아도 되게 하려는 것이다.

---

#### ③ Funnel
```cpp
float3_t vApex = vStart, vLeft = vStart, vRight = vStart;  // 꼭대기, 왼쪽 다리 끝, 오른쪽 다리 끝
size_t   iApex = 0,      iLeft = 0,      iRight = 0;       // 각각이 몇 번 문에서 왔는지

for (size_t i = 1; i < Lefts.size(); ++i)
{
    const float3_t& vNewLeft  = Lefts[i];
    const float3_t& vNewRight = Rights[i];

    // ---------- 오른쪽 다리 ----------
    if (Side(vApex, vRight, vNewRight) <= 0.f)                 // (a) 새 오른쪽 끝이 안쪽인가?
    {
        if (Same(vApex, vRight) || Side(vApex, vLeft, vNewRight) > 0.f)  // (b) 왼쪽 다리를 안 넘었나?
        {
            vRight = vNewRight;  iRight = i;                   // (c) 좁힌다
        }
        else
        {
            m_Route.push_back(vLeft);                          // (d) 왼쪽 꼭짓점에서 꺾인다
            vApex = vLeft;            iApex = iLeft;
            vLeft = vRight = vApex;   iLeft = iRight = iApex;  // 다리 길이 0으로 초기화
            i = iApex;                                         // ++i 되어 iApex+1번 문부터 다시
            continue;
        }
    }

    // ---------- 왼쪽 다리 (좌우 대칭) ----------
    if (Side(vApex, vLeft, vNewLeft) >= 0.f)
    {
        if (Same(vApex, vLeft) || Side(vApex, vRight, vNewLeft) < 0.f)
        {
            vLeft = vNewLeft;  iLeft = i;
        }
        else
        {
            m_Route.push_back(vRight);                         // 오른쪽 꼭짓점에서 꺾인다
            vApex = vRight;           iApex = iRight;
            vLeft = vRight = vApex;   iLeft = iRight = iApex;
            i = iApex;
            continue;
        }
    }
}

// 마지막 문(목표점)에서 이미 목표가 들어갔을 수 있으므로 중복 방지
if (m_Route.empty() || false == Same(m_Route.back(), vGoal))
    m_Route.push_back(vGoal);
return true;
```

##### 변수
| 변수 | 의미 |
|---|---|
| `vApex` | 마지막으로 확정된 위치. 깔때기의 꼭대기 |
| `vLeft`, `vRight` | 왼쪽/오른쪽 다리의 끝점. 다리 = `vApex → vLeft`, `vApex → vRight` |
| `iApex`, `iLeft`, `iRight` | 위 점들이 **몇 번 문**에서 왔는지. 꺾였을 때 어디서부터 다시 볼지 정하는 데만 쓴다 |

##### 줄별 설명
| 줄 | 설명 |
|---|---|
| `vApex = vLeft = vRight = vStart` | 처음엔 꼭대기와 두 다리 끝이 모두 시작점이다. 다리 길이 0인 깔때기에서 출발한다 |
| `iApex = iLeft = iRight = 0` | 셋 다 0번 문(시작점 문)에서 왔다 |
| `for (i = 1; i < Lefts.size(); ++i)` | 0번 문은 이미 초기값으로 썼으니 1번 문부터 본다. 마지막 문(목표)까지 간다 |
| `vNewLeft = Lefts[i]`, `vNewRight = Rights[i]` | 이번에 볼 문의 왼쪽/오른쪽 끝. 복사하지 않고 참조로 받는다 |
| 오른쪽 블록 `if (Side(...) <= 0.f)` | 아래 (a)~(d) 표 |
| `continue;` (오른쪽 꺾임 후) | 꺾였으면 Apex가 바뀌었으므로 **왼쪽 블록은 건너뛰고** 새 Apex 기준으로 처음부터 다시 본다 |
| 왼쪽 블록 `if (Side(vApex, vLeft, vNewLeft) >= 0.f)` | 새 왼쪽 끝이 왼쪽 다리보다 **오른쪽(= 안쪽)**인가. 오른쪽 블록과 부등호가 반대 |
| `Same(vApex, vLeft)` | 왼쪽 다리 길이가 0이면 무조건 받는다 |
| `Side(vApex, vRight, vNewLeft) < 0.f` | 새 왼쪽 끝이 아직 오른쪽 다리의 **왼쪽**에 있다 = 교차 안 함 |
| `vLeft = vNewLeft; iLeft = i;` | 왼쪽 다리를 좁힌다 |
| `m_Route.push_back(vRight);` | 왼쪽이 오른쪽 다리를 넘었다 → **오른쪽 다리 끝**이 꺾이는 점 |
| `vApex = vRight; iApex = iRight;` | 꺾인 점이 새 꼭대기. 오른쪽 다리 끝이 몇 번 문에서 왔는지도 같이 옮긴다 |
| `vLeft = vRight = vApex; iLeft = iRight = iApex;` | 새 꼭대기에서 다리 길이 0으로 다시 시작 |
| `i = iApex;` | `for`의 `++i` 때문에 다음 반복은 `iApex + 1`번 문부터다 |
| `if (m_Route.empty() \|\| !Same(m_Route.back(), vGoal))` | 마지막 문에서 이미 목표점이 꺾이는 점으로 들어갔을 수 있다. 같은 점이 두 번 들어가지 않게 확인한다 |
| `m_Route.push_back(vGoal);` | 경로의 마지막은 항상 플레이어 위치 |

##### 꺾일 때 상태 변화 (오른쪽 블록에서 꺾이는 경우)
```
꺾이기 전                         꺾인 후
  vLeft  = L (k번 문)              m_Route += L
  vRight = 새 R이 L을 넘음   →     vApex  = L,  iApex  = k
  vApex  = A                       vLeft  = L,  iLeft  = k
                                   vRight = L,  iRight = k
                                   i = k  →  다음 반복은 k+1번 문
```
- 꺾인 점(L)보다 **뒤에 있던 문들**(k+1 ~ i)은 옛 Apex(A) 기준으로 판정했던 것이라 다시 봐야 한다. 그래서 `i`를 되돌린다.

##### 오른쪽 다리 한 번 처리할 때
| 단계 | 조건 | 의미 |
|---|---|---|
| (a) | `Side(Apex, 오른다리, 새R) <= 0` | 새 R이 오른쪽 다리의 **왼쪽 = 안쪽**이다. 거짓이면 바깥이라 넓어지는 쪽이므로 무시 |
| (b) | `Same(Apex, 오른다리)` | 다리 길이가 0(시작 직후, 방금 꺾임). 비교 기준이 없으니 무조건 받는다 |
| (b) | `Side(Apex, 왼다리, 새R) > 0` | 새 R이 아직 왼쪽 다리의 **오른쪽**. 교차하지 않았다 |
| (c) | (b)가 참 | 오른쪽 다리를 새 R로 좁힌다 |
| (d) | (b)가 거짓 | 새 R이 왼쪽 다리를 **넘어갔다**. Apex에서 직선으로 못 간다 → 왼쪽 다리 끝을 돌아야 한다 |

- (d)에서 **왼쪽 다리 끝**을 경로에 넣는 이유: 오른쪽이 왼쪽을 넘었다는 건 길이 왼쪽 다리 끝 모서리를 감아 돈다는 뜻이다. 그 모서리가 실이 걸리는 점이다.
- 꺾인 뒤 `i = iApex`: 새 Apex가 나왔던 문 **바로 다음 문**부터 새 꼭대기 기준으로 다시 본다. 그 사이 문들은 새 Apex 기준으로 다시 판정해야 하기 때문이다.
- 왼쪽 다리는 부등호와 좌우만 반대다.

> **주의 — 다리 끝을 `Lefts[iLeft]`로 쓰면 안 된다.** 꺾인 직후 다리 끝은 Apex 자신인데, Apex가 오른쪽 꼭짓점에서 왔다면 `Lefts[iApex]`는 그 문의 **왼쪽 끝**(다른 점)이다. 그래서 `vLeft`, `vRight`를 점으로 따로 들고 있어야 한다.
>
> **`Same()`으로 비교하는 이유:** 꺾인 꼭짓점은 다음 문들의 끝점과 **같은 정점**인 경우가 많다(한 정점을 여러 삼각형이 공유). 인덱스가 달라도 점이 같으면 다리 길이가 0이므로 점으로 비교한다.

---

#### 손으로 따라가 보기
오른쪽으로 꺾이는 통로 예시 (x = 오른쪽, z = 앞).

```
 z
 6 |              L3
 5 | L2               ★G(6,5)
 4 |       R2 ●  R3
 3 |
 2 | L1    R1
 1 |
 0 | S
   +--------------------- x
    -1  0  1  2  3  4  5  6
```

| 문 | Left | Right |
|---|---|---|
| 0 | S(0,0) | S(0,0) |
| 1 | (-1,2) | (2,2) |
| 2 | (-1,5) | (2,4) |
| 3 | (4,6) | (4,4) |
| 4 | G(6,5) | G(6,5) |

정답 예상: S에서 G로 직선은 1번 문 오른쪽 밖으로 나가므로 막힌다. **R2(2,4) 모서리**만 돌면 된다.

| i | Apex | 오른쪽 처리 | 왼쪽 처리 | 결과 |
|---|---|---|---|---|
| 1 | S | 다리 길이 0 → R=(2,2) | 다리 길이 0 → L=(-1,2) | 깔때기 생성 |
| 2 | S | `Side(S,(2,2),(2,4))=-4` 안쪽, `Side(S,(-1,2),(2,4))=8>0` 교차 없음 → R=(2,4) | `Side(S,(-1,2),(-1,5))=3` 안쪽, `Side(S,(2,4),(-1,5))=-14<0` → L=(-1,5) | 깔때기 좁아짐 |
| 3 | S | `Side(S,(2,4),(4,4))=8>0` 바깥 → 무시 | `Side(S,(-1,5),(4,6))=26` 안쪽, `Side(S,(2,4),(4,6))=4` **<0 아님 → 교차** | **(2,4) 경로 추가**, Apex=(2,4), i=2→3 |
| 3 | (2,4) | 다리 길이 0 → R=(4,4) | 다리 길이 0 → L=(4,6) | 새 깔때기 |
| 4 | (2,4) | `Side(A,(4,4),G)=-2` 안쪽, `Side(A,(4,6),G)=6>0` → R=G | `Side(A,(4,6),G)=6` 안쪽, `Side(A,G,G)=0` <0 아님 → 교차 | G 경로 추가 |

- 최종 `m_Route = [(2,4), G]` → 예상과 같다.
- 마지막 줄처럼 목표 문에서 G가 이미 들어갈 수 있다. 그래서 루프 뒤에서 `Same()`으로 **중복을 막고** 목표를 넣는다.
- `m_Route`에 시작점은 들어가지 않는다. 몬스터가 이미 시작점에 있기 때문이다.

### 6-4. Transform::Follow_Route
플레이어 위치(`vTargetPos`)를 받아서 넘긴다. 셀이 크기 때문에 **셀이 바뀔 때만** 갱신하면 부족하다. 플레이어가 일정 거리 이상 움직였을 때도 다시 만든다.

#### Transform.h
```cpp
void    Follow_Route(int32_t iGoalIndex, fvector_t vTargetPos, f32_t fDeltaTime,
                     shared_ptr<CNavigation> pNavigation, f32_t fArriveDistance = 0.3f);
```

| 매개변수 | 의미 |
|---|---|
| `iGoalIndex` | 플레이어가 있는 셀 인덱스 (플레이어 Navigation의 `Get_CurrentCellIndex()`) |
| `vTargetPos` | 플레이어 위치. `Make_Route`의 목표점이 된다 |
| `fDeltaTime` | 이동량 계산용 |
| `pNavigation` | **몬스터 자신의** Navigation. 경로(`m_Route`)를 이 컴포넌트가 들고 있다 |
| `fArriveDistance` | 경유점에 이만큼 가까워지면 도착으로 보고 다음 경유점으로 넘어간다 |

#### Transform.cpp
```cpp
void CTransform::Follow_Route(int32_t iGoalIndex, fvector_t vTargetPos, f32_t fDeltaTime,
                              shared_ptr<CNavigation> pNavigation, f32_t fArriveDistance)
{
    if (nullptr == pNavigation)
        return;

    // 목표 셀이 바뀌었을 때 + 플레이어가 0.5 이동했을 때 Route 다시 만들기
    if (iGoalIndex != pNavigation->Get_RoutGoalIndex() ||
        XMVectorGetX(XMVector3LengthSq(vTargetPos - XMLoadFloat3(&m_vLastRouteTarget))) > 0.5f * 0.5f)
    {
        pNavigation->Make_Route(iGoalIndex, Get_State(STATE::POSITION), vTargetPos);
        XMStoreFloat3(&m_vLastRouteTarget, vTargetPos);
    }

    list<float3_t>& Route = pNavigation->Get_Route();
    if (true == Route.empty())          // 도착했거나 갈 수 없는 경우
        return;

    // 다음 경유지를 꺼내고 Y값을 내 높이로 맞춘다
    vector_t vGoal = XMLoadFloat3(&Route.front());
    vector_t vPos  = Get_State(STATE::POSITION);
    vGoal = XMVectorSetY(XMVectorSetW(vGoal, 1.f), XMVectorGetY(vPos));

    // 경유지 근처에 왔다면 다음 경유지로 넘어간다
    if (XMVectorGetX(XMVector3Length(vGoal - vPos)) <= fArriveDistance)
    {
        Route.pop_front();
        return;
    }

    // 경유지를 바라보면서 이동한다
    LookAt(vGoal);
    Move_To(vGoal, fDeltaTime, fArriveDistance, pNavigation);

    Set_State(STATE::POSITION, pNavigation->On_Navigation(Get_State(STATE::POSITION)));
}
```

| 줄 | 설명 |
|---|---|
| `if (nullptr == pNavigation) return;` | 네비가 없으면 경로를 따라갈 수 없다 |
| `iGoalIndex != Get_RoutGoalIndex()` | 플레이어가 **다른 셀로 넘어갔다**. 지금 경로의 목표 셀이 틀렸으니 다시 만든다 |
| `XMVector3LengthSq(...) > 0.5f * 0.5f` | 같은 셀 안에서도 플레이어가 **0.5 넘게 움직였다**. 셀이 크면 같은 셀 안에서도 한참 움직일 수 있다 |
| `LengthSq`와 `0.5f * 0.5f` | 거리 제곱끼리 비교한다. `Length`는 제곱근을 계산해야 하는데, 크기 비교만 할 거라면 제곱끼리 비교해도 결과가 같고 더 싸다 |
| `Make_Route(iGoalIndex, 내 위치, 플레이어 위치)` | A* + Funnel로 경로를 새로 만든다 |
| `XMStoreFloat3(&m_vLastRouteTarget, vTargetPos)` | 이번 경로를 만들 때 플레이어가 어디 있었는지 기억한다. 다음 프레임의 0.5 비교 기준 |
| `list<float3_t>& Route = Get_Route()` | **참조**로 받는다. 아래 `pop_front()`가 Navigation이 들고 있는 실제 경로에서 지워야 하기 때문이다 |
| `if (Route.empty()) return;` | 경유점을 다 지났거나(도착), `Make_Route`가 실패해서 비어 있다 |
| `XMLoadFloat3(&Route.front())` | 다음에 갈 경유점 |
| `XMVectorSetW(vGoal, 1.f)` | `XMLoadFloat3`는 W를 0으로 채운다. 위치 벡터라서 W를 1로 맞춘다 |
| `XMVectorSetY(..., XMVectorGetY(vPos))` | 경유점 높이를 **내 높이**로 맞춘다. 높이 차이 때문에 거리가 멀게 나오거나 `LookAt`이 위아래로 기울어지는 걸 막는다 |
| `XMVector3Length(vGoal - vPos) <= fArriveDistance` | 경유점에 충분히 가까워졌다 |
| `Route.pop_front(); return;` | 이 경유점은 끝. 다음 프레임부터 다음 경유점으로 간다 |
| `LookAt(vGoal)` | 경유점 방향으로 몸을 돌린다 |
| `Move_To(...)` | 경유점 쪽으로 이동. 네비메시 밖으로 나가면 `Can_Move`가 막고 슬라이딩한다 |
| `On_Navigation(...)` | 이동 후 위치의 Y를 **현재 셀의 높이**로 붙인다 |

#### Wolf.cpp — 호출
```cpp
vector_t vPlayerPos = pTargetTransform->Get_State(STATE::POSITION);
...
m_pTransformCom->Follow_Route(pTargetNavigation->Get_CurrentCellIndex(), vPlayerPos, fDeltaTime, m_pNavigationCom);
```
| 인자 | 어디서 오나 |
|---|---|
| `pTargetNavigation->Get_CurrentCellIndex()` | **플레이어** Navigation의 현재 셀 |
| `vPlayerPos` | **플레이어** Transform의 위치 |
| `m_pNavigationCom` | **늑대 자신의** Navigation (경로를 들고 있음) |

- 셀 개수가 적으면 A*가 가볍다. 0.1~0.2초마다 그냥 다시 계산해도 괜찮다.

#### m_vLastRouteTarget
`CTransform` 멤버로 추가한다.
```cpp
float3_t    m_vLastRouteTarget = {};
```
- **마지막으로 경로를 만들 때 플레이어가 있던 위치**다.
- `Make_Route` 호출 직후, 같은 `if` 블록 안에서만 갱신한다.
- 매 프레임 갱신하면 거리가 항상 0에 가까워져서 거리 조건이 의미가 없어진다. 결국 셀이 바뀔 때만 다시 만드는 원래 문제로 돌아간다.
- 첫 프레임은 `Get_RoutGoalIndex()`가 -1이라 첫 번째 조건으로 무조건 경로를 만든다. 그래서 초기값은 `{}`여도 된다.

| 프레임 | 플레이어 이동량 (마지막 경로 기준) | 동작 |
|---|---|---|
| 1 | 첫 프레임 (`RoutGoalIndex == -1`) | 경로 생성, 위치 저장 |
| 2~10 | 0.5 이하 | 기존 경로 유지, **갱신 안 함** |
| 11 | 0.5 초과 | 경로 재생성, 위치 다시 저장 |
| ... | 플레이어가 다른 셀로 이동 | 거리와 상관없이 재생성, 위치 저장 |

---

## 7. 코드 읽는 법 요약
| 코드 | 의미 |
|---|---|
| `Same(vApex, vRight)` | 다리 길이가 0인 상태(시작 직후 or 방금 꺾임). 비교할 다리가 없으니 무조건 갱신 |
| `else` 블록 | 다리 교차 → 반대쪽 다리 끝이 꺾이는 점. 경로에 넣고 거기서 다시 시작 |
| `i = iApex; continue;` | `for`의 `++i` 때문에 **새 Apex가 있던 문의 다음 문**부터 다시 검사 |
| `Lefts/Rights[0]`, `[N]` | 시작점/목표점. 크기 0짜리 문이라 첫 문과 마지막 문 처리가 따로 필요 없다 |

---

## 8. 결과가 이상할 때
| 증상 | 원인 / 해결 |
|---|---|
| 경로가 벽 쪽으로 튀거나 엉뚱한 꼭짓점을 찍는다 | 포탈의 좌/우가 뒤집힌 것. 맵툴에서 셀 점을 시계방향으로 찍었는지 확인한다. (2. 포탈의 왼쪽/오른쪽) |
| 모서리를 너무 바짝 돌아서 벽에 걸리고 미끄러진다 | Funnel 경로는 꼭짓점을 정확히 밟는다. 포탈 만들 때 `vLeft`, `vRight`를 서로를 향해 **몬스터 반지름만큼** 당겨준다. |
| 플레이어 몸에 파고든다 | `fArriveDistance`(기본 0.3)가 너무 작다. 마지막 경유점만 공격 사거리만큼 일찍 멈추게 한다. |
| 플레이어가 움직여도 안 따라온다 | `Follow_Route` 갱신 조건이 셀 인덱스만 보고 있는지 확인한다. (6-4) |
| 몬스터가 갔다가 되돌아오는 경유점이 생긴다 | 포탈 양 끝을 고정 0.4씩 깎아서 짧은 포탈의 좌우가 뒤집혔다. (9-1) |
| 길이 뚫려 있는데 나무/장애물을 끼고 돌아온다 | A*가 셀 중심 거리로 비용을 재서 통로(셀 순서)를 잘못 골랐다. Funnel로는 못 고친다. (9-2) |

---

## 9. 추가 개선 — 돌아오는 늑대 문제 (ZeroZone)

### 9-0. 문제 상황
- ZeroZone에서 늑대가 플레이어 쪽으로 오다가 **옆으로 빠졌다가 되돌아오거나**, 플레이어 쪽에 메시가 뚫려 있는데도 **나무를 끼고 돌아온다.**
- 원인은 두 가지였다. 둘 다 `Navigation.cpp` `Make_Route` 안이다.

| 원인 | 어느 단계 | 증상 |
|---|---|---|
| 포탈 깎기가 고정 0.4라서 짧은 포탈의 좌우가 뒤집힘 | ② 포탈 만들기 | 경로에 뒤쪽 경유점이 생겨서 갔다가 되돌아온다 |
| A* 비용을 셀 **중심점** 거리로 계산 | A* (① 이전) | 길쭉한 삼각형 때문에 엉뚱한 통로를 골라서 돌아간다 |

> Funnel은 **A*가 고른 통로 안에서만** 실을 당긴다. 통로 자체가 돌아가 있으면 Funnel이 아무리 정확해도 경로는 돌아간다. 그래서 9-2는 Funnel이 아니라 **A*를 고쳐야** 한다.

---

### 9-1. 포탈 깎기를 포탈 길이에 맞추기
8장 표의 "모서리를 너무 바짝 돈다" 해결책으로 포탈 양 끝을 0.4씩 안쪽으로 당겨놨었다.

```cpp
// 기존: 길이와 상관없이 0.4
vector_t vOffset = XMVector3Normalize(vB - vA) * 0.4f;
XMStoreFloat3(&vLeft,  vA + vOffset);
XMStoreFloat3(&vRight, vB - vOffset);
```

#### 무엇이 문제인가
포탈 길이가 0.8보다 짧으면 **왼쪽 점이 오른쪽 점을 지나쳐서 좌우가 바뀐다.**

```
포탈 길이 0.3 (A ──── B)
  vLeft  = A + 0.4 → B를 0.1 지나침
  vRight = B - 0.4 → A를 0.1 지나침

        vRight   A ─── B   vLeft      ← 좌우가 뒤집힌 포탈
```

- Funnel은 "Left는 왼쪽, Right는 오른쪽"이라고 믿고 `Side`로 판정한다. 뒤집힌 포탈이 들어오면 **다리 교차**로 잘못 판단해서 필요 없는 꼭짓점을 경로에 넣는다.
- 이 꼭짓점이 늑대 **뒤쪽**에 찍히면 늑대가 그쪽으로 갔다가 되돌아온다.
- ZeroZone 네비메시는 포탈의 **25.4%(4957개)가 0.8보다 짧았다.** (중간값 2.17, 최솟값 0.003)

#### 수정
```cpp
vector_t vEdge   = vB - vA;
vector_t vOffset = XMVector3Normalize(vEdge) * min(0.4f, XMVectorGetX(XMVector3Length(vEdge)) * 0.45f);
XMStoreFloat3(&vLeft,  vA + vOffset);
XMStoreFloat3(&vRight, vB - vOffset);
```

| 포탈 길이 | 깎는 양 | 남는 폭 |
|---|---|---|
| 0.3 | 0.135 (길이×0.45) | 0.03 → 좌우 유지 |
| 0.8 | 0.36 | 0.08 |
| 2.0 | 0.4 (상한) | 1.2 |
| 10.0 | 0.4 (상한) | 9.2 |

- 기본은 0.4를 유지하고, **짧은 포탈만** 덜 깎는다. 0.45 < 0.5라서 양쪽을 깎아도 절대 서로를 지나치지 않는다.

#### 정규화만 빼면 안 되나? (`(vB - vA) * 0.4f`)
| 깎는 양 | 뒤로 가는 경유점이 생긴 경로 (400쌍) | 직선 대비 길이 |
|---|---|---|
| 0.4 고정 (기존) | 36 | 1.16배 |
| `min(0.4, 길이*0.45)` | **3** | **1.12배** |
| 길이×0.4 (정규화 제거) | 17 | 1.19배 |

- 정규화를 빼면 **길이의 40%**를 양쪽에서 깎는다. 뒤집히지는 않지만 긴 포탈이 가운데 20%만 남는다. 6.7m 포탈이면 1.3m만 남는다.
- 넓은 공터에서도 포탈 한가운데를 꼭 지나야 해서 **지그재그**가 된다.
- 0.4를 깎는 원래 목적은 "벽 모서리에서 일정 거리 띄우기"다. 그러니 **기본 0.4, 짧을 때만 줄이기**가 맞다.

---

### 9-2. A* 비용을 경계선 중점 기준으로 계산하기

#### A*의 G와 H 복습
| 값 | 의미 |
|---|---|
| G | 출발점에서 이 셀까지 **실제로 걸어온 거리** |
| H | 이 셀에서 목표까지 **남은 거리 추정** (직선거리) |
| G + H | 이 값이 작은 셀부터 넓혀간다 |

→ **G를 얼마나 실제 걸음에 가깝게 재느냐**가 어떤 통로를 고를지 결정한다.

#### 기존: 셀 중심점 → 셀 중심점
```cpp
f32_t fCost_NewG = m_Costs_G[iCurIndex] + Compute_Distance(iCurIndex, iNeighborIndex);
// Compute_Distance = 두 삼각형 중심점(Get_Center) 사이 거리
f32_t fCost_H    = Compute_Distance(iNeighborIndex, iGoalIndex);
```
"옆 셀로 가면 **두 셀의 중심점 사이 거리**만큼 걷는다"고 본다. 삼각형이 고른 정삼각형이면 꽤 정확하다.

#### 무엇이 문제인가
ZeroZone은 나무 구멍 꼭짓점에서 **아주 길고 가는 삼각형**이 부채꼴로 뻗어 있다.

```
늑대 ●───────────────────────────────▶ 플레이어
     ▲ 실제로는 이 삼각형의 끝부분만 1~2m 스친다

     ◆ ← 그런데 중심점은 몇 m 떨어진 여기
```

- 늑대는 길쭉한 삼각형의 **끝만 스쳐** 지나가는데, A*는 **중심점까지 갔다 오는** 거리로 계산한다.
- 그래서 뚫린 직선 길을 **비싸다고 착각**하고, 중심점이 마침 가까운 삼각형들을 따라 **돌아가는 통로**를 고른다.
- Funnel은 그 통로 안에서만 당기므로 경로가 돌아간다. → "나무를 끼고 돌아온다"

#### 수정: 들어온 경계선 중점 → 나갈 경계선 중점
늑대는 셀 중심을 지나지 않는다. **셀과 셀이 맞닿은 경계선(= 포탈)을 반드시 통과**한다. 그러니 경계선 위의 점끼리 재면 실제 걸음에 가까워진다.

```
기존:   중심점 ◆ ─────── ◆ 중심점          (실제로 안 밟는 점끼리)
수정:   입구 ● ──── |경계선 중점|          (실제로 지나는 선 위의 점끼리)

늑대 ● ──▶ |중점1| ──▶ |중점2| ──▶ |중점3| ──▶ ● 플레이어
          셀A→셀B    셀B→셀C    셀C→셀D
```

- 셀마다 **"이 셀에 들어온 위치"(입구, `EntryPos`)** 를 기억한다. 출발 셀의 입구는 늑대 위치다.
- 옆 셀로 가는 비용 = **현재 셀 입구 → 둘이 맞닿은 경계선의 중점**
- 그 경계선 중점이 **옆 셀의 입구**가 된다.
- 그래서 G는 **경계선 중점들을 이어서 걸은 꺾은선의 길이**가 된다.
- H도 셀 중심이 아니라 **경계선 중점 → 목표 위치** 직선거리로 잰다.

#### 코드
```cpp
// [추가] 셀마다 "들어온 위치"를 저장할 배열
vector<float3_t> EntryPos(m_Cells.size());
XMStoreFloat3(&EntryPos[iStartIndex], vStartPos);      // 출발 셀의 입구 = 몬스터 위치

m_Costs_G[iStartIndex] = 0.f;
// [변경] 첫 H도 실제 위치 기준
OpenList.push({ XMVectorGetX(XMVector3Length(vGoalPos - vStartPos)), iStartIndex });

while (false == OpenList.empty())
{
    ...
    for (uint32_t i = 0; i < ETOUI(CCell::LINE::END); ++i)
    {
        int32_t iNeighborIndex = m_Cells[iCurIndex]->Get_NeighborIndex(i);
        if (-1 == iNeighborIndex || true == m_Visited[iNeighborIndex] || false == m_Cells[iNeighborIndex]->Get_Active())
            continue;

        // [추가] 현재 셀과 이웃 셀이 맞닿은 변 i의 중점
        vector_t vA   = m_Cells[iCurIndex]->Get_Point(CCell::POINT(i));
        vector_t vB   = m_Cells[iCurIndex]->Get_Point(CCell::POINT((i + 1) % 3));
        vector_t vMid = (vA + vB) * 0.5f;

        // [변경] 비용 = 현재 셀 입구 → 경계선 중점
        f32_t fCost_NewG = m_Costs_G[iCurIndex]
                         + XMVectorGetX(XMVector3Length(vMid - XMLoadFloat3(&EntryPos[iCurIndex])));

        if (fCost_NewG < m_Costs_G[iNeighborIndex])
        {
            m_Costs_G[iNeighborIndex]       = fCost_NewG;
            m_ParentIndices[iNeighborIndex] = iCurIndex;
            XMStoreFloat3(&EntryPos[iNeighborIndex], vMid);    // [추가] 이웃 셀의 입구 = 경계선 중점

            // [변경] H = 경계선 중점 → 목표 위치
            f32_t fCost_H = XMVectorGetX(XMVector3Length(vGoalPos - vMid));
            OpenList.push({ fCost_NewG + fCost_H, iNeighborIndex });
        }
    }
}
```

| 줄 | 설명 |
|---|---|
| `vector<float3_t> EntryPos(m_Cells.size())` | 셀 인덱스별 입구 위치. A* 한 번 돌 때만 쓴다 |
| `EntryPos[iStartIndex] = vStartPos` | 출발 셀은 경계선을 넘어 들어온 게 아니므로 몬스터 위치가 입구다 |
| `Get_Point(POINT(i))`, `POINT((i+1)%3)` | 변 i의 양 끝점. 2장의 LINE/POINT 대응 표와 같다 |
| `vMid = (vA + vB) * 0.5f` | 두 셀이 맞닿은 경계선의 중점 |
| `vMid - EntryPos[iCurIndex]` | 현재 셀에 들어온 위치에서 나갈 경계선 중점까지 = 이 셀 안에서 걷는 거리 |
| `if (fCost_NewG < m_Costs_G[...])` | 더 짧은 길을 찾았을 때만 갱신한다 |
| `EntryPos[iNeighborIndex] = vMid` | **G, 부모와 함께 입구도 같이 덮어쓴다.** 같은 셀이라도 어느 쪽에서 들어왔느냐에 따라 입구가 달라지기 때문이다 |
| `fCost_H = |vGoalPos - vMid|` | 남은 거리 추정. 직선거리는 실제 거리보다 **절대 길지 않으므로** A*가 좋은 길을 버리지 않는다 |

- 기존 `Compute_Distance`(중심점끼리)는 A*에서 더 이상 쓰지 않는다.
- **경계선 중점은 A* 비용 계산에만 쓴다.** 실제 경로 점은 여전히 Funnel이 포탈(깎은 양 끝점)을 보고 만든다.
- 그래서 바뀌는 건 **"어떤 셀들을 지나갈지(Path)"** 뿐이고, ① 경로 복원, ② 포탈 만들기, ③ Funnel, `Follow_Route`는 그대로다.

#### 전체 흐름
| 단계 | 하는 일 | 이번에 바뀌었나 |
|---|---|---|
| A* | 경계선 중점 기준 G/H로 탐색, 목표 셀 도착 시 종료 | **바뀜 (9-2)** |
| ① Path | `m_ParentIndices`를 거꾸로 따라가 셀 번호 모으고 뒤집기 | 그대로 |
| ② 포탈 | 맞닿은 변 양 끝을 `min(0.4, 길이*0.45)`만큼 깎기 | **바뀜 (9-1)** |
| ③ Funnel | 꺾이는 꼭짓점만 `m_Route`에 넣고 마지막에 목표점 | 그대로 |
| `Follow_Route` | 앞 경유점으로 이동, 0.3 안에 오면 `pop_front` | 그대로 |

#### 효과 (ZeroZone 실제 네비메시로 시뮬레이션)
스크린샷 구역에서 늑대-플레이어 4~16m 거리 250쌍을 **실제 최단 경로**와 비교했다.

| A* 비용 | 최단 경로보다 1m 이상 돌아간 경우 |
|---|---|
| 셀 중심점 (기존) | 58 / 250 (23%) |
| 경계선 중점 (수정) | **15 / 250 (6%)** |

| 사례 | 최단 | 기존 | 수정 |
|---|---|---|---|
| 늑대 (44.2,-200.5) → 플레이어 (48.3,-194.6) | 7.2 | 16.4 | 7.2 |
| 늑대 (52.0,-191.6) → 플레이어 (42.6,-200.8) | 13.2 | 19.1 | 13.2 |

---

### 9-3. 네비메시를 다시 만들면 코드는 안 고쳐도 되나?
아니다. 둘은 서로 대신하지 못하고 **같이 하면 가장 좋다.**

| | 효과 | 작업량 |
|---|---|---|
| A* 비용 수정 (9-2) | 23% → 6% (확인함) | 몇 줄 |
| 네비메시 재생성 (삼각형을 덜 길쭉하게) | 남은 6%를 더 줄일 것으로 **예상** (측정 안 함) | 생성 도구 수정 + 재생성 |

- 셀 중심점 거리는 **근본적으로 근사값**이라, 삼각형이 고르게 나와도 가끔 돌아간다.
- 삼각형을 잘게 나누면 셀 수가 늘어서 A*가 무거워진다.
- 나무 구멍 주변에는 짧은 포탈이 생길 수밖에 없으니 **9-1도 계속 필요하다.**
- 순서: 코드 먼저 고치고 → 그래도 거슬리면 네비메시 재생성.

---

## 10. 참고
- 원본: Mikko Mononen, *Simple Stupid Funnel Algorithm* (Recast/Detour 제작자)
- 높이(Y)는 Funnel에서 무시한다. `Follow_Route`가 목표 Y를 현재 Y로 맞추고, 이동 후 `On_Navigation`으로 셀 높이에 붙이므로 그대로 동작한다.
