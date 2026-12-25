#include "QmlBody.h"

#include <algorithm>
#include <cstring>
#include <unordered_map>

namespace QML {
namespace {
template <class T> const T* Data(int which) { return reinterpret_cast<const T*>(reinterpret_cast<const unsigned char*>(BodyWords) + BodyInfo.at[which]); }
constexpr int Bases = 3, Morphs = 19; enum { QuadsAt = Bases + Morphs, LowSkin, LowSuit, BoneAt, WeightAt, CodeAt, TextureAt, ParentAt, JointAt, JointMove, ScaleAt };
constexpr float Unit16 = 2.2f / 32767;

Xf Mul(const Xf& a, const Xf& b) { Xf r; r.x = a.Turn(b.x); r.y = a.Turn(b.y); r.z = a.Turn(b.z); return r; }
Xf Spin(const V3& axis, float angle) { // turn about a unit axis
	const float c = std::cos(angle), s = std::sin(angle), k = 1 - c; Xf r; const auto one = [&](const V3& v) { return v * c + Cross(axis, v) * s + axis * (Dot(axis, v) * k); }; r.x = one(V3(1, 0, 0)); r.y = one(V3(0, 1, 0)); r.z = one(V3(0, 0, 1)); return r; }
Xf Arc(const V3& from, const V3& to) { // shortest turn between two directions
	const V3 a = Unit(from), b = Unit(to), x = Cross(a, b); const float s = std::sqrt(Dot(x, x)), c = Dot(a, b); if (s < 1e-5f) return Xf(); return Spin(x * (1 / s), std::atan2(s, c)); }
struct Guide { std::vector<float> arm, leg; };
float Reach(const V3& p, const V3& a, const V3& b) { const V3 d = b - a; return Dot(p - a, d) / Dot(d, d); }
const Guide& Guides() { // how far down an arm or leg each point of the standard body lies
	static const Guide g = [] {
		Guide o; const Grown& s = Standard(); const unsigned char *id = Data<unsigned char>(BoneAt), *w = Data<unsigned char>(WeightAt);
		for (int i = 0; i < BodyInfo.verts; i++) {
			float arm = 0, leg = 0; for (int k = 0; k < 4; k++) { const int b = id[i * 4 + k]; const float q = w[i * 4 + k] / 255.f; if ((b >= UpperArmL && b <= HandR) || b >= FirstFinger) arm += q; if (b == ThighL || b == ThighR || (b >= CalfL && b <= BallL) || (b >= CalfR && b <= BallR)) leg += q; }
			const V3& p = s.v[static_cast<size_t>(i)]; const bool left = p.y > 0; const size_t u = left ? UpperArmL : UpperArmR, l = u + 1, h = u + 2, t = left ? ThighL : ThighR, c = t + 1, f = t + 2;
			const float a0 = Reach(p, s.head[u], s.head[l]), a1 = Reach(p, s.head[l], s.head[h]), a2 = Dot(p - s.head[h], Unit(s.head[h] - s.head[l])) / .19f; float at = a0 < 1 ? a0 : a1 < 1 ? 1 + std::max(0.f, a1) : 2 + std::max(0.f, a2);
			const float k = std::max(0.f, std::min(1.f, (arm - .12f) / .45f)); o.arm.push_back(-.6f + (std::max(-.1f, at) + .6f) * k);
			const float b0 = Reach(p, s.head[t], s.head[c]), b1 = Reach(p, s.head[c], s.head[f]); at = b0 < 1 ? b0 : 1 + std::max(0.f, b1); const float j = std::max(0.f, std::min(1.f, (leg - .1f) / .4f)); o.leg.push_back(-.6f + (std::max(-.2f, at) + .6f) * j);
		}
		return o;
	}();
	return g;
}
}

float Bumps(const V3& p) {
	const auto hash = [](int x, int y, int z) { unsigned h = static_cast<unsigned>(x) * 374761393u + static_cast<unsigned>(y) * 668265263u + static_cast<unsigned>(z) * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return static_cast<float>((h ^ (h >> 16)) & 0xffff) / 32767.5f - 1; };
	const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z); const int x = static_cast<int>(fx), y = static_cast<int>(fy), z = static_cast<int>(fz); const auto s = [](float t) { return t * t * (3 - 2 * t); }; const float u = s(p.x - fx), v = s(p.y - fy), w = s(p.z - fz); const auto mix = [](float a, float b, float t) { return a + (b - a) * t; };
	return mix(mix(mix(hash(x, y, z), hash(x + 1, y, z), u), mix(hash(x, y + 1, z), hash(x + 1, y + 1, z), u), v), mix(mix(hash(x, y, z + 1), hash(x + 1, y, z + 1), u), mix(hash(x, y + 1, z + 1), hash(x + 1, y + 1, z + 1), u), v), w);
}

