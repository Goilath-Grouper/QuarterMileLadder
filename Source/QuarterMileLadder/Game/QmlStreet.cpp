#include "QmlDirector.h"

#include <algorithm>
#include <cmath>

// The director's side of an underground race: setting it up, filming it and the podium.
namespace QML {
namespace { constexpr float RoomX = -400, IntroTime = 6, M = static_cast<float>(Unit2M); }

void Director::StartShow(int i) {
	if (Out() || i < 0 || i >= static_cast<int>(Shows.size())) return; const ShowDef& d = Shows[static_cast<size_t>(i)]; if (!d.drag) { career.showing = i; StartStreet(d.place); if (!street) career.showing = -1; return; }
	if (!career.PayShow(i)) return; Wager w; w.kind = Wager::Show; w.t = 4; w.i = std::min(LadderRaces - 1, 2 + i / 2); w.name = d.rival; w.label = d.n; w.venue = ShowVenue; w.dist = d.place; StartRace(w); if (!race) career.showing = -1;
}
void Director::StartStreet(int i) {
	if (Out() || !career.PayCircuit(i)) return;
	wantSave = true; podiumUp = false; street.emplace(&career.Ride(), i, career.MySpec(career.Ride())); street->parts = career.S.dents; street->tough = career.Level_().wreck; intro = IntroTime; introCar = 1; beat = 0; done = false; snap = true; wheel = Controls(); hands = steerNow = push = 0; calls.clear();
	const Track& t = street->track; if (built != i) { built = i; const bool grand = Circuits[static_cast<size_t>(i)].meet == Meet::Show; objs[city].mesh = grand ? MakeGrand(t, i - GrandFirst) : MakeCity(t, Circuits[static_cast<size_t>(i)].neon); }
	for (int k = 0; k < Grid; k++) { CarState look; if (k == 0) look = career.Ride(); else { look.id = street->r[static_cast<size_t>(k)].car; look.paint = street->r[static_cast<size_t>(k)].paint; look.stripe = look.wing = 2; look.rimStyle = k; } Fit(cars[k], look); lean[k] = rolled[k] = speed[k] = 0; }
	const std::vector<Xf> posts = CityLamps(t); size_t n = 0; for (LampDef& l : lamps) if (l.scene == Scene::City && l.car < 0) { l.on = n < posts.size(); if (l.on) { const Xf& s = posts[n]; l.pos = s.p + s.x * 2.1f + V3(0, 0, 6.8f); l.dir = Unit(s.x * .45f + V3(0, 0, -1)); } n++; }
	// the crowd lines the pavement either side of the start
	for (size_t k = 0; k < crowd.size(); k++) { const float d = k % 2 ? 1.f : -1.f, side = static_cast<float>(RoadHalf) * M + .9f + Rand(0, 1.1f); Xf s = TrackSpot(t, static_cast<int>(rng() % 36) - 14, d * side); s = s * Xf::Yaw(-d * Tau / 4); s.p = s.p + V3(Rand(-.8f, .8f), Rand(-.8f, .8f), .04f); crowd[k].street = s; }
	Go(Scene::City); for (const Rig& r : cars) Show(r, true);
	Update(0);
}
void Director::Spark(const V3& at, int count) { static const float more[4] = {.5f, .8f, 1, 1.6f}; const int all = std::max(1, RoundInt(static_cast<float>(count) * more[career.S.gfx.smoke])); for (int i = 0; i < all; i++) { Bit& b = sparks[nextSpark++ % sparks.size()]; b.life = Rand(.25f, .85f); b.size = Rand(.35f, 1.15f); const float a = Rand(0, Tau), out = Rand(1, 9); b.vel = V3(std::cos(a) * out, std::sin(a) * out, Rand(.6f, 6.5f)); objs[b.obj].at = Xf::At(at + V3(Rand(-.15f, .15f), Rand(-.15f, .15f), Rand(-.1f, .1f))); } }
// bits of bodywork, a kick of dust and a jolt through the camera
void Director::Shatter(const V3& at, const V3& vel, const std::string& paint, int count) {
	auto& kit = bits_[paint]; if (!kit[0]) for (int i = 0; i < 10; i++) kit[static_cast<size_t>(i)] = MakeShard(i, paint);
	for (int i = 0; i < count; i++) { Bit& b = shards[nextShard++ % shards.size()]; b.life = Rand(4, 7); b.size = Rand(.35f, count > 18 ? 1.5f : 1.f); const float a = Rand(0, Tau), out = Rand(.8f, 5.5f); b.vel = vel * Rand(.4f, 1) + V3(std::cos(a) * out, std::sin(a) * out, Rand(1.5f, 6)); b.spin = Rand(-16, 16); b.turn = Rand(0, Tau); b.lean = Rand(0, Tau); Obj& o = objs[b.obj]; o.mesh = kit[static_cast<size_t>(Rand(0, 9.99f))]; o.at = Xf::At(at + V3(Rand(-.4f, .4f), Rand(-.4f, .4f), Rand(-.2f, .3f))); }
	for (int i = 0; i < 2 + count / 5; i++) Puff(at + V3(Rand(-.5f, .5f), Rand(-.5f, .5f), -.2f), Rand(.8f, 1.2f + .05f * static_cast<float>(count)), i % 3 == 2);
	const V3 d = at - cam.pos; if (Dot(d, d) < 1600) jolt = std::max(jolt, std::min(1.f, .12f + .035f * static_cast<float>(count)));
}
void Director::Scrape(const V3& at, const V3& along) { Bit& b = scrapes[nextScrape++ % scrapes.size()]; b.life = 14; b.size = 1; objs[b.obj].at = Xf::At(V3(at.x, at.y, .016f)) * Xf::Yaw(std::atan2(along.y, along.x)); }

void Director::StreetUpdate(float dt) {
	CircuitSim& S = *street;
	if (done) { after += dt; Bits(dt); podiumUp = true; cam.pos = V3(RoomX - 15.5f, std::sin(after * .25f) * 2.2f, 3.1f); cam.aim = V3(RoomX, 0, -.9f); cam.fov = 60; return; }
	const auto place = [&] { for (int k = 0; k < Grid; k++) { const Racer& q = S.r[static_cast<size_t>(k)]; const float v = static_cast<float>(q.v) * M, st = static_cast<float>(q.steer); lean[k] += (-st * std::min(1.f, v / 20) * .055f - lean[k]) * std::min(1.f, 8 * dt); rolled[k] += v * dt; const float v0 = speed[k], haul = dt > 0 ? (v - v0) / dt / 9 : 0; speed[k] = v; Drive d; d.distance = rolled[k]; d.steer = st * .32f; d.nitro = q.nosOn; d.gear = StreetGear(q); d.push = std::max(-1.f, std::min(1.f, haul)); d.lean = lean[k]; Pose(cars[k], CarAt(k), d, dt); objs[cars[k].first + Head].on = true; } };
	if (intro > 0) {
		intro -= dt; if (intro > 0) { // one shot for each driver, you last
			const float each = IntroTime / Grid, past = IntroTime - intro, t = std::fmod(past, each) / each; introCar = (static_cast<int>(past / each) + 1) % Grid; place(); Dance(); const Xf at = CarAt(introCar); const float side = introCar % 2 ? -1.f : 1.f;
			cam.pos = at.p + at.x * (6.2f - t * 1.4f) + at.y * (side * (1.7f + t)) + V3(0, 0, .7f + t * .5f); cam.aim = at.p + V3(0, 0, .5f); cam.fov = 60; return; }
		intro = 0;
	}
	TurnWheel(dt, S.r[0].v / S.r[0].h.vmax); S.input = wheel; S.input.steer = steerNow;
 const bool boosting = S.r[0].nosOn, hot = S.temp >= 115, worse = S.cook >= 1.5; S.Tick(dt); if (!hot && S.temp >= 115) calls.push_back("OVERHEATING: EASE OFF"); if (!worse && S.cook >= 1.5) calls.push_back("ENGINE ABOUT TO BLOW");
	const int b = S.clock >= 0 ? 4 : S.clock > -1 ? 3 : S.clock > -2 ? 2 : 1; if (b != beat) { beat = b; sounds.push_back(b == 4 ? Sound::Go : Sound::Beep); if (b == 4 && career.showing >= 0) calls.push_back("GOLD NEEDS " + Fixed(Shows[static_cast<size_t>(career.showing)].time[0], 1) + "s"); }
	if (S.r[0].nosOn && !boosting) sounds.push_back(Sound::Nitro);
	const V3 me = CarAt(0).p;
	for (const Crash& c : S.crashes) { const V3 at = V3(static_cast<float>(c.x) * M, static_cast<float>(c.y) * M, .6f); Spark(at, c.wreck ? 44 : 8 + static_cast<int>(c.amount * 1.6)); { const Racer& who = S.r[static_cast<size_t>(c.who)]; Shatter(at, V3(static_cast<float>(who.v * std::cos(who.a)) * M * .5f, static_cast<float>(who.v * std::sin(who.a)) * M * .5f, 0), who.paint, c.wreck ? 26 : std::min(14, 2 + static_cast<int>(c.amount))); } if (c.wreck) for (int i = 0; i < 6; i++) Puff(at, Rand(1.4f, 2.4f));
		const V3 d = at - me; if (c.who == 0 || Dot(d, d) < 900) sounds.push_back(c.wreck || c.amount > 5 ? Sound::Crash : Sound::Bad);
		const Racer& q = S.r[static_cast<size_t>(c.who)]; const std::string amount = std::to_string(std::max(1, RoundInt(c.amount)));
		if (c.who == 0) calls.push_back(c.wreck ? (S.blown ? "ENGINE BLOWN: DNF" : "WRECKED: DNF") : (c.wall ? "WALL -" : "HIT -") + amount + "%"); else if (c.wreck) calls.push_back("WRECKED " + q.name + "!"); else if (q.lastHit == 0 && !c.wall) calls.push_back("RAMMED " + q.name + " -" + amount + "%"); }
	S.crashes.clear(); for (int k : S.dropped) { calls.push_back(k ? "ELIMINATED " + S.r[static_cast<size_t>(k)].name : "YOU ARE ELIMINATED"); sounds.push_back(k ? Sound::Win : Sound::Lose); } S.dropped.clear(); place();
	for (int k = 0; k < Grid; k++) { const Racer& q = S.r[static_cast<size_t>(k)]; const Xf at = CarAt(k); const V3 hood = at.p + at.Turn(cars[k].model.hood);
		Smolder(hood, k == 0 && S.blown ? 0 : q.hp, q.wrecked && !q.cut, dt); Damage(cars[k], q.dent); if (TearOff(cars[k], q.lost, true)) { const V3 d = at.p - me; if (k == 0) calls.push_back(LostWheels(q.lost) ? "PARTS LOST: YOU LOST A WHEEL" : "PARTS RIPPED OFF"); else if (q.lastHit == 0) calls.push_back(q.name + " IS FALLING APART"); if (Dot(d, d) < 2500) sounds.push_back(Sound::Crash); }
		if (q.v > 60 && (std::abs(q.steer) > .8 && q.v > 220) && Rand(0, 1) < 18 * dt) Puff(at.p + at.x * -1.4f + at.y * Rand(-.7f, .7f) + V3(0, 0, .15f), .6f); }
	Dance(); Bits(dt);
	if (S.over) { Podium(); return; }

	const Racer& y = S.r[0]; const float fast = std::min(1.f, static_cast<float>(y.v) / 380), k = snap ? 1 : std::min(1.f, 4.5f * dt);
	if (snap) camYaw = static_cast<float>(y.a); camYaw += static_cast<float>(TurnTo(y.a - camYaw)) * k; snap = false;
	if (view == 1) { Seat(cars[0], CarAt(0).y * (static_cast<float>(y.steer) * .8f)); cam.fov += (82 + (y.nosOn ? 9 : 0) - cam.fov) * (snap ? 1 : k); snap = false; return; }
	if (view == 2) { cam.pos = V3(me.x, me.y + .8f, 46); cam.aim = V3(me.x, me.y, 0); cam.fov = 78; return; }
	const Xf look = Xf::Yaw(camYaw); V3 p = me - look.x * (6.8f + fast * 1.1f) + V3(0, 0, 2.7f);
	// keep the camera over the road, clear of barriers and buildings
	double bd = 1e18; int near_ = y.idx; for (int j = -12; j <= 4; j++) { const auto& q = S.track.At(y.idx + j); const double dx = q.first * Unit2M - p.x, dy = q.second * Unit2M - p.y, d = dx * dx + dy * dy; if (d < bd) { bd = d; near_ = y.idx + j; } }
	const Xf mid = TrackSpot(S.track, near_, 0); const float side = Dot(p - mid.p, mid.y), lim = static_cast<float>(RoadHalf) * M - .7f, over = std::abs(side) > lim ? side - (side > 0 ? lim : -lim) : 0; push += (over - push) * (dt > 0 ? std::min(1.f, 7 * dt) : 1); p = p - mid.y * push;
	const float hum = y.nosOn ? .012f : 0; cam.pos = p + V3(0, std::sin(time * 47) * hum, std::sin(time * 39) * hum); cam.aim = me + look.x * 6 + V3(0, 0, -.35f); cam.fov += (78 + fast * 12 + (y.nosOn ? 7 : 0) - cam.fov) * (dt > 0 ? k : 1);
}

void Director::Podium() {
	CircuitSim& S = *street; result = career.FinishCircuit(S, false); const auto order = S.Standing(); done = true; after = 0; wantSave = true; sounds.push_back(result.win ? Sound::Win : Sound::Lose); podiumUp = true; Go(Scene::Room); objs[room[1]].on = false; objs[podium].on = true;
	const float y[3] = {0, -5.4f, 5.4f}, h[3] = {.88f, .48f, .18f}; for (int i = 0; i < 3; i++) { Rig& r = cars[order[static_cast<size_t>(i)]]; Show(r, true); r.flying = 0; Pose(r, Xf::At(V3(RoomX, y[i], h[i])) * Xf::Yaw(Tau / 2 + (i == 1 ? -.5f : i == 2 ? .5f : .3f)), Drive(), 0); }
	Winner(Xf::At(V3(-2.05f, 1.75f, .88f)), order[0] == 0); Party(V3(RoomX - 1, 0, 1.5f)); StreetUpdate(0);
}
}
