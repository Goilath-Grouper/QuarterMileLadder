#include "QmlPeople.h"
#include "QmlLife.h"

#include "QmlCarParts.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <random>
#include <set>
#include <unordered_map>

namespace QML {
struct Bust { Grown g, made[4]; float size = 1, eye = 1; V3 skull; }; // made: the same person blinking, yawning and smiling

namespace {
float Clamp(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
float Smooth(float a, float b, float v) { const float t = Clamp((v - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
float Mix(float a, float b, float t) { return a + (b - a) * t; }
float Bell(float d, float wide) { return std::exp(-(d / wide) * (d / wide)); }
Skin Shade(const Skin& s, float r, float g, float b) { const auto f = [](float v) { return static_cast<unsigned char>(Clamp(v, 0, 255)); }; return Skin{s.kind, f(s.r * r), f(s.g * g), f(s.b * b), s.a}; }
Skin Shade(const Skin& s, float k) { return Shade(s, k, k, k); }
Skin Blend(const Skin& a, const Skin& b, float t) { const auto f = [t](int p, int q) { return static_cast<unsigned char>(static_cast<float>(p) + static_cast<float>(q - p) * t); }; return Skin{a.kind, f(a.r, b.r), f(a.g, b.g), f(a.b, b.b), a.a}; }
const V3 SkullAt(-.062f, 0, 1.655f);                              // middle of the head on the standard body
const char* const Tones[5] = {"#eec3a6", "#d9a27c", "#bd8259", "#8a5638", "#54321f"};

// hollows hold a little shadow; it is what makes folds and features read
void Hollows(Cloth& c, float k) {
	std::vector<V3> sum(c.v.size()); std::vector<float> many(c.v.size(), 0); for (size_t i = 0; i + 2 < c.tri.size(); i += 3) for (size_t a = 0; a < 3; a++) { const size_t p = static_cast<size_t>(c.tri[i + a]), q = static_cast<size_t>(c.tri[i + (a + 1) % 3]); sum[p] = sum[p] + c.v[q]; sum[q] = sum[q] + c.v[p]; many[p]++; many[q]++; }
	std::vector<float> h(c.v.size(), 0); for (size_t i = 0; i < c.v.size(); i++) if (many[i] > 0) h[i] = Dot(sum[i] * (1 / many[i]) - c.v[i], c.n[i]); std::vector<float> soft(c.v.size(), 0); for (size_t i = 0; i + 2 < c.tri.size(); i += 3) for (size_t a = 0; a < 3; a++) { const size_t p = static_cast<size_t>(c.tri[i + a]), q = static_cast<size_t>(c.tri[i + (a + 1) % 3]); soft[p] += h[q]; soft[q] += h[p]; }
	for (size_t i = 0; i < c.v.size(); i++) if (many[i] > 0) c.c[i] = Shade(c.c[i], Clamp(1 - (h[i] * .5f + soft[i] / many[i] * .5f) * k, .62f, 1.1f));
}

/* ---- hair ---- */
// Where each beard grows, 0 to 1. Order as in BeardNames.
float BeardAt(int style, const V3& q) {
	const float y = std::abs(q.y); if (q.z < 1.485f || q.z > 1.63f || q.x > -.03f) return 0;
	const float under = Smooth(1.5f, 1.512f, q.z + std::max(0.f, q.x + .1f) * .1f), lipGap = 1 - Smooth(.03f, .024f, y) * Smooth(1.542f, 1.546f, q.z) * Smooth(1.571f, 1.567f, q.z);
	const float cheek = Smooth(0, .009f, 1.5575f + .55f * std::max(0.f, q.x + .118f) - q.z), jaw = cheek * under * Smooth(-.052f, -.062f, q.x) * lipGap, side = Smooth(.052f, .058f, y) * Smooth(-.052f, -.06f, q.x) * Smooth(-.09f, -.08f, q.x) * Smooth(1.545f, 1.555f, q.z) * Smooth(1.622f, 1.612f, q.z);
	const float front = q.x < -.12f ? 1.f : 0.f, lip = Smooth(.03f, .026f, y) * Smooth(1.5655f + y * -.12f, 1.569f + y * -.12f, q.z) * Smooth(1.5785f - y * .16f, 1.576f - y * .16f, q.z) * front, chin = Smooth(.029f, .022f, y) * Smooth(1.544f, 1.539f, q.z) * under * Smooth(-.095f, -.105f, q.x), soul = Smooth(.0085f, .006f, y) * Smooth(1.549f, 1.547f, q.z) * Smooth(1.532f, 1.535f, q.z) * front, corner = Smooth(.0225f, .025f, y) * Smooth(.0335f, .03f, y) * Smooth(1.57f, 1.566f, q.z) * Smooth(1.515f, 1.522f, q.z) * Smooth(-.095f, -.105f, q.x), low = Smooth(1.532f + .35f * std::max(0.f, q.x + .12f), 1.526f + .35f * std::max(0.f, q.x + .12f), q.z) * under * Smooth(-.052f, -.062f, q.x);
	switch (style) {
	case 1: return std::min(1.f, Smooth(1.579f, 1.566f, q.z) * Smooth(1.5f, 1.52f, q.z) * Smooth(-.055f, -.085f, q.x) + lip);
	case 2: return std::max({chin, lip, corner});                 // goatee
	case 3: case 8: return std::max({jaw, side, lip, chin, soul}); // full, long
	case 4: return lip;                                            // moustache
	case 5: return std::max(lip, corner);                          // horseshoe
	case 6: return std::max({low, side});                          // chin strap
	case 7: return std::max({lip, soul, chin * Smooth(.022f, .016f, y)}); // van dyke
	case 9: return std::max(side, jaw * Smooth(.03f, .037f, y));   // mutton chops
	case 10: return std::max(soul, 0.f); }
	return 0;
}
float Hairline(float x) { const float at[8][2] = {{-.2f, 1.703f}, {-.128f, 1.7f}, {-.102f, 1.688f}, {-.086f, 1.655f}, {-.076f, 1.612f}, {-.062f, 1.644f}, {-.03f, 1.62f}, {.0f, 1.572f}}; for (int i = 1; i < 8; i++) if (x < at[i][0]) return Mix(at[i - 1][1], at[i][1], (x - at[i - 1][0]) / (at[i][0] - at[i - 1][0])); return 1.558f; }
struct HeadMap { // how far the skin is from the middle of the skull, in every direction, plus the outline of the shoulders
	static constexpr int Up = 32, Round = 64; float r[Up][Round]; V3 mid; float back[40][24], front[40][24], size;
	HeadMap(const Cloth& skin, const Cloth& suit, const Bust& b) : mid(b.skull), size(b.size) {
		for (auto& a : r) for (float& q : a) q = 0; for (size_t i = 0; i < skin.v.size(); i++) if (skin.rest[i].z > 1.46f) { const V3 d = skin.v[i] - mid; const float m = std::sqrt(Dot(d, d)); const int u = std::min(Up - 1, static_cast<int>(std::acos(Clamp(d.z / m, -1, 1)) / (Tau / 2) * Up)), w = static_cast<int>((std::atan2(d.y, d.x) / Tau + 1) * Round) % Round; r[u][w] = std::max(r[u][w], m); }
		for (int pass = 0; pass < 40; pass++) for (int u = 0; u < Up; u++) for (int w = 0; w < Round; w++) if (r[u][w] <= 0) { float s = 0; int n = 0; for (int a = -1; a <= 1; a++) for (int q = -1; q <= 1; q++) { const float o = r[std::max(0, std::min(Up - 1, u + a))][(w + q + Round) % Round]; if (o > 0) { s += o; n++; } } if (n) r[u][w] = s / static_cast<float>(n); }
		for (int i = 0; i < 40; i++) for (int k = 0; k < 24; k++) { back[i][k] = -9; front[i][k] = 9; } for (size_t i = 0; i < suit.v.size(); i++) { const V3& p = suit.v[i]; const int y = static_cast<int>((p.y / size + .3f) / .6f * 24), z = static_cast<int>((mid.z - p.z) / size / .8f * 40); if (y < 0 || y > 23 || z < 0 || z > 39) continue; for (int a = -1; a <= 1; a++) for (int q = -1; q <= 1; q++) { const int zz = z + a, yy = y + q; if (zz < 0 || zz > 39 || yy < 0 || yy > 23) continue; back[zz][yy] = std::max(back[zz][yy], p.x); front[zz][yy] = std::min(front[zz][yy], p.x); } }
	}
	float At(const V3& d) const { const float u = std::acos(Clamp(d.z, -1, 1)) / (Tau / 2) * Up - .5f, w = (std::atan2(d.y, d.x) / Tau + 1) * Round - .5f; const int a = static_cast<int>(std::floor(u)), b = static_cast<int>(std::floor(w)); const float s = u - std::floor(u), t = w - std::floor(w); const auto q = [&](int i, int j) { return r[std::max(0, std::min(Up - 1, i))][(j + Round * 2) % Round]; }; return Mix(Mix(q(a, b), q(a, b + 1), t), Mix(q(a + 1, b), q(a + 1, b + 1), t), s); }
	V3 Clear(V3 p, float gap, float most, int body = 1) const { // body: 0 ignores the shoulders, 1 goes round them, 2 always behind
		 // out of the head and shoulders, and no further from the scalp than most
		V3 d = p - mid; float m = std::sqrt(Dot(d, d)); d = d * (1 / std::max(1e-5f, m)); const float base = At(d); if (m < base + gap) p = mid + d * (body ? base + gap : std::min(base + gap, m + .003f)); else if (m > base + most) p = mid + d * (base + most);
		const int y = static_cast<int>((p.y / size + .3f) / .6f * 24), z = static_cast<int>((mid.z - p.z) / size / .8f * 40); if (body && y >= 0 && y < 24 && z >= 10 && z < 40 && back[z][y] > -8) { const float half = (back[z][y] + front[z][y]) / 2; if (body == 2 || p.x > half) p.x = std::max(p.x, back[z][y] + gap * 1.5f); else p.x = std::min(p.x, front[z][y] - gap * 1.5f); } return p; }
};
struct Comb { bool drape = false; float len = .04f, lift = .35f, most = .05f, gravity = 0, wild = .1f, wide = .0032f, curl = 0, settle = 0; V3 dir; bool on = true; };
struct Root { int base, count; V3 at; };
struct Barber {
	std::vector<Root>* roots = nullptr; // filled in for hair that has to follow the moving face
	Mesh& m; const Xf& head; const HeadMap& map; std::mt19937 rng; Skin tone;
	float R(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }
	void Strand(const V3& root, const V3& out, const Comb& k, float shade) {
		const int steps = std::max(k.settle > 0 ? 3 : 2, std::min(12, static_cast<int>(k.len / .022f) + 2)); const float seg = k.len * R(.75f, 1.1f) / static_cast<float>(steps); std::vector<V3> p = {root - out * .001f}; V3 d = Unit(k.dir * (1 - k.lift) + out * k.lift + V3(R(-1, 1), R(-1, 1), R(-1, 1)) * k.wild); const float ph = R(0, Tau), layer = R(.15f, 1);
		for (int i = 0; i < steps; i++) { d = Unit(d + V3(0, 0, -k.gravity)); if (k.settle > 0 && i > 0) { const V3 o = Unit(p.back() - map.mid); d = Unit(d - o * (Dot(d, o) * k.settle)); } V3 q = p.back() + d * seg; if (k.curl > 0) q = q + V3(std::sin(ph + static_cast<float>(i) * 1.9f), std::cos(ph + static_cast<float>(i) * 2.3f), std::sin(ph * 2 + static_cast<float>(i) * 1.7f)) * (k.curl * seg); const bool free_ = k.drape && q.z < map.mid.z - .035f * map.size; q = map.Clear(q, .0024f + .003f * layer, free_ ? 1 : .004f + k.most * layer, k.drape ? 1 : k.gravity > 0 ? 2 : 0); if (k.drape && q.z < map.mid.z + .05f * map.size && q.x < map.mid.x - .012f) { const float s = root.y < map.mid.y ? -1.f : 1.f, w = (.071f + .012f * layer) * map.size; if (q.y * s < w) q.y += (s * w - q.y) * (q.z < map.mid.z + .02f * map.size ? 1.f : .55f); } if (free_) d = Unit(d + V3(0, 0, -.8f)); d = Unit(d * .4f + Unit(q - p.back())); p.push_back(q); }
		if (roots) roots->push_back({static_cast<int>(m.part[Hair_].v.size()), static_cast<int>(p.size()) * 2, root});
		Ribbon(p, out, k.wide * R(.7f, 1.3f), shade);
	}
	void Ribbon(const std::vector<V3>& p, const V3& out, float wide, float shade) {
		Part& to = m.part[Hair_]; const int base = static_cast<int>(to.v.size()), n = static_cast<int>(p.size()); const Skin root = Shade(tone, shade * .84f), tip = Shade(tone, shade * 1.06f);
		for (int i = 0; i < n; i++) { const size_t u = static_cast<size_t>(i); const V3 t = Unit(p[static_cast<size_t>(std::min(n - 1, i + 1))] - p[static_cast<size_t>(std::max(0, i - 1))]); V3 o = Unit(p[u] - map.mid) + out * .3f; o = Unit(o - t * Dot(o, t)); const V3 side = Cross(t, o); const float f = static_cast<float>(i) / static_cast<float>(n - 1), w = wide * (f < .5f ? 1 : 1 - (f - .5f) * 1.7f) * .5f;
			for (float s : {-1.f, 1.f}) { to.v.push_back(head.p + head.Turn(p[u] + side * (w * s))); to.n.push_back(head.Turn(Unit(o + side * (s * .45f)))); to.c.push_back(Blend(root, tip, f)); to.grain.resize(to.v.size() - 1); to.grain.push_back(V3(static_cast<float>(base) * .013f + s * .002f, 0, f)); } }
		for (int i = 0; i + 1 < n; i++) { const int a = base + i * 2; for (int q : {a, a + 1, a + 3, a, a + 3, a + 2}) to.t.push_back(q); }
	}
	// scatter roots over the skin wherever dense says so
	void Sow(const Cloth& skin, int many, const std::function<float(const V3&)>& dense, const std::function<Comb(const V3&, const V3&)>& comb) {
		std::vector<float> sum, most; std::vector<size_t> at; float all = 0; for (size_t i = 0; i + 2 < skin.tri.size(); i += 3) { const size_t a = static_cast<size_t>(skin.tri[i]), b = static_cast<size_t>(skin.tri[i + 1]), c = static_cast<size_t>(skin.tri[i + 2]); const V3 mid = (skin.rest[a] + skin.rest[b] + skin.rest[c]) * (1 / 3.f); if (mid.z < 1.5f) continue; float d = dense(mid); for (size_t e : {a, b, c}) d = std::max({d, dense(skin.rest[e]), dense((skin.rest[e] + mid) * .5f)}); if (d <= 0) continue; const V3 x = Cross(skin.v[b] - skin.v[a], skin.v[c] - skin.v[a]); all += std::sqrt(Dot(x, x)) * d; sum.push_back(all); at.push_back(i); most.push_back(d); }
		if (at.empty()) return; for (int i = 0; i < many; i++) { const size_t pick = static_cast<size_t>(std::lower_bound(sum.begin(), sum.end() - 1, R(0, all)) - sum.begin()), t = at[pick]; float u = R(0, 1), w = R(0, 1); if (u + w > 1) { u = 1 - u; w = 1 - w; } const size_t a = static_cast<size_t>(skin.tri[t]), b = static_cast<size_t>(skin.tri[t + 1]), c = static_cast<size_t>(skin.tri[t + 2]); const auto lerp = [&](const std::vector<V3>& q) { return q[a] + (q[b] - q[a]) * u + (q[c] - q[a]) * w; }; const V3 rest = lerp(skin.rest), n = Unit(lerp(skin.n)); if (R(0, most[pick]) > dense(rest)) continue; const Comb k = comb(rest, n); if (k.on) Strand(lerp(skin.v), n, k, R(.78f, 1.2f)); }
	}
};

void AddHair(Mesh& m, const Look& l, const Bust& b, const Xf& head, const Cloth& skin, const Cloth& suit, int detail, std::vector<Root>* roots) { // skin and suit in the resting pose
	const HeadMap map(skin, suit, b); Barber k{roots, m, head, map, std::mt19937(11), Make(Hair_, l.hairHex)}; const std::string& h = l.hair; const bool hatted = l.hat == "cap" || l.hat == "beanie" || l.hat == "cowboy"; const float z = b.size; const int many = detail == 2 ? 1 : 0;
	const auto Scalp = [&](const V3& q) { return Smooth(-.004f, .006f, q.z - Hairline(q.x) - Bumps(q * 90) * .003f); }; const auto Top = [](const V3& q) { return Smooth(1.685f, 1.72f, q.z - std::max(0.f, q.x + .03f) * .25f); };
	if (detail > 0) { // brows and stubble belong to everyone
		const Skin full = k.tone; k.tone = Blend(k.tone, Make(Hair_, Tones[l.skin]), .28f); k.Sow(skin, detail == 2 ? 1500 : 160, [&](const V3& q) { const float s = std::abs(q.y), arch = 1.6485f + .0045f * Bell(s - .038f, .016f) - (s > .042f ? (s - .042f) * .28f : 0) - (l.fem ? -.001f : .0012f); return q.x < -.09f && s > .0155f && s < .055f ? Smooth(l.fem ? .0021f : .0031f, .0008f, std::abs(q.z - arch)) : 0; }, [&](const V3& q, const V3&) { Comb c; c.len = .0074f * z; c.lift = .06f; c.most = .0018f; c.wild = .12f; c.wide = .00046f * (l.body.size() == TraitCount ? 1 + .22f * static_cast<float>(l.body[BrowSize] - 2) : 1); const float s = q.y < 0 ? -1.f : 1.f; c.dir = V3(.35f * std::abs(q.y) / .05f, s, std::abs(q.y) < .025f ? .55f : -.12f); return c; }); k.tone = full;
	}
	if (detail == 2 && !l.fem && l.age > -.5f && l.body.size() == TraitCount && l.body[FacialHair] >= 2) { const int style = l.body[FacialHair]; const int counts[11] = {0, 0, 1500, 4600, 900, 1500, 2600, 1100, 6500, 2600, 260};
		k.Sow(skin, counts[style], [&](const V3& q) { return BeardAt(style, q); }, [&](const V3& q, const V3&) { Comb c; const float y = std::abs(q.y), chin = Smooth(.05f, .01f, y) * Smooth(1.548f, 1.53f, q.z); const bool lip = q.z > 1.563f && y < .03f; c.len = (lip ? (style == 4 ? .0085f : .0065f) : style == 8 ? Mix(.012f, .055f, chin) : style == 7 ? Mix(.008f, .02f, chin) : style == 3 ? Mix(.007f, .014f, chin) : .0075f) * z; c.lift = lip ? .03f : .08f; c.most = (style == 8 ? .034f : lip ? .0035f : .006f) * z; c.gravity = style == 8 ? .25f : 0; c.wild = .09f; c.wide = .0011f; c.settle = style == 8 ? .1f : .5f; const float s = q.y < 0 ? -1.f : 1.f; c.dir = lip ? Unit(V3(.15f, s * (.35f + y * 40), -.75f)) : Unit(V3(-.12f, q.y * -2, -1)); return c; }); }
	k.roots = nullptr; if (h == "bald") return;
	// a hat presses everything under it flat against the head, and hair comes out below its edge
	struct Press { Mesh& m; const HeadMap& map; const Xf& head; float z, edge, tilt; size_t from; bool on; ~Press() { if (!on) return; Part& p = m.part[Hair_]; for (size_t i = from; i < p.v.size(); i++) { const V3 w = p.v[i] - head.p, d = V3(Dot(head.x, w), Dot(head.y, w), Dot(head.z, w)) - map.mid; const float far_ = std::sqrt(Dot(d, d)); if (far_ < 1e-4f) continue; const V3 way = d * (1 / far_); const float below = edge * z + tilt * d.x - d.z, most = map.At(way) + (.0045f + std::max(0.f, below) * 1.1f) * z; if (below < .05f * z && far_ > most) p.v[i] = head.p + head.Turn(map.mid + way * most); } } };
	const Press press{m, map, head, z, l.hat == "beanie" ? .01f : .036f, l.hat == "beanie" ? -.02f : 0.f, m.part[Hair_].v.size(), hatted}; (void)press;
	const bool tufts = h == "tufts"; const auto Dense = [&](const V3& q) { if (tufts) return Scalp(q) * Smooth(1.705f, 1.69f, q.z) * Smooth(-.09f, -.075f, q.x); if (h == "mohawk") return Scalp(q) * (std::abs(q.y) < .026f ? 1.f : .25f); return Scalp(q); };
	const auto Rim = [&](const V3& q) { return Smooth(0, .026f, q.z - Hairline(q.x)); }; // hair starts short at the hairline and grows out from there
	const auto Puff = [&](const V3& q) { return .004f + .05f * std::sqrt(Smooth(-.002f, .05f, q.z - Hairline(q.x))) + .003f * Bumps(q * 60); };
	const auto Braid = [](const V3& q) { return std::sin(std::atan2(q.y, q.z - 1.62f) * 26); };
	// a cap of base colour under the strands, so no scalp shows through
	{ Cloth cap = skin; cap.Cut([&](size_t i) { const V3& q = skin.rest.size() > i ? skin.rest[i] : cap.rest[i]; return Dense(q) - (h == "mohawk" || h == "buzz" ? .1f : .3f); }); cap.c.assign(cap.v.size(), Shade(k.tone, h == "buzz" ? .84f : .74f)); if (h == "fade" || h == "undercut" || h == "cornrows") for (size_t i = 0; i < cap.v.size(); i++) cap.c[i] = Blend(cap.c[i], Make(Hair_, Tones[l.skin]), h == "cornrows" ? .75f * Smooth(-.3f, -.75f, Braid(cap.rest[i])) : .42f * (1 - Smooth(1.66f, 1.7f, cap.rest[i].z))); if (h == "buzz" || h == "mohawk") for (size_t i = 0; i < cap.v.size(); i++) cap.c[i] = Blend(cap.c[i], Make(Hair_, Tones[l.skin]), .32f); const float swell = h == "afro" ? .05f : detail == 0 ? (h == "buzz" ? .002f : .012f) : h == "buzz" || h == "fade" || h == "undercut" ? .0016f : .0021f; for (size_t i = 0; i < cap.v.size(); i++) { cap.v[i] = cap.v[i] + cap.n[i] * ((h == "afro" ? Puff(cap.rest[i]) : swell) * z); cap.v[i] = head.p + head.Turn(cap.v[i]); cap.n[i] = head.Turn(cap.n[i]); } cap.Sew(m); }
	const auto Lay = [&](int count, const std::function<Comb(const V3&, const V3&)>& f) { k.Sow(skin, detail == 2 ? count : detail == 1 ? count / 5 : count / 12, Dense, [&](const V3& q, const V3& n) { Comb c = f(q, n); c.len *= z; c.most *= z; if (!many) c.wide *= detail ? 2.2f : 3.6f; if (hatted && q.z > 1.672f) c.on = false; return c; }); };
	const V3 fwd(-1, 0, 0), down(0, 0, -1); const auto Out = [](const V3& q) { return Unit(V3(q.x + .062f, q.y, 0)); };
	const auto Flow = [](const V3& q) { return V3(Bumps(q * 24 + V3(7, 0, 0)), Bumps(q * 24 + V3(0, 9, 0)), 0); }; // neighbours lean the same way, so hair falls in locks
	if (h == "crop" || h == "buzz") { const bool buzz = h == "buzz"; Lay(buzz ? 7000 : 10500, [&](const V3& q, const V3&) { Comb c; const float t = Top(q), e = Rim(q); c.len = buzz ? .0055f : Mix(.007f, Mix(.017f, .04f, t), e); c.lift = buzz ? .3f : Mix(.03f, .2f, t * e); c.most = buzz ? .003f : Mix(.002f, .013f, t * e); c.wild = buzz ? .14f : .05f; c.wide = buzz ? .0011f : .0016f; c.settle = buzz ? 0 : .7f; c.dir = Unit(V3(Mix(.25f, -.3f, t), Mix(0, -.75f, t), -(1 - t)) + Flow(q) * (.45f * t)); return c; }); }
	else if (h == "fade" || h == "sidepart" || h == "pixie" || h == "undercut") { const bool fade = h == "fade" || h == "undercut", part = h == "sidepart", pixie = h == "pixie"; Lay(10500, [&, fade, part, pixie](const V3& q, const V3&) { Comb c; const float t = Smooth(fade ? 1.69f : 1.675f, 1.715f, q.z - std::max(0.f, q.x + .03f) * .25f), e = Rim(q), split = Smooth(-.036f, -.03f, q.y); // the parting is on the right of the head
			c.len = fade ? Mix(.0035f, h == "undercut" ? .075f : .034f, t * std::max(e, .35f)) : pixie ? Mix(.012f, .055f, std::max(t, .35f * e)) : Mix(Mix(.007f, .018f, e), .062f, t); c.lift = fade ? Mix(.1f, .34f, t) : Mix(.03f, .16f, t * e); c.most = fade ? Mix(.0018f, .02f, t) : Mix(.003f, .017f, t * e); c.wild = .035f; c.wide = fade ? Mix(.001f, .0017f, t) : .0017f; c.settle = .65f;
			c.dir = part ? Unit(V3(Mix(.3f, .12f, t), Mix(0, Mix(-1.f, 1.f, split), t), -(1 - t)) + Flow(q) * .16f) : h == "undercut" ? Unit(V3(Mix(.2f, 1, t), Mix(0, .25f, t), -(1 - t)) + Flow(q) * .1f) : pixie ? Unit(V3(Mix(.35f, -.55f, t), Mix(0, .75f, t), -(1 - t) * .9f) + Flow(q) * .3f) : Unit(V3(Mix(.25f, -.4f, t), .2f * t, -(1 - t)) + Flow(q) * (.8f * t)); return c; }); }
	else if (h == "slick") Lay(9500, [&](const V3& q, const V3&) { Comb c; const float t = Top(q); c.len = Mix(Mix(.01f, .03f, Rim(q)), .085f, t); c.lift = .04f; c.most = Mix(.003f, .009f, t); c.wild = .012f; c.wide = .0016f; c.settle = .8f; c.dir = Unit(V3(1, q.y * 2, Mix(-.55f, .2f, t)) + Flow(q) * .05f); return c; });
	else if (h == "curly") { Cloth ball = skin; const auto Fluff = [&](const V3& q) { return .003f + .024f * std::sqrt(Smooth(-.002f, .04f, q.z - Hairline(q.x))) + .004f * Bumps(q * 75); }; for (size_t i = 0; i < ball.v.size(); i++) ball.v[i] = ball.v[i] + ball.n[i] * (Fluff(ball.rest[i]) * z * .7f); k.Sow(ball, detail == 2 ? 13000 : detail == 1 ? 1500 : 380, Dense, [&](const V3& q, const V3&) { Comb c; c.len = .019f * z; c.lift = .12f; c.most = .036f * z; c.wild = .25f; c.curl = 1.7f; c.wide = detail == 2 ? .0019f : .006f; c.settle = .85f; c.dir = Unit(V3(Bumps(q * 160), Bumps(q * 160 + V3(4, 4, 4)), Bumps(q * 160 + V3(8, 1, 2)) - .3f)); if (hatted && q.z > 1.672f) c.on = false; return c; }); }
	else if (h == "cornrows") Lay(9000, [&](const V3& q, const V3&) { Comb c; const float row = Braid(q); c.on = row > -.55f; c.len = .024f; c.lift = .02f; c.most = .002f + .008f * std::max(0.f, row); c.wild = .05f; c.wide = .0015f; c.settle = .8f; const V3 along(1, 0, q.x < -.05f ? .5f : -.7f); c.dir = Unit(along + V3(0, (Bumps(q * 260) > 0 ? .55f : -.55f), 0)); return c; });
	else if (h == "dreads") Lay(detail == 2 ? 1000 : 900, [&](const V3& q, const V3&) { Comb c; const float t = Top(q), s = q.y > 0 ? 1.f : -1.f; c.len = .19f + .06f * t; c.lift = .16f; c.most = .022f; c.gravity = .5f; c.wild = .05f; c.wide = .0095f; c.curl = .12f; c.drape = true; c.dir = Unit(V3(.55f + (q.x < -.1f ? .7f : 0), s, .1f * t - .4f * (1 - t))); return c; });
	else if (h == "tufts") Lay(2600, [&](const V3& q, const V3&) { Comb c; c.len = .042f; c.lift = .35f; c.most = .026f; c.wild = .2f; c.wide = .0018f; c.curl = .6f; c.settle = .4f; c.dir = Unit(Out(q) * .5f + V3(.3f, 0, -.5f)); return c; });
	else if (h == "pompadour") Lay(8200, [&](const V3& q, const V3&) { Comb c; const float t = Top(q), f = Smooth(-.06f, -.13f, q.x) * t; c.len = Mix(Mix(.008f, .02f, Rim(q)), .095f, t); c.lift = Mix(.04f, .42f, f); c.most = Mix(.004f, .036f, t); c.wild = .03f; c.wide = .0019f; c.settle = .5f; c.dir = Unit(V3(1, q.y * 3, Mix(-.6f, .35f, t)) + Flow(q) * .14f); return c; });
	else if (h == "spikes") Lay(8200, [&](const V3& q, const V3&) { Comb c; const float t = Top(q), e = Rim(q); c.len = Mix(.007f, Mix(.017f, .044f, t), e); c.lift = Mix(.04f, .62f, t * e); c.most = Mix(.003f, .032f, t * e); c.wild = .06f; c.wide = .0018f; c.settle = .3f; c.dir = Unit(V3(Mix(.25f, -.45f, t), 0, -(1 - t)) + Flow(q) * (1.1f * t)); return c; }); // tousled rather than spiked
	else if (h == "mohawk") Lay(7000, [&](const V3& q, const V3&) { Comb c; const bool mid = std::abs(q.y) < .026f; const float e = Rim(q); c.len = mid ? Mix(.03f, .078f, e) : .005f; c.lift = mid ? .62f : .3f; c.most = mid ? .08f : .003f; c.wild = mid ? .035f : .14f; c.wide = mid ? .002f : .0011f; c.settle = mid ? .16f : 0; c.dir = mid ? Unit(V3(.75f, -q.y * 9, .8f) + Flow(q) * .15f) : Unit(V3(.3f, 0, -1)); return c; });
	else if (h == "afro") { Cloth ball = skin; for (size_t i = 0; i < ball.v.size(); i++) ball.v[i] = ball.v[i] + ball.n[i] * (Puff(ball.rest[i]) * z); const int curls = detail == 2 ? 13000 : detail == 1 ? 1800 : 420; k.Sow(ball, curls, Dense, [&](const V3& q, const V3&) { Comb c; c.len = .013f * z; c.lift = .25f; c.most = .075f * z; c.wild = .55f; c.curl = 1.5f; c.wide = detail == 2 ? .0019f : .0055f; c.settle = .8f; c.dir = Unit(Cross(Unit(q - SkullAt), V3(Bumps(q * 200), Bumps(q * 200 + V3(5, 5, 5)), .4f))); if (hatted && q.z > 1.672f) c.on = false; return c; }); }
	else { // the long ones part a little off the middle and fall
		const bool bob = h == "bob", bun = h == "bun" || h == "topknot", pigtails = h == "pigtails", pony = h == "pony" || bun || h == "braid", mullet = h == "mullet", wavy = h == "wavy"; const V3 tie = h == "topknot" ? V3(-.03f, 0, 1.79f) : V3(.075f, 0, 1.672f); const float part = .016f; Lay(mullet ? 9000 : 8200, [&](const V3& q, const V3&) { Comb c; const float t = Top(q), s = q.y > part ? 1.f : -1.f, rear = Smooth(-.05f, .0f, q.x);
			if (pony) { c.len = .13f; c.lift = .02f; c.most = .007f; c.wild = .02f; c.wide = .002f; c.dir = Unit(tie - q); return c; }
			if (pigtails) { c.len = .1f; c.lift = .02f; c.most = .007f; c.wild = .02f; c.wide = .002f; c.dir = Unit(V3(-.02f, q.y > 0 ? .1f : -.1f, 1.61f) - q); return c; }
			if (mullet) { c.len = Mix(Mix(Mix(.007f, .018f, Rim(q)), .045f, t), .17f, rear * Smooth(1.72f, 1.64f, q.z)); c.lift = Mix(.04f, .25f, t * Rim(q)); c.most = Mix(.004f, .018f, std::max(t, rear) * Rim(q)); c.wild = .05f; c.wide = .0019f; c.settle = .5f; c.gravity = rear * .5f; c.dir = Unit(V3(Mix(.2f, .5f, rear), .3f * t, Mix(-1, .1f, t)) + Flow(q) * .25f); return c; }
			c.len = (bob ? .17f : .36f) + .07f * t; c.lift = .22f; c.most = bob ? .028f : .024f; c.gravity = .5f; c.wild = .025f; c.wide = .0022f; c.curl = bob ? 0 : wavy ? .3f : .1f; if (wavy) { c.most = .03f; c.len = .3f + .06f * t; } c.drape = true; c.dir = Unit(V3(.45f + (q.x < -.1f ? .75f : 0), s * 1.1f, .1f * t - .4f * (1 - t))); if (q.x < -.095f) { c.dir = Unit(V3(1.1f, s * .85f, .3f)); c.wide = .0013f; } else { const float edge = 1 - Rim(q); c.dir = Unit(c.dir + V3(1.6f * edge, 0, -.9f * edge)); c.lift = .22f * (1 - .8f * edge); c.wide = Mix(.0022f, .0014f, edge); } return c; });
		const auto Tail = [&](const V3& knot, const V3& out, float longest, float fat, bool plait) { m.Ball(Make(Fabric, l.topHex), head.p + head.Turn(knot), V3(.013f, .014f, .014f) * z, 10, 14); const int n = detail == 2 ? 900 : 70; for (int i = 0; i < n; i++) { const float a = k.R(0, Tau), r = std::sqrt(k.R(0, 1)) * fat; std::vector<V3> p; const float len = longest * k.R(.75f, 1.05f); const int steps = plait ? 16 : 8; for (int j = 0; j <= steps; j++) { const float f = static_cast<float>(j) / static_cast<float>(steps); const float full = plait ? r * (.85f + .5f * std::abs(std::sin(f * 15))) * (1 - .45f * f) : r * (1 + 1.5f * std::sin(f * 2.6f)), swirl = plait ? a + f * 9 : a; const V3 side = Unit(Cross(V3(0, 0, 1), out)); p.push_back(map.Clear(knot + (out * (.05f * std::sin(std::min(1.f, f * 1.6f) * 1.57f)) + side * (std::cos(swirl) * full) + V3(0, 0, -len * f * f - .02f * f + std::sin(swirl) * full)) * z, .006f, .45f)); } k.Ribbon(p, out, detail == 2 ? .0026f : .012f, k.R(.86f, 1.14f)); } };
		if (bun) { const V3 way = Unit(tie - SkullAt), knot = map.Clear(map.mid + way * (.13f * z), .012f, .018f); m.Ball(Shade(k.tone, .78f), head.p + head.Turn(knot + way * (.014f * z)), V3(.026f, .026f, .026f) * z, 12, 18); const V3 u = Unit(Cross(way, V3(0, 1, 0))), v = Cross(way, u); for (int i = 0; i < (detail == 2 ? 900 : 90); i++) { const float tilt = k.R(-.5f, .5f), from = k.R(0, Tau), rad = k.R(.026f, .031f); std::vector<V3> p; for (int j = 0; j <= 6; j++) { const float a = from + static_cast<float>(j) * .3f, e = tilt + .25f * std::sin(a * 2); p.push_back(knot + (way * .014f + (u * std::cos(a) + v * std::sin(a)) * (rad * std::cos(e)) + way * (rad * std::sin(e))) * z); } k.Ribbon(p, way, detail == 2 ? .0024f : .008f, k.R(.86f, 1.14f)); } }
		else if (pony) Tail(map.Clear(map.mid + V3(.13f, 0, .02f) * z, .012f, .016f), V3(1, 0, 0), .29f, .013f, h == "braid");
		else if (pigtails) for (float s : {-1.f, 1.f}) Tail(map.Clear(map.mid + V3(.03f, s * .12f, -.05f) * z, .008f, .014f), Unit(V3(.1f, s, 0)), .22f, .011f, true);
	}
}

/* ---- the face ---- */
void AddEyes(Mesh& m, const Look& l, const Bust& b, const Xf& head, int detail) {
	const char* const iris[4] = {"#4a2f1b", "#3d5a6e", "#4d5a35", "#2b1a10"}; const Skin white = Make(Eye, "#e6e0da"), pink = Make(Eye, "#c9a093"), ring = Make(Eye, "#191512"), pupil = Make(Eye, "#050506"), col = Make(Eye, iris[l.body.size() == TraitCount ? static_cast<size_t>(l.body[EyeColour] & 3) : l.skin > 2 ? 3 : static_cast<size_t>(l.face + l.skin) % 3]); const float r = .01435f * b.size * (1 + (b.eye - 1) * .6f);
	for (const V3& at : b.g.eye) { const V3 c = head.p + head.Turn(at + V3(.0006f, 0, 0)), f = head.x * -1, u = head.z, s = Cross(u, f); Part& p = m.part[Eye]; const int base = static_cast<int>(p.v.size()), rings = detail == 2 ? 26 : 9, sides = detail == 2 ? 32 : 12; for (int i = 0; i <= rings; i++) { const float t = static_cast<float>(i) / static_cast<float>(rings), a = t * t * 1.9f; const float bulge = a < .46f ? 1 + .055f * (1 - (a / .46f) * (a / .46f)) : 1; for (int j = 0; j <= sides; j++) { const float g = Tau * static_cast<float>(j) / static_cast<float>(sides); const V3 d = f * std::cos(a) + (s * std::cos(g) + u * std::sin(g)) * std::sin(a); p.v.push_back(c + d * (r * bulge)); p.n.push_back(d); const float streak = 1 + .3f * Bumps(V3(g * 7, a * 4, 3)) + .25f * Bell(a - .24f, .08f); p.c.push_back(a < .155f ? pupil : a < .37f ? Shade(col, streak) : a < .43f ? ring : Blend(white, pink, Smooth(.7f, 1.3f, a) * .8f)); } }
		for (int i = 0; i < rings; i++) for (int j = 0; j < sides; j++) { const int q = base + i * (sides + 1) + j, w = q + sides + 1; for (int k : {q, w, w + 1, q, w + 1, q + 1}) p.t.push_back(k); } }
}
void PaintSkin(Cloth& c, const Look& l) {
	const Skin tone = Make(Flesh, Tones[l.skin]), lip = l.fem ? Blend(tone, Make(Flesh, "#a02840"), .62f) : Blend(tone, Make(Flesh, "#8c4238"), .42f), nail = Blend(tone, Make(Flesh, "#f0c8bc"), .5f), beard = Blend(tone, Make(Flesh, l.hairHex), .3f); c.c.resize(c.v.size()); const int face_ = l.body.size() == TraitCount ? l.body[FacialHair] : 1;
	for (size_t i = 0; i < c.v.size(); i++) { const V3& q = c.rest[i]; Skin s = tone; const float mottled = 1 + .035f * Bumps(q * 55) + .03f * Bumps(q * 17 + V3(3, 1, 7)), y = std::abs(q.y); float red = 0;
		if (q.z > 1.5f && q.x < -.05f) { red = .55f * Bell(std::sqrt((y - .043f) * (y - .043f) + (q.z - 1.592f) * (q.z - 1.592f)), .02f) + .6f * Bell(std::sqrt(q.y * q.y + (q.z - 1.588f) * (q.z - 1.588f)), .013f); const float socket = Bell(std::sqrt((y - .03f) * (y - .03f) * .5f + (q.z - 1.622f) * (q.z - 1.622f)), .013f); s = Shade(s, 1 - .1f * socket, 1 - .16f * socket, 1 - .12f * socket); if (!l.fem && l.age > -.5f && face_ > 0) { if (face_ == 1) s = Blend(s, beard, BeardAt(1, q)); else { s = Blend(s, beard, .45f * BeardAt(1, q) * (face_ == 5 || face_ == 6 || face_ == 9 ? .3f : 1.f)); s = Blend(s, Make(Flesh, l.hairHex), .72f * BeardAt(face_, q)); } } }
		if (l.mean) { const float tip = std::abs(q.y);
			if (q.x < -.06f && q.z < 1.572f && q.z > 1.515f && tip < .034f) s = Blend(s, Make(Flesh, "#15100e"), .72f * Smooth(.034f, .026f, tip) * (std::abs(q.z - 1.558f) < .008f && tip < .022f ? 0.f : 1.f));
			if (q.x < -.04f && q.y > .02f && q.z > 1.562f && q.z < 1.645f && std::abs(q.y - .03f - (1.645f - q.z) * .33f) < .0032f) s = Make(Flesh, "#e8a9a0");
			if (q.z > 1.455f && q.z < 1.525f && q.y < -.02f && Bumps(q * 110) > .05f) s = Blend(s, Make(Flesh, "#16283c"), .7f); }
		if (c.code[i] == 4) red += .35f; if (c.code[i] == 3) s = nail; if (c.code[i] == 2 && l.fem) s = Shade(s, .8f, .72f, .74f); if (c.arm[i] > 2) red += .25f; s = Shade(s, mottled * (1 + .05f * red), mottled * (1 - .15f * red), mottled * (1 - .14f * red)); if (c.code[i] == 1) s = Shade(lip, 1 + .06f * Bumps(V3(q.x, q.y * 300, q.z * 30))); c.c[i] = s; }
}

/* ---- clothes ---- */
struct Fit { float body = .007f, hem = .016f, sleeve = .008f, cuff = .01f, bottom = .885f, arm = .52f, fold = .004f, neck = 0; Surface kind = Fabric; bool tucked = false; };
Fit TopFit(const std::string& top) {
	Fit f; if (top == "tee") { f.body = .01f; f.hem = .022f; } if (top == "flannel") { f.body = .01f; f.hem = .021f; f.sleeve = .01f; f.cuff = .012f; f.arm = 1.93f; f.fold = .0055f; f.bottom = .86f; } if (top == "hoodie") { f.body = .017f; f.hem = .02f; f.sleeve = .016f; f.cuff = .012f; f.arm = 1.97f; f.fold = .007f; f.bottom = .885f; } if (top == "leather" || top == "racing") { f.body = .016f; f.hem = .017f; f.sleeve = .014f; f.cuff = .013f; f.arm = 1.97f; f.fold = .0055f; f.bottom = .905f; f.kind = Leather; } if (top == "suit") { f.body = .014f; f.hem = .026f; f.sleeve = .012f; f.cuff = .015f; f.arm = 1.88f; f.fold = .003f; f.bottom = .925f; }
	if (top == "overall") { f.body = .012f; f.hem = .012f; f.sleeve = .012f; f.cuff = .011f; f.arm = 1.98f; f.fold = .006f; f.bottom = .97f; } if (top == "crop") { f.body = .005f; f.hem = .007f; f.sleeve = .007f; f.arm = 1.95f; f.fold = .003f; f.bottom = 1.075f; } if (top == "tank" || top == "bikini") { f.arm = -.2f; f.body = .005f; } return f; }
float Crease(const V3& q, float arm, float leg) { // sharp-edged folds, tight around the joints
	const float ridge = 1 - 2.4f * std::abs(arm > -.1f ? Bumps(V3(q.x * 13, q.y * 6 + arm * 1.5f, arm * 6.5f + q.x * 9)) : leg > .1f ? Bumps(V3(q.x * 11, q.y * 11, leg * 7 + q.x * 6 + 9)) : Bumps(V3(q.x * 8, q.y * 7 + q.z * 5, q.z * 13 - std::abs(q.y) * 9))); const float a = arm > -.1f ? .35f + Bell(arm - 1, .22f) * 1.1f + Bell(arm - 1.85f, .2f) * .5f + Bell(arm, .2f) * .4f : leg > .1f ? .28f + Bell(leg - 1, .16f) * .9f + Smooth(1.55f, 1.9f, leg) * .9f + Bell(leg - .06f, .13f) * .7f : .4f + Bell(q.z - 1.02f, .07f) * .6f; return ridge * a; }

// Cloth hangs across the dips in a body and doesn't follow them: relax the trunk, only ever outwards.
void Drape(Cloth& c, int passes) {
	std::vector<std::vector<int>> next(c.v.size());
	const std::vector<int>& faces = c.quad.empty() ? c.tri : c.quad; const size_t corners = c.quad.empty() ? 3 : 4;
	for (size_t i = 0; i + corners <= faces.size(); i += corners) for (size_t k = 0; k < corners; k++) { const int a = faces[i + k], b = faces[i + (k + 1) % corners]; next[static_cast<size_t>(a)].push_back(b); next[static_cast<size_t>(b)].push_back(a); }
	c.Normals();
	for (int pass = 0; pass < passes; pass++) {
		const std::vector<V3> was = c.v;
		for (size_t i = 0; i < c.v.size(); i++) {
			const float how = (1 - Smooth(-.35f, -.05f, c.arm[i])) * Smooth(1.43f, 1.37f, c.rest[i].z);
			if (how <= 0 || next[i].empty()) continue;
			V3 mean; for (int j : next[i]) mean = mean + was[static_cast<size_t>(j)];
			const float out = Dot(mean * (1.f / static_cast<float>(next[i].size())) - was[i], c.n[i]);
			if (out > 0) c.v[i] = was[i] + c.n[i] * (out * how);
		}
	}
	c.Normals();
}
void AddTop(Mesh& m, const Look& l, const Bust& b, const std::vector<Xf>& bones, int detail, const Fit& f) {
	Cloth c = TakeBody(1, b.g, bones, detail, [&](const V3& q, float arm, float) { if (arm > -.1f) return Mix(f.body, Mix(f.sleeve, f.cuff, Smooth(.4f, 1.9f, arm)), Smooth(-.1f, .3f, arm)) ; const float waist = Smooth(1.22f, 1.0f, q.z), chest = l.fem ? 0 : .004f * Bell(q.z - 1.26f, .1f); return Mix(f.body, f.hem, waist) + chest + (l.fem ? 0 : .008f * Bell(q.z - 1.06f, .09f)) + (q.z < .95f ? (.95f - q.z) * .12f : 0); });
	if (detail) c.Finer(); Drape(c, detail ? 90 : 4); if (detail == 2) c.Finer(); c.Triangles(); c.Normals(); if (detail) { for (size_t i = 0; i < c.v.size(); i++) c.v[i] = c.v[i] + c.n[i] * (Crease(c.rest[i], c.arm[i], -.6f) * f.fold); c.Normals(); }
	const bool suit = l.top == "suit", open_ = l.top == "leather" || l.top == "racing"; const float collar = suit ? 1.462f : l.top == "flannel" || open_ || l.top == "overall" ? 1.468f : 1.452f; const auto Neck = [&](const V3& q) { const float low = collar + (q.x + .02f) * (l.top == "tank" || l.top == "crop" ? .75f : .42f) - q.z - (l.fem && !open_ ? .018f * Smooth(0, -.08f, q.x) : 0), ring = std::sqrt((q.x + .012f) * (q.x + .012f) * .8f + q.y * q.y) - (l.top == "tank" ? .095f : l.fem && !open_ && !suit ? .088f : .073f); return std::max(low, ring); };
	c.Cut([&](size_t i) { const V3& q = c.rest[i]; const float a = c.arm[i]; return std::min({a > -.45f ? Mix(q.z - f.bottom, 1, Smooth(-.45f, -.2f, a)) : q.z - f.bottom, (f.arm - a) * .2f, Neck(q)}); });
	const Skin cloth = Make(f.kind, l.topHex); c.c.resize(c.v.size()); for (size_t i = 0; i < c.v.size(); i++) { const V3& q = c.rest[i]; Skin s = Shade(cloth, 1 + .05f * Bumps(q * 23)); const float a = c.arm[i], y = std::abs(q.y);
		if (l.top == "flannel") { const float u = a > -.1f ? a * .19f : q.z, w = a > -.1f ? q.x : q.y; const auto band = [](float v, float p) { const float t = v / p - std::floor(v / p); return Smooth(.0f, .06f, t) * Smooth(.5f, .44f, t); }; const float k = band(u, .062f) + band(w + .5f, .062f); s = Blend(s, Make(f.kind, "#16161c"), .36f * k); const float thin = Bell((u / .062f - std::floor(u / .062f) - .75f), .05f) + Bell(((w + .5f) / .062f - std::floor((w + .5f) / .062f) - .75f), .05f); s = Blend(s, Make(f.kind, "#e8dcc0"), std::min(.55f, .45f * thin)); }
		if (l.top == "racing" && a > -.1f && a < 2) { const float t = Smooth(.0f, .012f, q.z - (1.2f + 0 * y)) ; (void)t; if (a > .3f && a < 1.9f && q.x > -.03f - .09f * Smooth(1, 2, a) && q.x < .0f - .09f * Smooth(1, 2, a)) s = Make(f.kind, "#eeeeea"); } if (l.top == "racing" && a < -.1f && std::abs(q.z - 1.3f) < .02f) s = Make(f.kind, "#eeeeea");
		if (Neck(q) < .014f && !suit) s = Shade(s, .84f); if (l.top == "hoodie" && ((a < -.3f && q.z < f.bottom + .045f) || a > 1.84f)) s = Shade(s, .86f); if (l.top == "tee" && ((a > f.arm - .05f) || (a < -.4f && q.z < f.bottom + .012f))) s = Shade(s, .9f); c.c[i] = s; }
	// however thick the neck is, the cloth stays outside it
	const Xf& chest = bones[Spine3];
	const auto Posed = [&](int k) { const size_t i = static_cast<size_t>(k); return bones[i].p + bones[i].Turn(b.g.head[i]); };
	const V3 root = Posed(NeckBone), axis = Unit(Posed(HeadBone) - root), fwd = Unit(chest.x * -1 - axis * Dot(chest.x * -1, axis)), side = Cross(axis, fwd);
	std::vector<V3> throat; { const Cloth bare = TakeBody(0, b.g, bones, detail); for (size_t i = 0; i < bare.v.size(); i++) if (bare.arm[i] < -.3f && bare.rest[i].z > 1.40f && bare.rest[i].z < 1.56f) { const V3 d = bare.v[i] - root; const float h = Dot(d, axis); const V3 o = d - axis * h; throat.push_back(V3(std::atan2(Dot(o, side), Dot(o, fwd)), std::sqrt(Dot(o, o)), h)); } }
	const auto Girth = [&](float a, float h) { float most = 0; for (const V3& t : throat) { float d = std::abs(t.x - a); if (d > Tau / 2) d = Tau - d; if (d < .4f && std::abs(t.z - h) < .016f && t.y < .1f) most = std::max(most, t.y); } return most; };
	const auto Clear = [&](V3 q, float gap) { const V3 d = q - root; const float h = Dot(d, axis); const V3 o = d - axis * h; const float r = std::sqrt(Dot(o, o)); if (r < 1e-4f) return q; const float want = Girth(std::atan2(Dot(o, side), Dot(o, fwd)), h) + gap; return r < want ? root + axis * h + o * (want / r) : q; };
	for (size_t i = 0; i < c.v.size(); i++) if (c.rest[i].z > 1.425f && c.arm[i] < -.1f && std::abs(c.rest[i].y) < .09f) c.v[i] = Clear(c.v[i], .003f);
	Hollows(c, 90);
	if (suit) { // open to the button: shirt, tie and turned-back lapels
		const auto Gap = [](const V3& q) { return q.x < -.02f ? (q.z - 1.12f) * .3f - std::abs(q.y) : -1.f; }; Cloth shirt = c; shirt.Cut([&](size_t i) { return Gap(shirt.rest[i]) + .02f; }); for (size_t i = 0; i < shirt.v.size(); i++) { shirt.v[i] = shirt.v[i] - shirt.n[i] * .009f; const bool tie = std::abs(shirt.rest[i].y) < .016f + .012f * Smooth(1.42f, 1.16f, shirt.rest[i].z) && shirt.rest[i].z < 1.45f; shirt.c[i] = tie ? Shade(Make(f.kind, "#8f1526"), 1 + .15f * (std::fmod((shirt.rest[i].z + shirt.rest[i].y) * 90, 2.f) > 1)) : Make(f.kind, "#eeeeec"); if (tie) shirt.v[i] = shirt.v[i] + shirt.n[i] * .004f; } shirt.Sew(m);
		Cloth flap = c; flap.Cut([&](size_t i) { const V3& q = flap.rest[i]; const float g = Gap(q), wide = .052f * Smooth(1.12f, 1.3f, q.z) + .004f; return std::min(-g + .002f, std::min(g + wide, q.z - 1.13f)); }); for (size_t i = 0; i < flap.v.size(); i++) { flap.v[i] = flap.v[i] + flap.n[i] * .005f; flap.c[i] = Shade(flap.c[i], 1.16f); } flap.Sew(m); c.Cut([&](size_t i) { return -Gap(c.rest[i]); });
	}
	if (suit) { // the tails of the jacket hang from the hips as one skirt, open below the button
		const int n = detail ? 44 : 20; std::vector<V3> ring(static_cast<size_t>(n) + 1), many(static_cast<size_t>(n) + 1); V3 mid; int all = 0; for (size_t i = 0; i < c.v.size(); i++) if (c.arm[i] < -.4f && c.rest[i].z < f.bottom + .012f && c.rest[i].z > f.bottom - .003f) { mid = mid + c.v[i]; all++; } if (all > 8) { mid = mid * (1.f / static_cast<float>(all));
			const auto At = [&](const V3& p) { return (std::atan2(p.y - mid.y, -(p.x - mid.x)) / Tau + .5f) * static_cast<float>(n); }; for (size_t i = 0; i < c.v.size(); i++) if (c.arm[i] < -.4f && c.rest[i].z < f.bottom + .012f && c.rest[i].z > f.bottom - .003f) { const size_t k = static_cast<size_t>(At(c.v[i]) + .5f) % static_cast<size_t>(n); ring[k] = ring[k] + c.v[i]; many[k].x += 1; } for (int pass = 0; pass < n; pass++) for (size_t k = 0; k < static_cast<size_t>(n); k++) if (many[k].x < .5f) { const size_t a = (k + 1) % static_cast<size_t>(n), e = (k + static_cast<size_t>(n) - 1) % static_cast<size_t>(n); if (many[a].x > .5f) { ring[k] = ring[a] * (1 / many[a].x); many[k].x = 1; } else if (many[e].x > .5f) { ring[k] = ring[e] * (1 / many[e].x); many[k].x = 1; } } for (size_t k = 0; k < static_cast<size_t>(n); k++) ring[k] = ring[k] * (1 / std::max(1.f, many[k].x)); ring[static_cast<size_t>(n)] = ring[0];
			std::vector<std::vector<V3>> g; std::vector<V3> core; for (int r = 0; r <= 6; r++) { const float t = static_cast<float>(r) / 6; std::vector<V3> row; for (int k = 0; k <= n; k++) { V3 p = ring[static_cast<size_t>(k)]; const V3 o = Unit(V3(p.x - mid.x, p.y - mid.y, 0)); const float a = (static_cast<float>(k) / static_cast<float>(n) - .5f) * Tau, open = .1f + .3f * t * t; if (std::abs(a) < open) { const float slide = (a < 0 ? -open : open) - a; const int q = static_cast<int>(((a + slide) / Tau + .5f) * static_cast<float>(n) + .5f); if (t > .05f) p = ring[static_cast<size_t>(std::max(0, std::min(n, q)))]; } row.push_back(p + o * (.002f + .02f * t) + V3(0, 0, .012f - .135f * t)); } g.push_back(row); core.push_back(mid - V3(0, 0, .1f * t)); }
			const Skin tail = Shade(cloth, .97f); Part& fab = m.part[f.kind]; const size_t old_ = fab.v.size(); fab.grain.resize(old_); m.Sheet(g, core, [&](int, int) { return tail; });
			const Xf& hip = bones[PelvisBone]; for (size_t i = old_; i < fab.v.size(); i++) { const V3 d = fab.v[i] - hip.p; fab.grain.push_back(V3(Dot(hip.x, d), Dot(hip.y, d), Dot(hip.z, d))); } } } // they belong to the hips, however close the hands hang
	c.Sew(m); if (!detail) return;
	const auto Front = [&](float y, float z, float off) { size_t best = 0; float far_ = 9; for (size_t i = 0; i < c.v.size(); i++) if (c.arm[i] < -.1f && c.rest[i].x < -.02f) { const float d = (c.rest[i].y - y) * (c.rest[i].y - y) + (c.rest[i].z - z) * (c.rest[i].z - z); if (d < far_) { far_ = d; best = i; } } return c.v[best] + c.n[best] * off; };
	if (open_ || l.top == "overall") { std::vector<V3> zip; for (float z = l.top == "overall" ? 1 : f.bottom + .012f; z < collar - .035f; z += .03f) zip.push_back(Front(0, z, .0015f)); Tube(m, Make(Metal, "#b9bdc6"), zip, .0032f, 6); for (float s : {-1.f, 1.f}) { std::vector<V3> seam; for (int i = 0; i < 6; i++) seam.push_back(Front(s * (.075f + .012f * static_cast<float>(i) * .4f), 1.06f + .016f * static_cast<float>(i), .001f)); if (open_) Tube(m, Make(Metal, "#8d929c"), seam, .0022f, 6); } }
	if (l.top == "flannel") for (float z = f.bottom + .06f; z < collar - .05f; z += .085f) m.Ball(Make(Fabric, "#e9e4d8"), Front(0, z, .002f), V3(.0055f, .0055f, .0055f), 6, 10); if (suit) for (float z : {1.1f, 1.0f}) m.Ball(Make(Fabric, "#111118"), Front(.004f, z, .003f), V3(.0065f, .0085f, .0085f), 6, 12);
	if (l.top != "tank" && l.top != "crop") { // a neckband or collar grown from the edge of the neckline, so it always fits
		const int n = 48; std::vector<V3> edge(static_cast<size_t>(n)); std::vector<int> many(static_cast<size_t>(n), 0);
		for (size_t i = 0; i < c.v.size(); i++) if (c.rest[i].z > 1.36f && c.arm[i] < -.1f && std::abs(Neck(c.rest[i])) < .0015f) { const V3 d = c.v[i] - root; const float a = std::atan2(Dot(d, side), Dot(d, fwd)); const size_t k = static_cast<size_t>((a / Tau + 1) * n + .5f) % static_cast<size_t>(n); edge[k] = edge[k] + c.v[i]; many[k]++; }
		int filled = 0; for (size_t k = 0; k < edge.size(); k++) if (many[k]) { edge[k] = edge[k] * (1.f / static_cast<float>(many[k])); filled++; }
		if (filled > 6) {
			for (size_t k = 0; k < edge.size(); k++) if (!many[k]) { int lo = 1, hi = 1; while (!many[(k + edge.size() - static_cast<size_t>(lo)) % edge.size()]) lo++; while (!many[(k + static_cast<size_t>(hi)) % edge.size()]) hi++; const float t = static_cast<float>(lo) / static_cast<float>(lo + hi); edge[k] = edge[(k + edge.size() - static_cast<size_t>(lo)) % edge.size()] * (1 - t) + edge[(k + static_cast<size_t>(hi)) % edge.size()] * t; }
			for (int pass = 0; pass < 6; pass++) { const std::vector<V3> was = edge; for (size_t k = 0; k < edge.size(); k++) edge[k] = (was[(k + edge.size() - 1) % edge.size()] + was[k] * 2 + was[(k + 1) % edge.size()]) * .25f; }
			const bool stand = open_ || l.top == "overall", folded = l.top == "flannel" || suit; const float up = stand ? .032f : folded ? .022f : .011f;
			std::vector<std::vector<V3>> g; const int gap = stand || (folded && !suit) ? 1 : 0;
			std::vector<float> round_(edge.size()); for (size_t k = 0; k < edge.size(); k++) { const V3 d = edge[k] - root; const float h = Dot(d, axis); const V3 o = d - axis * h; round_[k] = Girth(std::atan2(Dot(o, side), Dot(o, fwd)), h + up * .6f) + .006f; }
			for (int pass = 0; pass < 8; pass++) { const std::vector<float> was = round_; for (size_t k = 0; k < round_.size(); k++) round_[k] = std::max(was[k], (was[(k + was.size() - 1) % was.size()] + was[(k + 1) % was.size()]) * .5f); }
			for (int k = 0; k <= 4; k++) { const float t = static_cast<float>(k) / 4; std::vector<V3> row; for (int i = gap; i <= n - gap; i++) { const V3 from = edge[static_cast<size_t>(i % n)]; const V3 d = from - root; const float h = Dot(d, axis); const V3 o = d - axis * h; const float r = std::sqrt(Dot(o, o)); const float high = h + up * t, snug = round_[static_cast<size_t>(i % n)], want = std::max(snug, r + (snug - r) * std::min(1.f, t * 1.3f)); row.push_back(k == 0 ? from - axis * .016f + o * (.016f / std::max(1e-4f, r)) : root + axis * high + o * (want / std::max(1e-4f, r))); } g.push_back(row); }
			const Skin band = suit ? Make(Fabric, "#eeeeec") : Shade(cloth, stand || folded ? .9f : .82f), inside = Shade(band, .7f);
			for (size_t k = 0; k + 1 < g.size(); k++) for (size_t i = 0; i + 1 < g[k].size(); i++) { const V3 &qa = g[k][i], &qb = g[k][i + 1], &qc = g[k + 1][i + 1], &qd = g[k + 1][i]; const V3 centre = (qa + qb + qc + qd) * .25f; V3 out = centre - root; out = Unit(Unit(out - axis * Dot(out, axis)) + axis * (k == 0 ? 1.5f : .15f)); m.Quad(band, qa, qb, qc, qd, out); const V3 in_ = out * -.0018f; m.Quad(inside, qa + in_, qb + in_, qc + in_, qd + in_, out * -1); }
		}
	}
	if (l.top == "hoodie") { // the hood lies over the shoulders
		std::vector<std::vector<V3>> g; const int n = 40; for (int k = 0; k <= 6; k++) { std::vector<V3> row; const float t = static_cast<float>(k) / 6; for (int i = 0; i <= n; i++) { const float a = Mix(.9f, Tau - .9f, static_cast<float>(i) / static_cast<float>(n)); const float cs = -std::cos(a), sn = std::sin(a), rear = Smooth(-.5f, .8f, cs); const float r = .074f + .05f * std::sin(t * 3.1f) * (.55f + .8f * rear) + .012f * t, z = 1.438f + rear * .03f + .05f * std::sin(t * 2.2f) - .06f * t * rear; row.push_back(Clear(chest.p + chest.Turn((V3(-.018f + cs * r * 1.02f, sn * r * 1.08f, z - 1.4f) * b.size) + (b.g.head[NeckBone] - V3(-.013f, 0, 1.493f) * 1.f) + V3(0, 0, 1.4f) + V3(0, 0, 0)), .012f)); } g.push_back(row); }
		std::vector<V3> mid(g.size(), chest.p + chest.Turn(b.g.head[NeckBone])); const Skin lining = Shade(cloth, .9f); m.Sheet(g, mid, [&](int, int) { return lining; });
	}
	if (l.top == "hoodie") for (float s : {-1.f, 1.f}) { std::vector<V3> cord; for (int i = 0; i < 6; i++) cord.push_back(Front(s * (.026f + .002f * static_cast<float>(i)), 1.4f - .024f * static_cast<float>(i), .004f)); Tube(m, Make(Fabric, "#e6e6e2"), cord, .0024f, 6); }
}
void AddTrousers(Mesh& m, const Look& l, const Bust& b, const std::vector<Xf>& bones, int detail) {
	const bool slim = l.fem, cargo = l.pants == "cargo", slacks = l.pants == "slacks", overall = l.top == "overall"; const Skin cloth = Make(Fabric, overall ? l.topHex : l.pantsHex);
	Cloth c = TakeBody(1, b.g, bones, detail, [&](const V3& q, float, float leg) { if (leg < .1f) return .0045f + .004f * Smooth(1.0f, .92f, q.z); return slim ? Mix(.0055f, .009f, Smooth(1.2f, 1.95f, leg)) : Mix(.0095f, slacks ? .03f : cargo ? .032f : .027f, Smooth(.5f, 1.85f, leg)) + (cargo ? .006f : 0); });
	if (detail) c.Finer(); c.Triangles(); c.Normals(); if (detail) { const float fold = slim ? .0035f : slacks ? .0035f : .0062f; for (size_t i = 0; i < c.v.size(); i++) c.v[i] = c.v[i] + c.n[i] * (Crease(c.rest[i], -.6f, c.leg[i]) * fold); c.Normals(); }
	const float top = overall ? 1.0f : l.fem ? 1.01f : .985f; c.Cut([&](size_t i) { return std::min({top - c.rest[i].z, (-.05f - c.arm[i]) * .2f, (1.965f - c.leg[i]) * .2f}); }); c.c.resize(c.v.size());
	const bool denim = l.pants == "jeans" || l.pants == "black"; for (size_t i = 0; i < c.v.size(); i++) { const V3& q = c.rest[i]; float worn = 1 + .06f * Bumps(q * 30); if (denim) worn += .5f * Bell(c.leg[i] - .55f, .35f) * Smooth(.04f, -.05f, q.x) * (l.pants == "black" ? .5f : 1) + .16f * Bumps(q * 70) * .5f; Skin s = Shade(cloth, worn); if (top - q.z < .034f) s = Shade(s, .82f); if (c.leg[i] > 1.945f) s = Shade(s, .84f); c.c[i] = s; } Hollows(c, 90); c.Sew(m);
}
// a two-piece swimsuit: the whole body is skin, and the pieces are cut to follow it
void AddBikini(Mesh& m, const Look& l, const Bust& b, const std::vector<Xf>& bones, int detail) {
	const auto Body = [&]() { Cloth c = TakeBody(1, b.g, bones, detail); if (detail) c.Finer(); if (detail == 2) c.Finer(); c.Triangles(); c.Normals(); return c; };
	const Cloth whole = Body();
	{ Cloth c = whole; c.Cut([&](size_t i) { return std::min((-.18f - c.arm[i]) * .2f, 1.47f - c.rest[i].z); }); PaintSkin(c, l); Hollows(c, 70); c.Sew(m); }
	const Skin cloth = Make(Fabric, l.topHex), edge = Make(Fabric, "#f4f1ea");
	const auto Piece = [&](float off, const std::function<float(const V3&)>& keep) { Cloth c = whole; for (size_t i = 0; i < c.v.size(); i++) c.v[i] = c.v[i] + c.n[i] * off; c.Cut([&](size_t i) { return c.arm[i] < -.25f ? keep(c.rest[i]) : -1.f; }); c.c.resize(c.v.size()); for (size_t i = 0; i < c.v.size(); i++) { const V3& q = c.rest[i]; c.c[i] = Shade(keep(q) < .007f ? edge : cloth, 1 + .04f * Bumps(q * 60)); } Hollows(c, 50); c.Sew(m); };
	if (!l.fem) { Piece(.013f, [](const V3& q) { return std::min(.995f + .015f * Smooth(-.05f, .08f, q.x) - q.z, q.z - .64f); }); return; } // swim shorts
	Piece(.006f, [](const V3& q) { // cups and the band under them
		const float t = Clamp((q.z - 1.218f) / .128f, 0, 1), half = Mix(.066f, .01f, t * t * .5f + t * .5f);
		const float cup = q.x < -.035f ? std::min({q.z - 1.218f, 1.346f - q.z, half - std::abs(std::abs(q.y) - .074f)}) : -1.f;
		const float band = std::min(q.z - 1.208f, 1.233f - q.z);
		return std::max(cup, band); });
	Piece(.0045f, [](const V3& q) { // briefs, cut higher at the front than the back
		const float y = std::abs(q.y), back = Smooth(-.03f, .05f, q.x), rise = Mix(1.02f, .72f, back);
		const float waist = 1.0f - .02f * Bell(y, .06f) * (1 - back) - q.z, leg = q.z - (.795f + rise * std::max(0.f, y - .028f));
		return std::min(waist, leg); });
	const auto On = [&](float y, float z, bool rear) { size_t best = 0; float far_ = 9; for (size_t i = 0; i < whole.v.size(); i++) if (whole.arm[i] < -.1f && (rear ? whole.rest[i].x > -.02f : whole.rest[i].x < -.04f)) { const float d = (whole.rest[i].y - y) * (whole.rest[i].y - y) + (whole.rest[i].z - z) * (whole.rest[i].z - z); if (d < far_) { far_ = d; best = i; } } return whole.v[best] + whole.n[best] * .007f; };
	for (float s : {-1.f, 1.f}) { // halter straps, tied behind the neck
		Tube(m, cloth, {On(s * .074f, 1.34f, false), On(s * .067f, 1.37f, false), On(s * .06f, 1.40f, false), On(s * .054f, 1.43f, false), On(s * .05f, 1.455f, false), On(s * .03f, 1.47f, true), On(0, 1.468f, true)}, .0035f, 6);
		m.Ball(Make(Metal, "#e8b93a"), On(s * .14f, .985f, false), V3(.008f, .008f, .008f), 8, 12); // gold rings at the hips
	}
	m.Ball(Make(Metal, "#e8b93a"), On(0, 1.243f, false), V3(.008f, .008f, .008f), 8, 12);
}
// a real shoe: a loft from heel to toe on a separate sole, carried by the foot bone
void AddShoes(Mesh& m, const Look& l, const Bust& b, const std::vector<Xf>& bones, int detail) {
	const bool boots = l.shoes == "boots", high = l.shoes == "hitops" || boots, loafer = l.shoes == "loafers", smart = loafer || boots; const Skin up = Make(smart ? Leather : Fabric, l.shoesHex), sole = Make(Matte, smart ? "#1a1613" : "#e9e7e0"), lace = Make(Fabric, boots ? "#3a2a18" : "#f4f4f0"), in = Make(Fabric, "#17171b"); const int n = detail ? 22 : 9, round = detail ? 26 : 12; const float k = b.size * (l.fem ? .95f : 1.02f);
	for (int side = 0; side < 2; side++) { const size_t f = side ? FootR : FootL; const Xf& x = bones[f]; const V3 heel(b.g.head[f].x, b.g.head[f].y, 0); const Xf turn = Xf::Yaw((side ? 1.f : -1.f) * .1f); const float in_ = side ? 1.f : -1.f; // towards the other foot
		const auto Half = [&](float t, float s) { const float w = t < .3f ? Mix(.03f, .034f, t / .3f) : t < .68f ? Mix(.034f, .049f, Smooth(.3f, .68f, t)) : .049f * std::sqrt(std::max(0.f, 1 - std::pow((t - .68f) / .325f, loafer ? 2.f : 2.4f))); const float round_ = t < .1f ? std::sqrt(std::max(0.f, 1 - std::pow((.1f - t) / .102f, 2.f))) : 1; return w * round_ * (1 + .12f * s * in_ * -1 * Smooth(.4f, .9f, t)); };
		const auto Place = [&](float t, float y, float z) { const V3 q = turn.Turn(V3(.075f - .29f * t, y, z) * k) + V3(heel.x, heel.y, 0); return x.p + x.Turn(q); };
		const float slab = smart ? .02f : .026f; const auto Lift = [&](float t) { return .012f * Smooth(.75f, 1, t); };
		// sole: a rounded slab
		{ std::vector<std::vector<V3>> g; std::vector<V3> mid; for (int i = 0; i <= n; i++) { const float t = static_cast<float>(i) / static_cast<float>(n); std::vector<V3> row; for (int j = 0; j <= 14; j++) { const float a = Tau * static_cast<float>(j) / 14, cs = std::cos(a), sn = std::sin(a); const float w = Half(t, cs) + .0045f, sq = std::pow(std::abs(sn), .45f) * (sn < 0 ? -1.f : 1.f), cq = std::pow(std::abs(cs), .45f) * (cs < 0 ? -1.f : 1.f); row.push_back(Place(t, w * cq, slab * .5f + slab * .5f * sq + Lift(t) + (smart && t > .3f && t < .42f && sn < 0 ? .008f : 0) - .001f)); } g.push_back(row); mid.push_back(Place(t, 0, slab * .5f + Lift(t))); } m.Sheet(g, mid, [&](int, int) { return sole; }); }
		// upper: tall at the ankle, low over the toes
		{ std::vector<std::vector<V3>> g; std::vector<V3> mid; for (int i = 0; i <= n; i++) { const float t = static_cast<float>(i) / static_cast<float>(n); const float tall = t < .36f ? (high ? .125f : loafer ? .062f : .076f) : t < .62f ? Mix(high ? .125f : loafer ? .062f : .078f, .056f, Smooth(.36f, .62f, t)) : Mix(.056f, .03f, Smooth(.62f, .98f, t)) * (t > .93f ? std::sqrt(std::max(0.f, 1 - std::pow((t - .93f) / .074f, 2.f))) * .5f + .5f : 1); std::vector<V3> row; for (int j = 0; j <= round; j++) { const float a = Tau / 2 * static_cast<float>(j) / static_cast<float>(round), cs = std::cos(a), sn = std::max(0.f, std::sin(a)); const float w = Half(t, cs), h = std::pow(sn, .62f), lean = 1 - .2f * h * h; row.push_back(Place(t, w * (cs < 0 ? -1.f : 1.f) * std::pow(std::abs(cs), .8f) * lean * .985f, slab * .85f + Lift(t) + tall * h * (1 + .0f * t))); } g.push_back(row); mid.push_back(Place(t, 0, slab)); }
			m.Sheet(g, mid, [&](int i, int j) { const float t = static_cast<float>(i) / static_cast<float>(n), a = std::abs(static_cast<float>(j) / static_cast<float>(round) - .5f); if (!smart && t > .82f) return Shade(up, l.shoes == "hitops" ? 2.f : .9f); if (!smart && t < .12f) return Shade(up, .8f); if (t < .34f && a < .13f) return in; return up; }); }
		if (detail && !loafer) for (int i = 0; i < 5; i++) { const float t = .4f + .055f * static_cast<float>(i), tall = Mix(high ? .125f : .078f, .056f, Smooth(.36f, .62f, t)), z = slab * .85f + tall; std::vector<V3> p; for (int j = -3; j <= 3; j++) { const float y = static_cast<float>(j) / 3; p.push_back(Place(t + .012f * y * (i % 2 ? 1.f : -1.f), y * .021f, z * (1 - .1f * y * y) + .001f)); } Tube(m, lace, p, .0022f, 6); }
		if (l.shoes == "sneaks" && detail) for (float s : {-1.f, 1.f}) { std::vector<V3> p; for (int j = 0; j < 6; j++) { const float t = .3f + .045f * static_cast<float>(j); p.push_back(Place(t, s * (Half(t, s) * .955f + .001f), .036f + .02f * std::pow(static_cast<float>(j) / 5, 2.f))); } Tube(m, Make(Fabric, "#3b4a66"), p, .0032f, 6); }
	}
}
void AddHat(Mesh& m, const Look& l, const Bust& b, const Xf& head, const Cloth& skin, int detail) {
	if (l.hat == "none") return; const Skin hat = Make(Fabric, l.hatHex); const float k = b.size; const V3 c = b.skull; const auto At = [&](const V3& q) { return head.p + head.Turn(c + q * k); }; Xf turn = head; turn.p = V3(); const int round = detail ? 48 : 20;
	const HeadMap map(skin, skin, b); const auto Shell = [&](float gap, float z0, float z1, float bump, const Skin& s, float tilt) { std::vector<std::vector<V3>> g; std::vector<V3> mid; const int rows = detail ? 12 : 6; for (int i = 0; i <= rows; i++) { const float a = Mix(0.02f, 1, static_cast<float>(i) / static_cast<float>(rows)); std::vector<V3> row; for (int j = 0; j <= round; j++) { const float w = Tau * static_cast<float>(j) / static_cast<float>(round); const V3 flat(std::cos(w), std::sin(w), 0); const float edge = z0 + tilt * flat.x; float up = std::atan2(edge, .09f); up = Mix(Tau / 4, up, a); V3 d = flat * std::cos(up) + V3(0, 0, std::sin(up)); float r = (map.At(d) + map.At(Unit(d + V3(.1f, .1f, .05f))) + map.At(Unit(d + V3(-.1f, -.1f, .05f)))) / 3 + (gap + bump * std::sin(a * 3.1f)) * k; V3 q = d * r; const float low = std::sin(std::atan2(edge, .09f)) * map.At(Unit(flat * .09f + V3(0, 0, edge))); q.z = low + (q.z - low) * z1; row.push_back(head.p + head.Turn(c + q)); } g.push_back(row); mid.push_back(At(V3())); } m.Sheet(g, mid, [&](int, int) { return s; }); };
	if (l.hat == "cap") { Shell(.011f, .038f, 1.06f, .006f, hat, 0); std::vector<std::vector<V3>> g; std::vector<V3> mid; for (int i = 0; i <= 8; i++) { const float t = static_cast<float>(i) / 8; std::vector<V3> row; for (int j = 0; j <= 20; j++) { const float a = Mix(-1.05f, 1.05f, static_cast<float>(j) / 20); const V3 d = Unit(V3(-std::cos(a), std::sin(a), .36f)); const V3 in = d * (map.At(d) + .012f * k); const float f_ = std::sqrt(std::max(0.f, std::cos(a * 1.49f))), reach = .075f * f_ * k; row.push_back(head.p + head.Turn(c + V3(in.x - reach * t, in.y * (1 - .06f * t), .053f * k - .022f * t * f_ * k - 1.6f * in.y * in.y * (.9f + t * f_) / k))); } g.push_back(row); mid.push_back(At(V3(-.1f, 0, -1))); } m.Sheet(g, mid, [&](int, int) { return Shade(hat, .92f); });  m.Ball(hat, head.p + head.Turn(c + V3(0, 0, .036f * k + (map.At(V3(0, 0, 1)) + .011f * k - .036f * k) * 1.06f)), V3(.006f, .006f, .004f), 6, 10); if (detail) { Xf face; face.x = turn.x * -1; face.y = turn.y * -1; face.z = turn.z; const V3 d = Unit(V3(-1, 0, .62f)); face.p = head.p + head.Turn(c + d * (map.At(d) + .02f * k)); Letters(m, Make(Fabric, "#f2f0e8"), "QM", face, .02f * k); } }
	if (l.hat == "beanie") { Shell(.012f, .012f, 1.1f, .009f, hat, -.02f); Shell(.0165f, .01f, .3f, 0, Shade(hat, .82f), -.02f); }
	if (l.hat == "cowboy") { Shell(.012f, .04f, 1.75f, .01f, hat, 0); std::vector<std::vector<V3>> g; std::vector<V3> mid; for (int i = 0; i <= 8; i++) { const float t = static_cast<float>(i) / 8; std::vector<V3> row; for (int j = 0; j <= 48; j++) { const float a = Tau * static_cast<float>(j) / 48, cs = std::cos(a), sn = std::sin(a); row.push_back(At(V3(cs * (.1f + .085f * t), sn * (.08f + .078f * t), .046f + .04f * t * t * std::pow(std::abs(sn), 3.f) - .02f * t * std::abs(cs)))); } g.push_back(row); mid.push_back(At(V3(0, 0, -1))); } m.Sheet(g, mid, [&](int, int) { return hat; }); std::vector<V3> band; for (int j = 0; j <= 40; j++) { const float a = Tau * static_cast<float>(j) / 40; const V3 d = Unit(V3(std::cos(a), std::sin(a), .55f)); band.push_back(head.p + head.Turn(c + d * (map.At(d) + .018f * k))); } Tube(m, Make(Leather, "#2a1a10"), band, .008f * k, 8); }
	if (l.hat == "shades") { const V3 e = (b.g.eye[0] + b.g.eye[1]) * .5f; const auto P = [&](float x, float y, float z) { return head.p + head.Turn(e + V3(x, y, z) * k); }; const Skin gold = Make(Metal, "#c9a86a"), lens = Make(Glass, "#08090c"); for (float s : {-1.f, 1.f}) { std::vector<V3> rim; std::vector<std::vector<V3>> g(5); std::vector<V3> mid(5, P(.1f, s * .032f, 0)); for (int j = 0; j <= 28; j++) { const float a = Tau * static_cast<float>(j) / 28, cs = std::cos(a), sn = std::sin(a); const float y = cs * (.0265f - .004f * sn), z = sn * (sn > 0 ? .017f : .024f) - .004f; const auto at = [&](float t) { return P(-.032f + .35f * (s * y * t + .031f) * (s * y * t + .031f) * 12 * .1f - .003f * (1 - t * t), s * .0325f + y * t * (1), z * t); }; for (int i = 0; i < 5; i++) g[static_cast<size_t>(i)].push_back(at(static_cast<float>(i) / 4)); rim.push_back(at(1)); } m.Sheet(g, mid, [&](int, int) { return lens; }); Tube(m, gold, rim, .0014f * k, 6); Tube(m, gold, {P(-.029f, s * .058f, .006f), P(-.01f, s * .073f, .007f), P(.04f, s * .078f, .005f), P(.075f, s * .078f, -.006f)}, .0014f * k, 6); } for (float z : {.004f, .012f}) Tube(m, gold, {P(-.031f, -.008f, z), P(-.0345f, 0, z + .002f), P(-.031f, .008f, z)}, .0013f * k, 6); }
}
}

// The jaw swings open about a hinge by the ears. The lips part along the middle and stay joined at the corners.
// Which points belong to the lower lip and everything below it, found by walking over the skin from the chin and from under the nose.
static const std::vector<char>& LowerLip() {
	static const std::vector<char> low = [] { const Grown& s = Standard(); const std::vector<int> q = SkinQuads(); std::vector<std::vector<int>> next(s.v.size()); for (size_t i = 0; i + 3 < q.size(); i += 4) for (size_t k = 0; k < 4; k++) { const int a = q[i + k], b = q[i + (k + 1) % 4]; next[static_cast<size_t>(a)].push_back(b); next[static_cast<size_t>(b)].push_back(a); }
		std::vector<float> from[2]; for (int side = 0; side < 2; side++) { std::vector<float>& d = from[side]; d.assign(s.v.size(), 9); std::set<std::pair<float, int>> open; for (size_t i = 0; i < s.v.size(); i++) { const V3& p = s.v[i]; if (next[i].empty() || p.x > -.12f || std::abs(p.y) > .03f || p.z < 1.53f || p.z > 1.578f) continue; if (side ? p.z < 1.5495f && p.x < -.143f + .3f * std::abs(p.y) : p.z > 1.567f) { d[i] = 0; open.insert({0.f, static_cast<int>(i)}); } }
			while (!open.empty()) { const auto at = *open.begin(); open.erase(open.begin()); const size_t a = static_cast<size_t>(at.second); if (at.first > d[a] || at.first > .06f) continue; for (int n : next[a]) { const size_t b = static_cast<size_t>(n); const V3 e = s.v[b] - s.v[a]; const float w = at.first + std::sqrt(Dot(e, e)); if (w < d[b]) { d[b] = w; open.insert({w, n}); } } } }
		std::vector<char> o(s.v.size(), 0); for (size_t i = 0; i < o.size(); i++) o[i] = from[1][i] >= 9 && from[0][i] >= 9 ? s.v[i].z < 1.5582f : from[1][i] < from[0][i]; return o; }();
	return low;
}
static void Gape(Grown& g, float size) {
	const Grown& s = Standard(); const V3 eyes = (g.eye[0] + g.eye[1]) * .5f, was = (s.eye[0] + s.eye[1]) * .5f, hinge = eyes + (V3(-.04f, 0, 1.592f) - was) * size; const float corner = .0268f, seam = 1.5582f, angle = .29f, sn = std::sin(angle), cs = std::cos(angle);
	for (size_t i = 0; i < g.v.size(); i++) {
		const V3& r = s.v[i]; if (r.z < 1.46f || std::abs(r.y) > .1f || r.x > -.03f) continue; V3& v = g.v[i]; const float out = std::abs(r.y), off = r.z - seam;
		const float part = out < corner ? .5f * std::sqrt(1 - (out / corner) * (out / corner)) : 0, wide = .026f + .55f * std::max(0.f, out - corner);
		float w = .5f + ((out < corner ? LowerLip()[i] != 0 : off < 0) ? 1.f : -1.f) * std::max(part, .5f * Smooth(0, wide, std::abs(off))); w *= Smooth(-.03f, -.075f, r.x) * Smooth(1.468f, 1.515f, r.z);
		const V3 d = v - hinge, to(d.x * cs - d.z * sn * -1, d.y, d.z * cs + d.x * sn); V3 q = v + (V3(to.x, v.y - hinge.y, to.z) + hinge - v) * w;
		const float near_ = Bell(off, .03f) * Smooth(-.09f, -.13f, r.x); q.y -= r.y * .2f * near_; if (off > 0) q.z += .0035f * Bell(off, .012f) * Bell(r.y, .02f); q.z += .0045f * Bell(r.z - 1.652f, .016f) * Smooth(-.08f, -.11f, r.x); v = q;
	}
}
// the points round the opening of the mouth, in order, as places in the coarse skin
static const std::vector<size_t>& MouthRing() {
	static const std::vector<size_t> ring = [] { const std::vector<Xf> still(static_cast<size_t>(BodyInfo.bones)); const Cloth c = TakeBody(0, Standard(), still, 2); std::vector<std::pair<int, int>> e; for (size_t i = 0; i + 3 < c.quad.size(); i += 4) for (size_t k = 0; k < 4; k++) { const int a = c.quad[i + k], b = c.quad[i + (k + 1) % 4]; if (c.rest[static_cast<size_t>(a)].z > 1.5f && c.rest[static_cast<size_t>(b)].z > 1.5f) e.push_back({a, b}); }
		std::vector<std::pair<int, int>> all = e; std::sort(all.begin(), all.end()); std::vector<std::pair<int, int>> open; for (const auto& q : e) if (!std::binary_search(all.begin(), all.end(), std::make_pair(q.second, q.first))) open.push_back(q);
		std::vector<size_t> o; if (open.empty()) return o; int at = open[0].first; for (size_t n = 0; n < open.size(); n++) { o.push_back(static_cast<size_t>(at)); for (const auto& q : open) if (q.first == at) { at = q.second; break; } } return o; }();
	return ring;
}
// Inside the mouth: a dark hollow behind the lips, and two rows of teeth. c is the coarse skin in its final pose.
static void AddMouth(Mesh& m, const Cloth& c, const Xf& head, float size) {
	const std::vector<size_t>& ring = MouthRing(); const size_t n = ring.size(); if (n < 8) return; const V3 back = head.x, up = head.z; V3 mid; for (size_t i : ring) mid = mid + c.v[i]; mid = mid * (1 / static_cast<float>(n));
	{ Part& p = m.part[Flesh]; p.grain.resize(p.v.size()); const int base = static_cast<int>(p.v.size()), rows = 7; for (int r = 0; r <= rows; r++) { const float t = static_cast<float>(r) / static_cast<float>(rows); for (size_t i = 0; i < n; i++) { const V3 a = c.v[ring[i]], d = a - mid; p.v.push_back(mid + back * (.055f * size * t + Dot(d, back) * (1 - t)) + (d - back * Dot(d, back)) * std::sqrt(std::max(0.f, 1 - t * t)) + back * .0004f); p.n.push_back(Unit(d * -1 - back * (.02f * t))); const bool low = c.rest[ring[i]].z < 1.5575f; p.c.push_back(Blend(Make(Flesh, low ? "#7a2f33" : "#5c2226"), Make(Flesh, "#120506"), Smooth(low ? .3f : .0f, low ? .95f : .6f, t))); p.grain.push_back(V3(-.1f, 0, 1.55f)); } }
		for (int r = 0; r < rows; r++) for (size_t i = 0; i < n; i++) { const int a = base + r * static_cast<int>(n) + static_cast<int>(i), b = base + r * static_cast<int>(n) + static_cast<int>((i + 1) % n), w = static_cast<int>(n); for (int q : {a, b, b + w, a, b + w, a + w, a, b + w, b, a, a + w, b + w}) p.t.push_back(q); } }
	for (int row = 0; row < 2; row++) { std::vector<std::pair<float, size_t>> arc; for (size_t i : ring) if (std::abs(c.rest[i].y) < .0215f && (c.rest[i].z > 1.5585f) == (row == 0)) arc.push_back({c.rest[i].y, i}); std::sort(arc.begin(), arc.end()); if (arc.size() < 4) continue; Part& p = m.part[Eye]; const int steps = 40;
		const auto On = [&](float y) { size_t k = 1; while (k + 1 < arc.size() && arc[k].first < y) k++; const float t = Clamp((y - arc[k - 1].first) / std::max(1e-5f, arc[k].first - arc[k - 1].first), 0, 1); return c.v[arc[k - 1].second] + (c.v[arc[k].second] - c.v[arc[k - 1].second]) * t; }; const auto Even = [&](float y) { V3 q; for (int g = -3; g <= 3; g++) q = q + On(Clamp(y + static_cast<float>(g) * .0028f, -.021f, .021f)) * (1 / 7.f); return q; };
		const int base = static_cast<int>(p.v.size()); for (int i = 0; i <= steps; i++) { const float u = static_cast<float>(i) / steps * 2 - 1, y = u * .019f, tooth = std::abs(std::sin(u * Tau * 1.75f)); const V3 a = Even(y) + back * (.0045f * size); const float tall = (row ? .0075f : .0115f) * size * (1 - .25f * u * u) - .0006f * (1 - tooth); const Skin white = Shade(Make(Eye, "#d9d2c2"), .62f + .3f * std::sqrt(tooth) * (1 - .35f * u * u));
			for (float e : {-.35f, .55f, 1.f}) { p.v.push_back(a + up * ((row ? 1.f : -1.f) * tall * e) + back * (e > .9f ? .0012f : 0)); p.n.push_back(Unit(back * -1 + head.y * (u * .7f))); p.c.push_back(e < 0 ? Make(Eye, "#8a4a4a") : white); } }
		for (int i = 0; i < steps; i++) for (int e = 0; e < 2; e++) { const int a = base + i * 3 + e; for (int q : {a, a + 1, a + 4, a, a + 4, a + 3, a, a + 4, a + 1, a, a + 3, a + 4}) p.t.push_back(q); } }
}
// The rim of each upper eyelid, as places in the body's own eyelash strips, from the nose outwards.
static const std::vector<size_t>* LidLines() {
	static const std::vector<std::vector<size_t>> lines = [] { const std::vector<size_t> left = {27, 13, 14, 20, 8, 3, 0, 18, 25, 32, 10}; const std::vector<Xf> still(static_cast<size_t>(BodyInfo.bones)); const Cloth c = TakeBody(2, Standard(), still, 2); std::vector<std::vector<size_t>> o = {left, {}};
		for (size_t i : left) { size_t best = i; float low = 9; for (size_t v = 0; v < c.v.size(); v++) { const V3 d = c.v[v] - V3(c.v[i].x, -c.v[i].y, c.v[i].z); if (Dot(d, d) < low) { low = Dot(d, d); best = v; } } o[1].push_back(best); } return o; }();
	return lines.data();
}
static void AddLashes(Mesh& m, const Cloth& c, const Xf& head, bool fem, float size) { // c: the eyelash strips in their final pose
	Part& p = m.part[Hair_]; const Skin dark = Make(Hair_, "#0f0a09"); const V3 fore = head.x * -1; p.grain.resize(p.v.size());
	const auto Strip = [&](const std::vector<V3>& q, const V3& side, float w0, float w1) { const int base = static_cast<int>(p.v.size()), n = static_cast<int>(q.size()); for (int i = 0; i < n; i++) { const float w = Mix(w0, w1, static_cast<float>(i) / static_cast<float>(n - 1)) * .5f; for (float s : {-1.f, 1.f}) { p.v.push_back(q[static_cast<size_t>(i)] + side * (w * s)); p.n.push_back(fore); p.c.push_back(dark); p.grain.push_back(V3()); } } for (int i = 0; i + 1 < n; i++) { const int a = base + i * 2; for (int k : {a, a + 1, a + 3, a, a + 3, a + 2}) p.t.push_back(k); } };
	for (int eye = 0; eye < 2; eye++) { const std::vector<size_t>& at = LidLines()[eye]; const float outer = eye ? -1.f : 1.f; std::vector<V3> e; for (size_t i = 0; i < at.size(); i++) { const V3 a = c.v[at[i ? i - 1 : 0]], b = c.v[at[i]], d = c.v[at[std::min(at.size() - 1, i + 1)]]; e.push_back((a + b * 2 + d) * .25f - fore * .0002f); } Strip(e, head.z, fem ? .0014f : .0008f, fem ? .0016f : .0008f);
		const int many = fem ? 24 : 16; for (int i = 0; i < many; i++) { const float t = (static_cast<float>(i) + .5f) / static_cast<float>(many) * static_cast<float>(e.size() - 1); const size_t k = std::min(e.size() - 2, static_cast<size_t>(t)); const V3 a = e[k] + (e[k + 1] - e[k]) * (t - static_cast<float>(k)); const float fan = t / static_cast<float>(e.size() - 1) * 2 - 1, len = (fem ? .0062f : .0034f) * size * (1 - .35f * fan * fan); const V3 dir = fore + head.y * (outer * fan * .55f); std::vector<V3> q; for (int j = 0; j <= 3; j++) { const float f = static_cast<float>(j) / 3; q.push_back(a + (dir * f + head.z * (.75f * f * f - .12f * f)) * len); } Strip(q, head.y, .00042f, .0001f); } }
}

// Reshapes a grown body to the creator's dials. Regions are picked on the resting standard body, so they land in the same
// place on every base. Distances are in metres; the face is around z 1.6 and looks towards -x.
static void Sculpt(Grown& g, const std::vector<int>& dial, bool fem) {
	if (dial.size() != TraitCount) return;
	const Grown& s = Standard(); const auto K = [&](int t) { return static_cast<float>(dial[static_cast<size_t>(t)] - 2); };
	const float jaw = K(JawWidth), chin = K(ChinLength), cheek = K(Cheekbones), nose = K(NoseSize), flare = K(NoseWidth), lips = K(LipSize), eyes = K(EyeSize), apart = K(EyeSpacing), ears = K(EarSize);
	const float shoulder = K(ShoulderWidth), chest = K(ChestSize), waist = K(WaistSize), hips = K(HipWidth), arms = K(ArmSize), legs = K(LegSize);
	const auto Ball = [](const V3& d, float x, float y, float z) { return std::exp(-(d.x * d.x / (x * x) + d.y * d.y / (y * y) + d.z * d.z / (z * z))); };
	// shoulders and hips slide whole limbs sideways, so the joints move by the same rule as the skin
	const auto Slide = [&](const V3& r) { const float side = r.y < 0 ? -1.f : 1.f, out = std::abs(r.y); V3 d;
		const bool arm = out > .2f && r.z > .9f; const float upper = arm ? 1 : Smooth(.05f, .2f, out) * Smooth(1.2f, 1.36f, r.z) * (1 - Smooth(1.45f, 1.52f, r.z));
		d.y += side * shoulder * .012f * upper;
		if (!arm) d.y += side * hips * .009f * Smooth(.0f, .09f, out) * (r.z < .92f ? 1 : Bell(r.z - .92f, .11f));
		return d; };
	const auto Around = [](const V3& v, const V3& a, const V3& b, float more) { const V3 along = b - a; const float t = Clamp(Dot(v - a, along) / Dot(along, along), 0, 1); const V3 on = a + along * t; return (v - on) * more; };
	for (size_t i = 0; i < g.v.size(); i++) {
		const V3& r = s.v[i]; V3& v = g.v[i]; const float side = r.y < 0 ? -1.f : 1.f, out = std::abs(r.y); V3 d;
		if (r.z > 1.49f && out < .14f) { // the face
			
			d.y += r.y * .075f * jaw * Bell(r.z - 1.535f, .028f) * Smooth(1.497f, 1.515f, r.z) * Smooth(.0f, -.04f, r.x);
			const float c = Ball(r - V3(-.14f, 0, 1.515f), .03f, .026f, .018f); d = d + V3(-.004f, 0, -.0075f) * (chin * c);
			const float k = Ball(r - V3(-.125f, side * .05f, 1.597f), .03f, .022f, .018f); d = d + V3(-.6f, side * .8f, 0) * (.0055f * cheek * k);
			const float n = Ball(r - V3(-.17f, 0, 1.595f), .024f, .02f, .024f); d = d + (r - V3(-.145f, 0, 1.605f)) * (.16f * nose * n); d.y += r.y * .17f * flare * Ball(r - V3(-.162f, 0, 1.588f), .026f, .024f, .013f);
			const float m = Ball(r - V3(-.151f, 0, 1.558f), .03f, .028f, .011f); d.x -= .0026f * lips * m; d.z += (r.z - 1.558f) * .26f * lips * m;
			const V3 eye(-.128f, side * .0293f, 1.6295f); const float e = Ball(r - eye, .026f, .019f, .017f); d = d + V3((r.x - eye.x) * .3f, r.y - eye.y, r.z - eye.z) * (.1f * eyes * e);
			d.y += side * .0026f * apart * Ball(r - eye, .04f, .022f, .022f);
			if (out > .068f && r.x > -.07f && r.z > 1.585f && r.z < 1.665f) d = d + (r - V3(-.035f, side * .072f, 1.622f)) * (.13f * ears);
		}
		else if (r.z <= 1.5f) {
			d = Slide(r);
			if (out > .2f && r.z > .9f) { const size_t u = side > 0 ? UpperArmL : UpperArmR; const V3 a = g.head[u], b = g.head[u + 1], c = g.head[u + 2]; const float fade = Smooth(.2f, .27f, out) * (1 - Smooth(.44f, .5f, out)); d = d + Around(v, out < .38f ? a : b, out < .38f ? b : c, (arms < 0 ? .075f : .13f) * arms * fade); }
			else {
				const float torso = 1 - Smooth(.19f, .23f, out);
				const float ch = chest * Bell(r.z - 1.29f, .085f) * torso; d.x += v.x * .065f * ch; d.y += v.y * .028f * ch; if (fem && r.x < -.02f) d.x -= .011f * chest * Ball(r - V3(-.09f, side * .07f, 1.28f), .09f, .06f, .055f);
				const float wa = waist * Bell(r.z - 1.09f, .085f) * torso; d.x += v.x * .085f * wa; d.y += v.y * .085f * wa;
				const float hp = hips * Bell(r.z - .93f, .09f) * torso; d.y += v.y * .05f * hp; d.x += std::max(0.f, v.x) * .07f * hp;
				if (r.z < .88f) { const size_t t = side > 0 ? ThighL : ThighR; const V3 a = g.head[t], b = g.head[t + 1], c = g.head[t + 2]; const float fade = (1 - Smooth(.74f, .88f, r.z)) * Smooth(.08f, .16f, r.z); d = d + Around(v, r.z > .515f ? a : b, r.z > .515f ? b : c, .095f * legs * fade); }
			}
		}
		v = v + d;
	}
	for (size_t b = 0; b < g.head.size(); b++) { // joints follow the skin around them
		const V3 h = s.head[b], t = s.tail[b]; if (h.z < 1.5f) g.head[b] = g.head[b] + Slide(h); if (t.z < 1.5f) g.tail[b] = g.tail[b] + Slide(t); }
	for (V3& e : g.eye) e.y += (e.y < 0 ? -1.f : 1.f) * .0026f * apart;
}

std::shared_ptr<const Bust> Cast(const Look& l) {
	auto b = std::make_shared<Bust>(); std::vector<std::pair<int, float>> mix; const int from = l.fem ? FemaleAfrican : MaleAfrican; const float heavy = Clamp((l.wide - (l.fem ? .9f : 1)) * 1.75f, -.35f, 1.1f);
	if (l.age >= -.5f) { if (l.skin >= 3) mix.push_back({from, l.skin == 4 ? 1.f : .7f}); else if (l.skin == 2) mix.push_back({from + 1, .75f}); else mix.push_back({from + 2, .8f}); if (std::abs(heavy) > .01f) mix.push_back({from + 3, heavy}); if (l.age > 0) mix.push_back({from + 4, l.age}); mix.push_back({from + 5 + l.face % 3, .9f}); }
	if (l.sad) mix.push_back({Frown, .9f}); else if (l.pose == 2 || l.pose == 3 || l.glad) mix.push_back({Smile, .85f}); else mix.push_back({Smile, .16f}); mix.push_back({Blink, .16f}); const int base = l.age < -.5f ? 2 : l.fem ? 1 : 0; b->g = Grow(base, mix); Sculpt(b->g, l.body, l.fem); if (l.body.size() == TraitCount) b->eye = 1 + .09f * static_cast<float>(l.body[EyeSize] - 2);
	const Grown& s = Standard(); const V3 eyes = (b->g.eye[0] + b->g.eye[1]) * .5f, was = (s.eye[0] + s.eye[1]) * .5f; float top = 0; for (size_t i = 0; i < b->g.v.size(); i++) top = std::max(top, b->g.v[i].z); b->size = Clamp((top - eyes.z) / .115f, .85f, 1.1f); b->skull = eyes + (SkullAt - was) * b->size;
	const auto Made = [&](int k, int morph, float more) { std::vector<std::pair<int, float>> with = mix; with.push_back({morph, more}); b->made[k] = Grow(base, with); Sculpt(b->made[k], l.body, l.fem); };
	Made(Blinking, Blink, .84f); Made(Smiling, l.sad ? Frown : Smile, .75f); b->made[Raising] = b->g; { const Grown& st = Standard(); for (size_t i = 0; i < b->g.v.size(); i++) { const V3& r = st.v[i]; if (r.z < 1.6f || r.x > -.06f) continue; const float y = std::abs(r.y); b->made[Raising].v[i].z += b->size * (.0068f * Bell(r.z - 1.654f, .0135f) * Smooth(.004f, .02f, y) * Smooth(-.07f, -.1f, r.x) + .0016f * Bell(r.z - 1.636f, .004f) * Bell(y - .03f, .014f)); } } b->made[Yawning] = b->g; Gape(b->made[Yawning], b->size); return b;
}

MeshPtr Dress(const Look& l, const Bust& b, const Stance& s, int detail, HeadRange* range) {
	auto m = std::make_shared<Mesh>(); const std::vector<Xf> bones = Bend(b.g, s), still(static_cast<size_t>(BodyInfo.bones)); const Xf& head = bones[HeadBone]; const Fit f = TopFit(l.top); const bool gloved = l.top == "overall";
	const bool swim = l.top == "bikini";
	const auto Hide = [&](const Grown& g) { Cloth c = TakeBody(0, g, bones, detail); if (detail == 2) c.Finer(); c.Triangles(); c.Normals(); c.Cut([&](size_t i) { const V3& q = c.rest[i]; const float a = c.arm[i]; if (a > -.3f) return (a - (f.arm - (f.arm < 0 ? .5f : .16f))) * .2f; return q.z - (swim ? 1.445f : l.top == "tank" || l.top == "crop" ? 1.2f : 1.39f); }); return c; };
	Cloth hide = Hide(b.g); { Cloth& c = hide; PaintSkin(c, l); if (gloved) for (size_t i = 0; i < c.c.size(); i++) if (c.arm[i] > 1.7f) { c.c[i] = Make(Flesh, "#17171b"); } Hollows(c, detail == 2 ? 170 : 60); c.Sew(*m); }
	if (l.top == "crop") { Cloth c = TakeBody(1, b.g, bones, detail); if (detail) c.Finer(); c.Triangles(); c.Normals(); c.Cut([&](size_t i) { return std::min({1.12f - c.rest[i].z, c.rest[i].z - .97f, (-.1f - c.arm[i]) * .2f}); }); PaintSkin(c, l); c.Sew(*m); }
	if (swim) AddBikini(*m, l, b, bones, detail); else { AddTop(*m, l, b, bones, detail, f); AddTrousers(*m, l, b, bones, detail); } AddShoes(*m, l, b, bones, detail);
	Cloth skin = TakeBody(0, b.g, still, detail), suit = TakeBody(1, b.g, still, detail); if (detail == 2) skin.Finer(); skin.Triangles(); skin.Normals(); suit.Triangles(); for (int k = 0; range && k < SurfaceCount; k++) range->from[k] = m->part[k].t.size();
	if (!l.masked) { AddEyes(*m, l, b, head, detail); std::vector<Root> roots; const bool alive = range && detail == 2;
		size_t first[SurfaceCount]; for (int k = 0; k < SurfaceCount; k++) first[k] = m->part[k].v.size();
		if (detail == 2) { if (alive) AddMouth(*m, TakeBody(0, b.g, bones, detail), head, b.size); AddLashes(*m, TakeBody(2, b.g, bones, detail), head, l.fem, b.size); }
		AddHair(*m, l, b, head, skin, suit, detail, alive ? &roots : nullptr); AddHat(*m, l, b, head, skin, detail);
		if (alive) { // how everything on the face moves for each expression
			for (Part& p : m->part) for (int e = 0; e < Expressions; e++) if (&p == &m->part[Flesh] || &p == &m->part[Hair_] || &p == &m->part[Eye]) { p.shift[e].resize(p.v.size()); p.turn[e].resize(p.v.size()); }
			// brows and beard ride on the nearest skin
			std::vector<std::vector<std::pair<size_t, float>>> held(roots.size()); { std::vector<size_t> face; for (size_t i = 0; i < skin.v.size(); i++) if (skin.rest[i].z > 1.48f && skin.rest[i].x < -.03f) face.push_back(i); std::sort(face.begin(), face.end(), [&](size_t i, size_t j) { return skin.v[i].z < skin.v[j].z; }); for (size_t r = 0; r < roots.size(); r++) { const V3 at = roots[r].at; float sum = 0; auto it = std::lower_bound(face.begin(), face.end(), at.z - .009f, [&](size_t i, float z) { return skin.v[i].z < z; }); for (; it != face.end() && skin.v[*it].z < at.z + .009f; ++it) { const V3 a = skin.v[*it] - at; const float far_ = Dot(a, a); if (far_ > 8e-5f) continue; const float w = 1 / (far_ + 2e-6f); sum += w; held[r].push_back({*it, w}); } for (auto& q : held[r]) q.second /= sum; } }
			for (int e = 0; e < Expressions; e++) {
				Cloth c = Hide(b.made[e]); c.c = hide.c; Mesh moved, extra; if (c.v.size() != hide.v.size()) continue; c.Sew(moved); AddMouth(extra, TakeBody(0, b.made[e], bones, detail), head, b.size); AddLashes(extra, TakeBody(2, b.made[e], bones, detail), head, l.fem, b.size);
				Part& face_ = m->part[Flesh]; const Part& to = moved.part[Flesh]; for (size_t i = 0; i < to.v.size() && i < first[Flesh]; i++) { const V3 d = to.v[i] - face_.v[i]; if (Dot(d, d) < 4e-10f && Dot(to.n[i] - face_.n[i], to.n[i] - face_.n[i]) < 1e-4f) continue; face_.shift[e][i] = d; face_.turn[e][i] = to.n[i] - face_.n[i]; }
				for (int k : {static_cast<int>(Flesh), static_cast<int>(Hair_), static_cast<int>(Eye)}) { Part& p = m->part[k]; const Part& q = extra.part[k]; for (size_t i = 0; i < q.v.size() && first[k] + i < p.v.size(); i++) { p.shift[e][first[k] + i] = q.v[i] - p.v[first[k] + i]; p.turn[e][first[k] + i] = q.n[i] - p.n[first[k] + i]; } }
				Cloth other = TakeBody(0, b.made[e], still, detail); other.Finer();
				for (size_t r = 0; r < roots.size(); r++) { V3 d; for (const auto& q : held[r]) d = d + (other.v[q.first] - skin.v[q.first]) * q.second; d = head.Turn(d); for (int i = 0; i < roots[r].count; i++) m->part[Hair_].shift[e][static_cast<size_t>(roots[r].base + i)] = d; }
			}
		}
	}
	for (int k = 0; range && k < SurfaceCount; k++) range->to[k] = m->part[k].t.size();
	for (Part& p : m->part) if (!p.grain.empty()) p.grain.resize(p.v.size());
	if (l.tall != 1) { auto t = std::make_shared<Mesh>(); Append(*t, *m, Xf(), l.tall); for (int k = 0; k < SurfaceCount; k++) { t->part[k].grain = m->part[k].grain; for (int e = 0; e < Expressions; e++) { t->part[k].shift[e] = m->part[k].shift[e]; t->part[k].turn[e] = m->part[k].turn[e]; for (V3& q : t->part[k].shift[e]) q = q * l.tall; } } return t; } return m;
}

/* ---- ways to stand and move ---- */
Stance StandingStance(int pose, bool fem) {
	Stance s; s.thigh[0] = V3(-.05f, .08f, -1); s.shin[0] = V3(.07f, .02f, -1); s.toes[0] = .34f; s.toes[1] = .12f; s.side = fem ? .05f : .025f; s.turn = .06f; s.twist = -.05f; s.look = -.04f;
	switch (pose) {
	case 1: s.upper[0] = V3(-.42f, .3f, -.88f); s.upper[1] = V3(-.46f, -.3f, -.88f); s.lower[0] = V3(-.42f, -.9f, .1f); s.lower[1] = V3(-.5f, .86f, .16f); s.hand[0] = V3(.05f, -.95f, .22f); s.hand[1] = V3(-.1f, .9f, -.12f); s.palm[0] = V3(1, 0, 0); s.palm[1] = V3(1, 0, 0); s.grip[0] = s.grip[1] = .5f; s.lean = -.03f; s.nod = -.04f; break;
	case 2: s.palm[1] = V3(-1, 0, 0); s.upper[1] = V3(-.35f, -.75f, -.35f); s.lower[1] = V3(-.32f, -.28f, 1); s.hand[1] = V3(-.18f, -.05f, 1); s.grip[1] = .08f; s.spread = .7f; s.tip = .06f; break;
	case 3: s.upper[0] = V3(-.35f, .42f, .85f); s.upper[1] = V3(-.35f, -.42f, .85f); s.lower[0] = V3(-.2f, -.32f, 1); s.lower[1] = V3(-.2f, .32f, 1); s.hand[0] = V3(-.1f, -.3f, 1); s.hand[1] = V3(-.1f, .3f, 1); s.palm[0] = V3(.1f, -1, 0); s.palm[1] = V3(.1f, 1, 0); s.grip[0] = s.grip[1] = 1.15f; s.lean = -.08f; s.nod = -.12f; break;
	case 5: s.upper[1] = V3(-.42f, -.3f, -.86f); s.lower[1] = V3(-.78f, .12f, .5f); s.hand[1] = V3(-.45f, .5f, .62f); s.palm[1] = V3(1, .35f, .1f); s.grip[1] = .78f; s.upper[0] = V3(-.12f, .3f, -.95f); s.lower[0] = V3(-.86f, -.3f, -.12f); s.hand[0] = V3(-.95f, -.2f, .05f); s.palm[0] = V3(.05f, -1, .25f); s.grip[0] = .82f; s.nod = .04f; break;
	case 6: s.upper[0] = V3(-.42f, .22f, -.88f); s.lower[0] = V3(-.8f, -.5f, .16f); s.hand[0] = V3(-.42f, -.56f, .6f); s.palm[0] = V3(1, -.3f, .1f); s.grip[0] = .74f; s.upper[1] = V3(-.44f, -.28f, -.86f); s.lower[1] = V3(-.8f, .5f, .22f); s.hand[1] = V3(-.45f, .74f, .46f); s.palm[1] = V3(1, .4f, -.1f); s.grip[1] = .78f; s.nod = .24f; s.look = .06f; break;
	case 4: s.lean = .34f; s.nod = .2f; s.upper[0] = V3(-.5f, .24f, -.8f); s.upper[1] = V3(-.42f, -.26f, -.85f); s.lower[0] = V3(-1, -.12f, .06f); s.lower[1] = V3(-1, .1f, -.05f); s.hand[0] = V3(-1, -.1f, .05f); s.hand[1] = V3(-1, .1f, .05f); s.palm[0] = V3(.1f, -.5f, -1); s.palm[1] = V3(.1f, .7f, -.7f); s.grip[0] = .55f; s.grip[1] = 1.2f; break;
	default: if (fem) { s.upper[0] = V3(.06f, .2f, -1); s.lower[0] = V3(-.3f, .02f, -1); } break; }
	return s;
}
Stance WalkingStance(float phase, bool fem) {
	Stance s; const float a = phase * Tau; s.lean = .04f; s.twist = .1f * std::sin(a); s.turn = -.05f * std::sin(a); s.side = .03f * std::cos(a) * (fem ? 1.6f : 1);
	for (int k = 0; k < 2; k++) { const float p = a + (k ? Tau / 2 : 0), f = k ? -1.f : 1.f, swing = std::sin(p), lift = std::max(0.f, std::cos(p)); s.thigh[k] = V3(-.46f * swing - .1f * lift, f * .045f, -1); s.shin[k] = V3(-.42f * swing + .78f * lift + .06f, f * .01f, -1); s.heel[k] = .75f * Smooth(.1f, 1, -swing) * Smooth(-.4f, .5f, std::cos(p)) - .3f * Smooth(.75f, 1, swing) + .3f * lift; s.toes[k] = .1f; const float arm = -std::sin(p); s.upper[k] = V3(-.4f * arm + .06f, f * .17f, -1); s.lower[k] = V3(-.45f * arm - .32f, f * -.03f, -1); s.hand[k] = V3(-.45f * arm - .3f, f * -.06f, -1); }
	return s;
}
Stance DancingStance(int kind, float beat) {
	Stance s; const float a = beat * Tau, sn = std::sin(a), cs = std::cos(a), hop = std::abs(std::sin(a)); s.side = .1f * sn; s.twist = .16f * cs; s.look = .18f * sn; s.nod = .1f * std::cos(a * 2);
	for (int k = 0; k < 2; k++) { const float f = k ? -1.f : 1.f, bend = .22f + .16f * std::max(0.f, f * sn); s.thigh[k] = V3(-bend, f * .17f, -1); s.shin[k] = V3(bend, f * -.05f, -1); s.heel[k] = .35f * std::max(0.f, -f * sn); s.toes[k] = .25f;
		switch (kind % 4) {
		case 0: s.upper[k] = V3(-.35f, f * .6f, .45f + .25f * hop); s.lower[k] = V3(-.2f, f * (.05f + .3f * sn * f), 1); s.hand[k] = V3(-.1f, f * .1f, 1); s.grip[k] = .15f; break; // both arms up, swaying
		case 1: s.upper[k] = V3(-.3f + .25f * f * cs, f * .5f, -.7f); s.lower[k] = V3(-.8f, f * -.25f, .35f + .45f * f * sn); s.hand[k] = V3(-.8f, f * -.2f, .5f); s.grip[k] = .9f; break; // elbows in, fists going
		case 2: if (k == 0) { s.upper[k] = V3(-.3f, .4f, .9f); s.lower[k] = V3(-.1f, .1f + .3f * sn, 1); s.hand[k] = s.lower[k]; s.grip[k] = .95f; } else { s.upper[k] = V3(.1f, -.5f, -.8f); s.lower[k] = V3(-.5f, -.1f, -.6f + .3f * cs); s.hand[k] = s.lower[k]; } break; // one fist in the air
		default: s.upper[k] = V3(-.6f, f * .5f, .2f); s.lower[k] = V3(-.45f, f * (-.55f - .35f * hop), .65f); s.hand[k] = V3(-.2f, f * -.4f, .9f); s.grip[k] = .05f; s.palm[k] = V3(0, -f, 0); } } // clapping overhead
	s.sink = .02f * hop; return s;
}
Stance FlaggerStance(float up) {
	Stance s; const float t = Smooth(0, 1, up); s.side = .05f; s.turn = .05f; s.thigh[0] = V3(-.03f, .16f, -1); s.thigh[1] = V3(-.02f, -.18f, -1); s.shin[0] = V3(.03f, .05f, -1); s.shin[1] = V3(.03f, -.05f, -1); s.lean = Mix(.05f, -.1f, t); s.nod = Mix(0, -.1f, t); for (int k = 0; k < 2; k++) { const float f = k ? -1.f : 1.f, a = Mix(-.95f, 1.2f, t); s.upper[k] = V3(-.22f, f * std::cos(a), std::sin(a)); s.lower[k] = V3(-.3f, f * std::cos(a + .18f), std::sin(a + .18f)); s.hand[k] = s.lower[k]; s.grip[k] = 1.1f; } return s;
}

// Where a hand can hold something, in the figure's own frame: the hollow of the fist, the way out of the palm, the way the
// fingers point, the way towards the thumb, and the spot where thumb and first finger meet.
struct Clutch { V3 hollow, palm, along, over, pinch; };
static Clutch HandAt(const Grown& g, const std::vector<Xf>& bones, int k, float tall) {
	const auto Head = [&](int b) { const size_t i = static_cast<size_t>(b); return bones[i].p + bones[i].Turn(g.head[i]); }; const auto Tip = [&](int b) { const size_t i = static_cast<size_t>(b); return bones[i].p + bones[i].Turn(g.tail[i]); };
	const int f = FirstFinger + k, wrist = k ? HandR : HandL; const V3 first = Head(f), mid = Head(f + 6), last = Head(f + 18), w = Head(wrist); Clutch c; c.along = Unit(mid - w); c.palm = Unit(Cross(Head(f + 12) - first, mid - w)); if (!k) c.palm = c.palm * -1; c.over = Unit(first - last); c.over = Unit(c.over - c.along * Dot(c.over, c.along));
	c.hollow = ((first + mid + last) * (1 / 3.f) + c.palm * .03f + c.along * .012f) * tall; c.pinch = (Tip(f + 24 + 4) + (Head(f + 2) + Head(f + 4)) * .5f) * .5f * tall; return c;
}
static Xf Facing(const V3& x, const V3& z, const V3& at) { Xf f; f.z = Unit(z); f.x = Unit(x - f.z * Dot(x, f.z)); f.y = Cross(f.z, f.x); f.p = at; return f; }
static void Slab(Mesh& m, const Skin& s, const Xf& f, const V3& at, const V3& size) { m.Box(s, f.p + f.Turn(at), size, f); }

static MeshPtr Stood(const Look& l, const std::shared_ptr<const Bust>& b, HeadRange* range = nullptr) {
	const Stance st = StandingStance(l.pose, l.fem); MeshPtr m = Dress(l, *b, st, 2, range); if (l.pose < 3) return m; const std::vector<Xf> bones = Bend(b->g, st); const Clutch left = HandAt(b->g, bones, 0, l.tall), right = HandAt(b->g, bones, 1, l.tall);
	if (l.pose == 3) { // a cup with two handles, one in each fist
		const V3 c = (left.hollow + right.hollow) * .5f + V3(0, 0, -.045f); const float reach = std::max(.07f, std::abs(left.hollow.y - right.hollow.y) * .5f); const Skin gold = Make(Metal, "#e8b93a"); m->Rod(Make(Metal, "#2a1c12"), c - V3(0, 0, .16f), c - V3(0, 0, .1f), .06f, .054f, 28); std::vector<std::vector<V3>> g; std::vector<V3> mid; const float pr[11][2] = {{.034f, -.1f}, {.016f, -.085f}, {.012f, -.05f}, {.022f, -.03f}, {.052f, -.01f}, {.07f, .03f}, {.077f, .08f}, {.083f, .14f}, {.09f, .155f}, {.083f, .15f}, {.06f, .04f}}; for (const auto& q : pr) { std::vector<V3> row; for (int j = 0; j <= 36; j++) { const float a = Tau * static_cast<float>(j) / 36; row.push_back(c + V3(std::cos(a) * q[0], std::sin(a) * q[0], q[1])); } g.push_back(row); mid.push_back(c + V3(0, 0, q[1])); } m->Sheet(g, mid, [&](int, int) { return gold; });
		for (float f : {-1.f, 1.f}) { const V3 grip = f > 0 ? left.hollow : right.hollow; std::vector<V3> p; const V3 from = c + V3(0, f * .062f, .01f), to = c + V3(0, f * .08f, .125f); for (int i = 0; i <= 14; i++) { const float t = static_cast<float>(i) / 14, u = 1 - t; const V3 low = V3(grip.x, c.y + f * (reach - .018f) / .75f, grip.z - .055f), high = V3(grip.x, c.y + f * (reach - .018f) / .75f, grip.z + .06f); p.push_back(from * (u * u * u) + low * (3 * u * u * t) + high * (3 * u * t * t) + to * (t * t * t)); } Tube(*m, gold, p, .0085f, 10); } }
	if (l.pose == 4) { // a spanner in the working hand
		const Skin steel = Make(Metal, "#b4bac4"); const V3 a = right.hollow - right.over * .075f, e = right.hollow + right.over * .15f; m->Rod(steel, a, e, .0085f, .0085f, 10); m->Ball(steel, a, V3(.017f, .017f, .017f), 8, 12); for (float f : {-1.f, 1.f}) m->Rod(steel, e, e + right.over * .03f + right.palm * (f * .017f), .0095f, .007f, 8); }
	if (l.pose == 5) { // a fan of tickets in the fingers, and the roll in the other hand
		const char* const col[3] = {"#ffd21f", "#ff6b5e", "#f4f4ee"}; const V3 up = Unit(V3(-.12f, 0, 1)), out = Unit(right.palm - up * Dot(right.palm, up)); const V3 wide = Cross(up, out);
		for (int i = 0; i < 5; i++) { const float a = (static_cast<float>(i) - 2) * .2f; const Xf f = Facing(out, up * std::cos(a) + wide * std::sin(a), right.pinch - up * .018f + out * (.0022f * static_cast<float>(i - 2))); Slab(*m, Make(Matte, col[i % 3]), f, V3(0, 0, .066f), V3(.0014f, .055f, .132f)); Slab(*m, Make(Matte, "#20222a"), f, V3(0, 0, .095f), V3(.0022f, .034f, .012f)); Slab(*m, Make(Matte, "#20222a"), f, V3(0, 0, .07f), V3(.0022f, .04f, .004f)); }
		m->Rod(Make(Matte, "#ffd21f"), left.hollow - left.over * .026f, left.hollow + left.over * .026f, .031f, .031f, 24); m->Rod(Make(Matte, "#8a6a10"), left.hollow - left.over * .0265f, left.hollow + left.over * .0265f, .01f, .01f, 14); }
	if (l.pose == 6) { // a fold of notes standing up between thumb and fingers, spread a little, and the next one in the other hand
		const Skin note = Make(Matte, "#7fae7c"), dark = Make(Matte, "#3f6b45"), edge = Make(Matte, "#dfe3c8"); const auto Note = [&](const Xf& f, float thick) { Slab(*m, note, f, V3(0, 0, .058f), V3(thick, .068f, .15f)); for (float side : {-1.f, 1.f}) { const float x = side * (thick * .5f + .0003f); Slab(*m, edge, f, V3(x, 0, .058f), V3(.0004f, .06f, .142f)); Slab(*m, note, f, V3(x * 1.2f, 0, .058f), V3(.0004f, .054f, .134f)); Slab(*m, dark, f, V3(x * 1.4f, 0, .06f), V3(.0004f, .03f, .04f)); for (float z : {.004f, .112f}) Slab(*m, dark, f, V3(x * 1.4f, .016f * (z > .05f ? 1.f : -1.f), z), V3(.0004f, .012f, .012f)); } };
		const auto Held = [&](const Clutch& c, float lean, float turn_, float ahead) { const V3 up = Unit(V3(-.16f, lean, 1)), out = Unit(c.palm - up * Dot(c.palm, up)), wide = Cross(up, out); return Facing(out, up * std::cos(turn_) + wide * std::sin(turn_), c.pinch - up * .016f + out * ahead); };
		for (int i = 0; i < 9; i++) Note(Held(left, .12f, (static_cast<float>(i) - 4) * .055f, .0024f * static_cast<float>(i - 4)), .001f);
		Note(Held(right, .1f, .1f, 0), .0012f); }
	return m;
}

MeshPtr MakeFigure(const Look& l) { return Stood(l, Cast(l)); }
float EyeHeight(const Look& l) { const auto b = Cast(l); return (b->g.eye[0].z + b->g.eye[1].z) * .5f * l.tall; }

/* ---- standing about ---- */
// Finds the nearest few points of the bare body, to borrow their bones.
struct Cloud { static constexpr float Cell = .03f; std::vector<V3> at; std::vector<size_t> who; std::unordered_map<int, std::vector<int>> grid;
	static int Key(int x, int y, int z) { return (x + 512) * 1048576 + (y + 512) * 1024 + (z + 512); } static int In(float v) { return static_cast<int>(std::floor(v / Cell)); }
	void Put(const V3& p, size_t id) { grid[Key(In(p.x), In(p.y), In(p.z))].push_back(static_cast<int>(at.size())); at.push_back(p); who.push_back(id); }
	int Near(const V3& p, int most, size_t* id, float* far_) const { int n = 0; for (int reach = 1; reach <= 6 && n < 1; reach += reach < 2 ? 1 : 2) { n = 0; for (int x = -reach; x <= reach; x++) for (int y = -reach; y <= reach; y++) for (int z = -reach; z <= reach; z++) { const auto it = grid.find(Key(In(p.x) + x, In(p.y) + y, In(p.z) + z)); if (it == grid.end()) continue; for (int i : it->second) { const V3 d = at[static_cast<size_t>(i)] - p; const float q = Dot(d, d); int k = n; if (n == most) { if (q >= far_[n - 1]) continue; k = n - 1; } else n++; while (k > 0 && far_[k - 1] > q) { far_[k] = far_[k - 1]; id[k] = id[k - 1]; k--; } far_[k] = q; id[k] = who[static_cast<size_t>(i)]; } } } return n; }
};
static const int LimbBone[Figure::Limbs] = {Spine3, HeadBone, UpperArmL, UpperArmR, LowerArmL, LowerArmR, HandL, HandR, ThighL, ThighR, CalfL, CalfR};
static int LimbOf(int bone) {
	if (bone == HeadBone) return 1; if (bone == HandL || (bone >= FirstFinger && (bone - FirstFinger) % 2 == 0)) return 6; if (bone == HandR || bone >= FirstFinger) return 7;
	switch (bone) { case UpperArmL: return 2; case UpperArmR: return 3; case LowerArmL: return 4; case LowerArmR: return 5; case ThighL: return 8; case ThighR: return 9; case CalfL: case FootL: case BallL: return 10; case CalfR: case FootR: case BallR: return 11; default: return 0; }
}
Figure MakePosed(const Look& l) {
	const auto b = Cast(l); Figure f; f.pose = l.pose; f.fem = l.fem; f.tall = l.tall; f.bust = b; const bool holding = l.pose >= 3; // props are built into the hands, everyone else is built at ease
	Look calm = l; if (!holding) calm.pose = 0; HeadRange head; const MeshPtr whole = Stood(calm, b, &head); f.bind = Bend(b->g, StandingStance(calm.pose, l.fem));
	static const Cloud flat = [] { Cloud c; const std::vector<size_t> all = BodyPoints(); for (size_t i : all) c.Put(Standard().v[i], i); return c; }(); // on the standard body
	static std::unordered_map<std::uint64_t, std::pair<std::array<unsigned char, 4>, std::array<float, 4>>> seen; // most people share most of these
	Cloud near_; for (size_t i : flat.who) near_.Put(Weigh(i, b->g.v[i], f.bind) * l.tall, i); // and as posed
	std::shared_ptr<Mesh> out[2] = {std::make_shared<Mesh>(), std::make_shared<Mesh>()};
	for (int kind = 0; kind < SurfaceCount; kind++) {
		const Part& from = whole->part[kind]; std::vector<int> map[2]; for (auto& v : map) v.assign(from.v.size(), -1);
		const auto Moves = [&](size_t v) { for (const auto& e : from.shift) if (v < e.size() && Dot(e[v], e[v]) > 0) return true; return false; };
		for (size_t i = 0; i + 2 < from.t.size(); i += 3) {
			const bool ofHead = i >= head.from[kind] && i < head.to[kind]; const size_t a = static_cast<size_t>(from.t[i]), c = static_cast<size_t>(from.t[i + 1]), e = static_cast<size_t>(from.t[i + 2]); const int p = ofHead && !Moves(a) && !Moves(c) && !Moves(e) ? Figure::Head : Figure::Body; Part& to = out[p]->part[kind];
			for (size_t v : {a, c, e}) { if (map[p][v] < 0) { map[p][v] = static_cast<int>(to.v.size()); to.v.push_back(from.v[v]); to.n.push_back(from.n[v]); to.c.push_back(from.c[v]); const V3 grain = v < from.grain.size() ? from.grain[v] : V3(); to.grain.push_back(grain);
				if (p == Figure::Body) { for (int x = 0; x < Expressions; x++) { to.shift[x].push_back(v < from.shift[x].size() ? from.shift[x][v] : V3()); to.turn[x].push_back(v < from.turn[x].size() ? from.turn[x][v] : V3()); } if (Moves(v)) f.faces[kind].push_back(map[p][v]);
					float sum[64] = {}; std::pair<std::array<unsigned char, 4>, std::array<float, 4>>* memo = nullptr; if (ofHead) sum[HeadBone] = 1; else { size_t id[4]; float far_[4]; const bool known = Dot(grain, grain) > .01f && grain.z > .02f; if (known) { const auto Q = [](float x) { return static_cast<std::uint64_t>(static_cast<std::int64_t>(std::lround(x * 5000)) + 65536) & 0x1fffff; }; const std::uint64_t key = Q(grain.x) << 42 | Q(grain.y) << 21 | Q(grain.z); const auto it = seen.find(key); if (it != seen.end()) { for (size_t k = 0; k < 4; k++) { f.bone[kind].push_back(it->second.first[k]); f.weight[kind].push_back(it->second.second[k]); } to.t.push_back(map[p][v]); continue; } memo = &seen[key]; }
						const int n = known ? flat.Near(grain, 4, id, far_) : near_.Near(from.v[v], 4, id, far_); for (int k = 0; k < n; k++) BonePull(id[k], 1 / (far_[k] + 1e-6f), sum); if (n == 0) sum[PelvisBone] = 1; }
					float all = 0; int pick[4]; float w[4]; for (int k = 0; k < 4; k++) { pick[k] = 0; for (int q = 1; q < 64; q++) if (sum[q] > sum[pick[k]]) pick[k] = q; w[k] = sum[pick[k]]; sum[pick[k]] = 0; all += w[k]; } for (int k = 0; k < 4; k++) { f.bone[kind].push_back(static_cast<unsigned char>(pick[k])); f.weight[kind].push_back(w[k] / all); if (memo) { memo->first[static_cast<size_t>(k)] = static_cast<unsigned char>(pick[k]); memo->second[static_cast<size_t>(k)] = w[k] / all; } } } }
				to.t.push_back(map[p][v]); } } }
	// a closing lid has to ride over the eyeball, not through it
	{ const Part& p = out[0]->part[Flesh]; f.lid.assign(p.v.size(), 0); f.ball = .01435f * b->size * (1 + (b->eye - 1) * .6f) * 1.065f * l.tall; const Xf& skull = f.bind[HeadBone]; for (int k = 0; k < 2; k++) f.eye[k] = (skull.p + skull.Turn(b->g.eye[k])) * l.tall; for (int i : f.faces[Flesh]) for (int k = 0; k < 2; k++) { const size_t v = static_cast<size_t>(i); const V3 a = p.v[v] - f.eye[k], c = a + p.shift[Blinking][v]; if (Dot(a, a) < f.ball * f.ball * 2.6f && Dot(a, a) > f.ball * f.ball * .9f && Dot(c, c) > f.ball * f.ball * .86f) f.lid[v] = static_cast<unsigned char>(k + 1); } }
	f.live = std::make_shared<Live>(); for (int k = 0; k < SurfaceCount; k++) { f.live->v[k] = out[0]->part[k].v; f.live->n[k] = out[0]->part[k].n; } for (int p = 0; p < 2; p++) f.piece[p] = out[p];
	for (int l_ = 0; l_ < Figure::Limbs; l_++) { f.limb[l_] = nullptr; f.bent[l_] = std::make_shared<Live>(); }
	{ std::shared_ptr<Mesh> cut[Figure::Limbs]; for (auto& c : cut) c = std::make_shared<Mesh>();
		for (int kind = 0; kind < SurfaceCount; kind++) { const Part& p = out[0]->part[kind]; if (p.t.empty()) continue; std::vector<int> at[Figure::Limbs]; for (auto& a : at) a.assign(p.v.size(), -1);
			for (size_t i = 0; i + 2 < p.t.size(); i += 3) { const size_t lead = static_cast<size_t>(p.t[i]) * 4; const int to = LimbOf(f.bone[kind][lead]); Part& q = cut[to]->part[kind]; for (size_t k = 0; k < 3; k++) { const int v = p.t[i + k]; int& id = at[to][static_cast<size_t>(v)]; if (id < 0) { id = static_cast<int>(q.v.size()); const size_t u = static_cast<size_t>(v); q.v.push_back(p.v[u]); q.n.push_back(p.n[u]); q.c.push_back(p.c[u]); q.grain.push_back(p.grain[u]); f.from[to][kind].push_back(v); } q.t.push_back(id); } } }
		for (int l_ = 0; l_ < Figure::Limbs; l_++) { f.limb[l_] = cut[l_]; for (int k = 0; k < SurfaceCount; k++) { f.bent[l_]->v[k] = cut[l_]->part[k].v; f.bent[l_]->n[k] = cut[l_]->part[k].n; } } }
	return f;
}
void Flex(Figure& f, const Stance& s, const float face[Expressions], Xf& head) {
	std::vector<Xf> now = Bend(f.bust->g, s); const auto Foot = [](const std::vector<Xf>& b, const Grown& g) { V3 p; for (int k : {static_cast<int>(FootL), static_cast<int>(FootR)}) p = p + (b[static_cast<size_t>(k)].p + b[static_cast<size_t>(k)].Turn(g.head[static_cast<size_t>(k)])) * .5f; return p; };
	V3 slip = Foot(f.bind, f.bust->g) - Foot(now, f.bust->g); slip.z = 0; // the feet stay put and the hips do the moving
	for (size_t b = 0; b < now.size(); b++) { const Xf& a = f.bind[b]; const auto Back = [&a](const V3& v) { return V3(Dot(a.x, v), Dot(a.y, v), Dot(a.z, v)); }; Xf r; r.x = now[b].Turn(Back(V3(1, 0, 0))); r.y = now[b].Turn(Back(V3(0, 1, 0))); r.z = now[b].Turn(Back(V3(0, 0, 1))); r.p = (now[b].p + slip - r.Turn(a.p)) * f.tall; now[b] = r; }
	head = now[HeadBone];
	for (int kind = 0; kind < SurfaceCount; kind++) { const Part& from = f.piece[Figure::Body]->part[kind]; if (from.v.empty()) continue; std::vector<V3>&v = f.live->v[kind], &n = f.live->n[kind]; const unsigned char* id = f.bone[kind].data(); const float* w = f.weight[kind].data();
		const auto Put = [&](size_t i, const V3& p, const V3& q) { const Xf& a = now[id[i * 4]]; const float w0 = w[i * 4]; if (w0 > .998f) { v[i] = a.p + a.Turn(p); n[i] = a.Turn(q); return; } V3 x = (a.p + a.Turn(p)) * w0, y = a.Turn(q) * w0; for (size_t k = 1; k < 4; k++) { const float t = w[i * 4 + k]; if (t <= 0) break; const Xf& c = now[id[i * 4 + k]]; x = x + (c.p + c.Turn(p)) * t; y = y + c.Turn(q) * t; } v[i] = x; n[i] = Unit(y); };
		for (size_t i = 0; i < v.size(); i++) Put(i, from.v[i], from.n[i]);
		if (face[0] + face[1] + face[2] + face[3] > .001f) for (int at : f.faces[kind]) { const size_t i = static_cast<size_t>(at); V3 p = from.v[i], q = from.n[i]; for (size_t e = 0; e < Expressions; e++) { p = p + from.shift[e][i] * face[e]; q = q + from.turn[e][i] * face[e]; } if (kind == Flesh && f.lid[i]) { const V3 d = p - f.eye[f.lid[i] - 1]; const float m = std::sqrt(Dot(d, d)); if (m < f.ball) p = f.eye[f.lid[i] - 1] + d * (f.ball / std::max(1e-5f, m)); } Put(i, p, Unit(q)); } }
	f.live->stamp++;
	for (int l_ = 0; l_ < Figure::Limbs; l_++) { const Xf& j = now[static_cast<size_t>(LimbBone[l_])]; f.joint[l_] = j; const auto Back = [&j](const V3& p) { return V3(Dot(j.x, p), Dot(j.y, p), Dot(j.z, p)); }; Live& b = *f.bent[l_]; b.stamp++; for (int kind = 0; kind < SurfaceCount; kind++) { const std::vector<int>& id = f.from[l_][kind]; for (size_t i = 0; i < id.size(); i++) { const size_t v = static_cast<size_t>(id[i]); b.v[kind][i] = Back(f.live->v[kind][v] - j.p); b.n[kind][i] = Back(f.live->n[kind][v]); } } }
}
void Mime(float time, float seed, int pose, float face[Expressions]) {
	const auto Dice = [seed](float n, float salt) { const float v = std::sin(n * 12.9898f + seed * 78.233f + salt * 37.719f) * 43758.5453f; return v - std::floor(v); };
	for (int e = 0; e < Expressions; e++) face[e] = 0; if (time <= 0) return;
	const auto Lid = [](float t) { return t < 0 || t > .27f ? 0.f : t < .08f ? Smooth(0, .08f, t) : 1 - Smooth(.12f, .27f, t); }; // quick shut, slower open
	{ const float gap = 3.6f, n = std::floor(time / gap), t = time - n * gap, at = .2f + 2.6f * Dice(n, 1); face[Blinking] = std::max(Lid(t - at), Dice(n, 2) < .22f ? Lid(t - at - .34f) : 0.f); }
	if (pose != 2 && pose != 3) { const float gap = 24, now = time + seed * 7 + 13, n = std::floor(now / gap), t = now - n * gap - 2 - 14 * Dice(n, 3); if (Dice(n, 4) < .6f && t > 0 && t < 4) { face[Yawning] = Smooth(0, 1.3f, t) * (1 - Smooth(2.5f, 3.6f, t)); face[Blinking] = std::max(face[Blinking], .92f * Smooth(.5f, 1.4f, t) * (1 - Smooth(2.7f, 3.8f, t))); } }
	{ const float gap = 9, n = std::floor((time + seed * 3) / gap), t = time + seed * 3 - n * gap - 1 - 3 * Dice(n, 5); if (Dice(n, 6) < .55f) face[Smiling] = Smooth(0, .6f, t) * (1 - Smooth(2.2f, 3.4f, t)) * (1 - face[Yawning]); }
	{ const float gap = 5.2f, n = std::floor((time + seed * 1.7f) / gap), t = time + seed * 1.7f - n * gap - 2.5f * Dice(n, 7); if (Dice(n, 8) < .5f) face[Raising] = Smooth(0, .18f, t) * (1 - Smooth(.9f, 1.5f, t)) * (1 - face[Yawning]); }
	// the people who greet you chat for a few seconds at a time
	if (pose == 2 || pose == 5 || pose == 6) { const float gap = 8, n = std::floor((time + seed * 2) / gap), t = time + seed * 2 - n * gap; if (Dice(n, 9) < .7f) { const float on = Smooth(.3f, .6f, t) * (1 - Smooth(3.6f, 4.2f, t)), beat = std::abs(std::sin(time * 9.1f) * .6f + std::sin(time * 5.7f + 1) * .4f) * (.55f + .45f * std::sin(time * 2.3f)); face[Yawning] = std::max(face[Yawning], .34f * on * std::max(0.f, beat)); face[Raising] = std::max(face[Raising], .5f * on * std::max(0.f, std::sin(time * 1.9f))); } }
}

// The things people do while they stand about.
enum Habit { AtEase, ArmsFolded, HandsOnHips, OneHip, Thinking, NeckRub, CheckWatch, BigStretch, HandsClasped, LookAround, ShiftLeft, ShiftRight, Shrug, HandsBehind, Habits };
Stance HabitStance(int k, bool fem) {
	Stance s = StandingStance(k == ArmsFolded ? 1 : 0, fem);
	switch (k) {
	case HandsOnHips: for (int i = 0; i < 2; i++) { const float f = i ? -1.f : 1.f; s.upper[i] = V3(.42f, f * .74f, -.66f); s.lower[i] = V3(-.34f, f * -.74f, -.7f); s.hand[i] = V3(-.72f, f * -.34f, -.5f); s.palm[i] = V3(.15f, f * -1, -.15f); s.grip[i] = .3f; } s.nod = -.03f; break;
	case OneHip: s.upper[0] = V3(.42f, .74f, -.66f); s.lower[0] = V3(-.34f, -.74f, -.7f); s.hand[0] = V3(-.72f, -.34f, -.5f); s.palm[0] = V3(.15f, 1.f * -1, -.15f); s.grip[0] = .3f; s.side = -.09f; s.tip = .07f; s.look = .12f; break;
	case Thinking: s.upper[1] = V3(-.5f, -.12f, -.86f); s.lower[1] = V3(-.5f, .34f, .86f); s.hand[1] = V3(-.1f, .32f, .9f); s.palm[1] = V3(.9f, .3f, .1f); s.grip[1] = .75f; s.upper[0] = V3(-.32f, .2f, -.92f); s.lower[0] = V3(-.45f, -.95f, .1f); s.hand[0] = V3(-.2f, -1, .1f); s.palm[0] = V3(1, 0, 0); s.grip[0] = .5f; s.nod = .06f; s.tip = -.07f; s.look = .16f; break;
	case NeckRub: s.upper[1] = V3(-.2f, -.86f, .32f); s.lower[1] = V3(.4f, .86f, .14f); s.hand[1] = V3(.42f, .9f, -.06f); s.palm[1] = V3(-.9f, .3f, 0); s.grip[1] = .4f; s.nod = .16f; s.tip = .1f; s.look = -.2f; break;
	case CheckWatch: s.upper[0] = V3(-.62f, .3f, -.72f); s.lower[0] = V3(-.7f, -.8f, .22f); s.hand[0] = V3(-.45f, -.95f, .1f); s.palm[0] = V3(.2f, .1f, -1); s.grip[0] = .6f; s.nod = .3f; s.look = .1f; break;
	case BigStretch: for (int i = 0; i < 2; i++) { const float f = i ? -1.f : 1.f; s.upper[i] = V3(-.1f, f * .75f, .7f); s.lower[i] = V3(.05f, f * -.3f, 1); s.hand[i] = V3(.05f, f * -.25f, 1); s.palm[i] = V3(-1, 0, 0); s.grip[i] = .3f; } s.lean = -.12f; s.nod = -.14f; break;
	case HandsClasped: for (int i = 0; i < 2; i++) { const float f = i ? -1.f : 1.f; s.upper[i] = V3(-.14f, f * .3f, -.95f); s.lower[i] = V3(-.56f, f * -.72f, -.62f); s.hand[i] = V3(-.2f, f * -.9f, -.42f); s.palm[i] = V3(1, 0, 0); s.grip[i] = .5f; } break;
	case HandsBehind: for (int i = 0; i < 2; i++) { const float f = i ? -1.f : 1.f; s.upper[i] = V3(.46f, f * .34f, -.85f); s.lower[i] = V3(.24f, f * -.78f, -.62f); s.hand[i] = V3(.08f, f * -.92f, -.3f); s.palm[i] = V3(1, 0, 0); } s.lean = -.03f; break;
	case LookAround: s.look = .62f; s.twist = .16f; s.nod = -.04f; break;
	case ShiftLeft: s.side = .11f; s.tip = .05f; s.look = -.18f; break;
	case ShiftRight: s.side = -.1f; s.tip = -.05f; s.look = .2f; s.twist = .08f; break;
	case Shrug: for (int i = 0; i < 2; i++) { const float f = i ? -1.f : 1.f; s.upper[i] = V3(-.18f, f * .5f, -.8f); s.lower[i] = V3(-.72f, f * .62f, .18f); s.hand[i] = V3(-.65f, f * .75f, .1f); s.palm[i] = V3(-.1f, 0, 1); s.grip[i] = .16f; } s.spread = .5f; s.tip = .12f; break;
	default: break; }
	return s;
}
static Stance Between(const Stance& a, const Stance& b, float t) {
	Stance s = a; const auto M = [t](float p, float q) { return p + (q - p) * t; }; const auto D = [t](const V3& p, const V3& q) { const V3 x = Unit(p), y = Unit(q); return Unit(x + (y - x) * t + V3(-.0001f, 0, 0)); };
	s.turn = M(a.turn, b.turn); s.lean = M(a.lean, b.lean); s.side = M(a.side, b.side); s.twist = M(a.twist, b.twist); s.nod = M(a.nod, b.nod); s.look = M(a.look, b.look); s.tip = M(a.tip, b.tip); s.sink = M(a.sink, b.sink); s.spread = M(a.spread, b.spread);
	for (int k = 0; k < 2; k++) { // an arm bows out in front as it goes from one place to the next, so it never passes through the body
		const float bow = std::sin(t * Tau / 2) * .35f * std::min(1.f, Unit(a.lower[k]).x * Unit(b.lower[k]).x < 0 || Dot(Unit(a.lower[k]) - Unit(b.lower[k]), Unit(a.lower[k]) - Unit(b.lower[k])) > .5f ? 1.f : 0.f);
		s.upper[k] = Unit(D(a.upper[k], b.upper[k]) + V3(0, (k ? -1.f : 1.f) * bow * .5f, 0)); s.lower[k] = Unit(D(a.lower[k], b.lower[k]) + V3(-bow, 0, 0)); s.hand[k] = Unit(D(a.hand[k], b.hand[k]) + V3(-bow, 0, 0)); s.palm[k] = D(a.palm[k], b.palm[k]); s.thigh[k] = D(a.thigh[k], b.thigh[k]); s.shin[k] = D(a.shin[k], b.shin[k]); s.grip[k] = M(a.grip[k], b.grip[k]); s.toes[k] = M(a.toes[k], b.toes[k]); s.heel[k] = M(a.heel[k], b.heel[k]); }
	return s;
}
Stance Moment(int pose, bool fem, float time, float seed) {
	Stance s = StandingStance(pose, fem); if (time <= 0) return s; const float t = time + seed * 2.3f;
	if (pose < 3) { // a new habit every few seconds, each eased into
		const float gap = 6.5f, clock = time + seed * 2.9f, n = std::floor(clock / gap), into = clock - n * gap;
		const auto Pick = [&](float k) { if (k < 1) return static_cast<int>(AtEase); const auto Dice = [&](float q) { const float v = std::sin(q * 41.37f + seed * 17.77f) * 15731.743f; return v - std::floor(v); }; if (pose == 1 && Dice(k + .5f) < .5f) return static_cast<int>(ArmsFolded); const int a = static_cast<int>(Dice(k) * 14) % Habits, last = static_cast<int>(Dice(k - 1) * 14) % Habits; const int k_ = a == last ? (a + 5) % Habits : a; return pose == 1 && (k_ == BigStretch || k_ == Shrug) ? static_cast<int>(HandsBehind) : k_; };
		const auto As = [&](float k) { return k < 1 ? StandingStance(pose, fem) : HabitStance(Pick(k), fem); }; s = Between(As(n - 1), As(n), Smooth(0, 1.15f, into)); const int now = Pick(n); const float on = Smooth(.8f, 1.6f, into);
		if (now == NeckRub && n >= 1) s.lower[1].y += .07f * on * std::sin(t * 6); if (now == LookAround && n >= 1) s.look += on * (-1.1f * Smooth(2.4f, 3.4f, into)); if (now == BigStretch && n >= 1) s.side += .08f * on * std::sin(t * 1.6f); if (now == Thinking && n >= 1) s.grip[1] += .15f * on * std::sin(t * 3);
		if (pose == 2 && n < 1) { s.lower[1].y += .32f * std::sin(t * 7.5f); s.hand[1].y += .4f * std::sin(t * 7.5f - .4f); } }
	if (pose == 5) { s.lower[1].z += .14f * std::sin(t * 1.7f); s.lower[1].y += .1f * std::sin(t * .8f); s.look += .2f * std::sin(t * .8f); }
	if (pose == 6) { s.lower[1].y += .12f - .3f * std::max(0.f, std::sin(t * 4.2f)); s.lower[1].z += .1f * std::max(0.f, std::cos(t * 4.2f)); s.hand[1].y += .1f * std::sin(t * 4.2f); s.look += .12f * std::sin(t * .4f); }
	if (pose == 4) for (int k = 0; k < 2; k++) { s.lower[k].z += (.12f + .08f * std::sin(t * .7f)) * std::sin(t * 6 + static_cast<float>(k) * Tau / 2); s.lower[k].y += .08f * std::sin(t * 3 + static_cast<float>(k)); }
	// breathing, and never quite standing still
	const float calm = pose == 3 ? .5f : 1; s.lean += .012f * std::sin(t * 1.6f); s.side += calm * .022f * std::sin(t * .53f); s.twist += calm * .035f * std::sin(t * .41f); s.look += calm * (.12f * std::sin(t * .52f) * std::sin(t * .19f + 1) + .05f * std::sin(t * 1.1f)); s.nod += .035f * std::sin(t * .77f); s.tip += .025f * std::sin(t * .37f + 2);
	for (int k = 0; k < 2; k++) { const float f = k ? -1.f : 1.f; s.upper[k].y += f * .014f * std::sin(t * 1.6f); s.lower[k].x += .03f * std::sin(t * .9f + static_cast<float>(k) * 2); s.grip[k] += .04f * std::sin(t * .8f + static_cast<float>(k)); }
	float face[Expressions]; Mime(time, seed, pose, face); const float gape = std::max(0.f, face[Yawning] - .35f); s.nod -= .22f * gape; s.lean -= .07f * gape; return s;
}

/* ---- the driver, in pieces that can move ---- */
DriverModel MakeRacer(const char* suitHex, const char* trimHex, int bike) {
	Look l; l.top = "overall"; l.topHex = suitHex; l.shoes = "hitops"; l.shoesHex = "#1b1c22"; l.masked = true; const auto b = Cast(l); DriverModel d; d.legs = std::make_shared<Mesh>(); d.torso = std::make_shared<Mesh>(); d.head = std::make_shared<Mesh>(); for (int k = 0; k < 2; k++) { d.upper[k] = std::make_shared<Mesh>(); d.lower[k] = std::make_shared<Mesh>(); }
	Stance s; s.floor = false; for (int k = 0; k < 2; k++) { const float f = k ? -1.f : 1.f; s.upper[k] = s.lower[k] = V3(-1, 0, 0); s.hand[k] = V3(-.92f, f * -.3f, .12f); s.grip[k] = 1.15f; s.thigh[k] = V3(-.39f, f * .05f, .15f); s.shin[k] = V3(-.31f, f * -.04f, -.28f); s.heel[k] = -.75f; s.toes[k] = .1f; if (bike == 1) { s.thigh[k] = V3(-.33f, f * .13f, -.2f); s.shin[k] = V3(.14f, f * -.02f, -.39f); s.heel[k] = 0; } if (bike == 2) { s.thigh[k] = V3(-.37f, f * .14f, -.12f); s.shin[k] = V3(.3f, f * -.03f, -.29f); s.heel[k] = .25f; } if (bike > 3) { s.thigh[k] = V3(-.36f, f * .19f, -.05f); s.shin[k] = V3(.06f, f * .02f, -.41f); s.heel[k] = 0; } if (bike == 3) { s.thigh[k] = V3(-.38f, f * .14f, .03f); s.shin[k] = V3(-.2f, f * .02f, -.37f); s.heel[k] = -.2f; } }
	const std::vector<Xf> bones = Bend(b->g, s); const auto Joint = [&](size_t k) { return bones[k].p + bones[k].Turn(b->g.head[k]); }; const V3 hip = (Joint(ThighL) + Joint(ThighR)) * .5f + V3(0, 0, .01f); const Skin trim = Make(Fabric, trimHex), black = Make(Leather, "#141519");
	{ Mesh legs; AddTrousers(legs, l, *b, bones, 1); AddShoes(legs, l, *b, bones, 1); Append(*d.legs, legs, Xf::Yaw(Tau / 2) * Xf::At(hip * -1), 1); }
	Mesh all; AddTop(all, l, *b, bones, 1, TopFit("overall")); { Cloth c = TakeBody(0, b->g, bones, 1); c.Triangles(); c.Normals(); c.Cut([&](size_t i) { return c.arm[i] > -.3f ? (c.arm[i] - 1.75f) * .2f : std::min(c.rest[i].z - 1.4f, 1.56f - c.rest[i].z); }); c.c.assign(c.v.size(), black); Hollows(c, 60); c.Sew(all); }
	// share the pieces out by where each triangle sits on the standard body
	const Grown& st = Standard(); const V3 shoulder = st.head[UpperArmL], elbow = st.head[LowerArmL]; const V3 along = elbow - shoulder; const auto into = [&](Mesh& to, const Part& p, int kind, size_t i, const Xf& x, float stretch) { Part& q = to.part[kind]; for (size_t k = 0; k < 3; k++) { const size_t v = static_cast<size_t>(p.t[i + k]); V3 at = x.p + x.Turn(p.v[v]); at.x *= stretch; q.t.push_back(static_cast<int>(q.v.size())); q.v.push_back(at); q.n.push_back(x.Turn(p.n[v])); q.c.push_back(p.c[v]); q.grain.push_back(p.grain[v]); } };
	Xf round = Xf::Yaw(Tau / 2); const auto From = [&](const V3& at) { Xf x = round; x.p = round.Turn(at) * -1; return x; }; const Xf toHip = From(hip); const float up = std::sqrt(Dot(along, along)), low = std::sqrt(Dot(st.head[HandL] - elbow, st.head[HandL] - elbow)) + .07f;
	for (int kind = 0; kind < SurfaceCount; kind++) { Part& p = all.part[kind]; p.grain.resize(p.v.size()); for (size_t i = 0; i + 2 < p.t.size(); i += 3) { const V3 g = (p.grain[static_cast<size_t>(p.t[i])] + p.grain[static_cast<size_t>(p.t[i + 1])] + p.grain[static_cast<size_t>(p.t[i + 2])]) * (1 / 3.f); const V3 q(g.x, std::abs(g.y), g.z); const int k = g.y < 0; const float t = Dot(q - shoulder, along) / Dot(along, along); if (q.y < .2f) into(*d.torso, p, kind, i, toHip, 1); else if (t < 1.03f) into(*d.upper[k], p, kind, i, From(Joint(k ? UpperArmR : UpperArmL)), DriverModel::Upper / up); if (q.y > .2f && t > .97f) into(*d.lower[k], p, kind, i, From(Joint(k ? LowerArmR : LowerArmL)), DriverModel::Lower / low); } }
	for (int k = 0; k < 2; k++) { const Skin suit = Make(Fabric, suitHex); d.upper[k]->Ball(suit, V3(0, 0, 0), V3(.062f, .058f, .062f), 12, 18); d.lower[k]->Ball(suit, V3(0, 0, 0), V3(.052f, .05f, .052f), 12, 18); d.upper[k]->Rod(trim, V3(.1f, 0, 0), V3(.125f, 0, 0), .063f, .062f, 22); }
	// harness straps and the helmet
	for (float f : {-1.f, 1.f}) Tube(*d.torso, Make(Fabric, trimHex), {V3(-.02f, f * .06f, .53f), V3(.09f, f * .075f, .47f), V3(.135f, f * .07f, .36f), V3(.15f, f * .05f, .2f), V3(.14f, f * .02f, .07f)}, .013f, 6);
	const Skin shell = Make(Paint, suitHex), stripe = Make(Paint, trimHex), seal = Make(Matte, "#0c0d10"); const auto Hull = [](float up_, float around, float grow) { const float cs = std::cos(around), sn = std::sin(around), z = std::sin(up_), h = std::cos(up_); const bool ahead = cs > 0; const float chin = ahead ? std::exp(-(z + .5f) * (z + .5f) / .12f) * .034f * cs : 0; return V3((cs * h * (ahead ? .138f : .142f) + chin) * grow, sn * h * .121f * (1 - .05f * std::max(0.f, -z)) * grow, .118f + z * (z > 0 ? .135f : .118f) * grow); };
	std::vector<std::vector<V3>> g; std::vector<V3> mid; for (int i = 0; i <= 30; i++) { std::vector<V3> row; const float u = -1.12f + 2.69f * static_cast<float>(i) / 30; for (int j = 0; j <= 56; j++) row.push_back(Hull(u, Tau * static_cast<float>(j) / 56 + Tau / 2, 1)); g.push_back(row); mid.push_back(V3(0, 0, .118f)); }
	d.head->Sheet(g, mid, [&](int i, int j) { const float u = -1.12f + 2.69f * (static_cast<float>(i) + .5f) / 30, w = std::abs(Tau * (static_cast<float>(j) + .5f) / 56 - Tau / 2); if (u > -.24f && u < .52f && w > Tau / 2 - 1.18f) return seal; const float side = std::abs(Hull(u, Tau * (static_cast<float>(j) + .5f) / 56 + Tau / 2, 1).y); return side < .026f || (u > -.42f && u < -.3f) ? stripe : shell; });
	g.clear(); mid.clear(); for (int i = 0; i <= 12; i++) { std::vector<V3> row; for (int j = 0; j <= 30; j++) row.push_back(Hull(-.21f + .7f * static_cast<float>(i) / 12, -1.14f + 2.28f * static_cast<float>(j) / 30, 1.018f)); g.push_back(row); mid.push_back(V3(0, 0, .118f)); } d.head->Sheet(g, mid, [&](int, int) { return Make(Glass, "#0a0d14"); }); for (float f : {-1.f, 1.f}) { const V3 p = Hull(.12f, f * 1.25f, 1.01f); d.head->Rod(Make(Metal, "#8d929c"), p, p + V3(0, f * .006f, 0), .012f, .011f, 16); } for (int i = -1; i <= 1; i++) d.head->Box(seal, Hull(-.62f, .16f * static_cast<float>(i), 1.012f), V3(.008f, .014f, .012f)); return d;
}

/* ---- people who move ---- */
Troupe MakeTroupe(int looks, int frames, int detail, bool dancing) {
	const char *const tops[8] = {"tee", "hoodie", "tee", "leather", "tank", "flannel", "tee", "hoodie"}, *const hers[8] = {"tee", "crop", "tank", "tee", "crop", "hoodie", "tee", "leather"}, *const col[8] = {"#c8323c", "#2f6f86", "#dcd6c8", "#23242b", "#c99a2e", "#8a3b32", "#51588a", "#4c5b3a"}, *const legs[4] = {"#2c3550", "#1b1c22", "#4a4438", "#35415e"}, *const his[4] = {"crop", "buzz", "pompadour", "afro"}, *const her[4] = {"long", "pony", "bob", "long"}, *const dye[4] = {"#1a1210", "#3f2a1a", "#7a5530", "#120e0d"};
	Troupe t; t.looks = looks; t.frames = frames; for (int i = 0; i < looks; i++) { Look l; l.fem = i % 2 == 1; l.top = l.fem ? hers[i % 8] : tops[i % 8]; l.topHex = col[(i * 3 + (dancing ? 0 : 5)) % 8]; l.pantsHex = legs[(i / 2 + i) % 4]; l.skin = (i * 2 + (dancing ? 1 : 0)) % 5; l.hair = l.fem ? her[i / 2 % 4] : his[i / 2 % 4]; l.hairHex = dye[i % 4]; l.face = i; l.wide = l.fem ? .9f + .05f * static_cast<float>(i % 3) : 1 + .09f * static_cast<float>(i % 4); l.tall = l.fem ? .99f : .98f + .02f * static_cast<float>(i % 3); l.shoesHex = i % 3 ? "#e4e2dc" : "#23242a"; l.glad = dancing; l.age = !dancing && i % 4 == 2 ? .8f : 0; const auto b = Cast(l); for (int f = 0; f < frames; f++) { const float p = static_cast<float>(f) / static_cast<float>(frames); t.mesh.push_back(Dress(l, *b, dancing ? DancingStance(i, p) : WalkingStance(p, l.fem), detail)); } } return t;
}
Troupe MakeSwimmers(int looks, int frames) { // dancing by the strip in what they wore to the beach
	const char *const wear[8] = {"#ff5fae", "#22b8c8", "#ffd21f", "#ff7a3a", "#8b5cf6", "#2f7bff", "#e83a3a", "#2fbf71"}, *const his[4] = {"crop", "curly", "buzz", "fade"}, *const her[4] = {"long", "wavy", "pony", "bun"}, *const dye[5] = {"#1a1210", "#5a3520", "#c9a05a", "#2a1a14", "#8a4a2a"};
	Troupe t; t.looks = looks; t.frames = frames; for (int i = 0; i < looks; i++) { Look l; l.fem = i % 2 == 0; l.top = "bikini"; l.topHex = wear[(i * 3 + 1) % 8]; l.skin = (i * 3 + 1) % 5; l.hair = l.fem ? her[i / 2 % 4] : his[i / 2 % 4]; l.hairHex = dye[i % 5]; l.face = i + 2; l.wide = l.fem ? .92f + .05f * static_cast<float>(i % 3) : 1.02f + .05f * static_cast<float>(i % 3); l.tall = l.fem ? .98f : 1.01f; l.shoesHex = "#e9e2d0"; l.glad = true; if (i % 3 == 1) { l.hat = "shades"; } const auto b = Cast(l); for (int f = 0; f < frames; f++) t.mesh.push_back(Dress(l, *b, DancingStance(i + 1, static_cast<float>(f) / static_cast<float>(frames)), 0)); } return t;
}
Troupe MakeFlagger(int frames, std::vector<Xf>& hands) {
	Look l; l.fem = true; l.top = "bikini"; l.topHex = "#d81f8f"; l.hair = "long"; l.hairHex = "#4a2a18"; l.wide = .92f; l.face = 1; l.glad = true; l.shoes = "boots"; l.shoesHex = "#1b1518"; const auto b = Cast(l); Troupe t; t.looks = 1; t.frames = frames; for (int f = 0; f < frames; f++) { const Stance s = FlaggerStance(static_cast<float>(f) / static_cast<float>(frames - 1)); t.mesh.push_back(Dress(l, *b, s, 2)); const std::vector<Xf> bones = Bend(b->g, s); for (int k = 0; k < 2; k++) { const size_t h = k ? HandR : HandL; Xf x; x.z = Unit(s.lower[k]); x.y = Unit(Cross(x.z, V3(-1, 0, 0))); x.x = Cross(x.y, x.z); x.p = bones[h].p + bones[h].Turn(b->g.tail[h]) + x.z * .03f; hands.push_back(x); } } return t;
}
MeshPtr MakeFlag() {
	auto a = std::make_shared<Mesh>(); const Skin white = Make(Fabric, "#ececf0"), black = Make(Fabric, "#121216"); a->Rod(Make(Metal, "#c5cad6"), V3(0, 0, -.12f), V3(0, 0, .72f), .009f, .008f, 10); std::vector<std::vector<V3>> g; std::vector<V3> mid; for (int i = 0; i <= 24; i++) { std::vector<V3> row; for (int j = 0; j <= 16; j++) { const float u = static_cast<float>(i) / 24, v = static_cast<float>(j) / 16; row.push_back(V3(std::sin(u * 7 + v * 1.4f) * .035f * u, .01f + u * .52f, .71f - v * .38f - u * u * .05f)); } g.push_back(row); mid.push_back(V3(-1, 0, 0)); }
	a->Sheet(g, mid, [&](int i, int j) { return (i / 4 + j / 4) % 2 ? black : white; }); return a;
}
}