Grown Grow(int base, const std::vector<std::pair<int, float>>& mix) {
	Grown g; const std::int16_t* p = Data<std::int16_t>(base); g.v.resize(static_cast<size_t>(BodyInfo.verts)); for (size_t i = 0; i < g.v.size(); i++) g.v[i] = V3(p[i * 3] * Unit16, p[i * 3 + 1] * Unit16, p[i * 3 + 2] * Unit16);
	const size_t points = static_cast<size_t>(BodyInfo.bones * 2 + 2); std::vector<V3> j(points); const float* q = Data<float>(JointAt) + static_cast<size_t>(base) * points * 3; for (size_t i = 0; i < points; i++) j[i] = V3(q[i * 3], q[i * 3 + 1], q[i * 3 + 2]);
	for (const auto& m : mix) { const std::int8_t* d = Data<std::int8_t>(Bases + m.first); const float k = Data<float>(ScaleAt)[m.first] * m.second; for (size_t i = 0; i < g.v.size(); i++) g.v[i] = g.v[i] + V3(d[i * 3] * k, d[i * 3 + 1] * k, d[i * 3 + 2] * k); const float* e = Data<float>(JointMove) + static_cast<size_t>(m.first) * points * 3; for (size_t i = 0; i < points; i++) j[i] = j[i] + V3(e[i * 3], e[i * 3 + 1], e[i * 3 + 2]) * m.second; }
	for (int b = 0; b < BodyInfo.bones; b++) { g.head.push_back(j[static_cast<size_t>(b * 2)]); g.tail.push_back(j[static_cast<size_t>(b * 2 + 1)]); } g.eye[0] = j[points - 2]; g.eye[1] = j[points - 1]; return g;
}
std::vector<int> SkinQuads() { const std::uint16_t* q = Data<std::uint16_t>(QuadsAt); return std::vector<int>(q, q + BodyInfo.quads[0] * 4); }
std::vector<size_t> BodyPoints() { const std::uint16_t* q = Data<std::uint16_t>(QuadsAt); std::vector<char> on(static_cast<size_t>(BodyInfo.verts), 0); for (size_t i = 0; i < static_cast<size_t>(BodyInfo.quads[0] + BodyInfo.quads[1]) * 4; i++) on[q[i]] = 1; std::vector<size_t> o; for (size_t i = 0; i < on.size(); i++) if (on[i]) o.push_back(i); return o; }
V3 Weigh(size_t point, const V3& at, const std::vector<Xf>& bones) { V3 p; float sum = 0; for (size_t k = 0; k < 4; k++) if (const unsigned char a = Data<unsigned char>(WeightAt)[point * 4 + k]) { const Xf& b = bones[Data<unsigned char>(BoneAt)[point * 4 + k]]; p = p + (b.p + b.Turn(at)) * static_cast<float>(a); sum += a; } return p * (1 / sum); }
void BonePull(size_t point, float share, float sum[64]) { for (size_t k = 0; k < 4; k++) if (const unsigned char a = Data<unsigned char>(WeightAt)[point * 4 + k]) sum[Data<unsigned char>(BoneAt)[point * 4 + k] & 63] += share * static_cast<float>(a) / 255.f; }
const Grown& Standard() { static const Grown g = Grow(0, {}); return g; }

