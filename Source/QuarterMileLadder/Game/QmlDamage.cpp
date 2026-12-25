#include "QmlModels.h"

#include <algorithm>
#include <map>
#include <tuple>

// Crumples a car body: panels cave in where it was hit, paint scrapes off, glass cracks and lights go out.
namespace QML {
namespace {
float Hash(int x, int y, int z) { unsigned h = static_cast<unsigned>(x) * 374761393u + static_cast<unsigned>(y) * 668265263u + static_cast<unsigned>(z) * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return static_cast<float>((h ^ (h >> 16)) & 0xffffu) / 65535.f; }
float Rough(const V3& p) { // smooth noise, 0 to 1
	const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z); const auto ease = [](float t) { return t * t * (3 - 2 * t); }; const float u = ease(p.x - fx), v = ease(p.y - fy), w = ease(p.z - fz); const int x = static_cast<int>(fx), y = static_cast<int>(fy), z = static_cast<int>(fz); float o = 0;
	for (int i = 0; i < 8; i++) { const int a = i & 1, b = (i >> 1) & 1, c = i >> 2; o += Hash(x + a, y + b, z + c) * (a ? u : 1 - u) * (b ? v : 1 - v) * (c ? w : 1 - w); } return o;
}
float Ramp(float t) { t = std::max(0.f, std::min(1.f, t)); return t * t * (3 - 2 * t); }

struct Crumple {
	const CarModel& m; float hit[4];
	// how much each end or side reaches this point
	float Reach(int zone, const V3& p) const { const float half = m.length / 2; return hit[zone] * (zone == 0 ? Ramp((p.x - half + 1.15f) / 1.15f) : zone == 1 ? Ramp((-p.x - half + 1.f) / 1.f) : Ramp(((zone == 2 ? -p.y : p.y) - .45f) / .5f)); }
	V3 Move(const V3& p) const {
		float free_ = 1; for (const auto& axle : m.axle) for (const V3& w : axle) if (p.y * w.y > 0) { const float dx = p.x - w.x, dz = p.z - w.z, gap = std::sqrt(dx * dx + dz * dz) - w.z; free_ = std::min(free_, Ramp((gap - .03f) / .3f)); } // never into a wheel
		const float big = Rough(p * 1.9f + V3(7, 3, 5)), fine = Rough(p * 5.5f + V3(1, 9, 4)), f = Reach(0, p), r = Reach(1, p), l = Reach(2, p), s = Reach(3, p); V3 o = p;
		o.x -= f * (.12f + .42f * big + .1f * fine) * free_; o.x += r * (.1f + .36f * big + .1f * fine) * free_;
		o.z += (f + r) * (big - .42f) * .22f * Ramp((p.z - .3f) / .3f) * free_; o.y += (f * .5f + r * .4f) * (fine - .5f) * .22f * free_;
		const float side = (l * (.1f + .9f * big) - s * (.1f + .9f * big)) * .24f + (l - s) * (fine - .5f) * .07f; o.y += side * free_ * (p.z > .98f ? .35f : 1); return o;
	}
};
unsigned char Blend(unsigned char a, float b, float t) { return static_cast<unsigned char>(static_cast<float>(a) + (b - static_cast<float>(a)) * std::max(0.f, std::min(1.f, t))); }
}

MeshPtr Batter(const CarModel& m, const MeshPtr& clean, const Dents& d) {
	if (!clean) return clean;
	Crumple c{m, {}}; float most = 0; for (size_t i = 0; i < 4; i++) { c.hit[i] = static_cast<float>(std::max(0.0, std::min(1.0, d[i]))); most = std::max(most, c.hit[i]); }
	if (most < .02f) return clean;
	auto out = std::make_shared<Mesh>(*clean);
	struct Bent { V3 at, dx, dy, dz; }; std::map<std::tuple<float, float, float>, Bent> seen; // panels share corners, so work each one out once
	for (int k = 0; k < SurfaceCount; k++) { Part& q = out->part[k];
		for (size_t i = 0; i < q.v.size(); i++) {
			const V3 p = q.v[i], n = q.n[i]; const float near_ = std::max(std::max(c.Reach(0, p), c.Reach(1, p)), std::max(c.Reach(2, p), c.Reach(3, p))); if (near_ < .01f) continue;
			// bend the normal with the metal
			const auto found = seen.try_emplace(std::make_tuple(p.x, p.y, p.z)); Bent& w = found.first->second; if (found.second) { constexpr float e = .012f; w.at = c.Move(p); if (IsPaint(k) || k == Glass || k == Clear) { w.dx = (c.Move(p + V3(e, 0, 0)) - w.at) * (1 / e); w.dy = (c.Move(p + V3(0, e, 0)) - w.at) * (1 / e); w.dz = (c.Move(p + V3(0, 0, e)) - w.at) * (1 / e); } }
			const V3 bent = Cross(w.dy, w.dz) * n.x + Cross(w.dz, w.dx) * n.y + Cross(w.dx, w.dy) * n.z;
			q.v[i] = w.at; if (Dot(bent, bent) > 1e-6f) q.n[i] = Unit(bent);
			Skin& s = q.c[i]; const float patch = Rough(p * 6.f + V3(2, 6, 1)), scratch = Rough(V3(p.x * 2.2f, p.y * 3, p.z * 17) + V3(4, 4, 4));
			if (IsPaint(k)) { const float t = Ramp((near_ * (.2f + .75f * patch) + near_ * scratch * .55f - .62f) / .16f) * .85f; s.r = Blend(s.r, 74, t); s.g = Blend(s.g, 70, t); s.b = Blend(s.b, 70, t); }
			else if (k == Glass || k == Clear) { const float t = near_ > .45f ? Ramp((std::max(patch, scratch) - .55f) / .12f) * .7f : 0; s.r = Blend(s.r, 190, t); s.g = Blend(s.g, 200, t); s.b = Blend(s.b, 210, t); }
			else if (k == Glow) { if (near_ > .5f && (near_ > .85f || p.y > 0)) { s.r = Blend(s.r, 30, .85f); s.g = Blend(s.g, 30, .85f); s.b = Blend(s.b, 34, .85f); s.a = static_cast<unsigned char>(s.a / 12); } }
		} }
	return out;
}
}
