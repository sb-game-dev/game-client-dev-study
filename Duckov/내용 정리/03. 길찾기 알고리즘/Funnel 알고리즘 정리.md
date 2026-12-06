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

### 6-1. Navigation.h
시작 위치와 목표(플레이어) 위치를 받도록 바꾼다.
```cpp
public:
    bool_t  Make_Route(int32_t iGoalIndex, fvector_t vStartPos, fvector_t vGoalPos);
```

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

### 6-3. Navigation.cpp — A* 이후 (기존 부모 추적 루프를 교체)
```cpp
if (false == m_Visited[iGoalIndex])
    return false;

// 1. 셀 경로 (시작 → 목표 순서)
vector<int32_t> Path;
for (int32_t i = iGoalIndex; i != iStartIndex; i = m_ParentIndices[i])
    Path.push_back(i);
Path.push_back(iStartIndex);
reverse(Path.begin(), Path.end());

// 2. 포탈 만들기
vector<float3_t> Lefts, Rights;
float3_t vStart, vGoal;
XMStoreFloat3(&vStart, vStartPos);
XMStoreFloat3(&vGoal, vGoalPos);

Lefts.push_back(vStart);  Rights.push_back(vStart);
for (size_t i = 0; i + 1 < Path.size(); ++i)
{
    const auto& pCell = m_Cells[Path[i]];
    for (int32_t l = 0; l < ETOUI(CCell::LINE::END); ++l)
    {
        if (pCell->Get_NeighborIndex(l) != Path[i + 1])
            continue;

        // 시계방향 셀: 나가는 변의 시작점이 왼쪽, 끝점이 오른쪽
        float3_t vLeft, vRight;
        XMStoreFloat3(&vLeft,  pCell->Get_Point(CCell::POINT(l)));
        XMStoreFloat3(&vRight, pCell->Get_Point(CCell::POINT((l + 1) % 3)));

        Lefts.push_back(vLeft);  Rights.push_back(vRight);
        break;
    }
}
Lefts.push_back(vGoal);  Rights.push_back(vGoal);

// 3. Funnel
size_t iApex = 0, iLeft = 0, iRight = 0;
for (size_t i = 1; i < Lefts.size(); ++i)
{
    // 마지막으로 꺾인 점이 Apex. 아직 없으면 시작점
    const float3_t vApex = m_Route.empty() ? vStart : m_Route.back();

    // 오른쪽 다리 좁히기
    if (Side(vApex, Rights[iRight], Rights[i]) <= 0.f)
    {
        if (iApex == iRight || Side(vApex, Lefts[iLeft], Rights[i]) > 0.f)
            iRight = i;                          // 그냥 좁힘
        else
        {
            m_Route.push_back(Lefts[iLeft]);     // 왼쪽 꼭짓점에서 꺾임
            iApex = iRight = iLeft;
            i = iApex;                           // 새 Apex 다음 문부터 다시
            continue;
        }
    }

    // 왼쪽 다리 좁히기 (대칭)
    if (Side(vApex, Lefts[iLeft], Lefts[i]) >= 0.f)
    {
        if (iApex == iLeft || Side(vApex, Rights[iRight], Lefts[i]) < 0.f)
            iLeft = i;
        else
        {
            m_Route.push_back(Rights[iRight]);   // 오른쪽 꼭짓점에서 꺾임
            iApex = iLeft = iRight;
            i = iApex;
            continue;
        }
    }
}
m_Route.push_back(vGoal);   // 마지막은 플레이어 실제 위치
return true;
```

> `m_Route`는 `Make_Route` 시작에서 `clear()` 되므로 **비어 있으면 아직 시작점이 Apex**라는 뜻이다. 그래서 Apex 위치를 따로 저장하지 않는다.

### 6-4. Transform::Follow_Route
플레이어 위치(`vTargetPos`)를 받아서 넘긴다. 셀이 크기 때문에 **셀이 바뀔 때만** 갱신하면 부족하다. 플레이어가 일정 거리 이상 움직였을 때도 다시 만든다.
```cpp
bool_t Follow_Route(int32_t iGoalIndex, fvector_t vTargetPos, f32_t fDeltaTime,
                    shared_ptr<CNavigation> pNavigation, f32_t fArriveDistance = 0.3f);

// 내부
if (iGoalIndex != pNavigation->Get_RoutGoalIndex() ||
    XMVectorGetX(XMVector3Length(vTargetPos - XMLoadFloat3(&m_vLastRouteTarget))) > 0.5f)
{
    pNavigation->Make_Route(iGoalIndex, Get_State(STATE::POSITION), vTargetPos);
    XMStoreFloat3(&m_vLastRouteTarget, vTargetPos);
}
```
- 셀 개수가 적으면 A*가 가볍다. 0.1~0.2초마다 그냥 다시 계산해도 괜찮다.
- `CWolf::Update`에서 플레이어 Transform의 `POSITION`을 넘겨준다.

---

## 7. 코드 읽는 법 요약
| 코드 | 의미 |
|---|---|
| `iApex == iRight` | 다리 길이가 0인 상태(시작 직후 or 방금 재시작). 비교할 다리가 없으니 무조건 갱신 |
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

---

## 9. 참고
- 원본: Mikko Mononen, *Simple Stupid Funnel Algorithm* (Recast/Detour 제작자)
- 높이(Y)는 Funnel에서 무시한다. `Follow_Route`가 목표 Y를 현재 Y로 맞추고, 이동 후 `On_Navigation`으로 셀 높이에 붙이므로 그대로 동작한다.