std::vector<Xf> Bend(const Grown& g, const Stance& s) {
	const size_t n = static_cast<size_t>(BodyInfo.bones); const unsigned char* parent = Data<unsigned char>(ParentAt); std::vector<Xf> r(n); std::vector<V3> at(n);
	const auto Dir = [&](size_t from, size_t to) { return g.head[to] - g.head[from]; };
	const Xf hips = Mul(Xf::Yaw(s.turn), Spin(V3(1, 0, 0), s.side * .5f)); const V3 across(0, 1, 0), ahead(1, 0, 0), up(0, 0, 1);
	const auto Aim = [&](size_t bone, const Xf& base, const V3& rest, const V3& want) { r[bone] = Mul(Arc(base.Turn(rest), want), base); };
	const auto Palm = [&](int k) { const size_t f0 = static_cast<size_t>(FirstFinger + k); const V3 q = Unit(Cross(g.head[f0 + 12] - g.head[f0], g.head[f0 + 6] - g.head[k ? HandR : HandL])); return k ? q : q * -1; };
	// how far to turn about the arm so the palm faces the way the stance wants
	const auto PalmTurn = [&](int k, const Xf& now, const V3& arm) { const V3 axis = Unit(arm), want = Xf::Yaw(s.turn).Turn(s.palm[k]), from = now.Turn(Palm(k)); const V3 a = from - axis * Dot(from, axis), c = want - axis * Dot(want, axis); if (Dot(a, a) < 1e-4f || Dot(c, c) < 1e-4f) return 0.f; return std::atan2(Dot(Cross(a, c), axis), Dot(a, c)); };
	for (size_t b = 0; b < n; b++) {
		const size_t p = parent[b]; const Xf base = p < n ? r[p] : hips; r[b] = base;
		switch (b) {
		case PelvisBone: r[b] = Mul(hips, Spin(across, -s.lean * .25f)); break;
		case Spine1: case Spine2: case Spine3: r[b] = Mul(base, Mul(Spin(across, -s.lean * .25f), Mul(Spin(up, s.twist / 3), Spin(ahead, -s.side * .5f)))); break;
		case NeckBone: r[b] = Mul(base, Mul(Spin(across, s.lean * .3f - s.nod * .4f), Mul(Spin(up, -s.look * .4f), Spin(ahead, s.tip * .4f)))); break;
		case HeadBone: r[b] = Mul(base, Mul(Spin(across, s.lean * .3f - s.nod * .6f), Mul(Spin(up, -s.look * .6f), Spin(ahead, s.tip * .6f)))); break;
		case ClavicleL: case ClavicleR: { const int k = b == ClavicleR; const float lift = Unit(s.upper[k]).z; r[b] = Mul(base, Spin(ahead, (k ? -1.f : 1.f) * (lift > -.2f ? (lift + .2f) * .42f : (lift + .2f) * .1f))); break; }
		case UpperArmL: case UpperArmR: { const int k = b == UpperArmR; Aim(b, base, Dir(b, b + 1), s.upper[k]); break; }
		case LowerArmL: case LowerArmR: { const int k = b == LowerArmR; Aim(b, base, Dir(b, b + 1), s.lower[k]); r[b] = Mul(Spin(Unit(s.lower[k]), PalmTurn(k, r[b], s.lower[k]) * .55f), r[b]); break; } // the forearm takes over half the twist
		case HandL: case HandR: { const int k = b == HandR; const size_t mid = static_cast<size_t>(FirstFinger) + 6 + static_cast<size_t>(k); Aim(b, base, Dir(b, mid), s.hand[k]); r[b] = Mul(Spin(Unit(s.hand[k]), PalmTurn(k, r[b], s.hand[k])), r[b]); break; }
		case ThighL: case ThighR: { const int k = b == ThighR; Aim(b, hips, Dir(b, b + 1), Xf::Yaw(s.turn).Turn(s.thigh[k])); break; }
		case CalfL: case CalfR: { const int k = b == CalfR; Aim(b, base, Dir(b, b + 1), Xf::Yaw(s.turn).Turn(s.shin[k])); break; }
		case FootL: case FootR: { const int k = b == FootR; r[b] = Mul(Xf::Yaw(s.turn + (k ? 1.f : -1.f) * (s.toes[k] - .1f)), Spin(across, s.heel[k])); break; } // flat, whatever the leg does
		case BallL: case BallR: { const int k = b == BallR; r[b] = Mul(base, Spin(across, -std::max(0.f, s.heel[k]) * .8f)); break; }
		default: { // fingers and thumbs curl towards the palm
			const int i = static_cast<int>(b) - FirstFinger, k = i % 2, digit = i / 6, joint = i % 6 / 2; const size_t h = k ? HandR : HandL, f0 = static_cast<size_t>(FirstFinger + k); const V3 palm = Unit(Cross(g.head[f0 + 12] - g.head[f0], g.head[f0 + 6] - g.head[h])); const V3 along = Unit(g.tail[b] - g.head[b]); V3 hinge = Unit(Cross(along, palm)); if (!k) hinge = hinge * -1; // towards the palm on both hands
			const float amount[3] = {1.0f, 1.25f, .8f}, each[5] = {.82f, .95f, 1.08f, 1.2f, 1}; // a loose hand closes from the little finger
			const V3 over = Unit(g.head[f0] - g.head[f0 + 18]); // towards the thumb
			Xf turn = digit < 4 ? Spin(hinge, s.grip[k] * amount[joint] * each[digit]) : joint == 0 ? Spin(Unit(Cross(over, palm)), s.grip[k] * .85f) : Spin(hinge, s.grip[k] * .55f); // the thumb comes round to close over the fingers
			if (joint == 0) { const size_t m0 = f0 + 6; const V3 mid = Unit(g.tail[m0] - g.head[m0]), flat = Unit(along - palm * Dot(along, palm)); const float apart = std::asin(std::max(-1.f, std::min(1.f, Dot(Cross(flat, Unit(mid - palm * Dot(mid, palm))), palm)))); turn = Mul(turn, Spin(palm, apart * (digit == 4 ? .3f : 1 - s.spread))); }
			r[b] = Mul(base, turn); }
		}
		at[b] = p < n ? at[p] + r[p].Turn(g.head[b] - g.head[p]) : g.head[b] - V3(0, 0, s.sink);
	}
	std::vector<Xf> out(n); float low = 9; for (size_t b = 0; b < n; b++) { out[b] = r[b]; out[b].p = at[b] - r[b].Turn(g.head[b]); }
	if (s.floor) { for (size_t b : {static_cast<size_t>(FootL), static_cast<size_t>(FootR)}) for (const V3& q : {V3(g.head[b].x + .06f, g.head[b].y, 0), V3(g.head[b + 1].x, g.head[b + 1].y, 0)}) low = std::min(low, (out[b].p + out[b].Turn(q)).z); for (size_t b : {static_cast<size_t>(BallL), static_cast<size_t>(BallR)}) low = std::min(low, (out[b].p + out[b].Turn(V3(g.head[b].x - .06f, g.head[b].y, 0))).z); for (Xf& x : out) x.p.z -= low; }
	return out;
}

