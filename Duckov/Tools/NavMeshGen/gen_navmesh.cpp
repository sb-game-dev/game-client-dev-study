// 실내 레벨(연구실 등) 네비메쉬 자동 생성기
//   지형 모델(_Map.bin, 원점) + .map 의 모든 구조물을 복셀화(Recast 방식)해서
//   걸을 수 있는 바닥 -> 사각형 병합 -> 삼각형 셀 + 이웃 인덱스 (CNavigation 형식) 로 저장한다.
//
// 빌드 (x64 Native Tools 프롬프트):  cl /O2 /EHsc /std:c++17 gen_navmesh.cpp
// 사용:  gen_navmesh <Resource폴더> <지형.bin> <씬.map> <출력.data> [미리보기.png]
//   예)  gen_navmesh ../../Resource Levels/31_Level_JLab_1/31_Level_JLab_1_Map.bin SceneComplete/Lab1.map ../../Resource/SceneData/Lab1_NavMesh.data lab1.png
//
// 출력 형식 (CNavigation::Initialize_Prototype):
//   uint32 셀 수, 셀마다 float3 x3 (A,B,C) + int32 x3 (AB,BC,CA 이웃, 없으면 -1)
//   XZ 평면에서 시계 방향 (기존 ZeroZone/Base 네비메쉬와 같음)
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <queue>
using namespace std;

// ---------------- 파라미터 ----------------
static float CS = 0.2f;            // 칸 크기 (XZ)
static float CH = 0.05f;           // 높이 단위
static float AGENT_H = 1.5f;       // 머리 위 여유
static float AGENT_CLIMB = 0.4f;   // 계단 한 칸 높이
static float AGENT_R = 0.3f;       // 벽에서 떨어질 거리
static float SLOPE_DEG = 45.f;     // 걸을 수 있는 최대 경사
static float FLAT_TOL = 0.1f;      // 사각형 하나 안의 높이 차 허용
static int   MAX_RECT = 48;        // 사각형 최대 칸 수 (한 변)
static float MAX_WALK_Y = 3.0f;    // 이보다 높은 면은 걷지 않음 (연구실: y=4 벽 윗면 / 바깥을 덮는 검은 판)
static float DOOR_MARGIN = 0.25f;  // 문 구역 = 문 모델 박스(XZ)를 이만큼 넓힌 곳. 이 안의 셀은 문 밖 셀과 합치지 않는다
static float DOOR_GROUP = 1.0f;    // 중심이 이보다 가까운 문 모델(문짝 2장 + 문틀)은 한 문으로 묶는다

struct V3 { float x, y, z; };
static V3 sub(V3 a, V3 b) { return { a.x - b.x,a.y - b.y,a.z - b.z }; }
static V3 cross(V3 a, V3 b) { return { a.y * b.z - a.z * b.y,a.z * b.x - a.x * b.z,a.x * b.y - a.y * b.x }; }

// ---------------- 모델 / 맵 읽기 ----------------
struct Mesh { vector<V3> v; vector<uint32_t> idx; };
static bool read_file(const string& p, vector<uint8_t>& d) {
    FILE* f = fopen(p.c_str(), "rb"); if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    d.resize(n); fread(d.data(), 1, n, f); fclose(f); return true;
}
template<class T> static T rd(const vector<uint8_t>& d, size_t& o) { T t; memcpy(&t, &d[o], sizeof(T)); o += sizeof(T); return t; }

static bool load_model(const string& p, Mesh& m) {
    vector<uint8_t> d; if (!read_file(p, d)) return false;
    if (memcmp(d.data(), "DKMD", 4)) return false;
    size_t o = 4; rd<uint32_t>(d, o); uint32_t typ = rd<uint32_t>(d, o);
    if (typ) { uint32_t nb = rd<uint32_t>(d, o); for (uint32_t i = 0; i < nb; i++) { uint32_t L = rd<uint32_t>(d, o); o += L + 4 + 64; } }
    uint32_t nm = rd<uint32_t>(d, o);
    for (uint32_t k = 0; k < nm; k++) {
        rd<uint32_t>(d, o); uint32_t stride = rd<uint32_t>(d, o), nv = rd<uint32_t>(d, o);
        uint32_t base = (uint32_t)m.v.size();
        for (uint32_t i = 0; i < nv; i++) { V3 v; memcpy(&v, &d[o + (size_t)i * stride], 12); m.v.push_back(v); }
        o += (size_t)stride * nv;
        uint32_t ni = rd<uint32_t>(d, o);
        for (uint32_t i = 0; i < ni; i++) m.idx.push_back(base + rd<uint32_t>(d, o));
        if (typ) { uint32_t nbn = rd<uint32_t>(d, o); o += (size_t)nbn * 68; }
    }
    return true;
}
struct Entry { float p[3], q[4], s[3]; string model; };
static bool load_map(const string& p, vector<Entry>& E) {
    vector<uint8_t> d; if (!read_file(p, d)) return false;
    if (memcmp(d.data(), "DKMP", 4)) return false;
    size_t o = 8; uint32_t n = rd<uint32_t>(d, o);
    for (uint32_t i = 0; i < n; i++) {
        Entry e; memcpy(e.p, &d[o], 12); memcpy(e.q, &d[o + 12], 16); memcpy(e.s, &d[o + 28], 12); o += 40;
        uint32_t L = rd<uint32_t>(d, o); string s;
        for (uint32_t k = 0; k < L; k++) { uint16_t c; memcpy(&c, &d[o + 2 * k], 2); s += (char)c; } // 경로는 ASCII
        o += 2 * L; e.model = s; E.push_back(e);
    }
    return true;
}
static V3 xform(const Entry& e, V3 v) {
    float qx = e.q[0], qy = e.q[1], qz = e.q[2], qw = e.q[3];
    float l = sqrtf(qx * qx + qy * qy + qz * qz + qw * qw); qx /= l; qy /= l; qz /= l; qw /= l;
    V3 a = { v.x * e.s[0], v.y * e.s[1], v.z * e.s[2] }, q = { qx,qy,qz };
    V3 t = cross(q, a); t = { 2 * t.x,2 * t.y,2 * t.z };
    V3 c = cross(q, t);
    return { a.x + qw * t.x + c.x + e.p[0], a.y + qw * t.y + c.y + e.p[1], a.z + qw * t.z + c.z + e.p[2] };
}

