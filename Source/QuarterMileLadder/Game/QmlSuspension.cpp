#include "QmlSuspension.h"

#include "QmlCarParts.h"
#include "QmlRules.h"

#include <algorithm>
#include <cmath>

namespace QML {
namespace {
const Skin Iron = Make(Matte, "#24262c"), Steel = Make(Metal, "#8d929c"), Rubber = Make(Matte, "#101114"), Cast = Make(Metal, "#5c6069"), Bolt = Make(Metal, "#c9ced8");

MeshPtr Wishbone(float len) { // lies along y: two legs from the body to one ball joint at the wheel
	auto m = std::make_shared<Mesh>(); for (float f : {-1.f, 1.f}) { m->Rod(Iron, V3(f * .15f, 0, 0), V3(f * .03f, len * .94f, 0), .021f, .017f, 9); m->Rod(Rubber, V3(f * .15f - .03f, 0, 0), V3(f * .15f + .03f, 0, 0), .03f, .03f, 12); }
	m->Rod(Iron, V3(-.085f, len * .5f, 0), V3(.085f, len * .5f, 0), .013f, .013f, 8); m->Box(Iron, V3(0, len * .72f, .004f), V3(.1f, .09f, .016f)); m->Ball(Steel, V3(0, len, 0), V3(.03f, .03f, .034f), 7, 11); return m;
}
MeshPtr Link_(float len) { auto m = std::make_shared<Mesh>(); m->Rod(Iron, V3(0, 0, 0), V3(0, len, 0), .02f, .02f, 9); for (float y : {0.f, len}) { m->Rod(Rubber, V3(-.028f, y, 0), V3(.028f, y, 0), .032f, .032f, 12); m->Rod(Bolt, V3(-.036f, y, 0), V3(.036f, y, 0), .009f, .009f, 7); } return m; }
MeshPtr Coilover(float len, const Skin& spring, bool coil, int firm) { // stands along z
	auto m = std::make_shared<Mesh>(); m->Rod(Steel, V3(0, 0, 0), V3(0, 0, len * .52f), .026f, .026f, 14); m->Rod(Bolt, V3(0, 0, len * .5f), V3(0, 0, len), .011f, .011f, 10); m->Rod(Rubber, V3(-.03f, 0, 0), V3(.03f, 0, 0), .026f, .026f, 12); m->Rod(Rubber, V3(0, 0, len * .8f), V3(0, 0, len * .92f), .022f, .026f, 12);
	if (coil) { std::vector<V3> path; const float low = len * .2f, high = len * .95f; for (int i = 0; i <= 96; i++) { const float t = static_cast<float>(i) / 96, a = t * Tau * 6.5f, end = std::min(1.f, std::min(t, 1 - t) * 9); path.push_back(V3(std::cos(a) * .056f, std::sin(a) * .056f, low + (high - low) * (t * end + (t < .5f ? .02f : .98f) * (1 - end)))); } Tube(*m, spring, path, .0095f, 7); for (float z : {low - .012f, high}) m->Rod(Iron, V3(0, 0, z), V3(0, 0, z + .014f), .07f, .07f, 20); }
	if (firm) { const Skin gold = Make(Metal, firm > 3 ? "#e0a92a" : "#aeb4be"); m->Rod(gold, V3(0, 0, len * .03f), V3(0, 0, len * .5f), .029f, .029f, 14); if (firm > 1) { m->Rod(gold, V3(-.085f, 0, len * .1f), V3(-.085f, 0, len * .46f), .02f, .02f, 12); m->Rod(Iron, V3(-.085f, 0, len * .1f), V3(0, 0, len * .06f), .006f, .006f, 6); } } // an upgraded damper, later with its own reservoir
	if (!coil) m->Rod(spring, V3(0, 0, len * .46f), V3(0, 0, len * .88f), .032f, .032f, 14); return m;
}
MeshPtr HalfShaft(float len) { auto m = std::make_shared<Mesh>(); m->Rod(Steel, V3(0, 0, 0), V3(0, len, 0), .015f, .015f, 10); for (float f : {0.f, 1.f}) { const float y = f > 0 ? len : 0, d = f > 0 ? -1.f : 1.f; m->Rod(Cast, V3(0, y, 0), V3(0, y + d * .045f, 0), .043f, .043f, 16); for (int i = 0; i < 4; i++) { const float a = y + d * (.045f + .017f * static_cast<float>(i)); m->Rod(Rubber, V3(0, a, 0), V3(0, a + d * .012f, 0), .042f - .006f * static_cast<float>(i), .035f - .006f * static_cast<float>(i), 14); } } return m; }
MeshPtr LeafPack() { // the eyes are at z 0 and the middle hangs to -1, so its bend is set by stretching z
	auto m = std::make_shared<Mesh>(); for (int k = 0; k < 4; k++) { const float half = .62f - .13f * static_cast<float>(k), drop = .055f * static_cast<float>(k); const int n = 12; const auto Z = [&](float x) { return -std::cos(x / .62f * Tau / 4) - drop; }; for (int i = 0; i < n; i++) { const float a = half * (-1 + 2 * static_cast<float>(i) / n), c = half * (-1 + 2 * static_cast<float>(i + 1) / n); for (float f : {-1.f, 1.f}) { m->Quad(Iron, V3(a, -.032f, Z(a) + f * .024f), V3(c, -.032f, Z(c) + f * .024f), V3(c, .032f, Z(c) + f * .024f), V3(a, .032f, Z(a) + f * .024f), V3(0, 0, f)); m->Quad(Cast, V3(a, f * .032f, Z(a) - .024f), V3(c, f * .032f, Z(c) - .024f), V3(c, f * .032f, Z(c) + .024f), V3(a, f * .032f, Z(a) + .024f), V3(0, f, 0)); } } }
	for (float x : {-.62f, .62f}) m->Rod(Rubber, V3(x, -.045f, 0), V3(x, .045f, 0), .03f, .03f, 12); return m;
}
void Pumpkin(Mesh& m, const V3& c, float s) { m.Ball(Cast, c, V3(.12f, .105f, .125f) * s, 10, 16); m.Rod(Cast, c + V3(-.115f * s, 0, 0), c + V3(-.135f * s, 0, 0), .1f * s, .085f * s, 18); for (int i = 0; i < 10; i++) { const float a = Tau * static_cast<float>(i) / 10; const V3 p = c + V3(-.12f * s, std::cos(a) * .092f * s, std::sin(a) * .092f * s); m.Rod(Bolt, p, p - V3(.012f, 0, 0), .007f, .007f, 6); } m.Rod(Cast, c, c + V3(.2f * s, 0, .01f), .06f * s, .04f * s, 12); }
MeshPtr Axle(float half, bool driven, float shaft) { // rides with the wheels, its middle at 0
	auto m = std::make_shared<Mesh>(); for (float f : {-1.f, 1.f}) { m->Rod(Iron, V3(0, 0, 0), V3(0, f * half, 0), .043f, .036f, 14); m->Rod(Cast, V3(0, f * (half - .04f), 0), V3(0, f * half, 0), .07f, .075f, 16); } if (driven) { Pumpkin(*m, V3(), 1.15f); m->Rod(Steel, V3(shaft > 0 ? .22f : -.22f, 0, .01f), V3(shaft, 0, .09f), .033f, .033f, 14); } return m;
}
MeshPtr Beam_(float half) { auto m = std::make_shared<Mesh>(); m->Box(Iron, V3(.18f, 0, -.01f), V3(.07f, half * 1.8f, .06f)); m->Box(Cast, V3(.18f, 0, -.045f), V3(.03f, half * 1.76f, .012f)); for (float f : {-1.f, 1.f}) { m->Box(Iron, V3(.0f, f * (half - .05f), -.01f), V3(.12f, .06f, .1f)); m->Rod(Iron, V3(.0f, f * (half - .05f), 0), V3(.2f, f * (half * .9f), 0), .03f, .03f, 9); } return m; }
MeshPtr Cradle(bool driven, float half, float shaft) { // bolted to the body: the cross member, the differential and the anti-roll bar
	auto m = std::make_shared<Mesh>(); m->Box(Iron, V3(0, 0, -.085f), V3(.24f, .5f, .045f)); for (float f : {-1.f, 1.f}) m->Box(Iron, V3(0, f * .24f, -.07f), V3(.36f, .05f, .07f)); if (driven) { Pumpkin(*m, V3(0, 0, 0), .95f); if (shaft != 0) m->Rod(Steel, V3(shaft > 0 ? .18f : -.18f, 0, .01f), V3(shaft, 0, .08f), .03f, .03f, 14); }
	Tube(*m, Make(Paint, "#b3172c"), {V3(-.05f, -half * .86f, -.06f), V3(.17f, -half * .7f, -.045f), V3(.2f, -half * .5f, -.04f), V3(.2f, half * .5f, -.04f), V3(.17f, half * .7f, -.045f), V3(-.05f, half * .86f, -.06f)}, .012f, 8); return m;
}
// disc and caliper, facing out along +y; they steer with the wheel but don't turn with it
MeshPtr Brake(float r, int stage) {
	auto m = std::make_shared<Mesh>(); const char* const c[6] = {"#6f747e", "#2c2e35", "#1f6fd8", "#f0b91a", "#c8172c", "#c8172c"}; const Skin paint = Make(stage ? Paint : Metal, c[stage]), disc = stage > 4 ? Make(Matte, "#33343a") : Steel; const float R = r * (.5f + .036f * static_cast<float>(stage)), w = .02f; m->Lathe(disc, V3(), {{R * .52f, w}, {R, w}, {R, w - .022f}, {R * .52f, w - .022f}}, 36); for (int i = 0; stage > 1 && i < 24; i++) { const float a = Tau * static_cast<float>(i) / 24, q = R * (i % 2 ? .68f : .86f); m->Ball(Iron, V3(std::cos(a) * q, w, std::sin(a) * q), V3(.007f, .002f, .007f), 3, 6); }
	const int n = 7; const float span = .5f + .07f * static_cast<float>(stage), in = R * .62f, out = R * 1.07f; const auto P = [&](float t, float q, float y) { const float a = Tau * .45f + span * (t - .5f) * 2; return V3(std::cos(a) * q, y, std::sin(a) * q); }; for (int i = 0; i < n; i++) { const float s = static_cast<float>(i) / n, e = static_cast<float>(i + 1) / n; const float top = w + .038f; m->Quad(paint, P(s, in, top), P(e, in, top), P(e, out, top), P(s, out, top), V3(0, 1, 0)); m->Quad(paint, P(s, out, top), P(e, out, top), P(e, out, w - .05f), P(s, out, w - .05f), Unit(P((s + e) / 2, 1, 0))); m->Quad(paint, P(s, in, top), P(e, in, top), P(e, in, w + .004f), P(s, in, w + .004f), Unit(P((s + e) / 2, 1, 0)) * -1); }
	for (float t : {0.f, 1.f}) { const V3 a = P(t, in, w + .004f), b = P(t, out, w + .004f), u(0, .034f, 0); m->Quad(paint, a, b, b + u, a + u, Unit(P(t + (t > .5f ? .1f : -.1f), 1, 0) - P(t, 1, 0))); } for (int i = 0; i < 1 + (stage + 1) / 2; i++) { const float t = (static_cast<float>(i) + .5f) / static_cast<float>(1 + (stage + 1) / 2); const V3 p = P(t, (in + out) / 2, w + .036f); m->Rod(paint, p, p + V3(0, .008f, 0), .021f, .018f, 12); } return m;
}
Xf Between(const V3& a, const V3& b, const V3& ahead, float rest, bool alongZ) { // carries a part built rest long from a to b, stretching it to fit
	const V3 way = b - a; const float len = std::sqrt(std::max(1e-6f, Dot(way, way))); const V3 u = way * (1 / len); Xf r; r.p = a; const V3 x = Unit(ahead - u * Dot(ahead, u)); if (alongZ) { r.x = x; r.y = Cross(u, x); r.z = u * (len / rest); } else { r.x = x; r.z = Cross(x, u); r.y = u * (len / rest); } return r;
}
}
Hold HoldOf(const CarState& s, int axle, bool truck, bool old, int tier) {
	const std::string d = DriveOf(s); if (axle) return truck && d == "4wd" ? Hold::LiveAxle : tier >= 2 || truck ? Hold::Wishbones : Hold::Struts;
	if (truck) return Hold::Leaves; if (d == "fwd") return Hold::Beam; if (d == "4wd" || (d == "rwd" && (old || tier < 2))) return Hold::LiveAxle; return Hold::Wishbones;
}
void AddSuspension(CarModel& m, const CarState& s, bool truck, bool old, int tier, float hubZ, const float tireW[2]) {
	const std::string d = DriveOf(s); m.hubZ = hubZ; const float soft[5] = {.4f, .65f, 1, 1.35f, 1.7f}; m.soft = soft[std::max(0, std::min(4, s.ride))] * (truck ? 1.25f : 1); const Skin springs[5] = {Make(Paint, "#c8172c"), Make(Paint, "#1f6fd8"), Make(Matte, "#33363e"), Make(Paint, "#f0b91a"), Make(Paint, "#f0b91a")}; const Skin& spring = springs[std::max(0, std::min(4, s.ride))];
	const auto Stage = [&](const char* id) { const int i = PartIndex(id); return i >= 0 && static_cast<size_t>(i) < s.up.size() ? s.up[static_cast<size_t>(i)] : 0; }; const int stop = Stage("brakes"), firm = Stage("susp"); m.calm = .32f + .075f * static_cast<float>(firm); m.soft *= 1 - .06f * static_cast<float>(firm);
	for (int a = 0; a < 2; a++) { m.brake[a] = Brake(m.axle[a][0].z * .73f, stop); const bool driven = a ? d != "rwd" : d != "fwd"; const Hold h = HoldOf(s, a, truck, old, tier); m.hold[a] = static_cast<int>(h); const float hub = std::abs(m.axle[a][1].y) - tireW[a] * .75f; m.hubIn[a] = hub; const bool free_ = h == Hold::Struts || h == Hold::Wishbones; const float shaft = d == "fwd" ? 0 : a ? -.75f : std::max(.6f, m.axle[1][0].x - m.axle[0][0].x - 1.35f);
		m.cross[a] = free_ ? Cradle(driven, hub, d == "fwd" ? 0 : shaft) : h == Hold::Beam ? Beam_(hub) : Axle(hub, driven, shaft); m.arm[a] = free_ ? Wishbone(1) : h == Hold::Leaves ? LeafPack() : Link_(1); if (free_) m.arm[a] = Wishbone(std::max(.12f, hub - .26f)); else if (h != Hold::Leaves) m.arm[a] = Link_(.52f);
		m.coil[a] = Coilover(.42f, firm > 2 ? Make(Paint, "#f0b91a") : firm ? Make(Paint, "#c8172c") : spring, h != Hold::Leaves, firm); m.shaft[a] = free_ && driven ? HalfShaft(std::max(.12f, hub - .13f)) : nullptr; }
}
void Hang(const CarModel& m, const Xf& body, const Xf& ground, const Xf hub[4], Xf out[CarModel::Links]) {
	const auto On = [&body](float x, float y, float z) { return body.p + body.Turn(V3(x, y, z)); };
	for (int a = 0; a < 2; a++) { const Hold h = static_cast<Hold>(m.hold[a]); const bool free_ = h == Hold::Struts || h == Hold::Wishbones; const float ax = m.axle[a][0].x, in = m.hubIn[a], z = m.hubZ; const V3 &l = hub[a * 2].p, &r = hub[a * 2 + 1].p;
		if (free_) out[a] = body * Xf::At(V3(ax, 0, z)); else { out[a].p = (l + r) * .5f; out[a].y = Unit(r - l); out[a].x = Unit(body.x - out[a].y * Dot(body.x, out[a].y)); out[a].z = Cross(out[a].x, out[a].y); }
		for (int d = 0; d < 2; d++) { const float f = d ? 1.f : -1.f; out[14 + a * 2 + d] = hub[a * 2 + d]; const V3 middle = hub[a * 2 + d].p, face = middle - ground.y * (f * (std::abs(m.axle[a][1].y) - in)); const int k = 2 + (a * 2 + d) * 3; V3 low;
			if (free_) { const V3 pivot = On(ax, f * .25f, z - .075f), ball = face - ground.y * (f * .01f) - ground.z * .1f; out[k] = Between(pivot, ball, body.x, std::max(.12f, in - .26f), false); low = pivot + (ball - pivot) * .74f + body.z * .015f; }
			else if (h == Hold::Leaves) { const V3 eyes = On(ax, f * .44f, z + .035f), seat = out[a].p + out[a].y * (f * .44f) - out[a].z * .06f; const float sag = std::max(.03f, Dot(eyes - seat, body.z)); out[k] = body; out[k].p = eyes; out[k].z = body.z * sag; low = out[a].p + out[a].y * (f * .36f) - out[a].x * .06f; }
			else { const float y = std::min(.42f, in - .1f); out[k] = Between(On(ax + .52f, f * y, z - .03f), out[a].p + out[a].y * (f * y) - out[a].z * .04f, body.z, .52f, false); low = out[a].p + out[a].y * (f * std::min(.47f, in - .06f)); }
			const float lean = free_ ? .05f : .04f; out[k + 1] = Between(low, On(ax - (h == Hold::Leaves ? .16f : .02f), f * std::max(.3f, (free_ ? .25f + (in - .25f) * .74f : std::min(.47f, in - .06f)) - lean), z + .36f), body.x, .42f, true);
			out[k + 2] = Between(On(ax, f * .12f, z), face, body.x, std::max(.12f, in - .13f), false); } }
}
}