Cloth TakeBody(int which, const Grown& g, const std::vector<Xf>& bones, int detail, const std::function<float(const V3&, float, float)>& thick) {
	Cloth c; const std::uint16_t* q = Data<std::uint16_t>(QuadsAt); size_t from = 0; for (int i = 0; i < which; i++) from += static_cast<size_t>(BodyInfo.quads[i]) * 4; size_t many = static_cast<size_t>(BodyInfo.quads[which]) * 4; const bool light = detail == 0 && which < 2; if (light) { q = Data<std::uint16_t>(which ? LowSuit : LowSkin); from = 0; many = static_cast<size_t>(BodyInfo.at[(which ? LowSuit : LowSkin) + 1] - BodyInfo.at[which ? LowSuit : LowSkin]) / 2; many -= many % 3; }
	std::vector<int> map(g.v.size(), -1); std::vector<size_t> back; std::vector<int>& list = light ? c.tri : c.quad; for (size_t i = 0; i < many; i++) { const size_t v = q[from + i]; if (map[v] < 0) { map[v] = static_cast<int>(back.size()); back.push_back(v); } list.push_back(map[v]); }
	// the source faces the other way round, so turn every face over
	if (light) for (size_t i = 0; i + 2 < list.size(); i += 3) std::swap(list[i + 1], list[i + 2]); else for (size_t i = 0; i + 3 < list.size(); i += 4) std::swap(list[i + 1], list[i + 3]);
	const Grown& s = Standard(); const Guide& u = Guides(); std::vector<V3> v; for (size_t i : back) { v.push_back(g.v[i]); c.rest.push_back(s.v[i]); c.arm.push_back(u.arm[i]); c.leg.push_back(u.leg[i]); c.code.push_back(Data<unsigned char>(CodeAt)[i]); }
	if (thick) { c.v = v; c.Normals(); for (size_t i = 0; i < v.size(); i++) v[i] = v[i] + c.n[i] * thick(c.rest[i], c.arm[i], c.leg[i]); }
	const unsigned char *id = Data<unsigned char>(BoneAt), *w = Data<unsigned char>(WeightAt); c.v.clear(); for (size_t i = 0; i < v.size(); i++) { V3 p; float sum = 0; for (size_t k = 0; k < 4; k++) if (const unsigned char a = w[back[i] * 4 + k]) { const Xf& b = bones[id[back[i] * 4 + k]]; p = p + (b.p + b.Turn(v[i])) * static_cast<float>(a); sum += a; } c.v.push_back(p * (1 / sum)); }
	return c;
}