// ---------------- 높이장 ----------------
struct Span { uint16_t smin, smax; uint8_t area; };
static int GW, GH; static float BX, BY, BZ;
static vector<vector<Span>> cols;
static int CLIMB_V, HEIGHT_V;

static void add_span(int x, int z, int smin, int smax, uint8_t area) {
    auto& c = cols[(size_t)z * GW + x];
    Span s{ (uint16_t)smin,(uint16_t)smax,area };
    size_t i = 0;
    while (i < c.size()) {
        Span& cur = c[i];
        if (cur.smin > s.smax) break;
        if (cur.smax < s.smin) { i++; continue; }
        uint8_t a;
        if (s.smax > cur.smax + 1) a = s.area; else if (cur.smax > s.smax + 1) a = cur.area; else a = max(s.area, cur.area);
        s.smin = min(s.smin, cur.smin); s.smax = max(s.smax, cur.smax); s.area = a;
        c.erase(c.begin() + i);
    }
    c.insert(c.begin() + i, s);
}
static void divide(const float* in, int n, float* o1, int& n1, float* o2, int& n2, float x, int ax) {
    float d[16]; for (int i = 0; i < n; i++) d[i] = x - in[i * 3 + ax];
    int m = 0, k = 0;
    for (int i = 0, j = n - 1; i < n; j = i, i++) {
        bool ina = d[j] >= 0, inb = d[i] >= 0;
        if (ina != inb) {
            float s = d[j] / (d[j] - d[i]);
            for (int c = 0; c < 3; c++) { o1[m * 3 + c] = in[j * 3 + c] + (in[i * 3 + c] - in[j * 3 + c]) * s; o2[k * 3 + c] = o1[m * 3 + c]; }
            m++; k++;
            if (d[i] > 0) { memcpy(o1 + m * 3, in + i * 3, 12); m++; }
            else if (d[i] < 0) { memcpy(o2 + k * 3, in + i * 3, 12); k++; }
        } else {
            if (d[i] >= 0) { memcpy(o1 + m * 3, in + i * 3, 12); m++; if (d[i] != 0) continue; }
            memcpy(o2 + k * 3, in + i * 3, 12); k++;
        }
    }
    n1 = m; n2 = k;
}
static void raster_tri(V3 a, V3 b, V3 c, uint8_t area) {
    float mnx = min({ a.x,b.x,c.x }), mxx = max({ a.x,b.x,c.x }), mnz = min({ a.z,b.z,c.z }), mxz = max({ a.z,b.z,c.z });
    int z0 = (int)floorf((mnz - BZ) / CS), z1 = (int)floorf((mxz - BZ) / CS);
    if (z1 < 0 || z0 >= GH) return;
    z0 = max(z0, 0); z1 = min(z1, GH - 1);
    float buf[6][16 * 3]; float* in = buf[0], * inrow = buf[1], * p1 = buf[2], * p2 = buf[3];
    float tri[9] = { a.x,a.y,a.z,b.x,b.y,b.z,c.x,c.y,c.z }; memcpy(in, tri, sizeof(tri)); int nin = 3;
    // 첫 행 아래 부분 잘라내기
    { float cz = BZ + z0 * CS; int n1, n2; divide(in, nin, p1, n1, inrow, n2, cz, 2); memcpy(in, inrow, n2 * 12); nin = n2; }
    for (int z = z0; z <= z1; z++) {
        float cz = BZ + (z + 1) * CS; int nrow, nrest;
        divide(in, nin, inrow, nrow, p1, nrest, cz, 2);
        memcpy(in, p1, nrest * 12); nin = nrest;
        if (nrow < 3) continue;
        float rmn = inrow[0], rmx = inrow[0];
        for (int i = 1; i < nrow; i++) { rmn = min(rmn, inrow[i * 3]); rmx = max(rmx, inrow[i * 3]); }
        int x0 = (int)floorf((rmn - BX) / CS), x1 = (int)floorf((rmx - BX) / CS);
        if (x1 < 0 || x0 >= GW) continue;
        x0 = max(x0, 0); x1 = min(x1, GW - 1);
        float* row = buf[4]; int nr = nrow; memcpy(row, inrow, nrow * 12);
        { float cx = BX + x0 * CS; int n1, n2; divide(row, nr, p1, n1, p2, n2, cx, 0); memcpy(row, p2, n2 * 12); nr = n2; }
        for (int x = x0; x <= x1; x++) {
            float cx = BX + (x + 1) * CS; int n1, n2;
            divide(row, nr, p1, n1, p2, n2, cx, 0);
            memcpy(row, p2, n2 * 12); nr = n2;
            if (n1 < 3) continue;
            float smn = p1[1], smx = p1[1];
            for (int i = 1; i < n1; i++) { smn = min(smn, p1[i * 3 + 1]); smx = max(smx, p1[i * 3 + 1]); }
            int is0 = (int)floorf((smn - BY) / CH), is1 = (int)ceilf((smx - BY) / CH);
            is0 = max(is0, 0); is1 = max(is1, is0 + 1); is1 = min(is1, 65535);
            add_span(x, z, is0, is1, area);
        }
    }
}

