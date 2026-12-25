#include "QmlCircuit.h"

#include "QmlLife.h"

#include <algorithm>
#include <cmath>

namespace QML {
const std::vector<CircuitDef> Circuits = {
	{"Downtown Loop", 1, .82, .2, {{300, 300}, {1200, 300}, {1200, 700}, {2000, 700}, {2000, 1300}, {900, 1300}, {900, 1000}, {300, 1000}}, "#ff2bd6", Meet::Circuit, 3, 0},
	{"Dockside Run", 4, .9, .3, {{250, 250}, {2100, 250}, {2100, 600}, {1500, 600}, {1500, 950}, {2100, 950}, {2100, 1350}, {700, 1350}, {700, 800}, {250, 800}}, "#22e5ff", Meet::Circuit, 3, 1},
	{"Neon Heights", 8, .97, .4, {{300, 300}, {800, 300}, {800, 700}, {1300, 700}, {1300, 250}, {2100, 250}, {2100, 800}, {1700, 800}, {1700, 1350}, {1100, 1350}, {1100, 1050}, {300, 1050}}, "#3dff9a", Meet::Circuit, 3, 2},
	{"Market Street Sprint", 2, .84, .2, {{300, 350}, {1900, 350}, {1900, 850}, {1250, 850}, {1250, 1250}, {300, 1250}}, "#ffb020", Meet::Circuit, 2, .3},
	{"Overpass Oval", 6, .95, .35, {{350, 300}, {2050, 300}, {2150, 750}, {2050, 1250}, {350, 1250}, {250, 750}}, "#ff5468", Meet::Circuit, 5, 1.6},
	{"Warehouse Maze", 11, .98, .45, {{250, 250}, {750, 250}, {750, 600}, {1200, 600}, {1200, 250}, {2150, 250}, {2150, 650}, {1650, 650}, {1650, 1000}, {2150, 1000}, {2150, 1400}, {1150, 1400}, {1150, 1000}, {700, 1000}, {700, 1400}, {250, 1400}}, "#c44dff", Meet::Circuit, 3, 2.6},
	{"Last Car Out", 3, .86, .25, {{300, 300}, {1500, 300}, {1500, 650}, {2100, 650}, {2100, 1200}, {900, 1200}, {900, 850}, {300, 850}}, "#ffd21f", Meet::Elimination, 3, .8},
	{"Midnight Cull", 10, .99, .45, {{300, 300}, {2100, 300}, {2100, 1350}, {1400, 1350}, {1400, 750}, {900, 750}, {900, 1350}, {300, 1350}}, "#22e5ff", Meet::Elimination, 3, 2.6},
	{"Scrapyard Brawl", 5, .8, .25, {{400, 350}, {1700, 350}, {1700, 1150}, {400, 1150}}, "#ff5468", Meet::Takedown, 99, 1.2},
	{"Demolition Row", 12, .92, .45, {{300, 300}, {1900, 300}, {1900, 700}, {1300, 700}, {1300, 1150}, {300, 1150}}, "#ff2bd6", Meet::Takedown, 99, 3},
	{"Aerlune Bay", 1, 1, 0, {{300, 300}, {900, 220}, {1500, 320}, {2150, 260}, {2250, 700}, {1850, 900}, {1450, 720}, {1050, 850}, {1200, 1250}, {800, 1420}, {330, 1250}, {250, 750}}, "#35d6ff", Meet::Show, 3, 2},
	{"Dawnlark Ring", 1, 1, 0, {{420, 280}, {1300, 230}, {2050, 280}, {2280, 750}, {2050, 1260}, {1500, 1320}, {1250, 1080}, {950, 1320}, {420, 1270}, {210, 750}}, "#ffcf40", Meet::Show, 4, 2},
	{"Velvetgate Hills", 1, 1, 0, {{260, 300}, {760, 230}, {950, 580}, {1300, 640}, {1420, 260}, {1900, 220}, {2260, 480}, {2050, 900}, {1600, 950}, {1700, 1350}, {1180, 1430}, {1000, 1050}, {620, 960}, {560, 1350}, {230, 1200}}, "#c44dff", Meet::Show, 3, 2}};
const char* const ShowNames[3] = {"Valentina Cross", "Sterling Ashdown III", "Mika Starling"};
// The sponsors' calendar: strip and circuit by turns, each one opened by a medal in the last
const std::vector<ShowDef> Shows = {
	{"Gildenhand Sprint", "GILDENHAND WATCHES", "#ffcf40", "Quarter mile on the sponsors' own strip.", "Valentina Cross", true, 0, {9.2, 9.9, 10.7}, 25000, 160000},
	{"Aerlune Bay Time Attack", "AERLUNE AIR", "#35d6ff", "Three laps beside the private marina.", "", false, 10, {41, 44, 48}, 30000, 200000},
	{"Bramblegate Half Mile", "BRAMBLEGATE BANK", "#3dff9a", "Half a mile between the VIP towers.", "Sterling Ashdown III", true, 1, {13.6, 14.6, 15.8}, 40000, 260000},
	{"Dawnlark Speed Ring", "DAWNLARK MOTORS", "#ff8a1f", "Four laps of fast, open corners.", "", false, 11, {48, 51.5, 56}, 50000, 320000},
	{"Saltwren Mile", "SALTWREN YACHTS", "#58a6ff", "One mile, flat out, with the world watching.", "Mika Starling", true, 2, {21.5, 23, 25}, 65000, 420000},
	{"Velvetgate Hills Cup", "VELVETGATE HOTELS", "#c44dff", "Three laps of the hardest track they own.", "", false, 12, {46.5, 50, 54}, 80000, 520000},
	{"Gildenhand Invitational", "GILDENHAND WATCHES", "#ffcf40", "The quarter mile again, by invitation, against tougher times.", "Valentina Cross", true, 0, {8.1, 8.6, 9.2}, 100000, 700000},
	{"The Crown Lap", "AERLUNE AIR", "#ff2bd6", "Aerlune Bay once more. Only the best leave with a medal.", "", false, 10, {36.5, 38.5, 41}, 150000, 1000000}};
const char* const StreetNames[3] = {"Switchblade Sal", "Neon Kate", "Mad Manny"};
const char* const StreetPaints[3] = {"#3dff9a", "#ff2bd6", "#ffd21f"};

double TurnTo(double a) { return std::atan2(std::sin(a), std::cos(a)); }
int StreetGear(const Racer& q) { return 1 + static_cast<int>(std::min(4.99, std::max(0.0, q.v / std::max(1.0, q.h.vmax * 1.05) * 5))); }
double StreetRevs(const Racer& q) { if (q.wrecked) return .12; const double g = std::min(4.99, std::max(0.0, q.v / std::max(1.0, q.h.vmax * 1.05) * 5)), whole = std::floor(g); return .25 + (whole > 0 ? .2 : 0) + (g - whole) * (whole > 0 ? .42 : .6); }
Handling HandlingOf(const Spec& s) { const double pw = s.P / s.kg; Handling h; h.vmax = 240 + 9 * std::sqrt(pw); h.acc = 100 + .35 * pw; h.lat = 420 * s.grip * s.turn; h.nitro = s.nitro; h.stop = s.stop; h.fill = s.nosFill * .56; h.shot = (s.nosPow - 1) / (Spec().nosPow - 1); return h; }
int CircuitFee(int i, int cls) { return RoundInt(Prize(cls, 0) * Circuits[static_cast<size_t>(i)].fee); }
int CircuitPrize(int i, int cls, int place) { const double m[4] = {2.5, .9, .3, 0}; return RoundInt(Prize(cls, 0) * m[place] * (1 + Circuits[static_cast<size_t>(i)].worth * .25)); }

// round the corners, then space points evenly so an index is a distance
Track::Track(const CircuitDef& def) {
	using P = std::pair<double, double>; std::vector<P> raw; const size_t n = def.pts.size();
	const auto toward = [](const P& a, const P& b) { const double l = std::hypot(b.first - a.first, b.second - a.second), f = std::min(.48, 150 / l); return P(a.first + (b.first - a.first) * f, a.second + (b.second - a.second) * f); };
	for (size_t i = 0; i < n; i++) { const P q = def.pts[i], a = toward(q, def.pts[(i + n - 1) % n]), b = toward(q, def.pts[(i + 1) % n]); for (double t = 0; t <= 1.001; t += .1) { const double u = 1 - t; raw.push_back({u * u * a.first + 2 * u * t * q.first + t * t * b.first, u * u * a.second + 2 * u * t * q.second + t * t * b.second}); } }
	raw.push_back(raw[0]); double need = 0;
	for (size_t i = 1; i < raw.size(); i++) { const P a = raw[i - 1], b = raw[i]; const double l = std::hypot(b.first - a.first, b.second - a.second); while (need <= l && l > 0) { p.push_back({a.first + (b.first - a.first) * need / l, a.second + (b.second - a.second) * need / l}); need += TrackStep; } need -= l; }
}
double Track::Heading(int i) const { const auto a = At(i), b = At(i + 1); return std::atan2(b.second - a.second, b.first - a.first); }

CircuitSim::CircuitSim(CarState* c, int i, const Spec& mine) : circuit(i), tier(ClassOf(*c)), car(c), track(Circuits[static_cast<size_t>(i)]), engine(mine), meet(Circuits[static_cast<size_t>(i)].meet), laps(Circuits[static_cast<size_t>(i)].laps) {
	for (auto& row : last) for (double& t : row) t = -9;
	const double skill = Circuits[static_cast<size_t>(i)].skill; const Handling theirs = HandlingOf(Rival(tier, std::min(2, RoundInt(Circuits[static_cast<size_t>(i)].worth))).s);
	for (int k = 0; k < Grid; k++) { // two rows behind the line, you at the back
		Racer& q = r[static_cast<size_t>(k)]; const int slot = k == 0 ? 3 : k - 1, at = 1 - (slot >> 1) * 4;
		if (k == 0) { q.name = "YOU"; q.car = c->id; q.paint = c->paint; q.h = HandlingOf(engine); q.dent = c->body; q.lost = LostParts(q.dent); }
		else { const bool grand = meet == Meet::Show; const double s = skill * (1 - .035 * (k - 1)); q.name = (grand ? ShowNames : StreetNames)[k - 1]; q.car = grand ? 4 : tier; q.paint = grand ? (k == 1 ? "#f2f2f2" : k == 2 ? "#0f2d1f" : "#c9a227") : StreetPaints[k - 1]; q.h.vmax = theirs.vmax * s; q.h.acc = theirs.acc * s; q.h.lat = theirs.lat * s; }
		q.a = track.Heading(at); q.lane = slot % 2 ? 38 : -38; q.x = track.At(at).first - std::sin(q.a) * q.lane; q.y = track.At(at).second + std::cos(q.a) * q.lane; q.idx = track.Wrap(at); q.prog = at * TrackStep; q.nos = q.h.nitro;
	}
}

void CircuitSim::Drive(Racer& q, double dt, const Controls& given) {
	Controls in = given; if (q.wrecked) { in = Controls(); in.brake = true; }
	q.steer = in.steer; q.nosOn = in.nos && q.nos > 0; if (q.nosOn) q.nos -= dt;
	const int gone = LostWheels(q.lost); if (gone) in.steer = std::max(-1.0, std::min(1.0, in.steer * .7 + ((q.lost & 10 ? .22 : 0) - (q.lost & 5 ? .22 : 0)) * std::min(1.0, q.v / 80)));
	const double top = (gone ? .55 : 1) * q.h.vmax * (q.nosOn ? 1.2 : 1) * (.55 + .45 * std::max(0.0, q.hp) / 100); // a battered car is a slower car
	if (in.gas && q.v < top) q.v = std::min(top, q.v + q.h.acc * (q.nosOn ? 1 + .7 * q.h.shot : 1) * (1 - .5 * q.v / top) * dt); else q.v = std::max(0.0, q.v - (q.v > top ? 120 : 60) * dt);
	if (in.brake) q.v = std::max(0.0, q.v - 420 * q.h.stop * dt);
	q.a += in.steer * std::min(3.1, q.h.lat / std::max(q.v, 60.0)) * std::min(1.0, q.v / 70) * dt; q.x += std::cos(q.a) * q.v * dt; q.y += std::sin(q.a) * q.v * dt;
	int best = q.idx; double bd = 1e9; for (int j = -8; j <= 8; j++) { const auto& t = track.At(q.idx + j); const double dx = t.first - q.x, dy = t.second - q.y, d = dx * dx + dy * dy; if (d < bd) { bd = d; best = q.idx + j; } }
	q.prog += (best - q.idx) * TrackStep; q.idx = track.Wrap(best);
	// barriers: push back onto the road and scrub speed
	const auto& t = track.At(q.idx); const double dir = track.Heading(q.idx), side = -(q.x - t.first) * std::sin(dir) + (q.y - t.second) * std::cos(dir), lim = RoadHalf - 14;
	if (std::abs(side) > lim) {
		const double extra = side - (side > 0 ? lim : -lim); q.x += std::sin(dir) * extra; q.y -= std::cos(dir) * extra;
		if (!q.wall) { const double impact = q.v * std::abs(std::sin(q.a - dir)); if (impact > 100) Hurt(static_cast<int>(&q - r.data()), (impact - 100) * (&q == &r[0] ? .035 : .02), true, side > 0 ? -std::sin(dir) : std::sin(dir), side > 0 ? std::cos(dir) : -std::cos(dir)); }
		q.wall = true; q.v *= std::pow(.35, dt); q.a += TurnTo(dir - q.a) * std::min(1.0, 5 * dt);
	} else q.wall = false;
	if (q.done <= 0 && q.prog >= track.Length() * laps) q.done = time;
}
// rivals aim at a point ahead and slow for the bend coming up
Controls CircuitSim::Think(const Racer& q) const {
	const int ahead = q.idx + 3 + RoundInt(q.v / 70); const auto& t = track.At(ahead); const double dir = track.Heading(ahead), tx = t.first - std::sin(dir) * q.lane * .6, ty = t.second + std::cos(dir) * q.lane * .6;
	const double err = TurnTo(std::atan2(ty - q.y, tx - q.x) - q.a); double want = q.h.vmax;
	for (int j = 2; j <= 20; j += 3) { const double bend = std::abs(TurnTo(track.Heading(q.idx + j + 4) - track.Heading(q.idx + j))); if (bend > .08) { const double corner = std::sqrt(q.h.lat * 4 * TrackStep / bend); want = std::min(want, std::sqrt(corner * corner + 2 * 300 * j * TrackStep)); } }
	Controls c; c.steer = std::max(-1.0, std::min(1.0, err * 4)); c.gas = q.v < want; c.brake = q.v > want + 25; return c;
}

void CircuitSim::Hurt(int who, double amount, bool wall, double dx, double dy) {
	Racer& q = r[static_cast<size_t>(who)]; if (q.wrecked || q.done > 0 || amount <= 0) return;
	const double ahead = dx * std::cos(q.a) + dy * std::sin(q.a), right = dy * std::cos(q.a) - dx * std::sin(q.a), by = amount / 38; const auto smash = [&](size_t zone, double f) { q.dent[zone] = std::min(1.0, q.dent[zone] + by * f); }; smash(ahead > 0 ? 0 : 1, std::min(1.0, std::abs(ahead) * (wall ? 2.2 : 1.3))); smash(right > 0 ? 3 : 2, std::abs(right));
	if (parts) { const int had = LostWheels(q.lost); q.lost |= LostParts(q.dent); if (LostWheels(q.lost) > std::max(1, had)) amount = 100; }
	if (who == 0) amount *= tough; q.hp = std::max(0.0, q.hp - amount); Crash c; c.who = who; c.x = q.x; c.y = q.y; c.amount = amount; c.wall = wall;
	if (q.hp <= 0) { q.wrecked = c.wreck = true; q.nosOn = false; if (who != 0 && q.lastHit == 0) takedowns++; }
	crashes.push_back(c);
}
// whoever drives into the other comes off better
void CircuitSim::Bump(int ia, int ib, double nx, double ny) {
	Racer &a = r[static_cast<size_t>(ia)], &b = r[static_cast<size_t>(ib)]; const double ax = std::cos(a.a) * a.v, ay = std::sin(a.a) * a.v, bx = std::cos(b.a) * b.v, by = std::sin(b.a) * b.v, closing = (ax - bx) * nx + (ay - by) * ny;
	if (closing < 15 || time - last[ia][ib] < .7) return;
	last[ia][ib] = time;
	const double aim = ax * nx + ay * ny, back = -(bx * nx + by * ny), scale = ia == 0 || ib == 0 ? 1 : .25, base = (3 + closing * .07) * scale * (meet == Meet::Takedown ? 1.5 : 1); // rivals mostly keep out of each other's way
	const int hitter = aim >= back ? ia : ib, other = hitter == ia ? ib : ia; r[static_cast<size_t>(other)].lastHit = hitter; r[static_cast<size_t>(hitter)].lastHit = other;
	const double way = hitter == ia ? 1 : -1; Hurt(other, base * (hitter == 0 ? 1.4 : 1), false, -nx * way, -ny * way); Hurt(hitter, base * .35, false, nx * way, ny * way); r[static_cast<size_t>(other)].v *= .82;
}
// each car is two circles, front and back, so bumpers and doors touch where they look like they do
void CircuitSim::Collide() {
	for (int i = 0; i < Grid; i++) for (int j = i + 1; j < Grid; j++) {
		Racer &a = r[static_cast<size_t>(i)], &b = r[static_cast<size_t>(j)]; double deep = 0, nx = 0, ny = 0;
		for (int e = -1; e <= 1; e += 2) for (int f = -1; f <= 1; f += 2) { const double dx = b.x + std::cos(b.a) * 13 * f - a.x - std::cos(a.a) * 13 * e, dy = b.y + std::sin(b.a) * 13 * f - a.y - std::sin(a.a) * 13 * e, d = std::hypot(dx, dy); if (d > 0 && 20.5 - d > deep) { deep = 20.5 - d; nx = dx / d; ny = dy / d; } }
		if (deep <= 0) continue;
		Bump(i, j, nx, ny); a.x -= nx * deep / 2; a.y -= ny * deep / 2; b.x += nx * deep / 2; b.y += ny * deep / 2; a.v *= .995; b.v *= .995;
	}
}
void CircuitSim::Tick(double dt) {
	if (over) return;
	if (clock < 0) { clock += dt; return; }
	Racer& me = r[0]; if (!me.nosOn && !me.wrecked) me.nos = std::min(me.h.nitro, me.nos + me.h.fill * dt); dry = me.nos <= 0 || (!me.nosOn && me.nos < .5 * me.h.nitro - 1e-6); // ready again at half
	if (dry) input.nos = false;
	for (int n = 0; n < 4; n++) { const double s = dt / 4; time += s; Drive(r[0], s, input); for (size_t k = 1; k < r.size(); k++) Drive(r[k], s, Think(r[k])); if (contact) Collide(); }
	Heat(dt);
	if (meet == Meet::Elimination && cuts < Grid - 1) { // the last car running when the leader starts a new lap goes home
		int ahead = 0, behind = -1; double far_ = 0, near_ = 1e18; for (int k = 0; k < Grid; k++) { const Racer& q = r[static_cast<size_t>(k)]; far_ = std::max(far_, q.prog); if (q.wrecked) continue; ahead++; if (q.prog < near_) { near_ = q.prog; behind = k; } }
		if (static_cast<int>(far_ / track.Length()) > cuts) { cuts++; if (ahead > 1 && ahead > Grid - 1 - cuts && behind >= 0) { Racer& q = r[static_cast<size_t>(behind)]; q.wrecked = q.cut = true; q.nosOn = false; dropped.push_back(behind); } }
		int left = 0; for (const Racer& q : r) left += !q.wrecked; if (left == 1 && !r[0].wrecked && r[0].done <= 0) r[0].done = time;
	}
	if (meet == Meet::Takedown) { int left = 0; for (size_t k = 1; k < r.size(); k++) left += !r[k].wrecked; if ((left == 0 || time >= TakedownTime) && !r[0].wrecked && r[0].done <= 0) { r[0].done = time; for (size_t k = 1; k < r.size(); k++) if (!r[k].wrecked) r[k].done = time - .01 * static_cast<double>(k); } }
	double end = 0; for (size_t k = 1; k < r.size(); k++) end = std::max(end, r[k].done > 0 ? r[k].done : r[k].wrecked ? 0 : 1e9);
	if (r[0].wrecked) out += dt;
	over = r[0].done > 0 || out > 1.5 || (end > 0 && time > end + 20) || time > 400;
}
// flat out is fine for a healthy car; nitrous on top of it, or a crushed front end, is not
void CircuitSim::Heat(double dt) {
	Racer& me = r[0]; if (me.wrecked || me.done > 0) return;
	const double rpm = StreetRevs(me), cool = (engine.cool + engine.coolRevs * rpm + (temp > 95 ? engine.coolHot : 0)) * (1 - .35 * me.dent[0]);
	const double h = -7 * (temp - 80) / 40 * cool + ((input.gas ? 2.6 + 2 * rpm * rpm : .8) + (me.nosOn ? 8 : 0)) * std::min(1.35, engine.heat * engine.rev / 8000);
	temp = std::max(80.0, std::min(135.0, temp + h * dt)); cook = temp >= 115 ? cook + dt : std::max(0.0, cook - .5 * dt);
	if (cook >= 4) { blown = me.wrecked = true; me.nosOn = false; Crash c; c.x = me.x; c.y = me.y; c.wreck = true; crashes.push_back(c); }
}
std::array<int, Grid> CircuitSim::Standing() const {
	std::array<int, Grid> o = {0, 1, 2, 3}; std::stable_sort(o.begin(), o.end(), [&](int a, int b) { const Racer &p = r[static_cast<size_t>(a)], &q = r[static_cast<size_t>(b)]; if (p.wrecked != q.wrecked) return q.wrecked; const double x = p.done > 0 ? p.done : 1e9, y = q.done > 0 ? q.done : 1e9; return x != y ? x < y : p.prog > q.prog; }); return o;
}
int CircuitSim::Lap() const { return std::max(1, std::min(laps, static_cast<int>(std::floor(r[0].prog / track.Length())) + 1)); }
bool CircuitSim::WrongWay() const { const Racer& y = r[0]; return time > 0 && ((y.prog < 0 && time > 6) || (std::cos(y.a - track.Heading(y.idx)) < -.3 && y.v > 30)); }

/* ---- money and wear ---- */
std::string Career::ShowLock(int i) {
	if (i < 0 || i >= static_cast<int>(Shows.size())) return "Closed"; const ShowDef& d = Shows[static_cast<size_t>(i)]; if (S.fame < ShowFame) return "Fame " + std::to_string(RoundInt(ShowFame)); S.medals.resize(Shows.size(), 0); if (i > 0 && !S.medals[static_cast<size_t>(i) - 1]) return "Medal first in\n" + std::string(Shows[static_cast<size_t>(i) - 1].n);
	if (CupLock()) return "Tournament running"; if (Broken(Car())) return "Repair first"; if (Cars[static_cast<size_t>(S.car)].brand == "black") return "No black\nmarket cars"; return S.cash < d.fee ? "Need " + Money(d.fee) : "";
}
bool Career::PayShow(int i) { ride = -1; if (!ShowLock(i).empty()) return false; const ShowDef& d = Shows[static_cast<size_t>(i)]; if (!MayRace(d.drag ? RaceHours[4] * Distances[d.place].hours : CircuitHours, Car())) return false; S.cash -= d.fee; showing = i; return true; }
int Career::Medal(int i, double time) const { if (i < 0 || i >= static_cast<int>(Shows.size()) || time <= 0) return 0; const ShowDef& d = Shows[static_cast<size_t>(i)]; return time <= d.time[0] ? 3 : time <= d.time[1] ? 2 : time <= d.time[2] ? 1 : 0; }
// what a run was worth; closes the event
std::string Career::ShowPay(int i, double time, bool out, int car) {
	showing = -1; if (i < 0 || i >= static_cast<int>(Shows.size())) return ""; const size_t k = static_cast<size_t>(i); const ShowDef& d = Shows[k]; S.medals.resize(Shows.size(), 0); S.showBest.resize(Shows.size(), 0); const int medal = out ? 0 : Medal(i, time); const double share[4] = {0, .3, .55, 1}; std::string text; const bool better = medal > S.medals[k];
	const int pay = Earn(d.purse * share[medal] * (better ? 1 : .35) * Boost(car)); S.cash += pay; if (CarState* c = Owned(car)) c->earned += pay; if (medal) text = "Prize " + Money(pay) + (better ? "" : " (you already hold this medal)"); else text = out ? "No prize" : "Bronze needed " + Fixed(d.time[2], 2) + "s";
	if (!out && (S.showBest[k] <= 0 || time < S.showBest[k])) { S.showBest[k] = time; text += "\nYour best time here"; } if (better) S.medals[k] = medal; if (medal && better && k + 1 < Shows.size() && S.medals[k + 1] == 0) text += "\nUnlocked: " + std::string(Shows[k + 1].n);
	Fame(medal == 3 ? 6 : medal == 2 ? 4 : medal == 1 ? 2 : -2); text += DealRace(car); text += Feel(medal == 3 ? 16 : medal ? 8 : -8, medal ? "won a medal at a sponsor race" : "missed out at a sponsor race"); Gain(out ? 0 : 60 + 80 * medal, text); return text;
}
std::string Career::CircuitLock(int i) { if (Circuits[static_cast<size_t>(i)].meet == Meet::Show) return ShowLock(showing); CarState& c = Ride(); const int fee = CircuitFee(i, ClassOf(c)), lv = Circuits[static_cast<size_t>(i)].lv; if (Lv() < lv) return "Level " + std::to_string(lv); if (Broken(c)) return ride >= 0 ? "Car broken down" : "Repair first"; return S.cash < fee ? "Need " + Money(fee) : ""; }
bool Career::PayCircuit(int i) { if (Circuits[static_cast<size_t>(i)].meet == Meet::Show) return showing >= 0 && !Shows[static_cast<size_t>(showing)].drag && Shows[static_cast<size_t>(showing)].place == i && PayShow(showing); if (CupLock() || !CircuitLock(i).empty() || !MayRace(CircuitHours, Ride())) return false; S.cash -= CircuitFee(i, ClassOf(Ride())); return true; }
RaceResult Career::FinishCircuit(CircuitSim& R, bool forfeit) {
	Racer& y = R.r[0]; const int i = R.circuit; const auto order = R.Standing(); int place = forfeit || y.wrecked ? 3 : static_cast<int>(std::find(order.begin(), order.end(), 0) - order.begin());
	const bool win = place == 0; const int pay = forfeit || y.wrecked ? 0 : Earn(CircuitPrize(i, R.tier, place) * (ride < 0 ? Boost(R.car->id) : 1)), downs = forfeit ? 0 : R.takedowns, loot = downs * Earn(Prize(R.tier, 0) * .4); const double lost = 100 - y.hp; S.cash += pay + loot;
	if (!forfeit) for (Racer& q : R.r) if (q.done <= 0 && !q.wrecked && q.prog > 0 && &q != &y) q.done = R.time + (R.track.Length() * R.laps - q.prog) * R.time / q.prog; // project the ones still out there
	if (R.meet == Meet::Show) { // the clock decides, not the place
		S.cash -= loot; CarState& own = *R.car; own.body = y.dent; const bool out_ = forfeit || y.wrecked || y.done <= 0, went = R.time > 5; const int show = showing, medal = out_ ? 0 : Medal(show, y.done); const double worn = Level_().wreck; if (went) { own.dEngine = std::min(100.0, own.dEngine + (R.blown ? 60 : 9) * worn + lost * .3); own.dTrans = std::min(100.0, own.dTrans + 6 * worn + lost * .15); own.dTires = std::min(100.0, own.dTires + 12 * worn + lost * .25); } own.races++; if (medal) own.wins++; own.meters += std::max(0.0, y.prog) * .25;
		RaceResult g; g.win = medal > 0; g.title = R.blown ? "DNF: ENGINE BLOWN" : y.wrecked ? "DNF: WRECKED" : out_ ? "YOU PULLED OUT" : medal == 3 ? "GOLD!" : medal == 2 ? "SILVER!" : medal == 1 ? "BRONZE!" : "NO MEDAL"; g.text = Circuits[static_cast<size_t>(i)].n + (out_ ? std::string() : "   |   " + Fixed(y.done, 2) + "s") + "\n" + ShowPay(show, y.done, out_, own.id); if (R.time > 0) g.text += AfterRace(4, false, CircuitHours); return g;
	}
	CarState& c = *R.car; c.body = y.dent; const bool ran = R.time > 5; const double k = Level_().wreck; const int e = RoundInt(((R.blown ? 60 : 0) + (ran ? RoundInt(10 * y.h.vmax / 400) : 0) + RoundInt(lost * .35)) * k), g = RoundInt(((ran ? 7 : 0) + RoundInt(lost * .2)) * k), w = RoundInt(((ran ? 14 : 0) + RoundInt(lost * .3)) * k);
	c.dEngine = std::min(100.0, c.dEngine + e); c.dTrans = std::min(100.0, c.dTrans + g); c.dTires = std::min(100.0, c.dTires + w);
	c.races++; if (win) c.wins++; c.meters += std::max(0.0, y.prog) * .25; c.earned += pay + loot;
	const int base[4] = {70 + RoundInt(35 * Circuits[static_cast<size_t>(i)].worth), 35, 20, 15}, moods[4] = {12, 3, -6, -10}; const int gain = base[place] + 15 * downs;
	const char* const nth[4] = {"1st", "2nd", "3rd", "4th"}; RaceResult o; o.win = win; o.title = R.blown ? "DNF: ENGINE BLOWN" : y.cut ? "ELIMINATED" : y.wrecked ? "DNF: WRECKED" : forfeit ? "YOU PULLED OUT" : win ? "YOU WIN!" : std::string("YOU FINISHED ") + nth[place];
	o.text = Circuits[static_cast<size_t>(i)].n + (y.done > 0 ? "   |   " + Fixed(y.done, 2) + "s" : "") + "\nPrize " + Money(pay);
	if (downs) o.text += "\n" + std::to_string(downs) + (downs > 1 ? " rivals" : " rival") + " wrecked: +" + Money(loot);
	Fame(win ? 4 : forfeit || y.wrecked ? -2 : place == 1 ? 1 : 0); if (ride < 0 && R.time > 0) o.text += DealRace(c.id); o.text += Feel(moods[place], win ? "won a street circuit" : "lost a street circuit"); if (ran) o.text += Police(R.tier, Cars[static_cast<size_t>(c.id)].brand == "black"); Gain(gain, o.text); if (R.time > 0) o.text += AfterRace(R.tier, false, CircuitHours);
	o.text += "\nWear: engine -" + std::to_string(e) + "%, gearbox -" + std::to_string(g) + "%, tires -" + std::to_string(w) + "%" + (lost >= .5 ? " (crash damage " + std::to_string(RoundInt(lost)) + "%)" : ""); if (LostWheels(y.lost)) o.text += "\nYou lost a wheel. Repair the car before the next race.";
	if (ride >= 0 && ride < static_cast<int>(S.life.stolen.size()) && ran && Luck() < .15) { const std::string n = Cars[static_cast<size_t>(c.id)].n; S.life.stolen.erase(S.life.stolen.begin() + ride); ride = -1; o.text += "\nPolice recognized the stolen " + n + " and impounded it." + Arrest(2 + static_cast<int>(Luck() * 3), "caught in a stolen car"); } return o;
}
}