/* ---- working with surfaces ---- */
void Cloth::Finer() { // Catmull-Clark
	const size_t many = v.size(), f = quad.size() / 4; Cloth o; std::unordered_map<std::uint64_t, int> edge; struct Side { int a, b, f0 = -1, f1 = -1; }; std::vector<Side> sides; const auto key = [](int a, int b) { return static_cast<std::uint64_t>(std::min(a, b)) << 32 | static_cast<std::uint64_t>(std::max(a, b)); };
	std::vector<int> of(quad.size()); for (size_t i = 0; i < f; i++) for (size_t k = 0; k < 4; k++) { const int a = quad[i * 4 + k], b = quad[i * 4 + (k + 1) % 4]; const auto e = edge.emplace(key(a, b), static_cast<int>(sides.size())); if (e.second) { Side s; s.a = a; s.b = b; s.f0 = static_cast<int>(i); sides.push_back(s); } else sides[static_cast<size_t>(e.first->second)].f1 = static_cast<int>(i); of[i * 4 + k] = e.first->second; }
	struct Mixed { V3 p, r; float a = 0, l = 0; void Add(const Mixed& m, float w) { p = p + m.p * w; r = r + m.r * w; a += m.a * w; l += m.l * w; } }; std::vector<Mixed> in(many), face(f), mid(sides.size()), sum(many), rim(many); std::vector<int> count(many, 0), open(many, 0);
	for (size_t i = 0; i < many; i++) { in[i].p = v[i]; in[i].r = rest[i]; in[i].a = arm[i]; in[i].l = leg[i]; }
	for (size_t i = 0; i < f; i++) for (size_t k = 0; k < 4; k++) face[i].Add(in[static_cast<size_t>(quad[i * 4 + k])], .25f);
	for (size_t i = 0; i < f; i++) for (size_t k = 0; k < 4; k++) { const size_t q = static_cast<size_t>(quad[i * 4 + k]); sum[q].Add(face[i], 1); count[q]++; }
	for (size_t i = 0; i < sides.size(); i++) { const Side& s = sides[i]; const size_t a = static_cast<size_t>(s.a), b = static_cast<size_t>(s.b); if (s.f1 >= 0) { mid[i].Add(in[a], .25f); mid[i].Add(in[b], .25f); mid[i].Add(face[static_cast<size_t>(s.f0)], .25f); mid[i].Add(face[static_cast<size_t>(s.f1)], .25f); sum[a].Add(in[b], 1); sum[b].Add(in[a], 1); } else { mid[i].Add(in[a], .5f); mid[i].Add(in[b], .5f); rim[a].Add(in[b], 1); rim[b].Add(in[a], 1); open[a]++; open[b]++; } }
	const auto put = [&o](const Mixed& m, int k) { o.v.push_back(m.p); o.rest.push_back(m.r); o.arm.push_back(m.a); o.leg.push_back(m.l); o.code.push_back(k); };
	for (size_t i = 0; i < many; i++) { Mixed m; if (open[i] == 2) { m.Add(in[i], .75f); m.Add(rim[i], .125f); } else if (open[i] || count[i] < 3) m = in[i]; else { const float k = static_cast<float>(count[i]); m.Add(sum[i], 1 / (k * k)); m.Add(in[i], (k - 2) / k); } put(m, code[i]); }
	for (size_t i = 0; i < f; i++) put(face[i], code[static_cast<size_t>(quad[i * 4])] == code[static_cast<size_t>(quad[i * 4 + 2])] ? code[static_cast<size_t>(quad[i * 4])] : 0); for (size_t i = 0; i < mid.size(); i++) put(mid[i], code[static_cast<size_t>(sides[i].a)] == code[static_cast<size_t>(sides[i].b)] ? code[static_cast<size_t>(sides[i].a)] : 0);
	const int fa = static_cast<int>(many), ea = static_cast<int>(many + f); for (size_t i = 0; i < f; i++) for (size_t k = 0; k < 4; k++) for (int q : {quad[i * 4 + k], ea + of[i * 4 + k], fa + static_cast<int>(i), ea + of[i * 4 + (k + 3) % 4]}) o.quad.push_back(q);
	*this = std::move(o);
}
void Cloth::Triangles() { for (size_t i = 0; i + 3 < quad.size(); i += 4) for (size_t k : {0, 1, 2, 0, 2, 3}) tri.push_back(quad[i + k]); quad.clear(); }
void Cloth::Cut(const std::function<float(size_t)>& keep) {
	Triangles(); std::vector<float> f(v.size()); for (size_t i = 0; i < f.size(); i++) f[i] = keep(i); std::vector<int> out; std::unordered_map<std::uint64_t, int> made; const bool coloured = c.size() == v.size(), lit = n.size() == v.size();
	const auto cross = [&](int a, int b) { const std::uint64_t k = static_cast<std::uint64_t>(std::min(a, b)) << 32 | static_cast<std::uint64_t>(std::max(a, b)); const auto e = made.emplace(k, static_cast<int>(v.size())); if (e.second) { const size_t i = static_cast<size_t>(a), j = static_cast<size_t>(b); const float t = f[i] / (f[i] - f[j]); v.push_back(v[i] + (v[j] - v[i]) * t); rest.push_back(rest[i] + (rest[j] - rest[i]) * t); arm.push_back(arm[i] + (arm[j] - arm[i]) * t); leg.push_back(leg[i] + (leg[j] - leg[i]) * t); code.push_back(code[f[i] > f[j] ? i : j]); if (coloured) c.push_back(c[f[i] > f[j] ? i : j]); if (lit) n.push_back(Unit(n[i] + (n[j] - n[i]) * t)); f.push_back(0); } return e.first->second; };
	for (size_t i = 0; i + 2 < tri.size(); i += 3) { int p[4], m = 0; for (size_t k = 0; k < 3; k++) { const int a = tri[i + k], b = tri[i + (k + 1) % 3]; const bool ia = f[static_cast<size_t>(a)] > 0, ib = f[static_cast<size_t>(b)] > 0; if (ia) p[m++] = a; if (ia != ib) p[m++] = cross(a, b); } for (int k = 1; k + 1 < m; k++) for (int q : {p[0], p[k], p[k + 1]}) out.push_back(q); }
	tri = std::move(out);
}
void Cloth::Normals() {
	n.assign(v.size(), V3()); const auto add = [&](int a, int b, int d) { const size_t i = static_cast<size_t>(a), j = static_cast<size_t>(b), k = static_cast<size_t>(d); const V3 q = Cross(v[j] - v[i], v[k] - v[i]); n[i] = n[i] + q; n[j] = n[j] + q; n[k] = n[k] + q; };
	for (size_t i = 0; i + 2 < tri.size(); i += 3) add(tri[i], tri[i + 1], tri[i + 2]); for (size_t i = 0; i + 3 < quad.size(); i += 4) { add(quad[i], quad[i + 1], quad[i + 2]); add(quad[i], quad[i + 2], quad[i + 3]); } for (V3& q : n) q = Unit(q);
}
void Cloth::Sew(Mesh& m) const {
	std::vector<int> map(v.size(), -1); for (size_t i = 0; i + 2 < tri.size(); i += 3) { Part& p = m.part[c[static_cast<size_t>(tri[i])].kind]; for (size_t k = 0; k < 3; k++) { const size_t q = static_cast<size_t>(tri[i + k]); if (map[q] < 0) { map[q] = static_cast<int>(p.v.size()); p.v.push_back(v[q]); p.n.push_back(n[q]); p.c.push_back(c[q]); if (p.grain.size() < p.v.size() - 1) p.grain.resize(p.v.size() - 1); p.grain.push_back(rest[q]); } p.t.push_back(map[q]); } }
}
}