// ---------------- 압축 span ----------------
struct CSpan { int y, ceil; int con[4]; int x, z; bool ok; };
static vector<CSpan> S; static vector<int> colStart, colCnt;
static const int DX[4] = { -1,0,1,0 }, DZ[4] = { 0,1,0,-1 };

// ---------------- PNG ----------------
static uint32_t crc_tab[256];
static void png(const string& p, int w, int h, const vector<uint8_t>& rgb);
static uint32_t crc(const uint8_t* b, size_t n, uint32_t c = 0xffffffff) {
    for (size_t i = 0; i < n; i++) c = crc_tab[(c ^ b[i]) & 255] ^ (c >> 8); return c;
}
static void png(const string& p, int w, int h, const vector<uint8_t>& rgb) {
    for (uint32_t n = 0; n < 256; n++) { uint32_t c = n; for (int k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >> 1) : c >> 1; crc_tab[n] = c; }
    vector<uint8_t> raw; for (int y = 0; y < h; y++) { raw.push_back(0); raw.insert(raw.end(), rgb.begin() + (size_t)y * w * 3, rgb.begin() + (size_t)(y + 1) * w * 3); }
    vector<uint8_t> z = { 0x78,0x01 }; size_t pos = 0; uint32_t s1 = 1, s2 = 0;
    for (uint8_t b : raw) { s1 = (s1 + b) % 65521; s2 = (s2 + s1) % 65521; }
    while (pos < raw.size()) {
        size_t n = min<size_t>(65535, raw.size() - pos); bool last = pos + n == raw.size();
        z.push_back(last); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back((~n >> 8) & 255);
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n); pos += n;
    }
    uint32_t ad = (s2 << 16) | s1; for (int k = 3; k >= 0; k--) z.push_back((ad >> (k * 8)) & 255);
    FILE* f = fopen(p.c_str(), "wb");
    auto be = [&](uint32_t v) { uint8_t b[4] = { uint8_t(v >> 24),uint8_t(v >> 16),uint8_t(v >> 8),uint8_t(v) }; fwrite(b, 1, 4, f); };
    auto chunk = [&](const char* t, const vector<uint8_t>& d) {
        be((uint32_t)d.size()); vector<uint8_t> td(t, t + 4); td.insert(td.end(), d.begin(), d.end());
        fwrite(td.data(), 1, td.size(), f); be(crc(td.data(), td.size()) ^ 0xffffffff);
    };
    const uint8_t sig[8] = { 137,80,78,71,13,10,26,10 }; fwrite(sig, 1, 8, f);
    vector<uint8_t> ih(13); uint32_t W = w, H = h;
    for (int k = 0; k < 4; k++) { ih[k] = W >> (24 - 8 * k); ih[4 + k] = H >> (24 - 8 * k); }
    ih[8] = 8; ih[9] = 2; chunk("IHDR", ih); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}

