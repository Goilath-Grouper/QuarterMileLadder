#include "QmlDirector.h"
#include "QmlSuspension.h"

#include <algorithm>
#include <cmath>

namespace QML {
static const char* const Suits[4][2] = {{"#f2f2f2", "#c8172c"}, {"#1d1f28", "#3dff9a"}, {"#2a1438", "#ff2bd6"}, {"#23252e", "#ffd21f"}};
namespace { float Clamp_(float v, float lo, float hi) { return std::max(lo, std::min(hi, v)); }
constexpr float RoomX = -400, IntroTime = 14; const char* const TornNames[4] = {"DOOR RIPPED OFF", "DOOR RIPPED OFF", "HOOD RIPPED OFF", "TRUNK LID RIPPED OFF"}; float Ease(float a, float b, float t) { return a + (b - a) * std::max(0.f, std::min(1.f, t)); } }

int Director::Add(const MeshPtr& m) { Obj o; o.mesh = m; objs.push_back(o); return static_cast<int>(objs.size()) - 1; }
static float Clamp01(float v) { return std::max(0.f, std::min(1.f, v)); }
float Director::Rand(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }

Director::Director() : rng(7) {
	world.push_back(Add(MakeStrip())); strips[0][0] = objs[world.back()].mesh;
	const char* const on[4] = {"#ffb020", "#ffb020", "#ffb020", "#3ddc84"}; const MeshPtr off = MakeBulb("#22232c", 0);
	for (int i = 0; i < 4; i++) for (int k = 0; k < 2; k++) { const int b = Add(k ? MakeBulb(on[i], 8) : off); objs[b].at = Xf::At(V3(4.88f, 0, 2.2f - i * .48f)); bulbs.push_back(b); }
	dancers = static_cast<int>(objs.size()); for (int i = 0; i < DanceLooks * DanceSteps; i++) { const float d = i % 2 ? 1.f : -1.f; const int row = i / 2 % 4; Add(nullptr); Dancer q; q.look = (i * 5 + i / 8) % DanceLooks; q.step = i / DanceLooks; q.home = V3((i < 64 ? 8 : StripEnd - 6) + Rand(-26, 26), d * (9.5f + static_cast<float>(row) * 1.6f), .7f + static_cast<float>(row) * .7f); crowd.push_back(q); }
	for (int i = 0; i < DanceLooks * DanceSteps; i++) { const float d = i % 2 ? 1.f : -1.f; const int row = 4 + i / 2 % 4; Add(nullptr); Dancer q; q.look = (i * 5 + i / 8) % DanceLooks; q.step = i / DanceLooks; q.home = V3((i < 64 ? 8 : StripEnd - 6) + Rand(-26, 26), d * (9.5f + static_cast<float>(row) * 1.6f), .7f + static_cast<float>(row) * .7f); crowd.push_back(q); } // the upper rows: the same people again
	swimmers = static_cast<int>(objs.size()); for (int i = 0; i < SwimLooks * DanceSteps; i++) Add(nullptr);
	flagger = static_cast<int>(objs.size()); for (int i = 0; i < FlagSteps; i++) Add(nullptr); for (int& a : arms) a = Add(MakeFlag());
	{ const MeshPtr card = MakePuff(); for (int i = 0; i < 260; i++) { Bit b; b.obj = Add(card); puffs.push_back(b); } } for (int i = 0; i < 36; i++) { Bit b; b.obj = Add(MakeFlame(i)); flames.push_back(b); } { const MeshPtr mark = MakeScrape(); for (int i = 0; i < 90; i++) { Bit b; b.obj = Add(mark); scrapes.push_back(b); } } for (int i = 0; i < 80; i++) { Bit b; b.obj = Add(nullptr); shards.push_back(b); } for (int i = 0; i < 70; i++) { Bit b; b.obj = Add(MakeConfetti(i)); confetti.push_back(b); }
	room.push_back(Add(MakeRoom())); objs[room[0]].at = Xf::At(V3(RoomX, 0, 0)); room.push_back(Add(MakeTurntable())); objs[room[1]].at = Xf::At(V3(RoomX, 0, 0));
	for (int i = 0; i < 3; i++) skies[i] = MakeSky(i); backdrop = Add(nullptr); objs[backdrop].at = Xf::At(V3(RoomX, 0, 0)); for (int& f : folk) { f = Add(nullptr); for (int i = 1; i < Figure::Pieces; i++) Add(nullptr); }
	townLife = static_cast<int>(objs.size()); for (int i = 0; i < TownMovers; i++) Add(nullptr); townObj = static_cast<int>(objs.size()); for (int i = 0; i < World::Pieces; i++) Add(nullptr); detail = static_cast<int>(objs.size()); for (int i = 0; i < World::Pieces; i++) Add(nullptr); { const MeshPtr silk = MakeChute(); chuteAt = Add(silk); Add(silk); } treeAt = static_cast<int>(objs.size()); for (int i = 0; i < 5; i++) { objs[static_cast<size_t>(Add(MakeTreeBulb(i)))].at = Xf::At(V3(DragX, DragStart, 0)); } { const MeshPtr flash = MakeBurst(); bursts = Add(flash); Add(flash); } beacon = Add(nullptr); harbour = static_cast<int>(objs.size()); for (int i = 0; i < HarbourParts; i++) Add(nullptr); rain = Add(MakeRain()); traffic = static_cast<int>(objs.size()); for (int i = 0; i < Roam::Traffic; i++) Add(nullptr); people_ = static_cast<int>(objs.size()); for (int i = 0; i < WalkLooks * WalkSteps; i++) Add(nullptr); lights = static_cast<int>(objs.size()); for (int i = 0; i < Roam::Cops * 2; i++) { auto bar = std::make_shared<Mesh>(); bar->Box(Make(Glow, i % 2 ? "#2f5bff" : "#ff1f33", 9), V3(), V3(.21f, .47f, .1f)); Add(bar); }
	{ auto post = std::make_shared<Mesh>(); post->Rod(Make(Glow, "#22e5ff", 2.2f), V3(), V3(0, 0, 60), .5f, .5f, 16); post->Rod(Make(Glow, "#ffffff", 4), V3(), V3(0, 0, 60), .12f, .12f, 8); objs[beacon].mesh = post; }
	sky = Add(skies[2]); city = Add(nullptr); podium = Add(MakePodium()); objs[podium].at = Xf::At(V3(RoomX, 0, 0)); { const MeshPtr streak[3] = {MakeSpark(0), MakeSpark(1), MakeSpark(2)}; for (int i = 0; i < 150; i++) { Bit b; b.obj = Add(streak[i % 3]); sparks.push_back(b); } }
	for (const auto& q : Suits) people.push_back(MakeRacer(q[0], q[1]));
	Lamps(); for (Rig* r : {&cars[0], &cars[1], &cars[2], &cars[3], &show}) { r->first = static_cast<int>(objs.size()); for (int i = 0; i < Bones; i++) Add(nullptr); }
	Menu();
}
void Director::Fit(Rig& r, const CarState& s) {
	const std::string drive = DriveOf(s); r.front = drive != "rwd"; r.rear = drive != "fwd"; r.extra = 0; r.model = MakeCar(s); r.shown = Dents{}; r.reach = r.shift = r.lean = r.kick = r.turn = 0; const CarModel& m = r.model; const auto put = [&](int bone, const MeshPtr& mesh) { objs[r.first + bone].mesh = mesh; };
	put(Body, m.body); for (int i = 0; i < 4; i++) put(Wheel0 + i, m.wheel[i / 2][i % 2]); put(Flame, m.flame); put(Inside, m.inside); put(DoorL, m.door[0]); put(DoorR, m.door[1]); put(Hood, m.lid); put(Trunk, m.trunk); put(Helm, m.helm); put(Lever, m.lever);
	if (&r != &show) { const int seat = static_cast<int>(&r - cars); if (m.bike && !riders.count(seat * 8 + m.bike)) riders[seat * 8 + m.bike] = MakeRacer(Suits[seat][0], Suits[seat][1], m.bike); const DriverModel& p = m.bike ? riders[seat * 8 + m.bike] : people[static_cast<size_t>(seat)]; put(Legs, p.legs); put(Torso, p.torso); put(Head, p.head); put(UpperL, p.upper[0]); put(UpperR, p.upper[1]); put(LowerL, p.lower[0]); put(LowerR, p.lower[1]); for (int i = Legs; i < Under; i++) objs[r.first + i].scale = m.person; }
	for (int a = 0; a < 2; a++) { put(Under + a, m.cross[a]); for (int d = 0; d < 2; d++) { const int k = Under + 2 + (a * 2 + d) * 3; put(k, m.arm[a]); put(k + 1, m.coil[a]); put(k + 2, m.shaft[a]); put(Under + 14 + a * 2 + d, m.brake[a]); } }
	if (r.id == s.id && std::abs(r.up - m.up) > .001f) r.dip[0] += r.up - m.up; else if (r.id != s.id) for (int i = 0; i < 3; i++) r.dip[i] = r.dipV[i] = 0; r.id = s.id; r.up = m.up; // it settles to a new height on its springs
	r.lost = r.flying = 0; r.moved = false; Damage(r, s.body); if (career.S.dents) TearOff(r, LostParts(s.body), false);
}
// the crushed body is rebuilt in steps, not every frame
void Director::Damage(Rig& r, const Dents& d) {
	Dents want{}; if (career.S.dents) for (size_t i = 0; i < want.size(); i++) want[i] = std::floor(d[i] * 8 + .5) / 8;
	if (want == r.shown || r.model.bike) return;
	r.shown = want; const CarModel& m = r.model; const std::pair<int, MeshPtr> panels[5] = {{Body, m.body}, {DoorL, m.door[0]}, {DoorR, m.door[1]}, {Hood, m.lid}, {Trunk, m.trunk}}; for (const auto& p : panels) objs[r.first + p.first].mesh = Batter(m, p.second, want);
}
// Pieces that come off: they fly, bounce and lie where they land. Without "fly" they are simply missing.
bool Director::TearOff(Rig& r, int lost, bool fly) {
	if (r.model.bike) return false;
	const int fresh = lost & ~r.lost; if (!fresh) return false;
	r.lost |= lost; auto& mine = loose[static_cast<size_t>(&r == &show ? 4 : &r - cars)];
	for (int i = 0; i < 8; i++) if (fresh >> i & 1) {
		Obj& o = objs[r.first + BoneOf(i)]; if (!fly || !o.mesh) { o.on = false; continue; }
		r.flying |= 1 << i; Piece& q = mine[static_cast<size_t>(i)]; q = Piece(); V3 lo(9, 9, 9), hi(-9, -9, -9); for (const Part& p : o.mesh->part) for (const V3& v : p.v) { lo = V3(std::min(lo.x, v.x), std::min(lo.y, v.y), std::min(lo.z, v.z)); hi = V3(std::max(hi.x, v.x), std::max(hi.y, v.y), std::max(hi.z, v.z)); }
		q.mid = (lo + hi) * .5f; q.p = o.at.p + o.at.Turn(q.mid); const Xf& body = objs[r.first].at; q.yaw = std::atan2(body.x.y, body.x.x); const float side = i < 6 ? (i % 2 ? 1.f : -1.f) : Rand(-.6f, .6f);
		q.v = r.vel * (i < 4 ? .85f : .6f) + body.y * (side * Rand(1.6f, 3)) + V3(0, 0, i == 6 ? Rand(5, 7) : Rand(2.2f, 4)); q.spin = Rand(5, 9) * (i == 6 ? 1.f : -1.f); q.turn = Rand(-4, 4); Spark(q.p, i < 4 ? 26 : 14); Shatter(q.p, r.vel * .5f, "#2a2c33", i < 4 ? 9 : 5);
	}
	return true;
}
void Director::Tumble(Rig& r, const Xf& at, float dt) {
	auto& mine = loose[static_cast<size_t>(&r == &show ? 4 : &r - cars)];
	for (int i = 0; i < 8; i++) if (r.lost >> i & 1) {
		Obj& o = objs[r.first + BoneOf(i)]; if (!(r.flying >> i & 1)) { o.on = false; continue; }
		Piece& q = mine[static_cast<size_t>(i)]; const bool lid = i >= 6; const float rest = lid ? .07f : .13f, lay = lid ? 0 : (i % 2 ? Tau / 4 : -Tau / 4); q.v.z -= 9.8f * dt; q.p = q.p + q.v * dt;
		float tall_ = 0; if (i < 4) { tall_ = r.model.axle[i / 2][i % 2].z; const float fast = std::sqrt(q.v.x * q.v.x + q.v.y * q.v.y); if (fast > 2.2f) { // a lost wheel bounces off down the road on its tread, then wobbles over
			if (q.p.z < tall_) { q.p.z = tall_; if (q.v.z < -1.2f) { q.v.z *= -.62f; q.v.y += Rand(-.8f, .8f); Puff(q.p - V3(0, 0, tall_), .45f); } else q.v.z = 0; } const float slow = std::min(1.f, .22f * dt); q.v.x -= q.v.x * slow; q.v.y -= q.v.y * slow; const float want = std::atan2(q.v.y, q.v.x); q.yaw += std::remainder(want - q.yaw, Tau) * std::min(1.f, 6 * dt); q.pitch = std::remainder(q.pitch - fast / tall_ * dt, Tau); q.roll += ((1 - Clamp_((fast - 2.2f) / 5, 0, 1)) * .35f * std::sin(time * 9) - q.roll) * std::min(1.f, 6 * dt); o.at = Xf::Yaw(q.yaw) * Xf::Roll(q.roll) * Xf::Pitch(q.pitch); o.at.p = q.p - o.at.Turn(q.mid); continue; } }
		if (q.p.z < rest) { q.p.z = rest; if (q.v.z < 0) q.v.z *= -.38f; if (q.v.z < .5f) q.v.z = 0; const float grip = std::min(1.f, (i < 4 ? 1.1f : 2.6f) * dt); q.v.x -= q.v.x * grip; q.v.y -= q.v.y * grip; const float settle = std::min(1.f, 9 * dt); q.pitch = std::remainder(q.pitch, Tau); q.pitch -= q.pitch * settle; q.roll += (lay - q.roll) * settle; q.spin *= 1 - settle; q.turn *= 1 - std::min(1.f, 1.5f * dt); if (!lid && i > 3 && Rand(0, 1) < 6 * dt * std::min(1.f, Dot(q.v, q.v) / 40)) Spark(q.p, 2); }
		else { q.pitch += q.spin * dt; q.roll += (lay * .6f - q.roll) * std::min(1.f, 2 * dt); }
		q.yaw += q.turn * dt; o.at = Xf::Yaw(q.yaw) * Xf::Pitch(q.pitch) * Xf::Roll(q.roll); o.at.p = q.p - o.at.Turn(q.mid);
	}
	// bare hubs drag along the road
	for (int i = 0; i < 4; i++) if (r.lost >> i & 1 && Dot(r.vel, r.vel) > 16 && Rand(0, 1) < 48 * dt) { V3 hub = r.model.axle[i / 2][i % 2]; hub.z = .06f; Spark(at.p + at.Turn(hub), 5); Scrape(at.p + at.Turn(hub), r.vel); if (Rand(0, 1) < .25f) Puff(at.p + at.Turn(hub), Rand(.25f, .5f)); }
}
void Director::Smolder(const V3& hood, double hp, bool dead, float dt) { // smoke below 60%, fire below 30%
	if (hp < 60 && Rand(0, 1) < (hp < 30 ? 14 : 7) * dt) Puff(hood, hp < 30 ? 1.3f : .7f, hp < 30);
	if (hp < 30 && Rand(0, 1) < (dead ? 40 : 12) * dt) { Bit& f = flames[nextFlame++ % flames.size()]; f.life = Rand(.35f, .6f); f.size = Rand(.7f, 1.5f); f.vel = V3(Rand(-.25f, .25f), Rand(-.25f, .25f), Rand(.9f, 2)); objs[f.obj].at = Xf::At(hood + V3(Rand(-.4f, .3f), Rand(-.45f, .45f), -.12f)) * Xf::Yaw(Rand(0, Tau)); if (Rand(0, 1) < .2f) Spark(hood, 1); }
}
// The keys are all or nothing, so turn the wheel by hand: slower at speed, quick to straighten, gentle around the middle.
void Director::TurnWheel(float dt, double pace) {
	const float feel[3] = {.65f, 1, 1.7f}, want = static_cast<float>(wheel.steer), rate = (want * hands < 0 || std::abs(want) < std::abs(hands) ? 6.5f : 4.6f - 2 * static_cast<float>(std::min(1.0, pace))) * feel[career.S.steer] * dt;
	hands += std::max(-rate, std::min(rate, want - hands)); steerNow += (hands * (.5f + .5f * std::abs(hands)) - steerNow) * std::min(1.f, 14 * dt);
}
void Director::Show(const Rig& r, bool on) { for (int i = 0; i < Bones; i++) objs[r.first + i].on = on && i != Flame && (i < Legs || i >= Under || &r != &show); }
void Director::Pose(Rig& r, const Xf& spot, const Drive& d, float dt) {
	// a bike leans into its corners, stands on its prop in the showroom, and lies down when it is beaten
	Xf at = spot; if (r.model.bike && !r.model.quad) { if (dt <= 0) { r.tip = 0; r.over = d.down ? 1.f : 0.f; } const float fast = std::min(1.f, std::sqrt(Dot(r.vel, r.vel)) / 16), stood = &r == &show ? -.13f : 0; r.tip += ((d.down ? 0 : d.steer * 2.1f * fast) - r.tip) * std::min(1.f, 7 * dt); r.over += ((d.down ? 1.f : 0.f) - r.over) * std::min(1.f, 5 * dt); at = spot * Xf::At(V3(0, 0, .12f * r.over)) * Xf::Roll(-r.tip + stood + 1.38f * r.over); }
	// the body tips back around the rear axle; the rear wheels stay planted
	const CarModel& m = r.model; const V3 pivot = m.axle[0][0]; const Xf tilt = Xf::At(V3(pivot.x, 0, pivot.z)) * Xf::Pitch(d.wheelie / 57.29578f) * Xf::At(V3(-pivot.x, 0, -pivot.z)); Xf sag; for (int i = 0; i < 4; i++) if (r.lost >> i & 1) sag = sag * Xf::At(V3(0, 0, -.035f)) * Xf::Pitch(i < 2 ? .028f : -.032f) * Xf::Roll(i % 2 ? -.055f : .055f);
	if (dt > 0) { const V3 by = at.p - r.was; r.vel = r.moved && Dot(by, by) < 25 ? by * (1 / dt) : V3(); r.was = at.p; r.moved = true; }
	// springs: the nose lifts under power and dives under braking, corners roll it, and the road keeps it busy
	if (dt > 0) { const float fast = std::min(1.f, std::sqrt(Dot(r.vel, r.vel)) / 25), soft = m.soft, w = 10.5f / std::sqrt(soft), step = std::min(dt, .033f); const float want[3] = {-.005f * soft * std::abs(d.push) + .0022f * soft * fast * (std::sin(d.distance * .83f) + .6f * std::sin(d.distance * 1.91f + 1)), .021f * soft * d.push + .0011f * soft * fast * std::sin(d.distance * .61f), soft * d.lean + .0012f * soft * fast * std::sin(d.distance * .47f + 2)}; for (int i = 0; i < 3; i++) for (int go = 0; go < 2; go++) { r.dipV[i] += ((want[i] - r.dip[i]) * w * w - 2 * m.calm * w * r.dipV[i]) * step / 2; r.dip[i] += r.dipV[i] * step / 2; } }
	const V3 poise((m.axle[0][0].x + m.axle[1][0].x) / 2, 0, m.axle[0][0].z); const Xf ride = Xf::At(poise + V3(0, 0, r.dip[0])) * Xf::Pitch(r.dip[1]) * Xf::Roll(r.dip[2]) * Xf::At(poise * -1), chassis = at * sag * tilt;
	const Xf body = chassis * ride; objs[r.first].at = objs[r.first + Inside].at = body;
	for (int i = 0; i < 4; i++) { const float spin = std::fmod((d.distance + ((i < 2 ? r.rear : r.front) ? r.extra : 0)) / m.axle[i / 2][i % 2].z, Tau), side = i % 2 ? 1.f : -1.f, tip = m.camber[i / 2]; const V3 lift(0, 0, .09f * std::abs(std::sin(tip))); objs[r.first + Wheel0 + i].at = (i < 2 ? at : chassis) * Xf::At(m.axle[i / 2][i % 2] + lift - (i < 2 ? V3() : V3(0, 0, .05f * m.soft * std::min(1.f, d.wheelie / 7)))) * Xf::Yaw((i < 2 ? 0 : d.steer) - side * m.toe[i / 2]) * Xf::Roll(-side * tip) * Xf::Pitch(-spin); }
	{ Xf hub[4]; for (int i = 0; i < 4; i++) { const float side = i % 2 ? 1.f : -1.f; hub[i] = (i < 2 ? at : chassis) * Xf::Yaw((i < 2 ? 0 : d.steer) - side * m.toe[i / 2] + (i % 2 ? 0 : Tau / 2)); hub[i].p = objs[r.first + Wheel0 + i].at.p; } Xf part[CarModel::Links]; Hang(m, body, chassis, hub, part); for (int i = 0; i < CarModel::Links; i++) { objs[r.first + Under + i].at = part[i]; } for (int i = 0; i < 4; i++) if (r.lost >> i & 1) objs[r.first + Under + 14 + i].at.p.z = -5; }
	Obj& f = objs[r.first + Flame]; f.on = d.nitro; f.at = body * Xf::At(V3(-Rand(0, .03f), 0, 0));
	// panels swing on their hinges; a badly crushed nose lets the bonnet flap
	const bool showing = &r == &show; const bool want[3] = {showing && openDoors, showing && openHood, showing && openTrunk}; float a[3]; for (int i = 0; i < 3; i++) { r.swing[i] += ((want[i] ? 1.f : 0.f) - r.swing[i]) * std::min(1.f, 4.5f * dt); a[i] = r.swing[i] * r.swing[i] * (3 - 2 * r.swing[i]); }
	const float flap = r.shown[0] > .7 ? .1f + .05f * std::sin(time * 23) * std::min(1.f, std::abs(d.push) + .3f) : 0; const auto swing = [&](int bone, const V3& h, const Xf& by) { objs[r.first + bone].at = body * Xf::At(h) * by * Xf::At(h * -1); };
	for (int k = 0; k < 2; k++) { const float side = k ? 1.f : -1.f; swing(DoorL + k, m.doorHinge[k], m.scissor ? Xf::Yaw(-side * .16f * a[0]) * Xf::Pitch(-1.12f * a[0]) : Xf::Yaw(-side * 1.1f * a[0])); }
	swing(Hood, m.lidHinge, Xf::Pitch(1.0f * a[1] + flap)); swing(Trunk, m.trunkHinge, Xf::Pitch((m.hatch ? -1.35f : m.tonneau ? 1.5f : -1.05f) * a[2]));
	if (m.bike && !m.quad) { const Xf fork = chassis * Xf::At(m.wheelAt) * Xf::Pitch(m.rake) * Xf::Yaw(d.steer * .8f), axle = fork * Xf::At(m.front) * Xf::Pitch(-m.rake); objs[r.first + Wheel0 + 2].at = axle * Xf::Pitch(-std::fmod(d.distance / m.axle[1][0].z, Tau)); }
	Driver(r, body, d, dt); if (r.lost) Tumble(r, at, dt);
}
void Director::Driver(Rig& r, const Xf& body, const Drive& d, float dt) {
	const CarModel& m = r.model; const auto Near = [&](float& v, float to, float rate) { v += (to - v) * std::min(1.f, rate * dt); };
	Near(r.turn, d.steer * 4.6f, 14); const Xf helm = m.bike ? Xf::At(m.wheelAt) * Xf::Pitch(m.rake) * Xf::Yaw(d.steer * .8f) : Xf::At(m.wheelAt) * Xf::Pitch(-.38f) * Xf::Roll(-r.turn * 1.25f); objs[r.first + Helm].at = body * helm;
	// a gear change sends the right hand to the lever and back
	if (d.gear != r.gear) { r.gear = d.gear; if (!m.autoBox) r.shift = .42f; } r.shift = std::max(0.f, r.shift - dt); Near(r.reach, r.shift > .12f || d.hold ? 1.f : 0.f, 15);
	const float throw_ = m.autoBox ? 0 : (r.gear % 2 ? -.24f : .24f) * (r.shift > .3f ? -1.f : 1.f); objs[r.first + Lever].at = body * Xf::At(m.knobAt) * Xf::Pitch(d.hold ? 0 : -throw_) * Xf::Roll(m.autoBox ? 0 : (r.gear / 2 - 1) * -.12f);
	if (m.bike) { r.reach = 0; objs[r.first + Lever].at = body; objs[r.first + Lever].on = &r == &show; }
	if (&r == &show) return;
	// nitrous slams the driver into the seat, then holds them there shaking
	if (d.nitro && !r.boosting) r.kick = 1; r.boosting = d.nitro; Near(r.kick, d.nitro ? .5f : 0.f, d.nitro ? 3.2f : 7); Near(r.lean, d.push * .085f + d.wheelie * .002f, 6); const float buzz = d.nitro ? std::sin(time * 61) * .014f + std::sin(time * 43) * .01f : 0, k = m.person;
	const Xf hips = Xf::At(m.hip), torso = hips * Xf::Pitch((m.bike ? m.sit - r.lean * 1.2f : .17f + r.lean) + r.kick * .06f + buzz * .4f) * Xf::Roll(-r.turn * .05f); objs[r.first + Legs].at = body * hips; objs[r.first + Torso].at = body * torso;
	const Xf head = torso * Xf::At(V3(0, 0, .5f * k)) * Xf::Pitch((m.bike ? -m.sit * .82f - .04f : -.15f - r.lean * .4f) + r.kick * (m.bike ? .12f : .42f) + buzz) * Xf::Yaw(r.turn * .32f + buzz * .5f) * Xf::Roll(-r.turn * .07f); objs[r.first + Head].at = body * head;
	const Xf stick = Xf::At(m.knobAt) * Xf::Pitch(d.hold ? 0 : -throw_); for (int s = 0; s < 2; s++) { // two-bone arms: find the elbow that puts the hand where it should be
		const float side = s ? 1.f : -1.f; const V3 shoulder = torso.p + torso.Turn(V3(.02f, side * .2f, .43f) * k), grip = helm.p + helm.Turn(m.bike ? V3(m.grip.x, side * m.grip.y, m.grip.z) : V3(-.03f, side * .17f, .035f)), knob = stick.p + stick.Turn(V3(-.01f, .02f, .175f)); V3 hand = s ? grip + (knob - grip) * r.reach : grip; if (s) hand.z += std::sin(r.reach * Tau / 2) * .05f;
		const float up = DriverModel::Upper * k, low = DriverModel::Lower * k; V3 to = hand - shoulder; float l = std::sqrt(Dot(to, to)); const V3 dir = Unit(to); l = std::max(std::abs(up - low) + .01f, std::min(up + low - .004f, l)); const float along = (up * up - low * low + l * l) / (2 * l), out = std::sqrt(std::max(0.f, up * up - along * along)); V3 pole(-.1f, side * (m.bike ? 1.4f : .55f), -1); pole = Unit(pole - dir * Dot(pole, dir)); const V3 elbow = shoulder + dir * along + pole * out, wrist = shoulder + dir * l;
		const auto bone = [&](const V3& a, const V3& b) { Xf x; x.x = Unit(b - a); x.y = Unit(Cross(V3(0, 0, 1), x.x)); x.z = Cross(x.x, x.y); x.p = a; return x; }; objs[r.first + (s ? UpperR : UpperL)].at = body * bone(shoulder, elbow); objs[r.first + (s ? LowerR : LowerL)].at = body * bone(elbow, wrist); }
}
// camera behind the driver's eyes
void Director::Seat(const Rig& r, const V3& ahead) { const Xf& h = objs[r.first + Head].at; const Xf& b = objs[r.first].at; const V3 eye = h.p + b.Turn(V3(-.1f, .03f, .17f) * r.model.person); cam.pos = eye; cam.aim = eye + b.x * 5 + ahead - b.z * .55f + (h.x - b.x) * .8f; objs[r.first + Head].on = false; }
// a car stands on whatever slope is under its wheels
static Xf OnGround(const V3& p, float yaw) {
	const World& w = TheWorld(); Xf o = Xf::Yaw(yaw); const auto At = [&](float x, float y) { V3 q = p + o.Turn(V3(x, y, 0)); q.z = w.Floor(q.x, q.y); return q; }; const V3 f = At(1.35f, 0), b = At(-1.35f, 0), l = At(0, -.75f), r = At(0, .75f); o.p = V3(p.x, p.y, (f.z + b.z + l.z + r.z) / 4); if (std::abs(f.z - b.z) + std::abs(l.z - r.z) > 1e-4f) { o.x = Unit(f - b); const V3 side = r - l; o.z = Unit(Cross(o.x, side)); o.y = Cross(o.z, o.x); } return o;
}
Xf Director::CarAt(int which) const {
	if (street) { const Racer& q = street->r[static_cast<size_t>(which)]; Xf o = Xf::Yaw(static_cast<float>(q.a)); o.p = V3(static_cast<float>(q.x), static_cast<float>(q.y), 0) * static_cast<float>(Unit2M); return o; }
	if (roam) return OnGround(roam->pos, roam->yaw);
	if (!race) return Xf::At(V3(RoomX, 0, 0));
	const Rig& r = which ? cars[1] : cars[0]; const Runner& run = which ? race->them : race->me; Xf o = Xf::Yaw(which ? 0 : static_cast<float>(race->yaw)); o.p = V3(static_cast<float>(run.x) - r.model.length / 2, which ? static_cast<float>(race->rivalSide) - Lane : static_cast<float>(race->side) + Lane, 0); return o;
}
bool Director::LampOn(const LampDef& l) const { return l.on && l.scene == Where() && (phase || l.car >= 0 || l.scene == Scene::Room || l.scene == Scene::Inside || l.scene == Scene::House); } // street lights are off by day
Xf Director::LampAt(const LampDef& l) const { Xf o; o.p = l.pos; o.x = l.dir; if (l.car >= 0 && Out()) { const Xf c = CarAt(l.car); o.p = c.p + c.Turn(l.pos); o.x = c.Turn(l.dir); } return o; }
void Director::Crowd() { const Scene s = Where(); if (s == Scene::Strip || (s == Scene::City && street)) Dance(); else for (int i = 0; i < DanceLooks * DanceSteps * 2; i++) objs[dancers + i].on = false; }
// the people a place needs are only made the first time it is shown
void Director::Hire(Scene s) {
	if ((s == Scene::Strip || s == Scene::City) && !objs[dancers].mesh) { const Troupe t = MakeTroupe(DanceLooks, DanceSteps, 0, true); for (size_t i = 0; i < t.mesh.size(); i++) objs[static_cast<size_t>(dancers) + i].mesh = objs[static_cast<size_t>(dancers) + t.mesh.size() + i].mesh = t.mesh[i]; }
	if ((s == Scene::Strip || s == Scene::World) && !objs[swimmers].mesh) { const Troupe t = MakeSwimmers(SwimLooks, DanceSteps); for (size_t i = 0; i < t.mesh.size(); i++) objs[static_cast<size_t>(swimmers) + i].mesh = t.mesh[i]; }
	if (s == Scene::Strip && !objs[flagger].mesh) { const Troupe t = MakeFlagger(FlagSteps, flagHands); for (size_t i = 0; i < t.mesh.size(); i++) objs[static_cast<size_t>(flagger) + i].mesh = t.mesh[i]; }
	const size_t liner_ = static_cast<size_t>(harbour + HarbourParts - 1); if (s == Scene::World && !objs[harbour].mesh) { objs[liner_].mesh = MakeAirliner(0); size_t k = static_cast<size_t>(harbour); objs[k].mesh = MakeSea(); objs[k + 1].mesh = MakeSurf(); objs[k + 2].mesh = objs[k + 3].mesh = LoadedFerry(); objs[k + 4].mesh = objs[k + 5].mesh = MakeRamp(); objs[k + 6].mesh = objs[k + 7].mesh = MakeWake(); for (int i = 0; i < Boats; i++) objs[k + 8 + static_cast<size_t>(i)].mesh = MakeSailboat(i); for (int i = 0; i < 3; i++) gull[i] = MakeGull(i); }
	if (s == Scene::World && !objs[people_].mesh) { const Troupe t = MakeTroupe(WalkLooks, WalkSteps, 0, false); for (size_t i = 0; i < t.mesh.size(); i++) objs[static_cast<size_t>(people_) + i].mesh = t.mesh[i]; for (int i = 0; i < Roam::Traffic; i++) objs[traffic + i].mesh = MakeTraffic(TrafficKind(i)); }
}
void Director::Go(Scene s) {
	const bool room_ = s == Scene::Room; for (int i : world) objs[i].on = s == Scene::Strip;
	phase = photo.on ? photo.light : room_ || s == Scene::Inside || s == Scene::House || (!Out() && (set == Set::Alley || set == Set::Cartel || set == Set::Meet || set == Set::Bookie || set == Set::Under || set == Set::Arena || set == Set::Gala)) ? 2 : !Out() && set == Set::Mood ? (career.S.life.mood >= 75 ? 0 : career.S.life.mood >= 30 ? 1 : 2) : career.DayPhase(); if (s == Scene::World && !objs[townObj].mesh) for (size_t i = 0; i < TheWorld().tiles.size(); i++) { objs[static_cast<size_t>(townObj) + i].mesh = TheWorld().tiles[i]; objs[static_cast<size_t>(detail) + i].mesh = TheWorld().details[i]; } objs[sky].mesh = skies[phase];
	Crowd();
	for (int i : bulbs) objs[i].on = false;
	for (int i : room) objs[i].on = room_;
	for (int i = 0; i < TownMovers; i++) objs[townLife + i].on = false;
	Hire(s); for (int i = 0; i < Roam::Traffic; i++) objs[traffic + i].on = s == Scene::World; for (int i = 0; i < WalkLooks * WalkSteps; i++) objs[people_ + i].on = false; for (int i = 0; i < Roam::Cops * 2; i++) objs[lights + i].on = false; for (int i = 0; i < FlagSteps; i++) objs[flagger + i].on = false; for (int i = 0; i < SwimLooks * DanceSteps; i++) objs[swimmers + i].on = false; for (int a : arms) objs[a].on = false; for (int i = 0; i < World::Pieces; i++) { objs[townObj + i].on = s == Scene::World; objs[detail + i].on = false; objs[detail + i].keep = s == Scene::World; } for (const Bit& b : puffs) objs[b.obj].keep = s == Scene::World || s == Scene::Strip || s == Scene::City; for (int i = 0; i < Roam::Traffic; i++) objs[traffic + i].keep = s == Scene::World; for (int i = 0; i < WalkLooks * WalkSteps; i++) objs[people_ + i].keep = s == Scene::World; for (int i = 0; i < SwimLooks * DanceSteps; i++) objs[swimmers + i].keep = s == Scene::World || s == Scene::Strip; for (int i = 0; i < DanceLooks * DanceSteps * 2; i++) objs[dancers + i].keep = s == Scene::Strip || s == Scene::City; for (int i = 0; i < HarbourParts; i++) objs[harbour + i].on = false; for (int i = 0; i < 5; i++) objs[treeAt + i].on = false; objs[beacon].on = objs[rain].on = objs[bursts].on = objs[bursts + 1].on = false; lit[0] = lit[1] = 0; objs[chuteAt].on = objs[chuteAt + 1].on = false; chuteOut = 0; objs[sky].on = !room_ && s != Scene::Inside && s != Scene::House; objs[city].on = s == Scene::City; objs[podium].on = false; objs[backdrop].on = false; for (int f : folk) for (int i = 0; i < Figure::Pieces; i++) objs[f + i].on = false;
	for (std::vector<Bit>* l : {&puffs, &confetti, &sparks, &flames, &shards, &scrapes}) for (Bit& b : *l) { b.life = 0; objs[b.obj].on = false; }
	for (const Rig& r : cars) Show(r, false);
	Show(show, false);
}

void Director::Menu() { race.reset(); street.reset(); roam.reset(); done = podiumUp = false; dressed.clear(); Preview(career.Car()); Visit(Set::Showroom); Update(0); }
void Director::Preview(const CarState& c) { Fit(show, c); const bool car = !Out() && (photo.on || Where() == Scene::Room || Where() == Scene::Yard); Show(show, car); }
void Director::Dressed(int slot, const Look& l) { // people you have just seen are kept, so going back to a page is quick
	std::string key; for (const std::string& q : {l.hair, l.hairHex, l.top, l.topHex, l.pants, l.pantsHex, l.shoes, l.shoesHex, l.hat, l.hatHex}) key += q + "|"; for (float q : {static_cast<float>(l.skin), l.wide, l.tall, l.age, static_cast<float>(l.pose), static_cast<float>(l.face), static_cast<float>(l.fem + l.sad * 2 + l.glad * 4 + l.masked * 8 + l.mean * 16)}) key += std::to_string(q) + ","; for (int q : l.body) key += std::to_string(q) + ".";
	const auto it = std::find_if(wardrobe.begin(), wardrobe.end(), [&](const std::pair<std::string, Figure>& q) { return q.first == key; }); if (it != wardrobe.end()) { const auto kept = *it; wardrobe.erase(it); wardrobe.push_back(kept); } else { wardrobe.push_back({key, MakePosed(l)}); if (wardrobe.size() > 18) wardrobe.erase(wardrobe.begin()); }
	posed[slot] = wardrobe.back().second; posed[slot].live = std::make_shared<Live>(*posed[slot].live); static const MeshPtr none = std::make_shared<Mesh>(); objs[static_cast<size_t>(folk[slot])].mesh = none; objs[static_cast<size_t>(folk[slot] + Figure::Head)].mesh = posed[slot].piece[Figure::Head]; // the first one only marks the spot
	for (int i = 0; i < Figure::Limbs; i++) { posed[slot].bent[i] = std::make_shared<Live>(*posed[slot].bent[i]); Obj& o = objs[static_cast<size_t>(folk[slot] + Figure::Limb + i)]; o.mesh = posed[slot].limb[i]; o.live = posed[slot].bent[i]; } rested[slot] = 9; }
// bends everybody who is standing about; hair, hats and eyes ride on the head
void Director::Fidget(float dt) {
	const float pace = career.S.gfx.effects ? 0 : 1 / 29.f; // a slower computer moves people at half the rate
	for (int s = 0; s < 5; s++) { const size_t at = static_cast<size_t>(folk[s]); const Obj base = objs[at]; Obj& top = objs[at + Figure::Head]; top.on = base.on && base.mesh; top.scale = base.scale; due[s] = false; for (size_t i = Figure::Limb; i < Figure::Pieces; i++) { objs[at + i].on = top.on; objs[at + i].scale = base.scale; } if (!top.on) { rested[s] = 9; continue; }
		rested[s] += dt; if (rested[s] >= pace) { rested[s] = rested[s] > 1 ? .004f * static_cast<float>(s) : 0; due[s] = true; } }
	const auto Bend_ = [this](int s) { if (due[s]) { const float now = photo.on ? 0 : time, seed = static_cast<float>(s); float face[Expressions]; Mime(now, seed, posed[s].pose, face); Flex(posed[s], Moment(posed[s].pose, posed[s].fem, now, seed), face, headAt[s]); } };
	if (crew) crew(5, Bend_); else for (int s = 0; s < 5; s++) Bend_(s);
	for (int s = 0; s < 5; s++) { const size_t at = static_cast<size_t>(folk[s]); const Obj base = objs[at]; Obj& top = objs[at + Figure::Head]; if (!top.on) continue;
		Xf j = headAt[s]; j.p = j.p * base.scale; top.at = base.at * j; for (size_t i = 0; i < Figure::Limbs; i++) { Xf k = posed[s].joint[i]; k.p = k.p * base.scale; objs[at + Figure::Limb + i].at = base.at * k; } }
}
void Director::Stand(int slot, const Look& l, const Xf& at, float scale) { Obj& o = objs[folk[slot]]; Dressed(slot, l); o.at = Xf::At(V3(RoomX, 0, 0)) * at; o.scale = scale; o.on = true; }
void Director::Visit(Set s, const std::string& with) {
	if (Out() || photo.on) return;
	const LifeState& p = draft ? *draft : career.S.life; std::string key = std::to_string(static_cast<int>(s)) + with + std::to_string(career.DayPhase()); // rebuild only when something you can see has changed
	if (s == Set::Home || s == Set::Wardrobe || s == Set::Jail || s == Set::Date || s == Set::Mood) { key += p.fem ? "f" : "m"; for (int v : p.body) key += static_cast<char>('0' + v); key += p.hair + p.top + p.pants + p.shoes + p.hat + std::to_string(static_cast<int>(p.mood >= 75) + static_cast<int>(p.mood >= 30)) + std::to_string(p.skin * 100 + p.dye) + std::to_string(static_cast<int>(p.kg)) + (p.mood < 30 ? "s" : "") + p.home; for (const std::string& f : p.furn) key += f; for (const Love& l : p.loves) key += l.who + std::to_string(l.wed > 0) + (l.mood < 30 ? "s" : ""); key += std::to_string(p.kids.size()); }
	if (key == dressed) return;
	dressed = key; set = s; with_ = with; Go(Where());
	if (greetLamp >= 0) lamps[static_cast<size_t>(greetLamp)].on = s == Set::JobOffice || s == Set::Cartel || s == Set::Meet || s == Set::Bookie || s == Set::Under || s == Set::Arena || s == Set::Gala;
	Obj& back = objs[backdrop]; back.mesh = s == Set::Showroom ? nullptr : MakeSet(s, p, with); back.at.p.z = s == Set::UsedLot || s == Set::Alley ? .27f : 0; back.on = back.mesh != nullptr; const bool car = Where() == Scene::Room || Where() == Scene::Yard; Show(show, car); objs[room[0]].on = Where() == Scene::Room; objs[room[1]].on = Where() == Scene::Room;
	const auto At = [](float x, float y, float yaw) { return Xf::At(V3(x, y, 0)) * Xf::Yaw(yaw); };
	const auto Keeper = [&](const char* top, const char* hex, const char* pants, const char* hair, const char* dye, int skin, int pose, float wide, const char* hat = "none", const char* hatHex = "#222222") { Look l; l.top = top; l.topHex = hex; l.pantsHex = pants; l.shoesHex = "#1a1a1e"; l.hair = hair; l.hairHex = dye; l.skin = skin; l.pose = pose; l.wide = wide; l.hat = hat; l.hatHex = hatHex; l.face = skin + pose; l.pants = std::string(top) == "suit" ? "slacks" : "jeans"; l.shoes = std::string(top) == "suit" ? "loafers" : "boots"; if (std::string(hair) == "tufts" || std::string(dye) == "#9a9a9a") l.age = .9f; return l; };
	switch (s) {
	case Set::Dealer: Stand(0, Keeper("suit", "#1f2d5a", "#1a2448", "pompadour", "#17110c", 1, 2, 1.18f), At(-4.6f, .22f, .12f)); break;
	case Set::Shop: Stand(0, Keeper("flannel", "#3a5f8a", "#2b3a55", "tufts", "#d8d8d8", 1, 1, 1.22f), At(-4.6f, .22f, .12f)); Stand(1, Keeper("tee", "#d9822a", "#30333c", "crop", "#241810", 3, 4, 1), At(3.9f, 1.1f, -1.9f)); Stand(2, Keeper("tee", "#55657a", "#30333c", "buzz", "#17110c", 4, 4, 1.1f, "cap", "#c8172c"), At(7.7f, 4.2f, Tau / 2)); break;
	case Set::UsedLot: Stand(0, Keeper("flannel", "#8a4a2a", "#4a4436", "crop", "#9a9a9a", 0, 2, 1.12f, "cowboy", "#7a5a34"), At(-4.6f, .22f, .12f)); break;
	case Set::Alley: Stand(0, Keeper("leather", "#17171c", "#121218", "buzz", "#101010", 3, 1, 1.15f, "shades"), At(-4.6f, .22f, .12f)); break;
	case Set::JobOffice: { Look desk = Keeper("suit", "#2a3a5a", "#1a2448", "bob", "#3a2414", 1, 2, .92f); desk.fem = true; desk.glad = true; desk.shoes = "loafers"; Stand(0, desk, At(-3.72f, .22f, .1f)); Look seeker = Keeper("hoodie", "#3f7a5a", "#2c3550", "crop", "#1a1210", 3, 0, 1); Stand(1, seeker, At(1.6f, 2.3f, -.5f)); Look other = Keeper("tee", "#c99a2e", "#35415e", "pony", "#5a3520", 0, 1, .92f); other.fem = true; Stand(2, other, At(2.7f, -1.9f, -.2f)); break; }
	case Set::Cartel: { Look boss = Keeper("leather", "#14110f", "#17171c", "bald", "#0c0a09", 1, 1, 1.38f); boss.mean = true; boss.sad = true; boss.age = .25f; boss.tall = 1.06f; Stand(0, boss, At(-4.7f, .22f, .06f)); for (int k = 0; k < 2; k++) { Look guard = Keeper(k ? "tank" : "tee", "#16161a", "#20242c", k ? "bald" : "buzz", "#0c0a09", k ? 3 : 2, 1, 1.25f); guard.sad = true; guard.mean = k == 0; Stand(1 + k, guard, At(-2.2f, k ? -1.1f : 1.75f, k ? -.25f : .25f)); } break; }
	case Set::Meet: { Look seller = Keeper("racing", "#ffd21f", "#1b1c22", "pompadour", "#2a1c12", 1, 5, 1.08f, "cap", "#c8172c"); const V3 hub(-4.0f, .35f, 0); Stand(0, seller, At(hub.x, hub.y, .25f));
		const float spot[4][2] = {{-4.55f, -.75f}, {-3.6f, 1.45f}, {-2.85f, -.35f}, {-3.0f, .75f}}; const char* const tops[4] = {"leather", "hoodie", "tee", "flannel"}; const char* const cols[4] = {"#23242b", "#2f6f86", "#c8323c", "#51588a"};
		for (int k = 0; k < 4; k++) { Look l = Keeper(tops[k], cols[k], k % 2 ? "#2c3550" : "#1b1c22", k == 1 ? "long" : k == 3 ? "afro" : "crop", "#1a1210", (k * 2 + 1) % 5, k == 0 ? 0 : k == 2 ? 2 : k == 3 ? 1 : 0, k == 1 ? .9f : 1.04f); l.fem = k == 1; const float yaw = std::atan2(hub.y - spot[k][1], hub.x - spot[k][0]) + Tau / 2; Stand(k + 1, l, At(spot[k][0], spot[k][1], yaw)); } break; }
	case Set::Bookie: { Look money = Keeper("suit", "#3a1f2a", "#20161c", "bald", "#4a3a30", 1, 6, 1.24f); money.glad = true; money.age = .45f; Stand(0, money, At(-4.25f, .22f, .08f)); Look muscle = Keeper("tee", "#16161a", "#20242c", "buzz", "#0c0a09", 3, 1, 1.3f); Stand(1, muscle, At(-1.6f, -1.6f, -.25f)); break; }
	case Set::Under: { const char* const tops[4] = {"hoodie", "leather", "tank", "hoodie"}; const char* const cols[4] = {"#1f2028", "#2a1a3a", "#c8323c", "#2f6f46"}; const float spot[4][3] = {{-4.3f, .2f, .15f}, {-2.6f, -1.6f, -.5f}, {-3.0f, 1.5f, .55f}, {-.4f, -2.8f, -.9f}};
		for (int k = 0; k < 4; k++) { Look l = Keeper(tops[k], cols[k], k % 2 ? "#2c3550" : "#1b1c22", k == 2 ? "pony" : k == 1 ? "buzz" : "crop", "#140f0c", (k * 3 + 1) % 5, k == 0 ? 1 : k == 2 ? 2 : 0, k == 2 ? .9f : 1.08f, k == 3 ? "cap" : "none", "#101115"); l.fem = k == 2; l.sad = k < 2; Stand(k, l, At(spot[k][0], spot[k][1], spot[k][2])); } break; }
	case Set::Gala: { Look patron = Keeper("suit", "#20202a", "#1a1a22", "sidepart", "#b9b4aa", 1, 5, 1.02f); patron.glad = true; patron.age = .5f; Stand(0, patron, At(-3.9f, .35f, .12f)); Look star = Keeper("racing", "#14141a", "#14141a", "long", "#d9b36a", 0, 1, .93f); star.fem = true; Stand(1, star, At(-2.4f, -1.75f, -.35f)); Look pilot = Keeper("racing", "#c9a227", "#1b1c22", "undercut", "#14100e", 3, 2, 1.06f); Stand(2, pilot, At(-2.2f, 1.95f, .45f)); break; }
	case Set::Arena: { Look host = Keeper("suit", "#17171c", "#14141a", "pompadour", "#1a1210", 2, 5, 1.04f); host.glad = true; Stand(0, host, At(-3.9f, .5f, .2f)); Look rivalA = Keeper("racing", "#c8172c", "#1b1c22", "crop", "#2a1c12", 1, 1, 1.08f); Stand(1, rivalA, At(-2.6f, -2.0f, -.45f)); Look rivalB = Keeper("racing", "#2f7bff", "#1b1c22", "pony", "#5a3520", 3, 1, .93f); rivalB.fem = true; Stand(2, rivalB, At(-2.6f, 2.1f, .5f)); break; }
	case Set::Wardrobe: { Look l = LookOf(p); if (draft) l.pose = 0; eyeZ = EyeHeight(l); Stand(0, l, At(0, 0, viewYaw)); break; }
	case Set::Hospital: { Look nurse = Keeper("tee", "#4fb8b0", "#4fb8b0", "pony", "#3a2414", 1, 2, .9f); nurse.fem = true; nurse.glad = true; nurse.shoesHex = "#f0f0f0"; Stand(0, nurse, At(-3.72f, .22f, .1f)); Look doctor = Keeper("suit", "#f2f4f6", "#3a4a5a", "crop", "#8a8a8a", 3, 0, 1); doctor.age = .35f; Stand(1, doctor, At(-2.2f, -.85f, -.25f)); Look patient = Keeper("tee", "#9fd4e4", "#9fd4e4", "buzz", "#1a1210", 2, 1, 1.15f); Stand(2, patient, At(1.4f, 2.0f, -.5f)); break; }
	case Set::Jail: { Stand(0, LookOf(p), At(1.1f, -2.2f, 0)); Stand(1, Keeper("racing", "#23407a", "#1a2444", "crop", "#2a1c12", 2, 1, 1.1f, "cap", "#1a2444"), At(-1.7f, -.35f, .1f)); break; }
	case Set::Mood: { Look l = LookOf(p); l.pose = p.mood >= 75 ? 2 : p.mood >= 30 ? 1 : 0; Stand(0, l, At(-2.4f, .8f, .35f)); objs[rain].on = p.mood < 30; break; }
	case Set::Home: { Stand(0, LookOf(p), At(-.4f, .25f, .1f)); int n = 1; const Love* wife = career.Spouse(); if (!wife && !p.loves.empty()) wife = &p.loves[0]; if (wife && !p.home.empty()) if (const GirlDef* g = Find(Girls, wife->who)) Stand(n++, LookOf(*g, wife->mood), At(-.3f, -.5f, -.1f)); for (size_t k = 0; k < p.kids.size() && n < 5; k++) { Look l; l.skin = p.skin; l.topHex = k % 2 ? "#ffd21f" : "#ff6b5e"; l.fem = k % 2 == 1; l.hair = l.fem ? "pony" : "crop"; l.age = -1; Stand(n++, l, At(-.9f, -.95f - .6f * static_cast<float>(k), 0), std::min(1.05f, .58f + .012f * static_cast<float>(p.day - p.kids[k].born))); } break; }
	case Set::Date: { const GirlDef* g = Find(Girls, with); if (!g) g = &Girls[p.fem ? 4 : 0]; const Love* l = career.With(g->id); Look her = LookOf(*g, l ? l->mood : 60); if (l && l->mood > 70) her.pose = 2; Stand(0, her, At(0, -.45f, 0)); Stand(1, LookOf(p), At(.15f, .55f, .15f)); break; }
	default: break; }
}
bool Director::Project(const V3& at, float aspect, float& sx, float& sy) const {
	const V3 f = Unit(cam.aim - cam.pos), r = Unit(Cross(V3(0, 0, 1), f)), u = Cross(f, r), d = at - cam.pos; const float z = Dot(d, f), t = std::tan(cam.fov * Tau / 720); if (z <= .1f) return false;
	sx = .5f + Dot(d, r) / z / t * .5f; sy = .5f - Dot(d, u) / z / t * aspect * .5f; return true;
}
void Director::Venue_(int v, int dist) {
	v = v < 0 || v > ShowVenue ? 0 : v; dist = dist < 0 || dist > 2 ? 0 : dist; const float end = static_cast<float>(Distances[dist].metres); if (!strips[v][dist]) strips[v][dist] = MakeStrip(v, end); objs[world[0]].mesh = strips[v][dist];
	for (Dancer& q : crowd) if (q.home.x > stripEnd - 60) q.home.x += end - stripEnd; // the finish-line stands move with the line
	stripEnd = end;
}
void Director::StartRace(const Wager& w) {
	if (Out() || Broken(career.Car())) return;
	race.emplace(&career.Car(), w.t, w.i, career.MySpec(career.Car()), w); Venue_(w.venue, w.dist); race->parts = career.S.dents; race->tough = career.Level_().wreck; race->burn = career.S.burnout ? RaceSim::BurnTime : 0; race->AskToStage(); intro = IntroTime; introCar = 0; beat = 0; done = podiumUp = false; gasHeld = false; snap = true; wheel = Controls(); hands = steerNow = 0; calls.clear(); wantSave = true; const int tier = w.t, index = w.i;
	CarState r; r.id = race->rivalCar; r.paint = Paints[static_cast<size_t>((tier * 3 + index + 4) % 8)]; r.stripe = r.wing = index == LadderRaces - 1 ? 2 : 0; if (r.paint == career.Car().paint) r.paint = Paints[static_cast<size_t>((tier * 3 + index + 5) % 8)];
	Fit(cars[0], career.Car()); Fit(cars[1], r); Go(Scene::Strip); Show(cars[0], true); Show(cars[1], true); Update(0);
}
// the driver who won, trophy in the air, next to the car
void Director::Winner(const Xf& at, bool you) { Look l; if (you) l = LookOf(career.S.life); else { l.top = "racing"; l.topHex = "#c8172c"; l.pantsHex = "#1d1f28"; l.hat = "shades"; l.hair = "crop"; l.face = 2; } l.pose = 3; l.sad = false; Stand(0, l, at); }
void Director::Forfeit() {
	if (street && !done) { result = career.FinishCircuit(*street, true); wantSave = true; Menu(); return; }
	if (!race || done) return;
	career.Forfeit(*race); wantSave = true; Menu();
}

/* ---- driving around town ---- */
// far off in town, leave out what is too small or too far to be missed
void Director::Thin() {
	const World& w = TheWorld(); const V3 eye = cam.pos; for (size_t i = 0; i < w.detailAt.size(); i++) { const Rect& r = w.detailAt[i]; const float x = std::max(0.f, std::max(r.x0 - eye.x, eye.x - r.x1)), y = std::max(0.f, std::max(r.y0 - eye.y, eye.y - r.y1)); Obj& o = objs[static_cast<size_t>(detail) + i]; static const float see[4] = {90, 150, 250, 1e5f}; const float reach = see[career.S.gfx.reach] + (o.on ? 15.f : 0.f); o.on = x * x + y * y < reach * reach; }
	if (!roam) return; const auto Far = [&](int from, int n, float reach) { for (int i = from; i < from + n; i++) if (objs[i].on) { V3 d = objs[i].at.p - eye; if (Dot(d, d) > reach * reach) objs[i].on = false; } }; static const float cars_[4] = {170, 260, 400, 1e5f}, folk_[4] = {70, 120, 200, 1e5f}; const size_t l = static_cast<size_t>(career.S.gfx.reach); Far(traffic, Roam::Traffic, cars_[l]); Far(people_, WalkLooks * WalkSteps, folk_[l]); Far(swimmers, SwimLooks * DanceSteps, folk_[l] * 1.4f);
}
void Director::NearLamps(const V3& at) { // the pool of lights goes to the closest posts
	const World& w = TheWorld(); std::vector<std::pair<float, size_t>> d; for (size_t i = 0; i < w.posts.size(); i++) { const V3 q = w.posts[i].p - at; d.push_back({Dot(q, q), i}); } std::sort(d.begin(), d.end()); size_t n = 0; for (LampDef& l : lamps) if (l.scene == Scene::World && l.car < 0) { l.on = n < d.size(); if (l.on) { const Xf& s = w.posts[d[n].second]; l.pos = s.p + s.x * 2.1f + V3(0, 0, 6.6f); l.dir = Unit(s.x * .35f + V3(0, 0, -1)); } n++; }
}
void Director::StartRoam(const std::string& target) {
	if (Out()) return; const CarState& c = career.Car(); if (career.S.life.drinks) { career.notice = "You have been drinking. No driving until you have slept."; return; } if (Broken(c) || (career.S.dents && LostWheels(LostParts(c.body)))) { career.notice = Broken(c) ? "Your car is broken down. Repair it first." : "Your car is missing a wheel. Repair it first."; return; }
	roam.emplace(career.MySpec(c), career.S.life.place, rng()); roam->target = target; roam->stripBest = static_cast<float>(career.S.stripBest); roam->ovalBest = static_cast<float>(career.S.ovalBest); roam->dent = c.body; roam->lost = career.S.dents ? LostParts(c.body) : 0; roam->parts = career.S.dents; roam->tough = static_cast<float>(career.Level_().wreck); ended = 0; view = view == 2 ? 0 : view; snap = true; wheel = Controls(); hands = steerNow = 0; calls.clear(); held = 0; Fit(cars[0], c); Go(Scene::World); Show(cars[0], true);
	if (landed != career.S.life.day) { landed = career.S.life.day; const Stop* q = TheWorld().At(target.empty() ? career.S.life.place : target); roam->Land(q && q->park.y > 0 ? 1 : 0); sounds.push_back(Sound::Horn); } // the first drive of each day comes over from the mainland, to the dock nearest where you are going
	Update(0);
}
bool Director::Park() { if (!roam || roam->wrecked > 0 || roam->jailed) return false; const Stop* s = roam->Near(); if (!s) return false; if (roam->wanted) { calls.push_back("LOSE THE POLICE FIRST"); return false; } career.S.life.place = s->id; Ended(); wantSave = true; Menu(); return true; }
// what the drive did to the car, and to you if the police caught you
void Director::Ended() {
	Roam& R = *roam; CarState& c = career.Car(); c.body = R.dent; const double hurt = 100 - static_cast<double>(R.hp); c.dEngine = std::min(100.0, c.dEngine + hurt * .4); c.dTrans = std::min(100.0, c.dTrans + hurt * .2); c.dTires = std::min(100.0, c.dTires + hurt * .25); c.meters += static_cast<double>(std::abs(R.rolled)); const int cls = ClassOf(c);
	if (R.wrecked > 0) { c.dEngine = 100; career.notice = "You wrecked the " + Cars[static_cast<size_t>(c.id)].n + ". Walt towed it home. Repair it before you drive again." + career.Feel(-10, "wrecked the car in town"); career.S.life.hp = std::max(5.0, career.S.life.hp - 12 * career.Level_().hurt); career.S.life.place = "home"; }
	if (R.jailed) { career.notice = "The police boxed you in."; career.notice += R.wanted > 2 || R.wrecks > 2 ? career.Arrest(std::min(6, R.wanted), "arrested after a chase") : career.Fine(200 * R.wanted * (cls + 1)); career.S.life.place = "police"; }
	else if (R.wanted && R.wrecked <= 0) career.notice = "You ditched the police on foot." + (career.Luck() < .5 ? career.Fine(150 * R.wanted * (cls + 1)) : std::string(" Nobody saw your plates."));
}
V3 Director::TownTag(size_t place, float wide, float tall, float boxW, float boxH) const {
	const V3 now(wide, tall, boxW * 1000 + boxH), a = now - tagsFor, b = cam.pos - tagsFrom; if (tags.size() != Places.size() || Dot(a, a) + Dot(b, b) > 1e-4f) {
		tagsFor = now; tagsFrom = cam.pos; tags.clear(); for (const PlaceDef& p : Places) { float x = 0, y = 0; if (!Project(TownSpot(p) + V3(RoomX, 0, 2.4f), wide / tall, x, y)) x = y = 0; tags.push_back(V3(x * wide - boxW / 2, y * tall - boxH - 12, 0)); }
		for (int go = 0; go < 200; go++) { bool touching = false; for (size_t i = 0; i < tags.size(); i++) for (size_t k = i + 1; k < tags.size(); k++) { const V3 d = tags[k] - tags[i]; const float x = boxW + 5 - std::abs(d.x), y = boxH + 5 - std::abs(d.y); if (x <= 0 || y <= 0) continue; touching = true; V3 shove; if (y < x) shove.y = (d.y < 0 ? -.5f : .5f) * (y + .5f); else shove.x = (d.x < 0 ? -.5f : .5f) * (x + .5f); tags[k] = tags[k] + shove; tags[i] = tags[i] - shove; } if (!touching) break; } }
	return tags[std::min(place, tags.size() - 1)];
}
// each pop you hear throws a tongue of flame and a little smoke out of one pipe
void Director::Backfire(int bangs) {
	const Rig& r = Out() ? cars[0] : show; if (!objs[r.first].on || bangs <= 0 || photo.on) return; const Xf body = objs[r.first].at;
	for (int i = 0; i < std::min(2, bangs); i++) { const size_t d = Rand(0, 1) < .5f && !r.model.bike ? 0 : 1; lit[d] = Rand(.07f, .12f); objs[static_cast<size_t>(bursts) + d].scale = Rand(.65f, 1.35f); const V3 at = body.p + body.Turn(V3(r.model.pipe.x - .12f, (d ? 1.f : -1.f) * r.model.pipe.y, r.model.pipe.z)); if (Rand(0, 1) < .6f) Puff(at - body.x * .25f, Rand(.12f, .24f), true); }
}
// the parachute: thrown out by hand on the road, by itself past the finish line in a race
void Director::PullChute() {
	if (career.Car().chute <= 0) { if (Out()) calls.push_back("NO PARACHUTE FITTED"); return; } if (chuteOut > 0) { chuteOut = 0; if (roam) roam->chute = 0; return; }
	if (race && !street && intro <= 0) { if (race->me.done > 0) chuteOut = .001f; else calls.push_back("CROSS THE LINE FIRST"); return; }
	if (!roam || roam->wrecked > 0) return; if (roam->v < 16) { calls.push_back("TOO SLOW FOR THE PARACHUTE"); return; } chuteOut = .001f; roam->chute = static_cast<float>(career.Car().chute); sounds.push_back(Sound::Shift);
}
void Director::Canopy(float dt) {
	const int n = career.Car().chute; if (race && !street && !podiumUp && n > 0 && race->me.done > 0 && race->dnf.empty() && chuteOut <= 0) { chuteOut = .001f; sounds.push_back(Sound::Shift); } if ((roam && roam->chute <= 0) || !Out() || podiumUp) chuteOut = 0; if (chuteOut > 0) chuteOut = std::min(1.f, chuteOut + dt * 2.6f);
	const Rig& r = cars[0]; const Xf body = objs[r.first].at; for (int i = 0; i < 2; i++) { Obj& o = objs[static_cast<size_t>(chuteAt + i)]; o.on = chuteOut > 0 && i < n; if (!o.on) continue; const float side = n > 1 ? (i ? 1.f : -1.f) : 0, open = chuteOut * chuteOut * (3 - 2 * chuteOut), pop = open + .12f * std::sin(open * Tau / 2); o.scale = std::max(.05f, pop) * (n > 1 ? .82f : 1); o.at = body * Xf::At(V3(r.model.pipe.x - .3f, side * .22f, r.model.pipe.z + .32f)) * Xf::Yaw(side * .13f + .035f * std::sin(time * 3.1f + side)) * Xf::Pitch(-.05f + .025f * std::sin(time * 4.3f + side * 2)) * Xf::Roll(.1f * std::sin(time * 2.2f + side)); }
}
void Director::Burst(float dt) {
	const Rig& r = Out() ? cars[0] : show; const Xf body = objs[r.first].at; for (size_t d = 0; d < 2; d++) { lit[d] = std::max(0.f, lit[d] - dt); Obj& o = objs[static_cast<size_t>(bursts) + d]; o.on = lit[d] > 0 && objs[r.first].on; if (o.on) o.at = body * Xf::At(V3(r.model.pipe.x, (d ? 1.f : -1.f) * r.model.pipe.y, r.model.pipe.z)) * Xf::Roll(time * 90) * Xf::Pitch(.05f * std::sin(time * 130)); }
	if (!Out() && !podiumUp) Bits(dt);
}
std::string Director::Offer() const {
	if (!roam || roam->wrecked > 0 || roam->jailed) return ""; if (roam->Sailing()) return "Skip the crossing"; if (roam->Aboard()) return "Sail to the " + TheWorld().docks[static_cast<size_t>(1 - roam->Berth())].name;
	const Stop* s = roam->Near(); const PlaceDef* p = s ? Find(Places, s->id) : nullptr; return p ? std::string("Go in: ") + p->n : "";
}
bool Director::Ferry() {
	if (!roam || roam->wrecked > 0 || roam->jailed) return false; if (roam->Sailing()) { roam->Skip(); snap = true; return true; } if (!roam->Aboard()) return false;
	if (roam->wanted) calls.push_back("LOSE THE POLICE FIRST"); else { roam->Board(1 - roam->Berth()); sounds.push_back(Sound::Horn); } return true;
}
// the sea, the ferries, sails and gulls
void Director::Harbour(const Roam* r) {
	const World& w = TheWorld(); const size_t k = static_cast<size_t>(harbour); for (size_t i = 0; i < 2; i++) objs[k + i].on = true; { const float swell = .0022f * std::sin(time * .7f); objs[k + 1].scale = 1 + swell; objs[k + 1].at = Xf::At(V3(-IslandX * swell, 0, 0)); }
	for (size_t i = 0; i < 2; i++) { const Dock& d = w.docks[i]; const float off = r ? r->atSea[i] : 0, moving = std::min(1.f, off / 12); Xf at = Xf::At(d.Berth() + V3(0, d.out * off, .05f * moving * std::sin(time * 1.3f))) * Xf::Yaw(d.out * Tau / 4); at = at * Xf::Pitch(.006f * moving * std::sin(time * 1.1f)); objs[k + 2 + i].at = at; objs[k + 2 + i].on = true; objs[k + 4 + i].at = at * Xf::At(V3(-FerryHalf, 0, 0)) * Xf::Pitch(-1.2f * std::min(1.f, off / 7)); objs[k + 4 + i].on = true; const bool leaving = r && r->sailed < 7; Obj& wake = objs[k + 6 + i]; wake.on = r && r->Sailing() && off > 6; wake.at = Xf::At(V3(at.p.x, at.p.y, 0)) * Xf::Yaw(d.out * Tau / 4) * Xf::At(V3(leaving ? -FerryHalf : FerryHalf, 0, 0)) * Xf::Yaw(leaving ? 0 : Tau / 2); }
	for (int i = 0; i < Boats; i++) { const float n = static_cast<float>(i), a = n * Tau / Boats + .5f + time * (i % 2 ? .0052f : -.0045f), far_ = ShoreAt(a) + 95 + 28 * n; const V3 p(IslandX + std::cos(a) * far_, IslandY + std::sin(a) * far_, -1.1f + .12f * std::sin(time + n)); Obj& o = objs[k + 8 + static_cast<size_t>(i)]; o.on = true; o.at = Xf::At(p) * Xf::Yaw(a + (i % 2 ? Tau / 4 : -Tau / 4)) * Xf::Roll(.12f + .05f * std::sin(time * .9f + n)) * Xf::Pitch(.03f * std::sin(time * 1.2f + n)); }
	for (int i = 0; i < Gulls; i++) { const float n = static_cast<float>(i), a = time * (.32f + .02f * static_cast<float>(i % 5)) + n * 2.4f, wide = 13 + 2.2f * static_cast<float>(i % 6); const Dock& d = w.docks[static_cast<size_t>(i % 2)]; Obj& o = objs[k + 8 + Boats + static_cast<size_t>(i)]; o.on = true; const int step = static_cast<int>(time * 9 + n * 1.7f) % 12; o.mesh = gull[step < 8 ? 1 : step == 8 || step == 10 ? 0 : 2]; o.at = Xf::At(V3(d.x + std::cos(a) * wide, d.end - d.out * 8 + std::sin(a) * wide * 1.3f, 9 + 1.1f * static_cast<float>(i % 5) + std::sin(time * .8f + n))) * Xf::Yaw(a + Tau / 4) * Xf::Roll(.35f); o.scale = 1.3f; }
}
void Director::LeaveRoam() { if (roam) { Ended(); wantSave = true; Menu(); } }
void Director::RoamUpdate(float dt) {
	Roam& R = *roam; TurnWheel(dt, R.v / 45); Controls in = wheel; in.steer = steerNow; const bool boosting = R.nosOn; if (dt > 0) R.Tick(dt, in); if (R.nosOn && !boosting) sounds.push_back(Sound::Nitro); if (R.bump > 3 && held <= 0) { sounds.push_back(R.bump > 9 ? Sound::Crash : Sound::Bad); held = .3f; } for (const Roam::Knock& q : R.knocks) { const V3 d = q.at - R.pos; if (Dot(d, d) > 8100) continue; const V3 spot = q.you ? R.pos + d * .5f : q.at; Spark(spot + V3(0, 0, .5f), std::min(40, 5 + static_cast<int>(q.hard * 1.6f))); if (q.hard > 2 || q.wreck) Shatter(spot + V3(0, 0, .5f), q.you ? Xf::Yaw(R.yaw).x * (R.v * .35f) : V3(), q.you ? career.Car().paint : "#8a8f9a", q.wreck ? 26 : std::min(16, 2 + static_cast<int>(q.hard))); if (q.wreck) for (int i = 0; i < 6; i++) Puff(q.at + V3(0, 0, .7f), Rand(1.3f, 2.2f)); if (!q.you && q.hard > 5) sounds.push_back(Sound::Crash); } for (const std::string& q : R.news) { calls.push_back(q); if (q == "WRECKED" || q == "BUSTED") sounds.push_back(Sound::Lose); } R.news.clear(); Damage(cars[0], R.dent); if (TearOff(cars[0], R.lost, true)) calls.push_back(LostWheels(R.lost) ? "YOU LOST A WHEEL" : "PARTS RIPPED OFF"); held -= dt;
	const float a = in.gas ? .7f : in.brake ? -.7f : 0; Drive d; d.distance = R.rolled; d.steer = R.steer * .36f; d.nitro = R.nosOn; d.gear = R.Gear(); d.down = R.wrecked > 0; d.push = std::abs(R.v) < .3f ? 0 : a; lean[0] += (-R.steer * std::min(1.f, std::abs(R.v) / 18) * .05f - lean[0]) * std::min(1.f, 8 * dt); d.lean = lean[0]; Pose(cars[0], CarAt(0), d, dt); objs[cars[0].first + Head].on = true;
	for (size_t i = 0; i < R.cars.size(); i++) { const Mover& m = R.cars[i]; Obj& o = objs[static_cast<size_t>(traffic) + i]; const int kind = TrafficKind(static_cast<int>(i)); o.on = true; o.mesh = MakeTraffic(kind, m.hp <= 0); o.at = m.ringer || m.p.z > 0 ? OnGround(m.p, m.yaw) : Xf::At(m.p) * Xf::Yaw(m.yaw); const V3 off = m.p - R.pos; if (Dot(off, off) < 8100 && m.hp < 60) Smolder(m.p + Xf::Yaw(m.yaw).x * 1.5f + V3(0, 0, .8f), m.hp, m.hp <= 0 && m.dead < 9, dt); if (m.cop) { const size_t k = (i - static_cast<size_t>(Roam::Civil)) * 2; const V3 roof = RoofOf(kind); const bool flash = m.chasing && m.hp > 0; for (size_t side = 0; side < 2; side++) { Obj& l = objs[static_cast<size_t>(lights) + k + side]; l.on = flash && std::fmod(time * 3.4f + static_cast<float>(side) * .5f + static_cast<float>(i) * .2f, 1.f) < .5f; l.at = o.at * Xf::At(V3(roof.x, side ? .32f : -.32f, roof.z + .09f)); } } }
	const int much = career.S.gfx.crowd, pace = static_cast<int>(time * 11); for (int i = 0; i < WalkLooks * WalkSteps; i++) objs[people_ + i].on = false; for (size_t i = 0; i < R.walkers.size(); i++) { if (much == 0 || (much == 1 && i % 2)) continue; const Walker& w = R.walkers[i]; const int look = static_cast<int>(i) % WalkLooks, step = (static_cast<int>(i) / WalkLooks * (WalkSteps / 3) + pace) % WalkSteps; Obj& o = objs[people_ + look * WalkSteps + step]; o.on = true; o.at = Xf::At(w.p) * Xf::Yaw(w.yaw + Tau / 2); o.hop = true; o.from = o.at; if (dt > 0) o.from.p = o.from.p - V3(w.along ? 0 : w.v * static_cast<float>(w.way) * dt, w.along ? w.v * static_cast<float>(w.way) * dt : 0, 0); }
	if ((R.wrecked > 0 || R.jailed) && dt > 0 && (ended += dt) > 3.2f) { LeaveRoam(); return; }
	const Stop* goal = TheWorld().At(R.target); objs[beacon].on = goal != nullptr; if (goal) { objs[beacon].at = Xf::At(goal->park); const V3 q = goal->park - R.pos; if (Dot(q, q) < 100) R.target.clear(); }
	NearLamps(R.pos + Xf::Yaw(R.yaw).x * 14); { const Roam::Pass& q = R.strip; for (int i = 0; i < 3; i++) objs[treeAt + i].on = q.stage == 1 && q.t > .7f + .5f * static_cast<float>(i); objs[treeAt + 3].on = (q.stage == 2 || (q.stage == 3 && q.t < 2.5f)) && !q.red; objs[treeAt + 4].on = q.red && q.stage == 3; if (R.stripBest > 0 && (career.S.stripBest <= 0 || R.stripBest < career.S.stripBest)) { career.S.stripBest = R.stripBest; wantSave = true; } if (R.ovalBest > 0 && (career.S.ovalBest <= 0 || R.ovalBest < career.S.ovalBest)) { career.S.ovalBest = R.ovalBest; wantSave = true; } } Harbour(&R); Swim(); { Obj& liner = objs[static_cast<size_t>(harbour + HarbourParts - 1)]; liner.on = true; liner.at = Flight(time); } Skid(dt); Bits(dt); Smolder(R.pos + CarAt(0).Turn(cars[0].model.hood), R.hp, R.wrecked > 0, dt); cam.roll = 0;
	if (R.Sailing()) { const bool leaving = R.sailed < 7; const size_t side = static_cast<size_t>(leaving ? R.sailFrom : R.sailTo); const Dock& dock = TheWorld().docks[side]; const V3 sea(0, dock.out, 0), boat = dock.Berth() + sea * R.atSea[side]; const float t = leaving ? R.sailed / 7 : (R.sailed - 7) / 9; if (leaving) { cam.pos = dock.Berth() + V3(dock.out * 34, 0, 9 + 5 * t) - sea * 16; cam.aim = boat + V3(0, 0, 4); } else { cam.pos = boat + sea * (66 - 14 * t) + V3(dock.out * (30 - 10 * t), 0, 21 - 5 * t); cam.aim = boat - sea * 34 + V3(0, 0, 3); } cam.fov = 68; snap = true; return; }
	const float fast = std::min(1.f, std::abs(R.v) / 40), k = snap ? 1 : std::min(1.f, 4.2f * dt); const float back = R.v < -1 ? Tau / 2 : 0; if (snap) camYaw = R.yaw; camYaw += static_cast<float>(TurnTo(R.yaw + (view == 0 ? back : 0) - camYaw)) * k;
	if (view == 1) { Seat(cars[0], CarAt(0).y * (R.steer * .8f)); cam.fov += (82 + (R.nosOn ? 8 : 0) - cam.fov) * (snap ? 1 : k); snap = false; return; } if (view == 2) { snap = false; cam.pos = R.pos + V3(-.8f, 0, 52); cam.aim = R.pos; cam.fov = 78; return; }
	const Xf look = Xf::Yaw(camYaw); V3 p = R.pos - look.x * (6.6f + fast * 1.3f) + V3(0, 0, 2.6f); for (const Rect& r : TheWorld().solid) if (r.Has(p.x, p.y, .5f)) { p = R.pos - look.x * 3.4f + V3(0, 0, 3.1f); break; } if (snap) push = 0; snap = false; cam.pos = p; cam.aim = R.pos + look.x * 6 + V3(0, 0, .1f); cam.fov += (76 + fast * 14 + (R.nosOn ? 7 : 0) - cam.fov) * (dt > 0 ? k : 1);
}

/* ---- photo mode ---- */
const char* const PhotoPlaces[9] = {"Showroom", "Drag strip", "Neon circuit", "Main street", "Park side", "Overlook", "Used lot", "Back alley", "Dealer"};
const char* const PhotoFilters[9] = {"None", "Warm", "Cool", "Vivid", "Faded", "Black and white", "Noir", "Old film", "Neon"};
const char* const PhotoPoses[4] = {"Relaxed", "Arms folded", "Waving", "Trophy"};
void Director::StartPhoto() { if (Out()) return; if (!photo.on) { photo.on = true; photo.light = career.DayPhase(); } SetPhoto(); }
void Director::EndPhoto() { if (!photo.on) return; photo.on = false; cam.roll = 0; dressed.clear(); Preview(career.Car()); }
void Director::SetPhoto() {
	const Scene s = Where(); const Set sets[9] = {Set::Showroom, Set::Showroom, Set::Showroom, Set::Showroom, Set::Showroom, Set::Mood, Set::UsedLot, Set::Alley, Set::Dealer}; LifeState calm = career.S.life; calm.mood = 60; photoAt = Xf::At(V3(RoomX, 0, 0));
	if (s == Scene::City) { const Track t(Circuits[0]); if (built != 0 || !objs[city].mesh) { built = 0; objs[city].mesh = MakeCity(t, Circuits[0].neon); } photoAt = TrackSpot(t, 26, 1.5f); const std::vector<Xf> posts = CityLamps(t); size_t n = 0; for (LampDef& l : lamps) if (l.scene == Scene::City && l.car < 0) { l.on = n < posts.size(); if (l.on) { l.pos = posts[n].p + posts[n].x * 2.1f + V3(0, 0, 6.8f); l.dir = Unit(posts[n].x * .45f + V3(0, 0, -1)); } n++; } }
	if (s == Scene::Strip) photoAt = Xf::At(V3(26, Lane * .2f, 0)); if (s == Scene::World) { const Stop* q = TheWorld().At(photo.place == 3 ? "neon" : "park"); photoAt = Xf::At(q->park) * Xf::Yaw(q->yaw); NearLamps(photoAt.p); }
	Go(s); if (s == Scene::Room || s == Scene::Yard) { const Set now = sets[photo.place]; Obj& back = objs[backdrop]; back.mesh = now == Set::Showroom ? nullptr : MakeSet(now, calm, "original"); back.at.p.z = now == Set::UsedLot || now == Set::Alley ? .27f : 0; back.on = back.mesh != nullptr; objs[room[0]].on = objs[room[1]].on = s == Scene::Room; }
	if (s == Scene::World) { Roam still(career.MySpec(career.Car()), "home", 5); for (int i = 0; i < 60; i++) still.Tick(.1f, Controls()); for (size_t i = 0; i < still.cars.size(); i++) { const V3 q = still.cars[i].p - photoAt.p; objs[static_cast<size_t>(traffic) + i].at = Xf::At(still.cars[i].p) * Xf::Yaw(still.cars[i].yaw); objs[static_cast<size_t>(traffic) + i].on = Dot(q, q) > 60; } for (size_t i = 0; i < still.walkers.size(); i++) { Obj& o = objs[static_cast<size_t>(people_) + i % WalkLooks * WalkSteps + i / WalkLooks * 4 + 1]; o.on = true; o.at = Xf::At(still.walkers[i].p) * Xf::Yaw(still.walkers[i].yaw + Tau / 2); } Harbour(nullptr); }
	Fit(show, career.Car()); Show(show, true); if (photo.hero) { Look l = LookOf(career.S.life); l.pose = photo.pose; l.sad = false; Dressed(0, l); objs[folk[0]].on = true; }
}
void Director::PhotoUpdate(float dt) {
	if (photo.spin) photo.turn = std::fmod(photo.turn + dt * 14, 360.f); const Xf at = photoAt * Xf::Yaw(photo.turn * Tau / 360); Drive d; d.steer = photo.wheels * .5f; Pose(show, at, d, dt); if (Where() == Scene::Room) objs[room[1]].at = Xf::At(V3(RoomX, 0, 0)) * Xf::Yaw(photo.turn * Tau / 360); if (Where() == Scene::Strip) Dance(); Bits(dt);
	const float a = photo.yaw * Tau / 360, e = photo.pitch * Tau / 360; const V3 aim = photoAt.p + photoAt.Turn(V3(photo.x, photo.y, 0)) + V3(0, 0, photo.z), out = photoAt.Turn(V3(std::cos(a) * std::cos(e), std::sin(a) * std::cos(e), std::sin(e))); V3 p = aim + out * photo.dist; p.z = std::max(.14f, p.z); cam.pos = p; cam.aim = aim; cam.fov = photo.fov; if (photo.side > 0) { V3 to = aim - p; const float far_ = std::sqrt(to.x * to.x + to.y * to.y), by = photo.side * std::tan(photo.fov * Tau / 720); const V3 right = Unit(V3(-to.y, to.x, 0)); cam.aim = aim - right * (far_ * by); } cam.roll = photo.roll;
	if (photo.hero) { const V3 side = at.Turn(V3(.2f, -1.75f, 0)); Xf h = Xf::At(at.p + side); const V3 to = cam.pos - h.p; objs[folk[0]].at = h * Xf::Yaw(std::atan2(to.y, to.x) + Tau / 2); objs[folk[0]].scale = 1; }
}

void Director::Puff(const V3& at, float size, int kind, const V3& along) {
	static const float often[4] = {.45f, .75f, 1, 1.5f}, lasts[4] = {.65f, .85f, 1, 1.35f}; const size_t level = static_cast<size_t>(career.S.gfx.smoke); float n = often[level]; // finer settings make more of it, and it hangs about for longer
	for (; n > 0; n -= 1) { if (n < 1 && Rand(0, 1) > n) return; Bit& b = puffs[nextPuff++ % puffs.size()]; Obj& o = objs[b.obj]; b.whole = b.life = lasts[level] * (kind == Soot ? Rand(1.5f, 2.6f) : kind == Dust ? Rand(1.2f, 2.2f) : Rand(1.3f, 2.4f)) * (.6f + .4f * std::min(1.f, size)); b.size = size * Rand(.85f, 1.2f); b.vel = along + V3(Rand(-1.6f, -.2f), Rand(-.6f, .6f), kind == Dust ? Rand(.2f, .7f) : Rand(.5f, 1.2f));
		o.at = Xf::At(at + V3(Rand(-.1f, .1f), Rand(-.1f, .1f), Rand(0, .08f)) * size); const float grey = Rand(.9f, 1.05f); o.cloud = {{0, (kind == Soot ? .55f : kind == Dust ? .42f : .55f) * std::min(1.f, .45f + .5f * size), Rand(0, 1), (kind == Soot ? .05f : kind == Dust ? .42f : .66f) * grey, (kind == Soot ? .048f : kind == Dust ? .33f : .68f) * grey, (kind == Soot ? .05f : kind == Dust ? .2f : .72f) * grey}}; }
}
// tires in town: smoke when they spin, lock or slide, dust when they leave the road
void Director::Skid(float dt) {
	const Roam& R = *roam; if (dt <= 0 || R.wrecked > 0 || R.Sailing()) return; const float pace = std::abs(R.v); const bool road = TheWorld().OnStreet(R.pos.x, R.pos.y); float rate = 0, size = .5f; int kind = White; bool front = false;
	if (!road) { if (pace > 5) { rate = 10 + pace * 1.1f; size = .55f + pace * .02f; kind = Dust; } } else if (wheel.gas && R.v > -.5f && R.v < 8.5f) { rate = 30 - R.v * 2; size = .75f; } else if (wheel.brake && R.v > 9) { rate = 16; front = true; } else if (std::abs(R.steer) > .7f && pace > 17) { rate = 9 + pace * .5f; size = .6f; }
	owed = std::min(6.f, owed + rate * dt); if (rate <= 0) owed = 0; const Xf at = CarAt(0); while (owed >= 1) { owed -= 1; const V3 a = cars[0].model.axle[front || (cars[0].front && !cars[0].rear) ? 1 : 0][Rand(0, 1) < .5f ? 0 : 1]; V3 p = at.p + at.Turn(V3(a.x - .3f, a.y + Rand(-.08f, .08f), .12f)); Puff(p, size * Rand(.8f, 1.2f), kind, at.x * (R.v * .12f)); }
}
void Director::Party(const V3& at) { for (Bit& b : confetti) { b.life = Rand(2.5f, 4); b.spin = Rand(-6, 6); b.vel = V3(Rand(-3, 3), Rand(-3, 3), Rand(5, 9)); objs[b.obj].at = Xf::At(at + V3(Rand(-2, 2), Rand(-2, 2), .5f)); } }
void Director::Animate(float dt) {
	const float clock = intro > 0 ? -9.f : static_cast<float>(race->clock);
	Dance(); Bits(dt);
	const bool go = clock > 0; const float up = Clamp01(go ? 1 - clock / .28f : .86f + .1f * std::sin(time * 4.2f)); const int step = static_cast<int>(up * static_cast<float>(FlagSteps - 1) + .5f); const Xf at = Xf::At(V3(9, 0, 0)); for (int i = 0; i < FlagSteps; i++) { objs[flagger + i].on = i == step; objs[flagger + i].at = at; }
	for (int i = 0; i < 2; i++) { objs[arms[i]].on = true; objs[arms[i]].at = at * flagHands[static_cast<size_t>(step * 2 + i)] * Xf::Roll((i ? -1.f : 1.f) * .12f * std::sin(time * 5)); }
	for (int i = 0; i < 4; i++) { const bool glows = i == 3 ? go : !go && clock > -2.4f + i * .8f; objs[bulbs[static_cast<size_t>(i * 2)]].on = !glows; objs[bulbs[static_cast<size_t>(i * 2 + 1)]].on = glows; }
}
// Everything that moves on the town map. It all follows from the clock, so there is nothing to keep track of.
void Director::TownLife() {
	const V3 o(RoomX, 0, 0); const float U = TownScale, V = TownScale * 1.35f, lane = .38f, walk = .93f;
	const auto X = [&](float y) { return (200 - y) * V; }; const auto Y = [&](float x) { return (x - 400) * U; };
	const float rows[3] = {X(110), X(235), X(315)}, cols[4] = {Y(150), Y(265), Y(540), Y(720)}, west = MapWest, east = MapEast, far_ = MapFar, near_ = MapNear;
	const auto Place = [&](int& at, int kind, int colour, const Xf& where, float scale = 1) { Obj& obj = objs[static_cast<size_t>(townLife + at++)]; MeshPtr& made = movers[kind][colour % 24]; if (!made) made = MakeTownMover(kind, colour % 24); obj.mesh = made; obj.at = where; obj.scale = scale; obj.on = true; };
	const auto Frac = [](float v) { return v - std::floor(v); };
	int n = 0;
	// once round road k (0-2 run left to right, 3-6 up and down): out on one side, about the palm at the end, and back on the other. s: share of the way; side: how far right of the middle; about: how wide it turns
	const auto Round_ = [&](int k, float s, float side, float about) {
		const V3 a = k < 3 ? V3(rows[k], west, 0) : V3(near_, cols[k - 3], 0), b = k < 3 ? V3(rows[k], east, 0) : V3(far_, cols[k - 3], 0), f = Unit(b - a), right(-f.y, f.x, 0); const float in = std::asin(std::min(.95f, side / about)), cut = about * std::cos(in), leg = std::sqrt(Dot(b - a, b - a)) - 2 * cut, arc = about * (Tau - 2 * in), all = 2 * (leg + arc); float d = Frac(s) * all; const bool home = d > all / 2; if (home) d -= all / 2; const V3 from = home ? b : a, to = home ? a : b, g = home ? f * -1 : f, r = home ? right * -1 : right;
		V3 p, h; if (d < leg) { p = from + g * (cut + d) + r * side; h = g; } else { const float u = in + (d - leg) / about; p = to - g * (std::cos(u) * about) + r * (std::sin(u) * about); h = g * std::sin(u) + r * std::cos(u); }
		return Xf::At(o + p) * Xf::Yaw(std::atan2(h.y, h.x)); };
	for (int i = 0; i < TownCars; i++) { // cars in the same lane share a speed, so they never drive through each other
		const int k = i % 7, nth = i / 7; const float s = static_cast<float>(nth) / 5 + static_cast<float>(k) * .137f, pace = .021f + .0025f * static_cast<float>(k * 3 % 7);
		const Xf where = Round_(k, s + time * pace, lane, MapRing);
		const int cop = i == 4 || i == 17 ? 1 + static_cast<int>(time * 4) % 2 : 0;
		Place(n, cop, i, where, 1.35f); }
	const bool quiet = career.S.gfx.crowd == 0;
	for (int i = 0; i < TownWalkers; i++) {
		if (quiet && i % 4) { n++; continue; }
		const int k = i % 7; const float s = Frac(static_cast<float>(i) * .618f) + (i % 2 ? -1.f : 1.f) * time * (.004f + .001f * static_cast<float>(i % 4));
		Xf where = Round_(k, s, walk, MapRing + .62f); if (i % 2) where = where * Xf::Yaw(Tau / 2);
		where.p.z = .05f * std::abs(std::sin(time * 7 + static_cast<float>(i)));
		Place(n, 3, i, where, 1.3f); }
	const V3 park = TownSpot(*Find(Places, "park"));
	for (int i = 0; i < TownBirds; i++) { const float a = time * .5f + static_cast<float>(i) * .12f, f = static_cast<float>(i); Place(n, 7, 0, Xf::At(o + V3(park.x * .4f + std::sin(a) * (8 + .3f * f), std::cos(a) * (13 + .4f * f), 4.5f + .3f * std::sin(time * 3 + f))) * Xf::Yaw(Tau * .75f - a) * Xf::Roll(.35f * std::sin(time * 9 + f * 2))); }
	const float drift = time * .09f;
	Place(n, 4, 0, Xf::At(o + V3(8 + std::sin(drift) * 9, std::cos(drift) * 20, 8)) * Xf::Yaw(Tau * .75f - drift));
	const float spin = -time * .28f; const V3 heli = o + V3(-4 + std::sin(spin) * 9, -6 + std::cos(spin) * 11, 6.5f);
	Place(n, 5, 0, Xf::At(heli) * Xf::Yaw(Tau / 4 - spin));
	Place(n, 6, 0, Xf::At(heli + V3(0, 0, .42f)) * Xf::Yaw(time * 17));
	Place(n, 8, 0, Xf::At(o + park + V3(.1f, 0, 0)), .85f + .15f * std::sin(time * 6));
	for (int i = 0; i < 2; i++) { // a ferry at each end: out to sea, back in, and a wait at the pier
		const float way = i ? 1.f : -1.f, t = Frac(time / 26 + static_cast<float>(i) * .5f); const auto Ease = [](float q) { return q * q * (3 - 2 * q); }; const float off = t < .3f ? 0 : t < .62f ? Ease((t - .3f) / .32f) : t < .68f ? 1 : 1 - Ease((t - .68f) / .32f); const bool leaving = t < .65f; const float lean_ = way * off * 7;
		Place(n, 10, 0, Xf::At(o + V3(rows[1] + lean_, way * (MapPier + 2.4f + off * 9), -.35f + .03f * std::sin(time * 2 + way))) * Xf::Yaw((leaving == (way > 0) ? 1.f : -1.f) * Tau / 4 - .35f * std::sin(Tau / 2 * off)), 1.15f); }
	for (int i = 0; i < 5; i++) { const float a = static_cast<float>(i) * 1.26f + .5f + time * .012f * (i % 2 ? 1.f : -1.f); const V3 s = MapShore(a); const float k = 1 + (3.2f + static_cast<float>(i % 3)) / std::sqrt(Dot(s, s)); Place(n, 11, i, Xf::At(o + V3(MapMid + s.x * k, s.y * k, -.4f)) * Xf::Yaw(a + (i % 2 ? Tau / 4 : -Tau / 4)) * Xf::Roll(.12f * std::sin(time + static_cast<float>(i))), 1.3f); }
	const PlaceDef* here = Find(Places, career.S.life.place);
	if (here) Place(n, 9, 0, Xf::At(o + TownSpot(*here) + V3(0, 0, 3.3f + .35f * std::sin(time * 3.5f))) * Xf::Yaw(time * 2));
}
void Director::Dance() {
	if (!street) Swim();
	const int beat_ = static_cast<int>(time * 9), much = career.S.gfx.crowd; const size_t each = static_cast<size_t>(DanceLooks * DanceSteps); for (int i = 0; i < DanceLooks * DanceSteps * 2; i++) objs[dancers + i].on = false;
	for (size_t k = 0; k < crowd.size(); k++) { if (much == 0 || (much == 1 && k % 4 > 1)) continue; const bool upper = k >= each; if (upper && (street || much < 2 || k % 2)) continue; const Dancer& d = crowd[k]; Obj& o = objs[dancers + (upper ? DanceLooks * DanceSteps : 0) + d.look * DanceSteps + (d.step + beat_) % DanceSteps]; o.on = true; o.at = (street ? d.street : Xf::At(d.home) * Xf::Yaw(d.home.y < 0 ? Tau / 4 : -Tau / 4)) * Xf::Yaw(Tau / 2); o.hop = true; o.from = o.at; // the same shape stands in for somebody else on the next beat, which must not look like it flew there
		 }
}
// people in swimwear dancing in ones, twos and threes down both sides of the strip: the race strip, or the island's own
void Director::Swim() {
	const bool town = Where() == Scene::World; const int many = SwimLooks * DanceSteps, beat_ = static_cast<int>(time * 9), much = career.S.gfx.crowd; for (int i = 0; i < many; i++) objs[swimmers + i].on = false; if (much == 0 || (town && (!roam || std::abs(roam->pos.x - DragX) > 170))) return;
	for (int i = 0; i < many; i++) { if (much == 1 && i % 2) continue; const int look = i % SwimLooks, step = i / SwimLooks, group = i / 3, one = i % 3; const auto Any = [&](int k, float q) { const float v = std::sin(static_cast<float>(k) * 12.9898f + q) * 43758.547f; return v - std::floor(v); }; const float from = town ? DragStart + 52 : 46, to = town ? DragTo - 22 : stripEnd - 44, along = from + (to - from) * (static_cast<float>(group) + .2f + .6f * Any(group, 1)) / static_cast<float>(many / 3) + (static_cast<float>(one) - 1) * 1.35f; const float side = Any(group, 2) < .62f ? 1.f : -1.f, off = (town ? (side > 0 ? 10.6f : 11.5f) : side > 0 ? 9.2f : 8.6f) + 1.2f * Any(i, 3) + (one == 1 ? .8f : 0);
		Obj& o = objs[swimmers + look * DanceSteps + (step + beat_) % DanceSteps]; o.on = true; o.at = (town ? Xf::At(V3(DragX + side * off, along, 0)) * Xf::Yaw(side > 0 ? 0 : Tau / 2) : Xf::At(V3(along, side * off, 0)) * Xf::Yaw(side > 0 ? Tau / 4 : -Tau / 4)) * Xf::Yaw((Any(i, 4) - .5f) * 1.3f); o.hop = true; o.from = o.at; }
}
void Director::Bits(float dt) {
	for (Bit& b : sparks) { Obj& o = objs[b.obj]; b.life -= dt; o.on = b.life > 0; if (!o.on) continue; b.vel = b.vel + V3(0, 0, -9 * dt); V3 p = o.at.p + b.vel * dt; if (p.z < .03f) { p.z = .03f; b.vel.z *= -.45f; b.vel.x *= .8f; b.vel.y *= .8f; } const float fast = std::sqrt(Dot(b.vel, b.vel)); Xf a; a.x = b.vel * (1 / std::max(.01f, fast)); a.y = Unit(Cross(V3(.01f, 0, 1), a.x)); a.z = Cross(a.x, a.y); a.p = p; o.at = a; o.scale = std::max(.04f, b.size * std::min(1.f, b.life * 3) * Clamp_(fast / 6, .25f, 1.5f)); }
	for (Bit& b : flames) { Obj& o = objs[b.obj]; b.life -= dt; o.on = b.life > 0; if (!o.on) continue; o.at.p = o.at.p + b.vel * dt; o.scale = std::max(.03f, b.size * std::sin(Clamp_(b.life / .5f, 0, 1) * Tau / 2 * .8f + .15f)); }
	for (Bit& b : shards) { Obj& o = objs[b.obj]; b.life -= dt; o.on = b.life > 0 && o.mesh; if (!o.on) continue; b.vel.z -= 9.8f * dt; V3 p = o.at.p + b.vel * dt; if (p.z < .02f) { p.z = .02f; if (b.vel.z < -1) b.vel.z *= -.35f; else b.vel.z = 0; b.vel.x *= 1 - std::min(1.f, 5 * dt); b.vel.y *= 1 - std::min(1.f, 5 * dt); b.spin *= 1 - std::min(1.f, 7 * dt); b.lean += (std::round(b.lean / (Tau / 2)) * Tau / 2 - b.lean) * std::min(1.f, 10 * dt); } else b.lean += b.spin * dt; b.turn += b.spin * .4f * dt; o.at = Xf::Yaw(b.turn) * Xf::Pitch(b.lean); o.at.p = p; o.scale = std::max(.05f, b.size * std::min(1.f, b.life)); }
	for (Bit& b : scrapes) { Obj& o = objs[b.obj]; b.life -= dt; o.on = b.life > 0; }
	for (Bit& b : puffs) { Obj& o = objs[b.obj]; b.life -= dt; o.on = b.life > 0; if (!o.on) continue; const float a = 1 - b.life / b.whole, slow = std::exp(-1.5f * dt); b.vel = V3(b.vel.x * slow - .25f * dt, b.vel.y * slow, b.vel.z * slow + .12f * dt); V3 p = o.at.p + b.vel * dt; o.scale = std::max(.05f, b.size * (.42f + 1.75f * std::pow(a, .6f))); p.z = std::max(p.z, o.scale * .32f); o.cloud[0] = std::max(0.f, std::min(1.f, a));
		V3 to = cam.pos - p; const float off = std::sqrt(Dot(to, to)); if (off < .01f) continue; o.at.x = to * (1 / off); V3 side = Cross(V3(0, 0, 1), o.at.x); const float flat = std::sqrt(Dot(side, side)); o.at.y = flat > .02f ? side * (1 / flat) : V3(0, 1, 0); o.at.z = Cross(o.at.x, o.at.y); o.at.p = p; } // always turned to face you
	for (Bit& b : confetti) { Obj& o = objs[b.obj]; b.life -= dt; o.on = b.life > 0 && o.at.p.z > .02f; if (!o.on) continue; b.vel = (b.vel + V3(0, 0, -3 * dt)) * (1 - .8f * dt); const V3 p = o.at.p + b.vel * dt; o.at = Xf::Yaw(b.life * b.spin) * Xf::Pitch(b.life * 7); o.at.p = p; }
}

void Director::Update(float dt) { Step(dt); Burst(dt); Canopy(dt); if (jolt > .004f) { jolt *= std::exp(-4.5f * dt); const V3 f = cam.aim - cam.pos; const float far_ = std::sqrt(Dot(f, f)) * .035f * jolt * Shake(); cam.aim = cam.aim + V3(std::sin(time * 71) * far_ * .5f, std::sin(time * 57 + 1) * far_, std::sin(time * 83 + 2) * far_); if (!photo.on) cam.roll = std::sin(time * 49) * 1.4f * jolt * Shake(); } Fidget(dt); pa.driver = career.S.name; pa.Follow(race ? &*race : nullptr, intro, done, dt); }
void Director::Step(float dt) {
	time += dt;
	if (street) { StreetUpdate(dt); return; }
	if (roam) { RoamUpdate(dt); if (roam) Thin(); return; }
	if (photo.on) { PhotoUpdate(dt); if (Where() == Scene::World) Thin(); return; }
	if (!race) { // the menu covers the left of the screen, so the car sits right of centre
		turn += dt * .22f; cam.roll = 0; Pose(show, set == Set::Mood ? Xf::At(V3(RoomX + .8f, -.55f, 0)) * Xf::Yaw(2.55f) : Xf::At(V3(RoomX, 0, 0)) * Xf::Yaw(turn), Drive(), dt); objs[room[1]].at = Xf::At(V3(RoomX, 0, 0)) * Xf::Yaw(turn);
		const V3 o(RoomX, 0, 0); const auto Shoot = [&](const V3& from, const V3& to, float fov) { cam.pos = o + from; cam.aim = o + to; cam.fov = fov; };
		switch (set) {
		case Set::Town: TownLife(); Shoot(V3(42, -86, 160), V3(42, -7, 0), 53); break; // seen from the short end, so the whole map stands in the space beside the menu
		case Set::Home: Shoot(V3(-7.6f, -4.f, 1.7f), V3(0, -4.f, 1.3f), 72); break;
		case Set::Mood: objs[rain].at = Xf::At(o + V3(0, 0, -std::fmod(time * 14, 3.f))); Shoot(V3(-10.5f, -2.9f, 1.55f), V3(0, -2.9f, 1.75f), 60); break;
		case Set::JobOffice: case Set::Cartel: case Set::Meet: case Set::Bookie: case Set::Under: case Set::Gala: Shoot(V3(-10.6f, -1.0f, 2.05f), V3(-3.6f, -1.0f, 1.0f), 42); break;
		case Set::Arena: Shoot(V3(-13.4f, -2.2f, 3.3f), V3(0, -2.2f, 1.75f), 54); break;
		case Set::Wardrobe: if (draft) objs[static_cast<size_t>(folk[0])].at = Xf::At(o) * Xf::Yaw(viewYaw);
			if (draft && faceCam) { Shoot(V3(-1.35f, -.225f, eyeZ + .02f), V3(0, -.225f, eyeZ - .035f), 43); break; }
			Shoot(V3(-7.4f, -1.25f, 1.45f), V3(0, -1.25f, 1.05f), 43); break;
		case Set::Date: Shoot(V3(-7.4f, -1.25f, 1.45f), V3(0, -1.25f, 1.05f), 43); break;
		case Set::Hospital: Shoot(V3(-11.6f, -2.5f, 2.6f), V3(0, -2.5f, 1.45f), 47); break;
		case Set::Jail: Shoot(V3(-10.5f, -4.75f, 2), V3(0, -4.75f, 1.6f), 52); break;
		default: Shoot(V3(-12.5f, -2.25f, 2.7f), V3(0, -2.25f, .55f), 43); }
		// with the menu folded away, whatever stood beside it moves to the middle
		opened += ((bare ? 1.f : 0.f) - opened) * std::min(1.f, dt * 5); if (!bare && opened < .001f) opened = 0; if (set == Set::Town) { const float by = opened * 43; cam.pos.x -= by; cam.aim.x -= by; } else { const float by = cam.aim.y * opened; cam.pos.y -= by; cam.aim.y -= by; }
		return;
	}
	const auto place = [&] { const bool wait = race->clock <= 0; const auto one = [&](const Runner& n, float steer) { Drive d; d.distance = static_cast<float>(n.x); d.wheelie = static_cast<float>(n.ang); d.steer = steer; d.nitro = n.nosOn; d.gear = n.g; d.hold = wait; d.push = wait || n.done > 0 ? 0 : n.cut > 0 ? -.4f : 1 - .5f * static_cast<float>(std::min(1.0, n.v / 80)); return d; }; Pose(cars[0], CarAt(0), [&] { Drive o = one(race->me, static_cast<float>(race->steer) * .2f); o.down = race->dead; return o; }(), dt); Pose(cars[1], CarAt(1), one(race->them, 0), dt); objs[cars[0].first + Head].on = true; };
	if (intro > 0) {
		intro -= dt; if (intro > 0) {
			place(); Animate(dt); introCar = intro > IntroTime / 2 ? 1 : 0; const float t = std::fmod(intro, IntroTime / 2) / (IntroTime / 2), side = introCar ? -1.f : 1.f; const V3 p = CarAt(introCar).p;
			cam.pos = p + V3(Ease(6.4f, 4.6f, t), side * Ease(2.1f, 3.3f, t), Ease(.55f, 1.2f, t)); cam.aim = p + V3(.3f, 0, .55f); cam.fov = 58; return; }
		intro = 0;
	}
	if (Burning()) { BurnUpdate(dt); return; }
	if (!done) {
		TurnWheel(dt, race->me.v / 80); race->steer = steerNow; const bool dead = race->dead; race->Tick(dt, gasHeld);
		const V3 me = CarAt(0).p; while (!race->hits.empty()) { const double a = race->hits.front(); race->hits.pop_front(); Spark(me + V3(.6f, race->side < 0 ? -.9f : .9f, .5f), 10 + static_cast<int>(a * 1.6)); Shatter(me + V3(.6f, race->side < 0 ? -.9f : .9f, .5f), V3(static_cast<float>(race->me.v) * .2f, 0, 0), career.Car().paint, 4 + static_cast<int>(a * .7)); sounds.push_back(Sound::Crash); }
		if (race->dead && !dead) { sounds.push_back(Sound::Crash); Spark(me + cars[0].model.hood, 44); Shatter(me + cars[0].model.hood, V3(static_cast<float>(race->me.v) * .2f, 0, 0), career.Car().paint, 24); for (int i = 0; i < 10; i++) Puff(me + cars[0].model.hood, Rand(1, 2)); }
		Damage(cars[0], race->dent); Damage(cars[1], race->rivalDent); const int before = cars[0].lost; if (TearOff(cars[0], race->lost, true)) { sounds.push_back(Sound::Crash); for (int i = 4; i < 8; i++) if (cars[0].lost & ~before & 1 << i) calls.push_back(TornNames[i - 4]); } if (TearOff(cars[1], race->rivalLost, true)) sounds.push_back(Sound::Crash);
		const double c = race->clock; const int b = c > 0 ? 4 : c > -.8 ? 3 : c > -1.6 ? 2 : c > -2.4 ? 1 : 0; if (b != beat) { beat = b; sounds.push_back(b == 4 ? Sound::Go : Sound::Beep); if (b == 4 && career.showing >= 0) calls.push_back("GOLD NEEDS " + Fixed(Shows[static_cast<size_t>(career.showing)].time[0], 1) + "s"); }
		while (!race->messages.empty()) { const std::string m = race->messages.front(); race->messages.pop_front(); calls.push_back(m); sounds.push_back(m == "NITROUS" ? Sound::Nitro : m.compare(0, 7, "PERFECT") == 0 || m == "WHEELIE!" || m.compare(0, 4, "GOOD") == 0 || m == "DOWNSHIFT" ? Sound::Shift : Sound::Bad); }
		place(); const auto tire = [&](int w) { const Rig& r = w ? cars[1] : cars[0]; Puff(CarAt(w).p + V3(r.model.rear - .4f, Rand(0, 1) < .5f ? -.8f : .8f, .2f), Rand(.5f, 1)); };
		if (c > 0 && c < 1.3) { if (Rand(0, 1) < (race->me.bm < .8 ? 60 : 30) * dt) tire(0); if (Rand(0, 1) < 26 * dt) tire(1); if (race->me.bm < .8) cars[0].extra += 22 * dt; }
		if (race->temp > 108 && Rand(0, 1) < 16 * dt) Puff(CarAt(0).p + cars[0].model.hood, .6f);
		if (race->over) { done = true; after = 0; result = career.FinishRace(*race); wantSave = true; sounds.push_back(result.win ? Sound::Win : Sound::Lose); if (result.win) Party(CarAt(0).p); }
	} else { after += dt; if (!podiumUp && race->dnf.empty()) for (Runner* q : {&race->me, &race->them}) if (q->done > 0) { q->x += q->v * dt; const double drag = q == &race->me ? 7 * q->s.stop + career.Car().chute * (3 + .0065 * q->v * q->v) : 8; q->v = std::max(0.0, q->v - drag * dt); } }
	if (podiumUp) Bits(dt); else Smolder(CarAt(0).p + CarAt(0).Turn(cars[0].model.hood), race->blown ? 0 : race->hp, race->dead, dt);
	if (!podiumUp) { Animate(dt); if (done) for (Rig* r : {&cars[0], &cars[1]}) if (r->flying) Tumble(*r, CarAt(static_cast<int>(r - cars)), dt); }
	if (done && !podiumUp && after > 1.7f && race->dnf.empty()) { // up on the podium
		podiumUp = true; Go(Scene::Room); objs[room[1]].on = false; objs[podium].on = true; const int first = race->Won() ? 0 : 1; const float y[2] = {0, -5.4f}, h[2] = {.88f, .48f};
		for (int i = 0; i < 2; i++) { Rig& r = cars[i ? 1 - first : first]; Show(r, true); r.flying = 0; Pose(r, Xf::At(V3(RoomX, y[i], h[i])) * Xf::Yaw(Tau / 2 + (i ? -.5f : .3f)), Drive(), 0); }
		Winner(Xf::At(V3(-2.05f, 1.75f, .88f)), first == 0); if (first == 0) Party(V3(RoomX - 1, 0, 1.5f));
	}
	if (podiumUp) { cam.pos = V3(RoomX - 14, std::sin(after * .25f) * 2 - 1.2f, 3); cam.aim = V3(RoomX, -1.4f, -.7f); cam.fov = 58; return; }
	if (done) { const V3 p = CarAt(race->Won() || !race->dnf.empty() ? 0 : 1).p; const float a = after * .3f + .6f; cam.pos = p + V3(std::cos(a) * 7.4f, std::sin(a) * 6.2f, 1.6f); cam.aim = p + V3(0, 0, -.35f); cam.fov = 60; return; }
	if (view == 1) { Seat(cars[0], V3()); cam.fov += (80 + (race->me.nosOn ? 9 : 0) - cam.fov) * (snap ? 1 : std::min(1.f, 6 * dt)); snap = false; return; }
	// chase camera: swings gently side to side but never falls behind
	const V3 p = CarAt(0).p; const float fast = std::min(1.f, static_cast<float>(race->me.v) / 85), sway = Shake() * (race->me.nosOn ? .014f : fast * .006f); const V3 want = p + V3(-7.2f - fast * 1.5f, 1.9f, 2 + fast * .25f); const float fov = 72 + fast * 14 + (race->me.nosOn ? 7 : 0), k = snap ? 1 : std::min(1.f, 5 * dt); snap = false;
	cam.pos = V3(want.x, std::max(-5.9f, std::min(5.9f, cam.pos.y + (want.y - cam.pos.y) * k)), cam.pos.z + (want.z - cam.pos.z) * k) + V3(0, std::sin(time * 23) * sway * .7f, std::sin(time * 31 + 1) * sway); cam.aim = p + V3(9, -1.6f, -1.1f); cam.fov += (fov - cam.fov) * k;
}

// Heating the tires: the car sits on the brakes with the driven wheels spinning.
void Director::BurnUpdate(float dt) {
	RaceSim& R = *race; const bool on = gasHeld && R.burn > 0, rivalOn = R.burn > RaceSim::BurnTime - 3.4;
	R.Tick(dt, gasHeld); while (!R.messages.empty()) { calls.push_back(R.messages.front()); sounds.push_back(R.burnXp ? Sound::Shift : Sound::Bad); R.messages.pop_front(); }
	const auto spin = [&](int w, float heat) { Rig& r = cars[w]; r.extra += 34 * dt; if (Rand(0, 1) > (18 + 26 * heat) * dt) return; const int end = r.rear ? 0 : 1; const V3 at = r.model.axle[end][Rand(0, 1) < .5f ? 0 : 1]; Puff(CarAt(w).p + V3(at.x - .45f, at.y + Rand(-.1f, .1f), .25f), Rand(.45f, .8f) + heat * .55f); };
	if (on) spin(0, static_cast<float>(R.tire));
	if (rivalOn) spin(1, .4f);
	const float squat = on ? .8f + std::sin(time * 40) * .12f : 0; Drive me, them; me.distance = static_cast<float>(R.me.x); me.wheelie = squat; me.hold = them.hold = true; me.push = on ? .35f + .2f * std::sin(time * 31) : 0; them.distance = static_cast<float>(R.them.x); them.wheelie = rivalOn ? .7f : 0; Pose(cars[0], CarAt(0), me, dt); Pose(cars[1], CarAt(1), them, dt); objs[cars[0].first + Head].on = true; Animate(dt);
	const V3 p = CarAt(0).p; const float t = static_cast<float>(RaceSim::BurnTime - R.burn) / static_cast<float>(RaceSim::BurnTime); cam.pos = p + V3(5.6f - t * .7f, 2.5f, 1.15f + t * .3f); cam.aim = p + V3(-.8f, -.7f, .1f); cam.fov = 70; snap = true; // from the front corner, so the smoke pours away behind
}

void Director::Lamps() {
	std::vector<LampDef>& l = lamps; const V3 down(0, 0, -1); const Scene room_ = Scene::Room, strip = Scene::Strip;
	for (int i = 0; i < 17; i++) for (float d : {-1.f, 1.f}) l.push_back({V3(-30 + i * 40.f, d * 6.1f, 7.2f), Unit(V3(0, -d * .35f, -1)), "#ffdcae", 330, 30, 62, i < 3, strip});
	for (float d : {-1.f, 1.f}) l.push_back({V3(8, d * 11, 6.1f), down, d < 0 ? "#ff5fdc" : "#5fe9ff", 170, 26, 78, false, strip});
	for (int c = 0; c < 2; c++) l.push_back({V3(2, 0, .7f), Unit(V3(1, 0, -.09f)), "#fff1d6", 420, 60, 24, false, strip, c});
	for (int c = 0; c < Grid; c++) l.push_back({V3(2, 0, .7f), Unit(V3(1, 0, -.07f)), "#fff1d6", c ? 110.f : 240.f, 45, 26, false, Scene::City, c});
	for (int i = 0; i < 28; i++) l.push_back({V3(), down, "#ffdcae", 300, 26, 66, false, Scene::City, -1, false}); // placed when a circuit opens
	l.push_back({V3(2, 0, .7f), Unit(V3(1, 0, -.07f)), "#fff1d6", 300, 45, 28, false, Scene::World, 0}); for (int i = 0; i < 16; i++) l.push_back({V3(), down, "#ffdcae", 300, 26, 66, i < 2, Scene::World, -1, false}); // moved to the nearest lamp posts as you drive
	const V3 o(RoomX, 0, 0); l.push_back({o + V3(.7f, 0, 2.5f), down, "#ffe0b4", 70, 16, 85, true, Scene::House}); l.push_back({o + V3(3.4f, -1.75f, 1.75f), Unit(V3(-.5f, -.2f, -1)), "#ffc98a", 9, 9, 80, false, Scene::House}); l.push_back({o + V3(3.4f, 1.9f, 1.2f), V3(-1, 0, 0), "#6fb4ff", 5, 8, 70, false, Scene::House}); l.push_back({o + V3(-6.5f, -.5f, 2.3f), Unit(V3(8, .8f, -2.2f)), "#fff0dc", 150, 22, 34, true, Scene::House});
	l.push_back({o + V3(-7, -3, 7.5f), Unit(V3(7, 3, -6.5f)), "#fff0dc", 170, 34, 50, true, Scene::Inside}); l.push_back({o + V3(-8.5f, -2.2f, 3.6f), Unit(V3(4.5f, 2.4f, -2.2f)), "#ffe6cc", 90, 18, 55, false, Scene::Inside, -1, false}); greetLamp = static_cast<int>(l.size()) - 1; l.push_back({o + V3(-3, 6, 6.5f), Unit(V3(3, -5, -5.5f)), "#cfe0ff", 60, 26, 55, false, Scene::Inside});
	l.push_back({o + V3(-7, -4, 6), Unit(V3(6.5f, 4, -5.2f)), "#ffe2bd", 260, 30, 45, true, Scene::Yard}); l.push_back({o + V3(6.6f, 8, 4.7f), Unit(V3(-.6f, -.7f, -1)), "#ffd9a0", 110, 22, 60, false, Scene::Yard}); l.push_back({o + V3(6.6f, -6, 4.7f), Unit(V3(-.6f, .6f, -1)), "#ff8a6a", 60, 20, 60, false, Scene::Yard});
	for (int k = 0; k < 12; k++) { const float rows[3] = {110, 235, 315}, cols[4] = {150, 265, 540, 720}; l.push_back({o + V3((200 - rows[k / 4]) * TownScale * 1.35f, (cols[k % 4] - 400) * TownScale, 9), down, "#ffd9a0", 260, 26, 64, false, Scene::Town}); }
	l.push_back({V3(RoomX - 5, -5, 5.5f), Unit(V3(5, 5, -5)), "#ffe9d2", 95, 24, 45, true, room_}); l.push_back({V3(RoomX, 0, 6), down, "#ffffff", 45, 20, 60, true, room_}); l.push_back({V3(RoomX + 5, 6, 3), Unit(V3(-5, -6, -2.4f)), "#46d9ff", 90, 22, 45, false, room_}); l.push_back({V3(RoomX + 5, -6, 3), Unit(V3(-5, 6, -2.4f)), "#ff4fd8", 90, 22, 45, false, room_});
	{ int street_ = 0, near_ = 0; for (LampDef& q : lamps) if (q.car < 0 && ((q.scene == Scene::World && near_++ < 6) || (q.scene == strip && q.cone == 62 && street_++ < 12))) q.fine = true; }
}
}
