#include "QmlCarParts.h"

#include <algorithm>
#include <cmath>

// The cabin, and the driver sitting in it.
namespace QML {
void AddInterior(Mesh& m, const CarState& s, const Cockpit& c) {
	const CarDef& def = Cars[static_cast<size_t>(s.id)]; const Skin carpet = Make(Matte, "#15161b"), hide = Make(Matte, c.old ? "#5a3424" : c.race ? "#1c1d23" : "#26272e"), stitch = Make(Matte, c.race ? "#b3122a" : c.old ? "#75462f" : "#3a3c46"), dash = Make(Matte, c.old ? "#2b2022" : "#1a1b20"), metal = Make(Metal, "#b8bdc7"), chrome = Make(Metal, "#dfe2ea"), dial = Make(Glow, c.old ? "#ffe9b8" : "#e8f3ff", 1.4f), red = Make(Glow, "#ff3b2a", 3), ink = Make(Matte, "#08090c");
	const V3 up(0, 0, 1), h = c.hip; const float fire = c.dash;
	m.Quad(carpet, V3(c.back, -c.half, c.floor), V3(fire, -c.half, c.floor), V3(fire, c.half, c.floor), V3(c.back, c.half, c.floor), up);
	Soft(m, carpet, V3((h.x - .3f + fire) / 2, 0, c.floor + .05f), V3(fire - h.x + .3f, .24f, .24f), Xf(), .3f, 8, 14);
	// seats
	const auto Seat = [&](float x, float y, float wide, bool bucket) {
		const float z = h.z - .07f; Soft(m, hide, V3(x + .13f, y, z - .03f), V3(.52f, wide, .15f), Xf::Pitch(.1f), .4f); const Xf lean = Xf::Pitch(.3f); const V3 foot(x - .12f, y, z); const auto on = [&](float a, float b, float d) { return foot + lean.Turn(V3(d, b, a)); };
		Soft(m, hide, on(.3f, 0, -.03f), V3(.13f, wide, .62f), lean, .4f, 12, 20); Soft(m, stitch, on(.3f, 0, .028f), V3(.03f, wide * .5f, .46f), lean, .4f);
		for (float f : {-1.f, 1.f}) { Soft(m, hide, on(.3f, f * wide * .44f, .035f), V3(.13f, .09f, .5f), lean, .6f); Soft(m, hide, V3(x + .13f, y + f * wide * .43f, z + .02f), V3(.44f, .08f, .13f), Xf::Pitch(.1f), .6f); }
		if (bucket) { Soft(m, hide, on(.7f, 0, -.035f), V3(.11f, wide * .56f, .26f), lean, .5f); if (c.race) for (float f : {-1.f, 1.f}) m.Box(Make(Matte, "#c8172c"), on(.34f, f * .1f, .05f), V3(.008f, .045f, .5f), lean); } else { Soft(m, hide, on(.68f, 0, -.03f), V3(.1f, wide * .5f, .15f), lean, .5f); } };
	const float sw = std::min(.5f, c.half * .7f); for (float f : {-1.f, 1.f}) Seat(h.x, f * std::abs(h.y), sw, !c.old || c.race);
	if (c.bench) { const float x = c.back + .24f; Soft(m, hide, V3(x + .16f, 0, h.z - .09f), V3(.44f, c.half * 1.75f, .16f), Xf::Pitch(.08f), .3f); Soft(m, hide, V3(x - .1f, 0, h.z + .17f), V3(.14f, c.half * 1.75f, .5f), Xf::Pitch(.3f), .3f); for (float f : {-1.f, 1.f}) Soft(m, stitch, V3(x - .045f, f * c.half * .45f, h.z + .18f), V3(.04f, c.half * .6f, .36f), Xf::Pitch(.3f), .4f); }
	// dashboard
	const float dx = std::min(h.x + .62f, fire - .1f), dz = c.belt - .1f, wx = h.x + .36f; Soft(m, dash, V3((dx + fire) / 2 + .02f, 0, dz), V3(fire - dx + .14f, c.half * 1.96f, .2f), Xf(), .35f, 12, 24); Soft(m, dash, V3(fire - .05f, 0, dz - .17f), V3(.22f, c.half * 1.9f, .26f), Xf(), .3f);
	m.Box(c.old ? chrome : Make(Metal, "#4a4e58"), V3(dx - .045f, 0, dz - .035f), V3(.012f, c.half * 1.7f, .016f)); const float gx = std::max(dx - .035f, wx + .08f);
	Soft(m, dash, V3(gx + .05f, h.y, dz + .085f), V3(.2f, .4f, .16f), Xf(), .45f); const Xf face = Xf::Pitch(.25f);
	for (int i = 0; i < 2; i++) { const V3 p(gx - .057f, h.y + (i ? .085f : -.085f), dz + .085f); const V3 out = face.x * -1.f; m.Rod(ink, p, p + out * .006f, .072f, .072f, 26); m.Rod(chrome, p + out * -.004f, p + out * .003f, .077f, .076f, 26); for (int k = 0; k < 11; k++) { const float a = 2.4f + 4.6f * static_cast<float>(k) / 10; const V3 d = face.y * -std::cos(a) + face.z * -std::sin(a) * -1.f; m.Box(k > 8 ? red : dial, p + out * .008f + d * .058f, V3(.002f, .005f, .013f), Xf()); } const float n = i ? 3.6f : 4.1f; const V3 d = face.y * -std::cos(n) + face.z * std::sin(n); m.Rod(red, p + out * .01f, p + out * .01f + d * .052f, .003f, .0015f, 5); }
	if (c.old) { m.Box(ink, V3(dx - .055f, 0, dz + .01f), V3(.01f, .2f, .07f)); m.Box(Make(Glow, "#ffc46b", 1.2f), V3(dx - .061f, 0, dz + .02f), V3(.004f, .14f, .022f)); for (float f : {-1.f, 1.f}) m.Rod(chrome, V3(dx - .05f, f * .085f, dz - .005f), V3(dx - .075f, f * .085f, dz - .005f), .013f, .012f, 12); }
	else { m.Box(ink, V3(dx - .06f, .02f, dz + .06f), V3(.016f, .28f, .16f), Xf::Pitch(.12f)); m.Box(Make(Glow, "#1d6fd8", 1.1f), V3(dx - .071f, .02f, dz + .06f), V3(.003f, .26f, .14f), Xf::Pitch(.12f)); m.Box(Make(Glow, "#dff3ff", 2), V3(dx - .074f, -.03f, dz + .09f), V3(.003f, .1f, .012f), Xf::Pitch(.12f)); m.Box(Make(Glow, "#36e0a0", 2), V3(dx - .073f, .03f, dz + .045f), V3(.003f, .16f, .008f), Xf::Pitch(.12f)); }
	for (float y : {-c.half * .86f, -.17f, .2f, c.half * .86f}) for (int i = 0; i < 4; i++) m.Box(metal, V3(dx - .048f, y, dz + .015f + .013f * static_cast<float>(i)), V3(.008f, .1f, .003f));
	m.Rod(dash, V3(wx + .03f, h.y, h.z + .3f), V3(gx + .06f, h.y, dz), .032f, .045f, 14); // column
	for (int i = 0; i < 3; i++) { const float y = h.y - .1f + .1f * static_cast<float>(i); m.Box(metal, V3(std::min(h.x + .8f, fire - .06f), y, c.floor + .11f), V3(.02f, i == 2 ? .05f : .07f, i == 2 ? .15f : .07f), Xf::Pitch(-.5f)); m.Rod(metal, V3(std::min(h.x + .82f, fire - .04f), y, c.floor + .12f), V3(fire, y, c.floor + .32f), .008f, .008f, 6); }
	// console, handbrake, mirror and cage
	const V3 k(h.x + .24f, 0, h.z + .03f); Soft(m, dash, V3(h.x + .16f, 0, h.z - .02f), V3(.72f, .19f, .15f), Xf(), .3f); m.Rod(Make(Matte, "#0d0e11"), k + V3(0, 0, -.01f), k + V3(0, 0, .06f), .055f, .018f, 14); m.Rod(chrome, V3(h.x - .02f, .055f, h.z + .06f), V3(h.x + .16f, .055f, h.z + .12f), .011f, .011f, 10); if (s.up[static_cast<size_t>(PartIndex("nitro"))] > 0) { m.Box(ink, V3(h.x + .36f, .02f, h.z + .065f), V3(.06f, .06f, .015f)); m.Rod(Make(Glow, "#ff2030", 3), V3(h.x + .36f, .02f, h.z + .07f), V3(h.x + .36f, .02f, h.z + .09f), .014f, .013f, 14); }
	m.Box(ink, V3(fire - .32f, 0, c.roof - .1f), V3(.02f, .2f, .055f)); m.Box(Make(Glass, "#5a6672"), V3(fire - .332f, 0, c.roof - .1f), V3(.004f, .185f, .045f));
	if (c.race) { const Skin bar = Make(Metal, def.tier >= 4 ? "#c8172c" : "#3a3d46"); const float y = c.half - .05f, x = h.x - .36f, z = c.roof - .05f; for (float f : {-1.f, 1.f}) { m.Rod(bar, V3(x, f * y, c.floor), V3(x, f * (y - .12f), z), .021f, .021f, 12); m.Rod(bar, V3(x, f * (y - .12f), z), V3(x - .5f, f * (y - .1f), c.belt - .12f), .019f, .019f, 10); } m.Rod(bar, V3(x, -(y - .12f), z), V3(x, y - .12f, z), .021f, .021f, 12); m.Rod(bar, V3(x, -y, c.floor + .1f), V3(x, y - .12f, z), .019f, .019f, 10); }
}

MeshPtr MakeHelm(const Cockpit& c) { // the steering wheel, facing the driver along -x
	auto m = std::make_shared<Mesh>(); const float r = c.old ? .195f : .175f; const Skin rim = Make(Matte, c.old ? "#3a2017" : "#121318"), spoke = Make(Metal, c.old ? "#cfd3dc" : "#3c3f48"); const int n = 28; const auto at = [&](int i) { const float a = Tau * static_cast<float>(i) / n; const float flat = !c.old && std::cos(a) < -.8f ? .9f : 1; return V3(0, std::sin(a) * r, std::cos(a) * r * flat); };
	for (int i = 0; i < n; i++) m->Rod(rim, at(i), at(i + 1), c.old ? .011f : .015f, c.old ? .011f : .015f, 10); for (int i : {7, 14, 21}) m->Box(spoke, at(i) * .55f + V3(.012f, 0, 0), i == 14 ? V3(.01f, .035f, r * .9f) : V3(.01f, r * .9f, .032f)); Soft(*m, rim, V3(.005f, 0, 0), V3(.045f, .1f, .09f), Xf(), .6f); m->Box(Make(Paint, "#c8172c"), at(0) + V3(-.002f, 0, 0), V3(.032f, .02f, .032f)); m->Rod(Make(Metal, "#d5d9e2"), V3(-.02f, 0, 0), V3(-.026f, 0, 0), .02f, .018f, 16); return m;
}
MeshPtr MakeLever(const CarState& s, const Cockpit& c) { // pivots at its foot
	auto m = std::make_shared<Mesh>(); const Skin chrome = Make(Metal, "#dfe2ea"); m->Rod(chrome, V3(), V3(0, 0, .15f), .009f, .008f, 10); if (s.autoBox) { Soft(*m, Make(Matte, "#15161b"), V3(0, 0, .17f), V3(.045f, .085f, .055f), Xf(), .6f); m->Rod(chrome, V3(0, .043f, .17f), V3(0, .05f, .17f), .012f, .012f, 10); } else m->Ball(c.old ? Make(Paint, "#f1f1ee") : Make(Metal, "#c9ced8"), V3(0, 0, .17f), V3(.028f, .028f, .028f), 12, 18); return m;
}

}