int main(int argc, char** argv) {
    if (argc < 5) { printf("usage: gen_navmesh <Resource> <map.bin> <scene.map> <out.data> [preview.png]\n"); return 1; }
    string R = string(argv[1]) + "/";
    const float slopeY = cosf(SLOPE_DEG * 3.14159265f / 180.f);

    // 1) 삼각형 모으기
    vector<V3> T; vector<uint8_t> TA; // 3개씩
    auto add_mesh = [&](const Mesh& m, const Entry* e) {
        for (size_t i = 0; i + 2 < m.idx.size(); i += 3) {
            V3 p[3]; for (int k = 0; k < 3; k++) p[k] = e ? xform(*e, m.v[m.idx[i + k]]) : m.v[m.idx[i + k]];
            V3 n = cross(sub(p[1], p[0]), sub(p[2], p[0])); float l = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z);
            if (l < 1e-12f) continue;
            T.push_back(p[0]); T.push_back(p[1]); T.push_back(p[2]); TA.push_back(fabsf(n.y / l) >= slopeY);
        }
    };
    Mesh terrain; if (!load_model(R + argv[2], terrain)) { printf("cannot load %s\n", argv[2]); return 1; }
    add_mesh(terrain, nullptr);
    size_t nTerrain = T.size() / 3;
    vector<Entry> E; if (!load_map(R + argv[3], E)) { printf("cannot load %s\n", argv[3]); return 1; }
    map<string, Mesh> cache; int missing = 0;
    int skippedDoors = 0;
    // 문 박스 (XZ 방향 박스 + 높이 범위). 문 자리 셀을 따로 만들어서 게임에서 문을 닫을 때 그 셀만 끌 수 있게 한다.
    struct Door { int entry; string fn; float cx, cz, ax[2], az[2], hx, hz, y0, y1; int group; };
    vector<Door> doors;
    for (size_t ei = 0; ei < E.size(); ei++) {
        auto& e = E[ei];
        string fn = e.model.substr(e.model.find_last_of('/') + 1);
        auto it = cache.find(e.model);
        if (it == cache.end()) { Mesh m; if (!load_model(R + e.model, m)) { missing++; printf("missing model %s\n", e.model.c_str()); } it = cache.emplace(e.model, move(m)).first; }
        // 문은 열고 닫히므로 장애물로 넣지 않는다 (닫힘은 게임에서 셀을 꺼서 막는다).
        // door_acceleratedoor 는 이름만 문이고 실제로는 가속기 링 장식이라 장애물로 둔다.
        if (fn.rfind("door_", 0) == 0 && fn.find("acceleratedoor") == string::npos) {
            skippedDoors++;
            const Mesh& m = it->second; if (m.v.empty()) continue;
            V3 lo = m.v[0], hi = m.v[0];
            for (auto& v : m.v) { lo = { min(lo.x,v.x),min(lo.y,v.y),min(lo.z,v.z) }; hi = { max(hi.x,v.x),max(hi.y,v.y),max(hi.z,v.z) }; }
            Door d; d.entry = (int)ei; d.fn = fn; d.group = -1;
            V3 c = xform(e, { (lo.x + hi.x) / 2,(lo.y + hi.y) / 2,(lo.z + hi.z) / 2 });
            Entry r = e; r.p[0] = r.p[1] = r.p[2] = 0; r.s[0] = r.s[1] = r.s[2] = 1; // 회전만
            V3 ax = xform(r, { 1,0,0 }), az = xform(r, { 0,0,1 });
            float la = sqrtf(ax.x * ax.x + ax.z * ax.z), lb = sqrtf(az.x * az.x + az.z * az.z);
            d.cx = c.x; d.cz = c.z; d.ax[0] = ax.x / la; d.ax[1] = ax.z / la; d.az[0] = az.x / lb; d.az[1] = az.z / lb;
            d.hx = (hi.x - lo.x) / 2 * fabsf(e.s[0]) * la; d.hz = (hi.z - lo.z) / 2 * fabsf(e.s[2]) * lb;
            d.y0 = 1e9f; d.y1 = -1e9f;
            for (int k = 0; k < 8; k++) { V3 p = xform(e, { k & 1 ? hi.x : lo.x, k & 2 ? hi.y : lo.y, k & 4 ? hi.z : lo.z }); d.y0 = min(d.y0, p.y); d.y1 = max(d.y1, p.y); }
            doors.push_back(d);
            continue;
        }
        add_mesh(it->second, &e);
    }
    int nDoorGroups = 0;
    for (size_t a = 0; a < doors.size(); a++) { // 가까운 문 모델끼리 한 문으로
        if (doors[a].group < 0) doors[a].group = nDoorGroups++;
        for (size_t b = a + 1; b < doors.size(); b++)
            if (hypotf(doors[a].cx - doors[b].cx, doors[a].cz - doors[b].cz) < DOOR_GROUP) {
                if (doors[b].group < 0) doors[b].group = doors[a].group;
                else { int from = doors[b].group, to = doors[a].group; for (auto& d : doors) if (d.group == from) d.group = to; }
            }
    }
    printf("doors: %zu models -> %d door groups\n", doors.size(), nDoorGroups);
    printf("triangles: terrain %zu, props %zu (%zu entries, %d doors passable, %d missing)\n", nTerrain, T.size() / 3 - nTerrain, E.size(), skippedDoors, missing);

    // 2) 경계 = 지형 모델 AABB (+여유)
    float mn[3] = { 1e9f,1e9f,1e9f }, mx[3] = { -1e9f,-1e9f,-1e9f };
    for (auto& v : terrain.v) { float a[3] = { v.x,v.y,v.z }; for (int k = 0; k < 3; k++) { mn[k] = min(mn[k], a[k]); mx[k] = max(mx[k], a[k]); } }
    for (size_t i = 0; i < T.size(); i++) { mn[1] = min(mn[1], T[i].y); }
    BX = mn[0] - 1; BZ = mn[2] - 1; BY = mn[1] - 1;
    GW = (int)ceilf((mx[0] + 1 - BX) / CS); GH = (int)ceilf((mx[2] + 1 - BZ) / CS);
    cols.assign((size_t)GW * GH, {});
    CLIMB_V = (int)floorf(AGENT_CLIMB / CH); HEIGHT_V = (int)ceilf(AGENT_H / CH);
    printf("grid %d x %d (cs %.2f)\n", GW, GH, CS);
    for (size_t i = 0; i < TA.size(); i++) raster_tri(T[i * 3], T[i * 3 + 1], T[i * 3 + 2], TA[i]);
    T.clear(); T.shrink_to_fit();

    // 3) 필터: 낮은 턱 넘기, 머리 위 여유
    for (auto& c : cols) {
        bool prevW = false; int prevTop = 0;
        for (auto& s : c) {
            bool w = s.area != 0;
            if (!w && prevW && (int)s.smax - prevTop <= CLIMB_V) s.area = 1;
            prevW = w; prevTop = s.smax;
        }
    }
    // 압축
    colStart.assign((size_t)GW * GH, 0); colCnt.assign((size_t)GW * GH, 0);
    for (int z = 0; z < GH; z++) for (int x = 0; x < GW; x++) {
        auto& c = cols[(size_t)z * GW + x]; colStart[(size_t)z * GW + x] = (int)S.size();
        for (size_t i = 0; i < c.size(); i++) {
            int ceil = i + 1 < c.size() ? c[i + 1].smin : 1000000;
            if (!c[i].area || ceil - (int)c[i].smax < HEIGHT_V) continue;
            if (BY + c[i].smax * CH > MAX_WALK_Y) continue;
            CSpan s; s.y = c[i].smax; s.ceil = ceil; s.x = x; s.z = z; s.ok = true; for (int k = 0; k < 4; k++) s.con[k] = -1;
            S.push_back(s); colCnt[(size_t)z * GW + x]++;
        }
    }
    vector<vector<Span>>().swap(cols);
    auto connect = [&]() {
        for (auto& s : S) {
            for (int d = 0; d < 4; d++) {
                s.con[d] = -1; if (!s.ok) continue;
                int nx = s.x + DX[d], nz = s.z + DZ[d];
                if (nx < 0 || nz < 0 || nx >= GW || nz >= GH) continue;
                size_t ci = (size_t)nz * GW + nx;
                for (int j = colStart[ci]; j < colStart[ci] + colCnt[ci]; j++) {
                    auto& n = S[j]; if (!n.ok) continue;
                    int bot = max(s.y, n.y), top = min(s.ceil, n.ceil);
                    if (top - bot >= HEIGHT_V && abs(n.y - s.y) <= CLIMB_V) { s.con[d] = j; break; }
                }
            }
        }
    };
    connect();
    printf("walkable spans %zu\n", S.size());

    // 4) 벽에서 떨어뜨리기 (chamfer 거리)
    {
        vector<int> dist(S.size(), INT32_MAX);
        priority_queue<pair<int, int>, vector<pair<int, int>>, greater<>> pq;
        for (size_t i = 0; i < S.size(); i++) {
            int c = 0; for (int d = 0; d < 4; d++) c += S[i].con[d] >= 0;
            if (c < 4) { dist[i] = 0; pq.push({ 0,(int)i }); }
        }
        while (!pq.empty()) {
            auto [dd, i] = pq.top(); pq.pop(); if (dd > dist[i]) continue;
            for (int d = 0; d < 4; d++) {
                int j = S[i].con[d]; if (j < 0) continue;
                if (dd + 2 < dist[j]) { dist[j] = dd + 2; pq.push({ dd + 2,j }); }
                int k = S[j].con[(d + 1) & 3];
                if (k >= 0 && dd + 3 < dist[k]) { dist[k] = dd + 3; pq.push({ dd + 3,k }); }
            }
        }
        int thr = (int)ceilf(AGENT_R * 2 / CS); int er = 0;
        for (size_t i = 0; i < S.size(); i++) if (dist[i] < thr) { S[i].ok = false; er++; }
        printf("eroded %d spans (r %.2f)\n", er, AGENT_R);
        connect();
    }

    // 5) 가장 큰 연결 영역만
    vector<int> comp(S.size(), -1); vector<int> csz; vector<float> ccx, ccz, ccy;
    for (size_t i = 0; i < S.size(); i++) {
        if (!S[i].ok || comp[i] >= 0) continue;
        int id = (int)csz.size(); int n = 0; double sx = 0, sz = 0, sy = 0; vector<int> st{ (int)i }; comp[i] = id;
        while (!st.empty()) {
            int a = st.back(); st.pop_back(); n++; sx += S[a].x; sz += S[a].z; sy += S[a].y;
            for (int d = 0; d < 4; d++) { int b = S[a].con[d]; if (b >= 0 && comp[b] < 0) { comp[b] = id; st.push_back(b); } }
        }
        csz.push_back(n); ccx.push_back(float(BX + (sx / n + .5) * CS)); ccz.push_back(float(BZ + (sz / n + .5) * CS)); ccy.push_back(float(BY + sy / n * CH));
    }
    int best = (int)(max_element(csz.begin(), csz.end()) - csz.begin());
    {
        vector<int> ord(csz.size()); for (size_t i = 0; i < ord.size(); i++) ord[i] = (int)i;
        sort(ord.begin(), ord.end(), [&](int a, int b) { return csz[a] > csz[b]; });
        printf("components %zu, largest:\n", csz.size());
        for (size_t k = 0; k < min<size_t>(10, ord.size()); k++) { int c = ord[k]; printf("  #%d %d spans (%.0f m2) center (%.1f, %.1f, %.1f)%s\n", c, csz[c], csz[c] * CS * CS, ccx[c], ccy[c], ccz[c], c == best ? "  <- kept" : ""); }
    }
    if (getenv("NAV_COMP_PNG")) { // 디버그: 연결 영역별 색 (큰 것만)
        vector<uint8_t> img((size_t)GW * GH * 3, 25);
        for (size_t i = 0; i < S.size(); i++) {
            if (!S[i].ok || csz[comp[i]] < 500) continue;
            uint32_t h = comp[i] * 2654435761u; uint8_t* p = &img[((size_t)(GH - 1 - S[i].z) * GW + S[i].x) * 3];
            p[0] = 60 + (h & 0x7f) * 3 / 2; p[1] = 60 + ((h >> 8) & 0x7f) * 3 / 2; p[2] = 60 + ((h >> 16) & 0x7f) * 3 / 2;
        }
        png(getenv("NAV_COMP_PNG"), GW, GH, img);
    }
    for (size_t i = 0; i < S.size(); i++) if (S[i].ok && comp[i] != best) S[i].ok = false;
    connect();

    // 5-1) 문 구역: 칸 중심이 (문 박스 + DOOR_MARGIN) 안이면 그 문 번호+1, 아니면 0
    vector<int> region(S.size(), 0);
    {
        int inDoor = 0;
        for (size_t i = 0; i < S.size(); i++) {
            if (!S[i].ok) continue;
            float px = BX + (S[i].x + 0.5f) * CS, pz = BZ + (S[i].z + 0.5f) * CS, py = BY + S[i].y * CH;
            for (auto& d : doors) {
                if (py < d.y0 - 1.f || py > d.y1 + 1.f) continue;
                float rx = px - d.cx, rz = pz - d.cz;
                float u = rx * d.ax[0] + rz * d.ax[1], v = rx * d.az[0] + rz * d.az[1];
                if (fabsf(u) <= d.hx + DOOR_MARGIN && fabsf(v) <= d.hz + DOOR_MARGIN) { region[i] = d.group + 1; inDoor++; break; }
            }
        }
        printf("door region spans %d\n", inDoor);
    }

    // 6) 사각형 병합 (같은 구역끼리만)
    vector<int> rectOf(S.size(), -1);
    struct Rect { int x0, z0, x1, z1; float h; vector<int> spans; int reg = 0; };
    vector<Rect> rects;
    auto spanAt = [&](int x, int z, int fromSpan, int dir) -> int { // fromSpan 의 dir 이웃
        (void)x; (void)z; return S[fromSpan].con[dir];
    };
    int tol = (int)roundf(FLAT_TOL / CH);
    for (int z = 0; z < GH; z++) for (int x = 0; x < GW; x++) {
        size_t ci = (size_t)z * GW + x;
        for (int si = colStart[ci]; si < colStart[ci] + colCnt[ci]; si++) {
            if (!S[si].ok || rectOf[si] >= 0) continue;
            int lo = S[si].y, hi = S[si].y;
            vector<int> row{ si };
            while ((int)row.size() < MAX_RECT) { // +x
                int n = spanAt(0, 0, row.back(), 2);
                if (n < 0 || rectOf[n] >= 0 || region[n] != region[si] || max(hi, S[n].y) - min(lo, S[n].y) > tol) break;
                lo = min(lo, S[n].y); hi = max(hi, S[n].y); row.push_back(n);
            }
            vector<vector<int>> rows{ row };
            while ((int)rows.size() < MAX_RECT) { // +z
                vector<int> nr; int l2 = lo, h2 = hi; bool good = true;
                for (size_t k = 0; k < row.size(); k++) {
                    int n = S[rows.back()[k]].con[1];
                    if (n < 0 || rectOf[n] >= 0 || region[n] != region[si] || max(h2, S[n].y) - min(l2, S[n].y) > tol) { good = false; break; }
                    if (k > 0 && S[nr.back()].con[2] != n) { good = false; break; } // 같은 행끼리도 이어져 있어야
                    l2 = min(l2, S[n].y); h2 = max(h2, S[n].y); nr.push_back(n);
                }
                if (!good) break;
                lo = l2; hi = h2; rows.push_back(nr);
            }
            Rect r; r.x0 = x; r.z0 = z; r.x1 = x + (int)row.size(); r.z1 = z + (int)rows.size(); r.reg = region[si]; double sh = 0;
            for (auto& rr : rows) for (int s : rr) { rectOf[s] = (int)rects.size(); r.spans.push_back(s); sh += S[s].y; }
            r.h = float(BY + sh / r.spans.size() * CH);
            rects.push_back(move(r));
        }
    }
    printf("rects %zu\n", rects.size());
    // 사각형 이웃
    vector<vector<int>> radj(rects.size());
    for (size_t ri = 0; ri < rects.size(); ri++) {
        for (int s : rects[ri].spans) for (int d = 0; d < 4; d++) {
            int n = S[s].con[d]; if (n < 0) continue; int o = rectOf[n];
            if (o >= 0 && o != (int)ri && find(radj[ri].begin(), radj[ri].end(), o) == radj[ri].end()) radj[ri].push_back(o);
        }
    }
    // 꼭짓점 높이: 모서리 주변 4칸 중 사각형 높이와 가까운 칸 평균
    auto cornerH = [&](int gx, int gz, float rh) -> float {
        double s = 0; int n = 0;
        for (int dz = -1; dz <= 0; dz++) for (int dx = -1; dx <= 0; dx++) {
            int x = gx + dx, z = gz + dz; if (x < 0 || z < 0 || x >= GW || z >= GH) continue;
            size_t ci = (size_t)z * GW + x;
            for (int j = colStart[ci]; j < colStart[ci] + colCnt[ci]; j++) {
                if (!S[j].ok) continue; float y = BY + S[j].y * CH;
                if (fabsf(y - rh) <= AGENT_CLIMB) { s += y; n++; }
            }
        }
        return n ? float(s / n) : rh;
    };

    // 7) 삼각형 만들기 (좌표는 격자 x2 정수로 관리)
    struct Cell { int gx[3], gz[3]; float y[3]; int nb[3]; int rect; };
    vector<Cell> cells;
    for (size_t ri = 0; ri < rects.size(); ri++) {
        auto& r = rects[ri];
        // 둘레 (시계 방향: 왼쪽 위로 -> 위쪽 오른쪽으로 -> 오른쪽 아래로 -> 아래쪽 왼쪽으로)
        vector<pair<int, int>> P;
        auto extra = [&](int ax, int az, int bx, int bz) { // a->b 사이 이웃 사각형 꼭짓점
            vector<pair<int, int>> pts;
            for (int o : radj[ri]) {
                auto& q = rects[o]; int cx[2] = { q.x0,q.x1 }, cz[2] = { q.z0,q.z1 };
                for (int i = 0; i < 2; i++) for (int j = 0; j < 2; j++) {
                    int px = cx[i], pz = cz[j];
                    if (ax == bx) { if (px == ax && pz > min(az, bz) && pz < max(az, bz)) pts.push_back({ px,pz }); }
                    else { if (pz == az && px > min(ax, bx) && px < max(ax, bx)) pts.push_back({ px,pz }); }
                }
            }
            sort(pts.begin(), pts.end(), [&](auto& p, auto& q) {
                long dp = abs(p.first - ax) + abs(p.second - az), dq = abs(q.first - ax) + abs(q.second - az); return dp < dq; });
            pts.erase(unique(pts.begin(), pts.end()), pts.end());
            return pts;
        };
        int C[4][2] = { {r.x0,r.z0},{r.x0,r.z1},{r.x1,r.z1},{r.x1,r.z0} };
        for (int k = 0; k < 4; k++) {
            P.push_back({ C[k][0],C[k][1] });
            auto ex = extra(C[k][0], C[k][1], C[(k + 1) % 4][0], C[(k + 1) % 4][1]);
            P.insert(P.end(), ex.begin(), ex.end());
        }
        auto mk = [&](pair<int, int> a, pair<int, int> b, pair<int, int> c, bool centerA) {
            Cell cl; pair<int, int> v[3] = { a,b,c };
            for (int k = 0; k < 3; k++) {
                cl.gx[k] = v[k].first; cl.gz[k] = v[k].second; cl.nb[k] = -1;
                cl.y[k] = (k == 0 && centerA) ? r.h : cornerH(v[k].first / 2, v[k].second / 2, r.h);
            }
            cl.rect = (int)ri; cells.push_back(cl);
        };
        for (auto& p : P) { p.first *= 2; p.second *= 2; }
        if (P.size() == 4) { mk(P[0], P[1], P[2], false); mk(P[0], P[2], P[3], false); }
        else { // 귀 자르기: 일직선 위 점은 귀가 될 수 없으니 넓이가 가장 큰 귀부터 (n-2개)
            auto ar = [](pair<int, int> a, pair<int, int> b, pair<int, int> c) {
                return (long long)(b.first - a.first) * (c.second - a.second) - (long long)(c.first - a.first) * (b.second - a.second); };
            vector<pair<int, int>> poly = P;
            auto alive = [&](const vector<pair<int, int>>& q) { // 남은 다각형이 일직선이 아닌지
                size_t n = q.size(); if (n < 3) return n == 0;
                for (size_t k = 0; k < n; k++) if (ar(q[(k + n - 1) % n], q[k], q[(k + 1) % n]) != 0) return true;
                return false;
            };
            while (poly.size() > 3) {
                long long best = 0; int bk = -1; size_t n = poly.size();
                for (size_t k = 0; k < n; k++) {
                    long long a = llabs(ar(poly[(k + n - 1) % n], poly[k], poly[(k + 1) % n]));
                    if (a <= best) continue;
                    auto rest = poly; rest.erase(rest.begin() + k);
                    if (!alive(rest)) continue;
                    best = a; bk = (int)k;
                }
                if (bk < 0) break;
                mk(poly[(bk + n - 1) % n], poly[bk], poly[(bk + 1) % n], false);
                poly.erase(poly.begin() + bk);
            }
            if (poly.size() == 3 && ar(poly[0], poly[1], poly[2]) != 0) mk(poly[0], poly[1], poly[2], false);
        }
    }
    // 8) 이웃 연결: 같은 선분을 반대 방향으로 가진 셀
    auto key = [](int ax, int az, int bx, int bz) { return ((uint64_t)(uint16_t)ax << 48) | ((uint64_t)(uint16_t)az << 32) | ((uint64_t)(uint16_t)bx << 16) | (uint16_t)bz; };
    unordered_multimap<uint64_t, pair<int, int>> EM; EM.reserve(cells.size() * 3);
    for (size_t i = 0; i < cells.size(); i++) for (int k = 0; k < 3; k++) {
        auto& c = cells[i]; int k2 = (k + 1) % 3;
        EM.insert({ key(c.gx[k],c.gz[k],c.gx[k2],c.gz[k2]),{(int)i,k} });
    }
    int linked = 0, open = 0;
    for (size_t i = 0; i < cells.size(); i++) for (int k = 0; k < 3; k++) {
        auto& c = cells[i]; if (c.nb[k] >= 0) continue; int k2 = (k + 1) % 3;
        float h = (c.y[k] + c.y[k2]) / 2;
        auto rg = EM.equal_range(key(c.gx[k2], c.gz[k2], c.gx[k], c.gz[k]));
        int bestj = -1, bestm = -1; float bd = 1e9f;
        for (auto it = rg.first; it != rg.second; ++it) {
            auto [j, m] = it->second; auto& o = cells[j]; if ((size_t)j == i || o.nb[m] >= 0) continue;
            if (o.rect != c.rect && find(radj[c.rect].begin(), radj[c.rect].end(), o.rect) == radj[c.rect].end()) continue;
            float oh = (o.y[m] + o.y[(m + 1) % 3]) / 2;
            if (fabsf(oh - h) <= AGENT_CLIMB && fabsf(oh - h) < bd) { bd = fabsf(oh - h); bestj = j; bestm = m; }
        }
        if (bestj >= 0) { c.nb[k] = bestj; cells[bestj].nb[bestm] = (int)i; linked++; }
    }
    { // 이웃으로 이어지지 않은 작은 셀 조각 제거 (가장 큰 덩어리만) + 인덱스 다시 매기기
        vector<int> cc(cells.size(), -1); vector<int> sz;
        for (size_t s = 0; s < cells.size(); s++) {
            if (cc[s] >= 0) continue; int id = (int)sz.size(), n = 0; vector<int> st{ (int)s }; cc[s] = id;
            while (!st.empty()) { int a = st.back(); st.pop_back(); n++; for (int b : cells[a].nb) if (b >= 0 && cc[b] < 0) { cc[b] = id; st.push_back(b); } }
            sz.push_back(n);
        }
        int keep = (int)(max_element(sz.begin(), sz.end()) - sz.begin());
        vector<int> remap(cells.size(), -1); vector<Cell> kept;
        for (size_t i = 0; i < cells.size(); i++) if (cc[i] == keep) { remap[i] = (int)kept.size(); kept.push_back(cells[i]); }
        for (auto& c : kept) for (int k = 0; k < 3; k++) if (c.nb[k] >= 0) c.nb[k] = remap[c.nb[k]];
        printf("dropped %zu island cells\n", cells.size() - kept.size());
        cells.swap(kept);
    }
    for (auto& c : cells) for (int k = 0; k < 3; k++) open += c.nb[k] < 0;
    printf("cells %zu, linked edges %d, open (boundary) edges %d\n", cells.size(), linked, open);

    // 9) 저장
    FILE* f = fopen(argv[4], "wb"); if (!f) { printf("cannot write %s\n", argv[4]); return 1; }
    uint32_t n = (uint32_t)cells.size(); fwrite(&n, 4, 1, f);
    for (auto& c : cells) {
        for (int k = 0; k < 3; k++) { float p[3] = { BX + c.gx[k] * CS * 0.5f, c.y[k], BZ + c.gz[k] * CS * 0.5f }; fwrite(p, 4, 3, f); }
        fwrite(c.nb, 4, 3, f);
    }
    fclose(f);
    printf("wrote %s (%u cells)\n", argv[4], n);

    if (const char* dp = getenv("NAV_DOORS")) { // 확인용: 문(그룹)마다 .map 항목 번호, 모델, 문 구역 셀 번호
        FILE* g = fopen(dp, "w");
        for (int gi = 0; gi < nDoorGroups; gi++) {
            vector<int> cl; for (size_t i = 0; i < cells.size(); i++) if (rects[cells[i].rect].reg == gi + 1) cl.push_back((int)i);
            string ms; float cx = 0, cz = 0; int nm = 0;
            for (auto& d : doors) if (d.group == gi) { ms += (ms.empty() ? "" : "|") + to_string(d.entry) + ":" + d.fn; cx += d.cx; cz += d.cz; nm++; }
            if (!nm) continue;
            fprintf(g, "%d\t%.2f\t%.2f\t%s\t%zu", gi, cx / nm, cz / nm, ms.c_str(), cl.size());
            for (int c : cl) fprintf(g, "\t%d", c);
            fprintf(g, "\n");
        }
        fclose(g); printf("door list %s\n", dp);
    }

    // 10) 미리보기: 높이 색, 벽/소품 회색, 열린 경계 빨강
    if (argc > 5) {
        vector<uint8_t> img((size_t)GW * GH * 3, 25);
        float ylo = 1e9f, yhi = -1e9f; for (auto& s : S) if (s.ok) { float y = BY + s.y * CH; ylo = min(ylo, y); yhi = max(yhi, y); }
        for (size_t ci = 0; ci < (size_t)GW * GH; ci++) {
            int x = int(ci % GW), z = int(ci / GW); uint8_t* p = &img[((size_t)(GH - 1 - z) * GW + x) * 3];
            bool any = false; float top = -1e9f;
            for (int j = colStart[ci]; j < colStart[ci] + colCnt[ci]; j++) if (S[j].ok) { any = true; top = max(top, BY + S[j].y * CH); }
            if (any) { float t = (top - ylo) / max(0.01f, yhi - ylo); p[0] = uint8_t(40 + 200 * t); p[1] = uint8_t(170 - 60 * t); p[2] = uint8_t(220 - 180 * t); }
        }
        for (auto& c : cells) for (int k = 0; k < 3; k++) if (c.nb[k] < 0) {
            int k2 = (k + 1) % 3; int steps = max(abs(c.gx[k2] - c.gx[k]), abs(c.gz[k2] - c.gz[k])) + 1;
            for (int s = 0; s <= steps; s++) {
                float t = float(s) / steps; int x = int((c.gx[k] + (c.gx[k2] - c.gx[k]) * t) / 2), z = int((c.gz[k] + (c.gz[k2] - c.gz[k]) * t) / 2);
                x = min(max(x, 0), GW - 1); z = min(max(z, 0), GH - 1);
                uint8_t* p = &img[((size_t)(GH - 1 - z) * GW + x) * 3]; p[0] = 255; p[1] = 40; p[2] = 40;
            }
        }
        png(argv[5], GW, GH, img);
        printf("preview %s (%d x %d px, 1px = %.2fm, +Z up, origin px (%.0f, %.0f))\n", argv[5], GW, GH, CS, -BX / CS, GH - 1 + BZ / CS);
    }
    return 0;
}
