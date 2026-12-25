#include "QmlRules.h"
#include "QmlLife.h"
#include "QmlStyle.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <sstream>

namespace QML {
const char* const TierNames[5] = {"D", "C", "B", "A", "S"};
const char* const TierCols[5] = {"#9aa4b2", "#3ddc84", "#4db5ff", "#c28bff", "#ffb020"};
const char* const Quality[5] = {"Street", "Sport", "Pro", "Race", "Elite"};

namespace {
const double Pie = 3.14159265358979323846, Scale = .65;
const int UCost[5] = {160, 450, 1300, 3400, 9000}, Purse[5] = {900, 2400, 6500, 17000, 45000};
const double StageMul[5] = {.6, .9, 1.2, 1.5, 1.8}, RivalUp[LadderRaces] = {0, .5, 1, 1.5, 2, 2.4}, Skill[LadderRaces] = {.25, .4, .52, .66, .8, .92}, PrizeMul[LadderRaces] = {1, 1.12, 1.26, 1.42, 1.62, 2.5};
const int ClassMin[5] = {0, 290, 480, 660, 960}, StageLv[5] = {0, 1, 2, 4, 6};
template <class T> bool Has(const std::vector<T>& l, const T& v) { return std::find(l.begin(), l.end(), v) != l.end(); }
}

int RoundInt(double v) { return static_cast<int>(std::floor(v + .5)); }
int PartIndex(const std::string& id) { for (size_t i = 0; i < Parts.size(); i++) if (Parts[i].id == id) return static_cast<int>(i); return -1; }
const EngineDef* FindEngine(const std::string& id) {
	for (const EngineDef& e : Engines) if (e.id == id) return &e;
	if (id.compare(0, 6, "stock:") != 0) return nullptr;
	static const std::vector<EngineDef> own = [] { std::vector<EngineDef> l; for (size_t i = 0; i < Cars.size(); i++) { const CarDef& c = Cars[i]; l.push_back({"stock:" + std::to_string(i), c.engName, c.brand, c.engL, static_cast<double>(c.hp), c.engKg, 1, RoundInt(c.hp * (8 + c.hp / 25.0) / 50) * 50}); } return l; }();
	const long n = std::strtol(id.c_str() + 6, nullptr, 10); return n >= 0 && n < static_cast<long>(own.size()) ? &own[static_cast<size_t>(n)] : nullptr;
}
const DriveDef& FindDrive(const std::string& id) { for (const DriveDef& d : Drives) if (d.id == id) return d; return Drives[0]; }
const std::vector<PipeDial> PipeDials = {
	{"Muffler", "The biggest change to how loud and raw it is.", {"Factory", "Turbo muffler", "Chambered", "Glasspack", "Straight pipe"}},
	{"Pipe size", "Bigger pipe gives a deeper note.", {"Factory", "2.5 inch", "3 inch", "4 inch"}},
	{"Crossover", "For V6 engines and up. An H pipe thumps, an X pipe smooths and sharpens, true duals chop.", {"Factory", "H pipe", "X pipe", "True duals"}},
	{"Pops and crackle", "What happens when you lift off.", {"Factory", "Off", "Some", "Lots"}}};
const std::vector<WheelSize> WheelSizes = {
	{"Stock -1 in", -1, .975f, .67f, -4, 1.02}, {"Stock", 0, 1, .73f, 0, 1}, {"+2 in", 2, 1.02f, .785f, 9, .988}, {"+4 in", 4, 1.045f, .835f, 19, .97}, {"+6 in", 6, 1.07f, .875f, 30, .948}};
const std::vector<TankDef> Tanks = {{"Single bottle", "The one that comes with the kit", 1, 0, 0, 1}, {"Twin bottles", "Lasts 1.6 times as long. +8 kg", 1.6, 8, 1.2, 2}, {"Triple rack", "Lasts 2.3 times as long. +16 kg", 2.3, 16, 2.4, 4}, {"Quad race tanks", "Lasts 3.2 times as long. +28 kg", 3.2, 28, 4.5, 7}};
const std::vector<TireWall> TireWalls = {
	{"25 series\nstretched", .6f, .95, 1.055, -5}, {"35 series\nlow", .8f, .978, 1.028, -2}, {"45 series\nstock", 1, 1, 1, 0}, {"55 series\ntall", 1.28f, 1.022, .974, 3}, {"70 series\ndrag", 1.58f, 1.045, .94, 6}};
const std::vector<RideHeight> RideHeights = {
	{"Slammed", -.085f, 0, .972, .945, .84}, {"Lowered", -.045f, 0, .99, .972, .92}, {"Stock", 0, 0, 1, 1, 1}, {"Raised", .075f, 6, 1.004, 1.04, 1.09}, {"Lifted", .16f, 22, .988, 1.095, 1.18}};
double Breath(double rpm) {
	if (rpm >= .65) return .6 + .4 * std::max(0.0, 1 - std::abs(rpm - .85) / .6);
	return std::max(0.0, rpm * (1.3633 - 3.0 * (rpm - .55) * (rpm - .55))); // below that, torque swells gently and power climbs to meet it
}
double Manners(const Spec& s, double rpm) { const double t = std::max(0.0, std::min(1.0, (rpm - .65) / .2)), up = t * t * (3 - 2 * t); return s.low * (1 - s.lag) * (1 - up) + s.high * up; }
double EngineHp(const Spec& s, double rpm) { return s.P / 746 * Breath(rpm) * Manners(s, rpm); }
std::vector<int> StockTune() { std::vector<int> t; for (const TuneDef& d : Tunes) t.push_back(d.def); return t; }
std::string DriveOf(const CarState& c) { return c.dt.empty() ? Cars[c.id].dt : c.dt; }
double Litres(const CarState& c) { const EngineDef* e = FindEngine(c.eng); return e ? e->l : Cars[c.id].engL; }
std::string EngineName(const CarState& c) { const EngineDef* e = FindEngine(c.eng); return e ? e->n : Cars[c.id].engName; }

/* ---- car stats ---- */
// stock = true ignores tuning, which is how a car's class is judged
EngineKind KindOf(const CarState& s) {
	const std::string name = EngineName(s); const auto Has_ = [&](const char* w) { return name.find(w) != std::string::npos; }; EngineKind k;
	k.flat = Has_("Boxer") || Has_("flat-12"); k.vee = !k.flat && !Has_("Single") && !Has_("I3") && !Has_("I4") && !Has_("I6") && !Has_("Slant");
	k.cyl = Has_("Single") ? 1 : Has_("V-Twin") ? 2 : Has_("V12") || Has_("flat-12") ? 12 : Has_("V10") ? 10 : Has_("V6") || Has_("I6") || Has_("Slant") ? 6 : Has_("I4") || Has_("Boxer") ? 4 : Has_("I3") ? 3 : 8; const bool boost = s.up[static_cast<size_t>(PartIndex("turbo"))] > 0;
	k.twostroke = Has_("Two-stroke"); k.diesel = Has_("diesel"); k.plane = Has_("lat-plane"); k.blown = Has_("upercharged") || Has_("SC ") || Has_("Blown") || (boost && s.super); k.turbo = !k.blown && (Has_("TT") || Has_("Turbo") || Has_("turbo") || k.diesel || boost); return k;
}
Spec Build(const CarState& car, bool stock) {
	std::map<std::string, double> up;
	for (size_t i = 0; i < Parts.size(); i++) up[Parts[i].id] = car.up[i] * Scale;
	Spec m; const CarDef& c = Cars[car.id]; double power = 1, grip = 1, fd = 1, gt = 1.03, mw = 0, shot = 1, last = 1, warm = 1, refill = 1;
	const std::map<std::string, double*> knobs = {{"power", &power}, {"grip", &grip}, {"fd", &fd}, {"drag", &m.drag}, {"low", &m.low}, {"high", &m.high}, {"heat", &m.heat}, {"wear", &m.wear}, {"tireWear", &m.tireWear}, {"squat", &m.squat}, {"nosMul", &shot}, {"nosLast", &last}, {"nosWarm", &warm}, {"nosRate", &refill}};
	const std::map<std::string, double*> sets = {{"launch0", &m.launch0}, {"launch1", &m.launch1}, {"g1", &m.g1}, {"gt", &gt}, {"barCap", &m.barCap}, {"nosPow", &m.nosPow}, {"nosTime", &m.nosTime}, {"nosHeat", &m.nosHeat}};
	m.wear = 1 - .03 * up["rods"];
	for (size_t i = 0; i < Tunes.size(); i++) {
		const TuneDef& t = Tunes[i];
		if (!t.part.empty() && !(t.part == "bar" ? car.bar : up[t.part] > 0)) continue;
		for (const Mod& o : t.opts[stock ? t.def : car.tune[i]].mods) {
			const auto k = knobs.find(o.k); if (k != knobs.end()) { *k->second *= o.v; continue; }
			const auto s = sets.find(o.k); if (s != sets.end()) *s->second = o.v;
		}
	}
	for (size_t i = 0; i < MatKeys.size(); i++) {
		if (MatKeys[i] == "cam" && up["cam"] <= 0) continue;
		const MatDef& x = Mats[i][car.mat[i]]; power *= x.pow; mw += x.kg; m.wear *= x.wear; m.heat *= x.heat;
	}
	const FuelDef& fu = Fuels[car.fuel]; power *= fu.pow; m.low *= fu.low; m.high *= fu.high; m.heat *= fu.heat; m.wear *= 1 - .02 * up["block"];
	const RadiatorDef& ra = Radiators[static_cast<size_t>(car.rad)]; const FanDef& fa = Fans[static_cast<size_t>(car.fan)]; m.cool = ra.cool * fa.cool; m.coolRevs = ra.cool * fa.revs; m.coolHot = ra.cool * fa.hot; power *= fa.pow; mw += ra.kg + fa.kg;
	grip *= (1 + .01 * up["chassis"]) * (1 + .01 * up["susp"]); m.turn *= 1 + .015 * up["susp"]; m.stop = 1 + .12 * up["brakes"]; mw += car.chute * 6; mw += car.bar ? 9 : 0; mw -= c.kg * .008 * up["chassis"];
	const DriveDef &dv = FindDrive(DriveOf(car)), &d0 = FindDrive(c.dt);
	grip *= dv.grip / d0.grip; mw += dv.kg - d0.kg + (car.autoBox ? 20 : 0); power *= dv.eff / d0.eff * (car.autoBox ? .985 : 1); m.lift = dv.lift; m.autoBox = car.autoBox;
	if (car.autoBox) { m.launch0 -= .04; m.launch1 += .04; }
	const int gears = stock ? 5 : car.gears; const RevDef& rv = Revs[stock ? 1 : car.rev]; const ShiftDef& sh = Shifts[stock ? 1 : car.shift];
	const EngineDef* eng = FindEngine(car.eng);
	m.P = (eng ? eng->hp : c.hp) * 746 * (1 + .05 * up["engine"]) * (1 + .025 * up["exhaust"]) * (1 + .03 * up["cam"]) * (1 + (car.super ? .045 : .065) * up["turbo"])
		* (1 + .012 * up["crank"]) * (1 + .01 * up["rods"]) * (1 + .018 * up["pistons"]) * (1 + .0045 * up["block"]) * (1 + .009 * up["fuel"]) * power * rv.pow * sh.pow;
	const bool bike = BikeKind(car.id) > 0, quad = BikeKind(car.id) > 3; if (bike) { mw *= c.kg / 1500; m.drag *= quad ? .8 : .62; } // parts for a bike are small, and so is the hole it makes in the air
	const double vmax = std::pow(m.P * .85 / (quad ? .45 * .8 : bike ? .45 * .62 : .45), 1.0 / 3);
	m.kg = (c.kg + mw + (eng ? eng->kg - c.engKg : 0)) * (1 - .035 * up["weight"]) * (1 - .01 * up["exhaust"]);
	m.lag = car.super ? 0 : .03 * up["turbo"];
	m.grip = c.grip * grip * (eng && eng->id.compare(0, 5, "boxer") == 0 ? 1.04 : 1) * (1 + .08 * up["tires"]);
	m.shift = (.32 - .07 * up["gearbox"]) * sh.time; m.rev = rv.rpm; m.lo = .95 - rv.win - .006 * up["cam"] - fu.zone;
	m.bar = car.bar ? m.barCap : 0; m.torque = std::pow(fd, -.06); m.nosPow = 1 + (m.nosPow - 1) * shot; m.nosHeat *= warm; const TankDef& tk = Tanks[static_cast<size_t>(stock ? 0 : car.tank)]; const double one = up["nitro"] * m.nosTime * last; m.nitro = std::floor(one * tk.size * 10 + .5) / 10; m.nosFill = one / 9 * refill; if (one > 0) m.kg += bike ? tk.kg * .3 : tk.kg;
	for (int i = 0; i < gears; i++) m.gears.push_back((m.g1 + (gt - m.g1) * i / (gears - 1)) * vmax * fd);
	if (!stock) { // the stance: heavier or lighter wheels, taller or shorter gearing, and how the weight moves
		const int driven = DriveOf(car) == "fwd" ? 1 : 0; const WheelSize &w = WheelSizes[static_cast<size_t>(car.Size(driven))], &o = WheelSizes[static_cast<size_t>(car.Size(1 - driven))]; const RideHeight& h = RideHeights[static_cast<size_t>(car.ride)];
		m.kg += bike ? 0 : (w.kg + o.kg) / 2 + h.kg; m.grip *= w.grip * h.grip; m.drag *= h.drag; m.squat *= h.squat; m.torque *= std::pow(static_cast<double>(w.tyre), -.5); for (double& g : m.gears) g *= w.tyre;
		// tall sidewalls wrinkle and bite off the line, low ones hold their shape in a corner
		const TireWall &back = TireWalls[static_cast<size_t>(car.wall[driven])], &fore = TireWalls[static_cast<size_t>(car.wall[1 - driven])]; m.grip *= back.launch; m.kg += bike ? 0 : back.kg + fore.kg; m.turn *= (back.corner + fore.corner) / 2 / back.launch;
		// alignment: a leaning tire launches on its edge, but a little lean at the front helps it corner; toe scrubs
		const double tilt = car.camber[driven], nose = car.camber[1]; const auto Help = [](double cant) { return std::max(.82, 1 + .045 * (1 - (cant + 2.5) * (cant + 2.5) / 6.25)); }; m.grip *= std::max(.75, 1 - .0012 * tilt * tilt); m.turn *= Help(nose) * (1 - .016 * car.toe[1]) * (1 + .005 * (car.offset[0] + car.offset[1]) / 2); m.grip *= 1 + .004 * std::max(-1.0, std::min(.8, car.toe[0]));
		const double scrub = std::abs(car.toe[0]) + std::abs(car.toe[1]); m.drag *= (1 + .014 * scrub) * (1 + .0016 * std::max(0.0, car.offset[0] + car.offset[1])); m.tireWear *= 1 + .12 * scrub + .045 * (std::abs(car.camber[0]) + std::abs(car.camber[1])) / 2;
	}
	m.hp = RoundInt(m.P / 746); return m;
}
const std::vector<RadiatorDef> Radiators = {
	{"Stock radiator", "Fine for a stock engine.", 1, 0, 0, 1},
	{"Two-row copper-brass", "The classic heavy-duty swap. Cheap, but heavy.", 1.35, 4, .8, 2},
	{"Three-row aluminum", "Cools better and weighs less than stock.", 1.75, -2, 1.8, 4},
	{"Dual-pass aluminum", "Runs the coolant across the core twice.", 2.25, 0, 3.5, 6},
	{"Race radiator with oil cooler", "Built for full boost and long pulls on the limiter.", 3, 3, 6, 9}};
const std::vector<FanDef> Fans = {
	{"Clutch fan (stock)", "Slips when cool to save power. A steady all-rounder.", 1, 0, 0, 1, 0, 0, 1},
	{"Solid fan", "Bolted straight to the engine: weak at idle, a gale at high rpm. Costs power all the time.", .7, 1.1, 0, .985, -1, .5, 1},
	{"Heavy-duty clutch fan", "Locks up hard once the engine runs warm. Costs a little power.", 1.05, .1, .6, .995, 2, 1, 2},
	{"Electric fan", "No belt drag, so it frees up power, and it cools the same at any rpm.", 1.3, 0, .1, 1.01, 3, 2, 4},
	{"Dual electric fans", "The most air at low rpm, with the power gain. Heavier.", 1.7, 0, .3, 1.014, 6, 4, 7}};
static double Penalty(double d) { return std::max(0.0, d - 20) / 80; }
Spec Worn(const CarState& c) { Spec s = Build(c); if (c.tired > 0 && c.eng.empty()) s.P *= 1 - c.tired; s.P *= 1 - .25 * Penalty(c.dEngine); s.shift *= 1 + .6 * Penalty(c.dTrans); s.grip *= 1 - .25 * Penalty(c.dTires); return s; }
bool Broken(const CarState& c) { return c.dEngine >= 100 || c.dTrans >= 100 || c.dTires >= 100; }
int Rating(const CarState& c) { const Spec s = Build(c, true); return RoundInt(BikeKind(c.id) ? s.hp * 1000 / s.kg : s.hp + 30 * Litres(c)); } // a bike is judged by its power for its weight
int ClassOf(const CarState& c) { const int r = Rating(c); int n = 0; for (int m : ClassMin) if (r >= m) n++; return n - 1; }
int NextClassAt(int cls) { return cls < 4 ? ClassMin[cls + 1] : 0; }

/* ---- prices and levels ---- */
static int BaseCost(const CarState& c) { return UCost[Cars[c.id].tier]; }
int StageCost(const CarState& c, int stage) { return RoundInt(BaseCost(c) * StageMul[stage - 1]); }
int StageLevel(int part, int stage) { return Parts[part].lv + StageLv[stage - 1]; }
int MultCost(const CarState& c, double mult) { return RoundInt(BaseCost(c) * mult); }
int RepairCost(const CarState& c) { return RoundInt((c.body[0] + c.body[1] + c.body[2] + c.body[3]) * .2 * BaseCost(c)) + RoundInt((c.dEngine + c.dTrans + c.dTires) / 100 * BaseCost(c)); }
double Prize(int t, int i) { return Purse[t] * PrizeMul[i]; }
double ClassMod(int t, int cls) { return std::max(.25, 1 + .25 * (t - cls)); }
int Level(int xp, int* into, int* need) { int l = 1, n = 100; while (xp >= n) { xp -= n; l++; n = 100 + 50 * (l - 1); } if (into) *into = xp; if (need) *need = n; return l; }

std::string Fixed(double v, int places) { char b[48]; std::snprintf(b, sizeof b, "%.*f", places, v); return b; }
std::string Money(double v) {
	std::string s = std::to_string(std::abs(static_cast<long long>(std::floor(v + .5)))); for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<size_t>(i), ",");
	return (v < 0 ? "-$" : "$") + s;
}

/* ---- quarter-mile physics ---- */
std::string Launch(Runner& r) {
	const double q = r.rpm; const Spec& s = r.s; const double lift = s.grip * s.squat * std::sqrt(.3 / s.g1) + s.P / s.kg / 600; r.lt = 0;
	r.amp = q >= s.launch0 ? std::min(42.0, std::max(0.0, (lift - .93) * 45) * s.lift * (q > (s.launch0 + s.launch1) / 2 ? 1.15 : .9)) : 0;
	if (q >= s.launch0 && q <= s.launch1) { r.bm = 1.25; r.boost = 1.2; return "PERFECT LAUNCH"; }
	if (q > s.launch1) { r.bm = .7; r.boost = .4 + (q - s.launch1) * 3; return "WHEELSPIN"; }
	r.bm = .65; r.boost = .3 + (s.launch0 - q); return "BOGGED";
}
std::string Shift(Runner& r) {
	if (r.s.autoBox || r.g >= r.s.Top() || r.cut > 0 || r.done > 0) return "";
	const double q = r.rpm; r.g++;
	if (q >= r.s.lo && q <= .95) { r.cut = r.s.shift; r.bm = 1.14; r.boost = 3.2 / r.s.Top(); return "PERFECT SHIFT"; }
	r.cut = r.s.shift * 2; return q < r.s.lo ? "EARLY" : "LATE";
}
void Step(Runner& r, double dt) {
	const Spec& s = r.s; r.t += dt;
	if (s.autoBox && r.cut <= 0 && r.done <= 0 && r.g < s.Top() && r.v / s.gears[r.g] >= .92) { r.g++; r.cut = s.shift; }
	const double q = r.v / s.gears[r.g]; r.rpm = std::max(.2, std::min(1.0, q));
	if (r.g == 0 && r.v < s.gears[0] * .6) r.rpm = .6;
	const double curve = q >= 1 ? 0 : Breath(r.rpm); double m = 1, nm = 1;
	if (r.boost > 0) { r.boost -= dt; m = r.bm; }
	if (r.nosOn && r.nos > 0) { r.nos -= dt; nm = s.nosPow; } else r.nosOn = false;
	double a = std::min(s.grip * 9.81 * (m < 1 ? m : 1), s.P * r.hot * Manners(s, r.rpm) * .85 * nm / (s.kg * std::max(r.v, 8.0))) * curve * std::max(m, 1.0);
	a *= s.torque * (r.g == 0 ? std::pow(.3 / s.g1, .05) : 1); r.ang = 0;
	if (r.amp > 0) {
		r.lt += dt; const double raw = r.amp * std::sin(Pie * std::min(1.0, r.lt / 1.7)); r.ang = s.bar > 0 ? std::min(raw, s.bar) : raw;
		if (r.ang > 14) a *= 1 - (r.ang - 14) * .008; else if (r.ang > 3) a *= 1.02;
		if (r.lt >= 1.7) { if (s.bar <= 0 && r.amp > 22) r.slam = true; r.amp = 0; }
	}
	if (r.cut > 0) { r.cut -= dt; a = 0; }
	a -= .45 * s.drag * r.v * r.v / s.kg;
	const double px = r.x; r.v = std::max(0.0, r.v + a * dt); r.x += r.v * dt;
	if (r.done <= 0 && r.x >= r.finish) r.done = r.t - (r.x - r.finish) / (r.x - px) * dt;
}
void DriveRival(Runner& r) {
	if (r.g < r.s.Top() && r.cut <= 0 && r.rpm >= .99 - .09 * r.skill + (r.g == 0 && r.v < 5 ? 1 : 0)) Shift(r);
	if (r.g >= 2 && r.nos > 0) r.nosOn = true;
}
// rivals use whole-ladder upgrade levels, which can fall between two stages
Runner Rival(int car, int i) {
	CarState c; c.id = car; const double lv = RivalUp[i]; Spec s = Build(c); const CarDef& b = Cars[car];
	s.wear = (1 - .03 * lv) * (1 - .02 * lv);
	s.P = b.hp * 746 * (1 + .05 * lv) * (1 + .025 * lv) * (1 + .03 * lv) * (1 + .065 * lv) * (1 + .012 * lv) * (1 + .01 * lv) * (1 + .018 * lv) * (1 + .0045 * lv) * (1 + .009 * lv);
	const double vmax = std::pow(s.P * .85 / .45, 1.0 / 3);
	s.kg = (b.kg - b.kg * .008 * lv) * (1 - .035 * lv) * (1 - .01 * lv); s.lag = .03 * lv; s.grip = b.grip * (1 + .01 * lv) * (1 + .08 * lv);
	s.shift = .32 - .07 * lv; s.lo = .95 - Revs[1].win - .006 * lv; s.nitro = std::floor(lv * 10 + .5) / 10;
	for (int g = 0; g <= s.Top(); g++) s.gears[g] = (.3 + .73 * g / s.Top()) * vmax;
	s.hp = RoundInt(s.P / 746); Runner r(s); r.skill = Skill[i]; return r;
}
double BestTime(const Spec& sp) {
	Runner r(sp); r.rpm = .63; Launch(r);
	while (r.done <= 0 && r.t < 60) { if (!sp.autoBox && r.cut <= 0 && r.rpm >= (sp.lo + .95) / 2) Shift(r); if (r.g >= 2 && r.nos > 0) r.nosOn = true; Step(r, 1.0 / 240); }
	return r.done;
}

/* ---- one race ---- */
int LostParts(const Dents& b) {
	int out = 0; const double side[2] = {b[2], b[3]}, end[2] = {b[1], b[0]}; for (int k = 0; k < 4; k++) if (end[k / 2] + side[k % 2] >= 1.45 && std::min(end[k / 2], side[k % 2]) >= .5) out |= 1 << k;
	if (b[2] >= .75) out |= 16; if (b[3] >= .75) out |= 32; if (b[0] >= .8) out |= 64; if (b[1] >= .8) out |= 128; return out;
}
int LostWheels(int parts) { return (parts & 1) + (parts >> 1 & 1) + (parts >> 2 & 1) + (parts >> 3 & 1); }
RaceSim::RaceSim(CarState* c, int t, int i, const Spec& mine, const Wager& w) : tier(t), index(i), car(c), me(mine), them(Rival(w.kind == Wager::Pink ? w.car : t, i)), rival(w.kind ? w.name : Rivals[t][i]), wager(w), rivalCar(w.kind == Wager::Pink ? w.car : t), lost(LostParts(c->body)), dent(c->body), rng(std::random_device{}()) { const double g = Venues[w.venue >= 0 && w.venue < 5 ? w.venue : 0].grip; me.s.grip *= g; them.s.grip *= g; me.finish = them.finish = Distances[w.dist >= 0 && w.dist < 3 ? w.dist : 0].metres; }
std::string CleanName(const std::string& s) {
	std::string o; for (char c : s) { if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '\'' || c == '.' || (c == ' ' && !o.empty() && o.back() != ' ')) o += c; if (static_cast<int>(o.size()) >= NameMax) break; }
	while (!o.empty() && o.back() == ' ') o.pop_back(); return o;
}
bool Career::Christen(const std::string& name) { const std::string n = CleanName(name); if (!S.name.empty() || n.empty()) return false; S.name = n; return true; }
bool Career::Rename(const std::string& name) { const std::string n = CleanName(name); if (n.empty() || n == S.name || S.cash < NameFee) return false; S.cash -= NameFee; S.name = n; notice = "The clerk stamps the papers. You are now " + n + "."; return true; }
void RaceSim::DoShift() {
	if (clock <= 0) return;
	std::string m = Shift(me); if (m.empty()) return;
	const double wears[4] = {.8, 1, 1.2, 1.5}; const double wear = wears[std::min(3, std::max(0, car->shift))];
	if (m == "LATE") { hurtTrans += 5 * wear; hurtEngine += 3; }
	if (m == "EARLY") hurtTrans += 3 * wear;
	if (m == "PERFECT SHIFT") { hurtTrans += wear - 1; shifts++; m += " +10 XP"; }
	messages.push_back(m);
}
void RaceSim::DoDownshift() { // back a gear: more pull if the revs have room, an over-rev if they don't
	if (clock <= 0 || me.s.autoBox || me.g <= 0 || me.cut > 0 || me.done > 0) return;
	const double lands = me.v / me.s.gears[static_cast<size_t>(me.g - 1)]; me.g--; me.cut = me.s.shift * .8; me.boost = 0;
	if (lands <= .97) { messages.push_back("DOWNSHIFT"); return; }
	const double past = std::min(1.0, lands - .97); hurtEngine += 4 + 26 * past; hurtTrans += 3 + 14 * past; me.v *= 1 - .05 * std::min(1.0, past * 2); messages.push_back("OVER-REV");
}
void RaceSim::DoNitro() { if (clock <= 0 || dead || me.nosOn || me.s.nitro <= 0) return; if (me.nos >= .5 * me.s.nitro - 1e-6) { me.nosOn = true; messages.push_back("NITROUS"); } else messages.push_back("BOTTLE UNDER HALF"); }
void RaceSim::Tick(double dt, bool gas) {
	if (over) return;
	if (Warming()) { Burnout(dt, gas); return; }
	if (stage.on) { Creep(dt, gas); return; }
	if (clock <= 0) {
		me.rpm = std::max(.15, std::min(1.0, me.rpm + (gas ? .75 : -.9) * dt)); clock += dt;
		if (clock > 0) {
			const double q = me.rpm; const std::string m = Launch(me); perfectLaunch = m == "PERFECT LAUNCH";
			if (m == "WHEELSPIN") { hurtTires += 6 + 40 * (q - me.s.launch1); hurtTrans += 3 + 20 * (q - me.s.launch1); }
			messages.push_back(m + (perfectLaunch ? " +15 XP" : ""));
			them.rpm = .55 - (1 - them.skill) * .14 + std::uniform_real_distribution<double>(0, 1)(rng) * (.1 + (1 - them.skill) * .1); if (!stage.noShow) Launch(them);
		}
	} else {
		const double h = 1.0 / 240; left += dt;
		while (left >= h) { left -= h; if (!stage.noShow) DriveRival(them); if (dead) { me.cut = 1; me.nosOn = false; me.v = std::max(0.0, me.v - 11 * h); } Step(me, h); if (!stage.noShow) Step(them, h); Swerve(h); }
		if (dead) me.rpm = 0;
		if (!me.nosOn && !dead && me.done <= 0) me.nos = std::min(me.s.nitro, me.nos + me.s.nosFill * dt); // the bottle refills while you are not using it, and is ready again at half
		clock += dt;
	}
	Heat(dt);
	if (!dnf.empty()) { over = clock > dnfAt + 2.4; return; }
	over = (me.done > 0 && them.done > 0) || (me.done > 0 && clock > me.done + 1.2) || (them.done > 0 && clock > them.done + 6 + (me.finish / Finish - 1) * 5);
}
void RaceSim::AskToStage() {
	const auto Dice = [&] { return std::uniform_real_distribution<double>(0, 1)(rng); }; stage = Stage(); stage.on = true; me.x = StageFrom; them.x = StageFrom + .4 * Dice(); stage.wait = .4 + 3.2 * Dice(); stage.stop = -.08 + .1 * Dice(); if (Dice() < .03) stage.wait = 99;
}
void RaceSim::Creep(double dt, bool gas) {
	if (!dnf.empty()) { me.rpm = .15; stage.gone += dt; over = stage.gone > 2.6; return; }
	me.rpm += ((gas && !stage.me ? .36 : .15) - me.rpm) * std::min(1.0, 5 * dt);
	if (!stage.me) {
		if (stage.back) { me.v = 0; me.x -= 1.1 * dt; if (me.x < -1.5) stage.back = false; }
		else { me.v = std::max(0.0, std::min(1.5, me.v + (gas ? 1.7 : -3.4) * dt)); me.x += me.v * dt; if (me.x > StageHi) { stage.back = true; me.v = 0; messages.push_back("ROLLED THROUGH: BACKING UP"); } }
		stage.still = me.x >= StageLo && me.x <= StageHi && me.v <= 0 && !gas ? stage.still + dt : 0;
		if (stage.still > .45) { stage.me = true; messages.push_back("GOOD: YOU ARE STAGED"); }
	}
	if (!stage.them && !stage.noShow) { stage.wait -= dt; if (!stage.me && stage.wait > 50 && stage.wait < 87) stage.wait = 0; if (stage.wait <= 0) { const double gap = stage.stop - them.x; them.x += std::min(gap, std::min(1.3, .25 + gap * 1.4) * dt); if (gap < .02) { stage.them = true; messages.push_back("RIVAL STAGED"); } } }
	if (stage.me != (stage.them || stage.noShow)) { stage.left -= dt; if (stage.left <= 0) { if (stage.me) { stage.noShow = true; messages.push_back("RIVAL DID NOT STAGE: DNF"); } else { stage.left = 0; Dnf("NOT STAGED IN TIME"); return; } } }
	if (stage.me && (stage.them || stage.noShow)) { stage.gone += dt; me.x += (0 - me.x) * std::min(1.0, 6 * dt); if (!stage.noShow) them.x += (0 - them.x) * std::min(1.0, 6 * dt); if (stage.gone > .8) { stage.on = false; stage.gone = 0; me.x = 0; me.v = 0; if (!stage.noShow) them.x = 0; } }
}
void RaceSim::Dnf(const std::string& why) { if (!dnf.empty() || me.done > 0) return; dnf = why; dnfAt = clock; messages.push_back(why + ": DNF"); }
void RaceSim::Hit(double amount, const char* what) {
	amount *= tough;
	hp = std::max(0.0, hp - amount); hurtEngine += .35 * amount; hurtTrans += .2 * amount; hurtTires += .3 * amount; hits.push_back(amount); bumped = .5; if (parts) { const int had = LostWheels(lost); lost |= LostParts(dent); rivalLost |= LostParts(rivalDent); if (LostWheels(lost) > had) { messages.push_back("LOST A WHEEL"); hurtTires += 20; } if (LostWheels(lost) > 1) hp = 0; }
	messages.push_back(std::string(what) + " -" + std::to_string(std::max(1, RoundInt(amount))) + "%"); if (hp <= 0 && !dead) { dead = true; Dnf("WRECKED"); }
}
void RaceSim::Swerve(double h) {
	const auto smash = [](Dents& d, int zone, double by) { double& z = d[static_cast<size_t>(zone)]; z = std::min(1.0, z + by / 45); };
	const double v = me.v, turn = me.done > 0 ? 0 : steer; bumped -= h;
	if (const int gone = LostWheels(lost)) { me.v = std::max(0.0, me.v - (me.v > 22 ? 9 : 2) * gone * h); yaw += ((lost & 10 ? .05 : 0) - (lost & 5 ? .05 : 0)) * std::min(1.0, v / 10) * h; } // drags towards the missing corner
	yaw += turn * std::min(.55, 4.2 / std::max(v, 4.0)) * std::min(1.0, v / 4) * h; if (std::abs(turn) < .05) yaw -= yaw * std::min(1.0, 2.5 * h); // lets go, runs straight
	side += v * std::sin(yaw) * h; const double push = std::abs(v * std::sin(yaw));
	if (side > WallAt || side < FarWallAt) {
		const double way = side > 0 ? 1 : -1; side = side > 0 ? WallAt : FarWallAt;
		if (yaw * way > 0) { if (push > .6 && bumped <= 0) { const double a = push * 5.5 + v * .1; smash(dent, way > 0 ? 3 : 2, a * 1.6); smash(dent, 0, a * .7); me.v *= std::max(.6, 1 - .05 * push); Hit(a, "WALL"); } yaw *= -.35; }
		me.v = std::max(0.0, me.v - 7 * h);
	}
	if (side < LineAt) Dnf("CROSSED THE LINE");
	const double along = me.x - them.x, across = 2 * LaneMid + side - rivalSide;
	if (std::abs(along) < 4.2 && std::abs(across) < 1.85) { // door to door with the rival
		const double way = across > 0 ? 1 : -1, deep = 1.85 - std::abs(across); side += way * deep / 2; rivalSide = std::max(-WallAt, rivalSide - way * deep / 2);
		if (bumped <= 0 && push > .4) { const double a = push * 5.5 + 3; smash(dent, way > 0 ? 2 : 3, a * 1.7); smash(rivalDent, way > 0 ? 3 : 2, a * 2); if (along < -2) { smash(dent, 0, a); smash(rivalDent, 1, a); } me.v *= .93; them.v *= .88; Hit(a, "HIT"); }
		yaw *= yaw * way < 0 ? -.3 : 1;
	}
}
void RaceSim::Burnout(double dt, bool gas) {
	if (settle > 0) { settle -= dt; me.rpm = std::max(.15, me.rpm - .9 * dt); return; }
	burn -= dt;
	if (gas) { tire = std::min(1.0, tire + (.28 + .25 * tire) * dt); me.rpm = std::min(.88 + .03 * std::sin(burn * 23), me.rpm + 2.2 * dt); }
	else { const bool lit = tire > .12; tire = std::max(0.0, tire - .06 * dt); me.rpm = std::max(.15, me.rpm - 1.2 * dt); if (lit) burn = 0; }
	if (tire >= 1) burn = 0;
	if (burn <= 0) EndBurnout();
}
void RaceSim::EndBurnout() {
	burn = 0; settle = 1;
	if (tire > BurnHi) { me.s.grip *= .95; hurtTires += 4; messages.push_back("TIRES OVERHEATED"); }
	else if (tire >= BurnBest0 && tire <= BurnBest1) { me.s.grip *= 1.07; burnXp = 15; messages.push_back("PERFECT BURNOUT +15 XP"); }
	else if (tire >= BurnLo) { me.s.grip *= 1.05; burnXp = 5; messages.push_back("GOOD BURNOUT +5 XP"); }
	else if (tire >= .3) { me.s.grip *= 1.02; messages.push_back("TIRES WARM"); }
	else messages.push_back("COLD TIRES");
}
void RaceSim::Heat(double dt) {
	double h = -7 * (temp - 80) / 40 * (me.s.cool + me.s.coolRevs * me.rpm + (temp > 95 ? me.s.coolHot : 0));
	const double pace = me.finish > Finish ? .55 : 1; // a long pull is mostly flat out, so the gauge climbs more gently
	if (me.rpm >= .96 && me.done <= 0 && (me.g < me.s.Top() || me.rpm >= .995)) h += 17 * pace * me.s.heat * me.s.rev / 8000; else if (me.rpm > .75) h += 4 * pace * me.s.heat * me.s.rev / 8000;
	if (clock > 0 && me.nosOn) h += me.s.nosHeat;
	temp = std::max(80.0, std::min(135.0, temp + h * dt));
	if (temp >= 115) { if (!cooked) { cooked = true; messages.push_back("OVERHEATING"); } hurtEngine += 4 * dt; }
	const double before = cook; cook = temp >= 115 && !dead ? cook + dt : std::max(0.0, cook - .5 * dt);
	if (before < 1.2 && cook >= 1.2) messages.push_back("ENGINE ABOUT TO BLOW");
	if (cook >= BlowTime && !dead && me.done <= 0) { dead = blown = true; hurtEngine += 60; Dnf("ENGINE BLOWN"); }
	me.hot = temp >= 115 ? .75 : 1;
	if (me.slam && !slammed) { slammed = true; hurtEngine += 4; hurtTrans += 5; messages.push_back("HARD LANDING"); }
	if (me.ang > 9 && !wheelied) { wheelied = true; messages.push_back("WHEELIE!"); }
}

/* ---- money, progress and purchases ---- */
CarState* Career::Owned(int id) { for (CarState& c : S.own) if (c.id == id) return &c; return nullptr; }
CarState& Career::Car() { CarState* c = Owned(S.car); return c ? *c : S.own[0]; }
bool Career::Pay(int cost, int level) { if (S.cash < cost || Lv() < level) return false; S.cash -= cost; return true; }
std::string Career::CarLock(int id) const {
	const CarDef& c = Cars[id]; std::string why = Lv() < c.lv ? "Level " + std::to_string(c.lv) : "";
	if (!TierOpen(c.tier)) why += (why.empty() ? "" : " + ") + std::string(TierNames[c.tier - 1]) + " boss";
	return why;
}
bool Career::TakeCar(int id) {
	if (SeriesOn() && id != S.bossCar && SeriesLock()) return false;
	if (!Owned(id)) { if (Cars[id].brand == "black" || !CarLock(id).empty() || !Pay(Cars[id].price, 1)) return false; CarState c; c.id = id; S.own.push_back(c); }
	S.car = id; return true;
}
bool Career::BuyStage(int part) { CarState& c = Car(); if (Held(part)) { notice = std::string(Sponsors[S.deal].name) + " fitted that one. It stays as it is until the contract ends."; return false; } const int n = c.up[part] + 1; if (n > MaxStage || !Pay(StageCost(c, n), StageLevel(part, n))) return false; c.up[part] = n; return true; }
static const char* const EngineParts[7] = {"engine", "cam", "turbo", "crank", "rods", "pistons", "block"};
static bool OfEngine(const std::string& key) { for (const char* p : EngineParts) if (key == p) return true; return key == "fuel" || key == "bore" || key == "stroke"; }
bool Career::Swappable() {
	if (DealOn() && S.car == S.dealCar) for (size_t i = 0; i < Parts.size(); i++) if (OfEngine(Parts[i].id) && Held(static_cast<int>(i))) { notice = "Your sponsor holds you to the engine that is in there."; return false; }
	if (BikeKind(S.car)) { notice = "This engine is part of the frame, so it stays put. Upgrade it instead."; return false; }
	if (static_cast<int>(S.motors.size()) >= MostMotors) { notice = "The engine room is full. Sell an engine first."; return false; } return true;
}
// takes the engine out with everything bolted to it; the car is left with bare mounts for the next one
void Career::StoreMotor() {
	CarState& c = Car(); CarState m; m.id = c.id; m.eng = c.eng; if (m.eng.compare(0, 6, "stock:") == 0) { m.id = std::max(0, std::min(static_cast<int>(Cars.size()) - 1, std::atoi(m.eng.c_str() + 6))); m.eng.clear(); }
	for (size_t i = 0; i < Parts.size(); i++) if (OfEngine(Parts[i].id)) std::swap(m.up[i], c.up[i]);
	for (size_t i = 0; i < MatKeys.size(); i++) if (OfEngine(MatKeys[i])) std::swap(m.mat[i], c.mat[i]);
	for (auto it = c.mats.begin(); it != c.mats.end();) if (OfEngine(it->substr(0, it->find(':')))) { m.mats.push_back(*it); it = c.mats.erase(it); } else ++it;
	const std::vector<int> def = StockTune(); for (size_t i = 0; i < Tunes.size(); i++) if (OfEngine(Tunes[i].part)) { m.tune[i] = c.tune[i]; c.tune[i] = def[i]; }
	std::swap(m.fuels, c.fuels); std::swap(m.fuel, c.fuel); std::swap(m.super, c.super); std::swap(m.dEngine, c.dEngine); m.tired = c.tired; c.tired = 0; S.motors.push_back(m);
}
void Career::DropIn(const CarState& m) {
	CarState& c = Car(); c.eng = m.eng.empty() ? (m.id == c.id ? "" : "stock:" + std::to_string(m.id)) : m.eng; for (size_t i = 0; i < Parts.size(); i++) if (OfEngine(Parts[i].id)) c.up[i] = m.up[i]; for (size_t i = 0; i < MatKeys.size(); i++) if (OfEngine(MatKeys[i])) c.mat[i] = m.mat[i]; c.mats.insert(c.mats.end(), m.mats.begin(), m.mats.end()); for (size_t i = 0; i < Tunes.size(); i++) if (OfEngine(Tunes[i].part)) c.tune[i] = m.tune[i]; c.fuels = m.fuels; c.fuel = m.fuel; c.super = m.super; c.dEngine = m.dEngine; c.tired = m.tired;
	if (c.kit.size() > static_cast<size_t>(BlowerKit) && c.kit[BlowerKit] > 0 && !KindOf(c).blown) c.kit[BlowerKit] = 0; // the blower went with the other engine
}
int Career::OwnMotor() const { for (size_t i = 0; i < S.motors.size(); i++) if (S.motors[i].eng.empty() && S.motors[i].id == S.car) return static_cast<int>(i); return -1; }
bool Career::FitEngine(const std::string& id) {
	const std::string want = id.empty() ? "stock:" + std::to_string(Car().id) : id; if (id.empty() && Car().eng.empty()) return false; const int own = id.empty() ? OwnMotor() : -1; if (own >= 0) return FitMotor(own);
	const EngineDef* e = FindEngine(want); if (!e || !Swappable() || !Pay(e->price, e->lv)) return false; StoreMotor(); CarState fresh; fresh.id = Car().id; fresh.eng = id; DropIn(fresh); notice = "The " + EngineName(Car()) + " is in. The old engine is on a stand in the engine room, upgrades and all."; return true;
}
bool Career::FitMotor(int i) {
	if (i < 0 || i >= static_cast<int>(S.motors.size())) return false; const CarState m = S.motors[static_cast<size_t>(i)]; S.motors.erase(S.motors.begin() + i); if (!Swappable()) { S.motors.insert(S.motors.begin() + i, m); return false; }
	StoreMotor(); DropIn(m); notice = "Swapped. The " + EngineName(Car()) + " went in with all its upgrades."; return true;
}
int Career::MotorValue(const CarState& m) const { const EngineDef* e = FindEngine(m.eng.empty() ? "stock:" + std::to_string(m.id) : m.eng); double parts = 0; for (int n : m.up) for (int s = 1; s <= n; s++) parts += StageCost(m, s); return RoundInt(((e ? e->price : 0) * .45 + parts * .35) * (1 - m.dEngine / 150) * (1 - m.tired) / 10) * 10; }
bool Career::SellMotor(int i) { if (i < 0 || i >= static_cast<int>(S.motors.size())) return false; const CarState& m = S.motors[static_cast<size_t>(i)]; const int v = MotorValue(m); notice = "Sold the " + EngineName(m) + " for " + Money(v) + "."; S.cash += v; S.motors.erase(S.motors.begin() + i); return true; }
bool Career::FitDrive(const std::string& id) { CarState& c = Car(); if (id != Cars[c.id].dt && !Has(c.dts, id)) { const DriveDef& d = FindDrive(id); if (!Pay(MultCost(c, d.mult), d.lv)) return false; c.dts.push_back(id); } c.dt = id; return true; }
bool Career::FitAuto(bool on) { CarState& c = Car(); if (on && !c.hasAuto) { if (!Pay(MultCost(c, 4), 3)) return false; c.hasAuto = true; } c.autoBox = on; return true; }
bool Career::ToggleBar() { CarState& c = Car(); if (!c.hasBar) { if (!Pay(MultCost(c, 3), 4)) return false; c.hasBar = c.bar = true; } else c.bar = !c.bar; return true; }
bool Career::FitChute(int i) { CarState& c = Car(); if (i > 0 && BikeKind(c.id)) { notice = "There is nowhere to pack a parachute on this one."; return false; } if (i > c.chutes) { if (!Pay(MultCost(c, i > 1 ? 3.5 : 2), i > 1 ? 6 : 3)) return false; c.chutes = i; } c.chute = i; return true; }
bool Career::FitRadiator(int i) { CarState& c = Car(); if (i > 0 && !Has(c.rads, i)) { const RadiatorDef& d = Radiators[static_cast<size_t>(i)]; if (!Pay(MultCost(c, d.mult), d.lv)) return false; c.rads.push_back(i); } c.rad = i; return true; }
bool Career::FitFan(int i) { CarState& c = Car(); if (i > 0 && !Has(c.fans, i)) { const FanDef& d = Fans[static_cast<size_t>(i)]; if (!Pay(MultCost(c, d.mult), d.lv)) return false; c.fans.push_back(i); } c.fan = i; return true; }
bool Career::FitFuel(int i) { CarState& c = Car(); if (i > 0 && !Has(c.fuels, i)) { if (!Pay(MultCost(c, Fuels[i].mult), Fuels[i].lv)) return false; c.fuels.push_back(i); } c.fuel = i; return true; }
bool Career::HasMat(int k, int i) { return i == 0 || Has(Car().mats, MatKeys[k] + ":" + std::to_string(i)); }
bool Career::FitMat(int k, int i) {
	CarState& c = Car(); if (!HasMat(k, i)) { const MatDef& m = Mats[k][i]; if (!Pay(MultCost(c, m.mult), m.lv)) return false; c.mats.push_back(MatKeys[k] + ":" + std::to_string(i)); }
	c.mat[k] = i; return true;
}
// short of cash, the crew takes what you have
bool Career::HasLook(const std::string& what) const { for (const CarState& c : S.own) if (c.id == S.car) return std::find(c.looks.begin(), c.looks.end(), what) != c.looks.end(); return false; }
bool Career::BuyLook(const std::string& what, double mult, int lv) { CarState& c = Car(); if (mult <= 0 || HasLook(what)) return true; if (!Pay(MultCost(c, mult), lv)) return false; c.looks.push_back(what); return true; }
bool Career::FitKit(int slot, int i) { const KitDef& d = Kits[slot][static_cast<size_t>(i)]; if (slot == BlowerKit && i > 0 && !KindOf(Car()).blown) return false; if (!BuyLook("kit" + std::to_string(slot) + ":" + std::to_string(i), d.mult, d.lv)) return false; Car().kit[static_cast<size_t>(slot)] = i; return true; }
bool Career::FitTint(int i) { const KitDef& d = Tints[static_cast<size_t>(i)]; if (!BuyLook("tint:" + std::to_string(i), d.mult, d.lv)) return false; Car().tint = i; return true; }
bool Career::FitTank(int i) { const TankDef& d = Tanks[static_cast<size_t>(i)]; if (i > 0 && Car().up[static_cast<size_t>(PartIndex("nitro"))] <= 0) return false; if (!BuyLook("tank:" + std::to_string(i), d.mult, d.lv)) return false; Car().tank = i; return true; }
bool Career::FitFinish(int i) { const KitDef& d = Finishes[static_cast<size_t>(i)]; if (!BuyLook("finish:" + std::to_string(i), d.mult, d.lv)) return false; Car().finish = i; return true; }
bool Career::FitRims(int i) { const KitDef& d = RimStyles[static_cast<size_t>(i)]; if (!BuyLook("rim:" + std::to_string(i), d.mult, d.lv)) return false; Car().rimStyle = i; return true; }
bool Career::AddDecal(int art) { CarState& c = Car(); if (c.decals.size() >= MostDecals || S.cash < DecalCost) return false; S.cash -= DecalCost; Decal d; d.art = art; const int n = static_cast<int>(c.decals.size()); d.x = .3 - .3 * (n % 3); d.y = n < 3 ? 0 : n % 2 ? .3 : -.3; c.decals.push_back(d); return true; }
void Career::DropDecal(int i) { CarState& c = Car(); if (i >= 0 && i < static_cast<int>(c.decals.size())) c.decals.erase(c.decals.begin() + i); }
void Career::Repair() { if (SeriesLock()) return; CarState& c = Car(); const int paid = std::min(S.cash, RepairCost(c)); S.cash -= paid; c.repairs += paid; c.dEngine = c.dTrans = c.dTires = 0; c.body = Dents{}; }
// running out on a race still wears the car, but costs no money
void Career::Forfeit(RaceSim& R) {
	R.car->body = R.dent; const Wager w = R.wager; S.life.pending = Wager(); if (w.kind == Wager::Show) { showing = -1; notice = "You left before the finish. The entry fee is gone."; Fame(-3); return; } if (R.clock > 0) { int a, b, c; Wear(R, a, b, c); R.car->races++; R.car->meters += std::min(R.me.x, R.me.finish); notice += AfterRace(R.tier, false, RaceHours[R.tier] * Distances[w.dist].hours); }
	if (w.kind == Wager::None && R.tier == S.bossTier) DropSeries();
	if (R.clock > 0) { Fame(-2); notice += DealRace(R.car->id); }
	if (w.kind == Wager::Tour) notice = "You forfeited. " + CupResult(false) + Feel(-10, "knocked out of a tournament"); else if (w.kind) notice = "You forfeited. " + Settle(w, false) + Feel(-12, "lost a wager");
}
void Career::Wear(RaceSim& R, int& e, int& t, int& w) {
	CarState& c = *R.car; const double f = std::max(.3, std::min(R.me.x, R.me.finish) / R.me.finish);
	const double k = Level_().wreck; e = RoundInt((9 + R.hurtEngine) * f * R.me.s.wear * k); t = RoundInt((8 + R.hurtTrans) * f * k); w = RoundInt((11 + R.hurtTires) * f * R.me.s.tireWear * k);
	c.dEngine = std::min(100.0, c.dEngine + e); c.dTrans = std::min(100.0, c.dTrans + t); c.dTires = std::min(100.0, c.dTires + w);
}
RaceResult Career::FinishRace(RaceSim& R) {
	const int t = R.tier, i = R.index, bet = R.wager.kind; const bool out_ = !R.dnf.empty(), win = R.Won(), boss = !bet && i == LadderRaces - 1 && S.beat[t] == i; S.life.pending = Wager();
	if (bet == Wager::Show) { // against the clock
		CarState& mine = *R.car; int a, b, d; Wear(R, a, b, d); mine.body = R.dent; mine.races++; mine.meters += std::min(R.me.x, R.me.finish); mine.shifts += R.shifts; RaceResult o; const int show = showing; const int medal = out_ ? 0 : Medal(show, R.me.done); o.win = medal > 0; if (medal > 0) mine.wins++; o.title = out_ ? "DNF: " + R.dnf : medal == 3 ? "GOLD!" : medal == 2 ? "SILVER!" : medal == 1 ? "BRONZE!" : "NO MEDAL"; o.text = Driver() + " " + (out_ ? std::string("did not finish") : Fixed(R.me.done, 2) + "s") + "   |   " + R.rival + " " + (R.them.done > 0 ? Fixed(R.them.done, 2) + "s" : std::string("did not finish")) + "\n" + ShowPay(show, R.me.done, out_, mine.id); o.text += AfterRace(t, R.slammed, RaceHours[t] * Distances[R.wager.dist].hours); return o;
	}
	const auto time = [](const Runner& r) { return r.done > 0 ? Fixed(r.done, 2) + "s" : std::string("did not finish"); };
	CarState& c = *R.car; int streak = 0; // wins so far in the boss series, counting this one
	if (boss) { if (win) { streak = (S.bossTier == t ? S.bossWins : 0) + 1; S.bossWins = streak; S.bossTier = t; S.bossCar = c.id; S.bossDist = R.wager.dist; } if (!win || streak >= SeriesWins) DropSeries(); }
	const bool first = win && !bet && i == S.beat[t] && (!boss || streak >= SeriesWins); const int pay = bet ? 0 : out_ ? 0 : Earn((win ? Prize(t, i) * (first ? 2 : 1) : Prize(t, i) * .25) * ClassMod(t, ClassOf(c)) * Distances[R.wager.dist].purse * Boost(c.id));
	S.cash += pay; if (first) S.beat[t]++;
	int gain = bet == Wager::Tour ? (win ? 50 + 20 * t : 15) : bet ? (win ? 40 + 20 * t : 15) : win ? 60 + 30 * t : 15; if (out_) gain = 0; if (first) gain += i == LadderRaces - 1 ? 150 + 50 * t : 50; if (R.perfectLaunch) gain += 15; gain += 10 * R.shifts + R.burnXp;
	int e, g, w; Wear(R, e, g, w);
	c.body = R.dent; c.races++; if (win) c.wins++; c.meters += std::min(R.me.x, R.me.finish); c.shifts += R.shifts; c.earned += pay + (win && bet == Wager::Cash ? R.wager.stake : 0); if (R.cooked) c.overheats++;
	if (!out_ && R.wager.dist == 0 && R.me.done > 0 && (c.best <= 0 || R.me.done < c.best)) c.best = R.me.done;
	if (!out_ && win) Fame(bet == Wager::Cash || bet == Wager::Pink ? 2 : 2 + t + (boss && streak >= SeriesWins ? 10 : 0) + (bet == Wager::Tour && S.life.cup.round == 2 ? 12 : 0)); else Fame(out_ ? -2 : -1);
	const std::string contract = DealRace(c.id);
	const bool hot = Cars[static_cast<size_t>(c.id)].brand == "black", champ = bet == Wager::Tour && win && S.life.cup.round == 2; if (champ) gain += 200;
	const std::string sick = AfterRace(t, R.slammed, RaceHours[t] * Distances[R.wager.dist].hours), wear = "\nWear: engine -" + std::to_string(e) + "%, gearbox -" + std::to_string(g) + "%, tires -" + std::to_string(w) + "%" + (R.blown ? " (blown engine)" : R.hp < 99.5 ? " (crash damage " + std::to_string(RoundInt(100 - R.hp)) + "%)" : R.cooked ? " (you overheated!)" : "");
	std::string text = Driver() + " " + (out_ ? std::string("did not finish") : time(R.me)) + "   |   " + R.rival + " " + time(R.them) + "\n"; // from here on the car may have changed hands
	if (bet == Wager::Tour) text += CupResult(win); else if (bet) text += Settle(R.wager, win); else text += "Earned " + Money(pay) + (first ? " (first-win bonus)" : "");
	if (boss) text += !win ? "\nSeries lost. Beating the boss takes " + std::to_string(SeriesWins) + " wins in a row, starting over." : streak < SeriesWins ? "\nBoss series: " + std::to_string(streak) + " of " + std::to_string(SeriesWins) + " won. No repairs until it is over." : "\n" + std::to_string(SeriesWins) + " in a row. The boss is beaten!";
	if (first && i == LadderRaces - 1) text += t < 4 ? "\nTier " + std::string(TierNames[t + 1]) + " unlocked!" : "\nYou are the champion!";
	text += bet == Wager::Tour ? Feel(champ ? 20 : win ? 6 : -10, champ ? "won a tournament" : win ? "won a tournament round" : "knocked out of a tournament") : bet ? Feel(win ? 12 : -12, win ? "won a wager" : "lost a wager") + Police(t, hot) : Feel(win ? (i == LadderRaces - 1 ? 15 : 8) : -8, win ? "won a race" : "lost a race");
	Gain(gain, text); text += contract + sick + wear;
	if (R.blown) text += "\nStay off the red line, or fit a better radiator and fan in the Garage."; else if (LostWheels(R.lost)) text += "\nYou lost a wheel. Repair the car before the next race."; else if (!win && !out_ && !bet) text += "\nUpgrade in the Garage, or replay an earlier race for cash.";
	RaceResult o; o.win = win; o.title = boss && win && streak < SeriesWins ? "BOSS SERIES: " + std::to_string(streak) + " OF " + std::to_string(SeriesWins) : champ ? "TOURNAMENT CHAMPION!" : win ? "YOU WIN!" : out_ ? "DNF: " + R.dnf : "YOU LOSE"; o.text = text; return o;
}

const char* const KeyTitles[KeyActions] = {"Gas (drag race)", "Shift up", "Nitrous (drag race)", "Steer left", "Steer right", "Gas (driving)", "Brake and reverse", "Nitrous (driving)", "Change camera", "Skip or confirm", "Go in / park", "Shift down", "Parachute"};
std::vector<std::string> StockKeys() { return {"SpaceBar", "-", "Up", "LeftShift", "N", "-", "Left", "A", "Right", "D", "Up", "W", "Down", "S", "SpaceBar", "N", "C", "-", "Enter", "-", "E", "-", "Down", "LeftControl", "P", "-"}; }
std::vector<double> StockPads() { return {.072, .843, .784, .876, .91, .843, .1, .838, .73, .876, .832, .843, .928, .843, .225, .838}; }
Graphics GraphicsPreset(int level, const Graphics& now) {
	Graphics g; g.vsync = now.vsync; g.fps = now.fps; g.cap = now.cap; g.shake = now.shake; g.blur = now.blur; g.upscaler = now.upscaler == 1 ? 0 : now.upscaler;
	if (level == 0) { g.scale = 4; g.light = g.shadow = g.effects = g.crowd = g.smoke = g.reach = 0; if (g.upscaler == 0) g.upscaler = 1; }
	if (level == 1) { g.scale = 2; g.light = g.shadow = g.effects = g.crowd = g.smoke = 1; }
	if (level == 3) { g.scale = 1; g.light = g.shadow = g.smoke = g.reach = 3; }
	return g;
}

/* ---- saving: one "name value value..." line per field ---- */
namespace {
struct Writer {
	std::ostringstream o; Writer() { o.precision(12); }
	void F(const char* k, int& v) { o << k << ' ' << v << '\n'; } void F(const char* k, bool& v) { o << k << ' ' << (v ? 1 : 0) << '\n'; } void F(const char* k, double& v) { o << k << ' ' << v << '\n'; } void F(const char* k, std::string& v) { o << k << ' ' << v << '\n'; }
	void F(const char* k, Dents& v) { o << k; for (const double x : v) o << ' ' << x; o << '\n'; }
	template <class T> void F(const char* k, std::vector<T>& v) { o << k; for (const T& x : v) o << ' ' << x; o << '\n'; }
};
struct Reader {
	std::map<std::string, std::string> m;
	void F(const char* k, int& v) { const auto i = m.find(k); if (i != m.end()) v = std::atoi(i->second.c_str()); } void F(const char* k, double& v) { const auto i = m.find(k); if (i != m.end()) v = std::atof(i->second.c_str()); }
	void F(const char* k, bool& v) { int n = v ? 1 : 0; F(k, n); v = n != 0; } void F(const char* k, std::string& v) { const auto i = m.find(k); if (i != m.end()) v = i->second; }
	void F(const char* k, Dents& v) { const auto i = m.find(k); if (i == m.end()) return; std::istringstream s(i->second); for (double& x : v) if (!(s >> x) || !(x >= 0 && x <= 1)) x = 0; }
	template <class T> void F(const char* k, std::vector<T>& v) { const auto i = m.find(k); if (i == m.end()) return; std::istringstream s(i->second); T x; v.clear(); while (s >> x) v.push_back(x); }
};
// names with spaces in them, kept on one line
std::string Join(const std::vector<std::string>& l) { std::string o; for (const std::string& x : l) o += (o.empty() ? "" : "|") + x; return o; }
std::vector<std::string> Split(const std::string& s) { std::vector<std::string> l; std::istringstream i(s); std::string x; while (std::getline(i, x, '|')) l.push_back(x); return l; }
template <class A> void Lines(A& a, const char* k, std::vector<std::string>& v) { std::string s = Join(v); a.F(k, s); v = Split(s); }
template <class A> void CarFields(A& a, CarState& c) {
	a.F("id", c.id); a.F("sticker", c.sticker); a.F("up", c.up); a.F("eng", c.eng); a.F("dt", c.dt); a.F("engines", c.engines); a.F("dts", c.dts); a.F("mats", c.mats); a.F("fuels", c.fuels); a.F("rads", c.rads); a.F("fans", c.fans); a.F("rad", c.rad); a.F("fan", c.fan); a.F("mat", c.mat); a.F("tune", c.tune);
	a.F("auto", c.autoBox); a.F("hasAuto", c.hasAuto); a.F("bar", c.bar); a.F("hasBar", c.hasBar); a.F("chute", c.chute); a.F("chutes", c.chutes); a.F("super", c.super); a.F("fuel", c.fuel); a.F("gears", c.gears); a.F("rev", c.rev); a.F("shift", c.shift);
	a.F("paint", c.paint); a.F("rim", c.rim); a.F("stripe", c.stripe); a.F("wing", c.wing); a.F("rimStyle", c.rimStyle); a.F("dEngine", c.dEngine); a.F("dTrans", c.dTrans); a.F("dTires", c.dTires); a.F("body", c.body);
	a.F("pipes", c.pipes); a.F("wheelSize", c.wheels); a.F("wheelF", c.fronts); a.F("wallR", c.wall[0]); a.F("wallF", c.wall[1]); a.F("camR", c.camber[0]); a.F("camF", c.camber[1]); a.F("toeR", c.toe[0]); a.F("toeF", c.toe[1]); a.F("offR", c.offset[0]); a.F("offF", c.offset[1]); a.F("ride", c.ride); a.F("finish", c.finish); a.F("tint", c.tint); a.F("tank", c.tank); a.F("kit", c.kit); a.F("looks", c.looks); { std::vector<std::string> l; for (const Decal& d : c.decals) { std::ostringstream o; o << d.art << ' ' << d.place << ' ' << d.num << ' ' << d.x << ' ' << d.y << ' ' << d.size << ' ' << d.turn << ' ' << d.hex; l.push_back(o.str()); } Lines(a, "decals", l); c.decals.clear(); for (const std::string& q : l) { std::istringstream in(q); Decal d; if (in >> d.art >> d.place >> d.num >> d.x >> d.y >> d.size >> d.turn >> d.hex) c.decals.push_back(d); } }
	a.F("races", c.races); a.F("wins", c.wins); a.F("shifts", c.shifts); a.F("overheats", c.overheats); a.F("meters", c.meters); a.F("best", c.best); a.F("earned", c.earned); a.F("repairs", c.repairs); a.F("odo", c.odo); a.F("tired", c.tired);
}
template <class A> void LifeFields(A& a, LifeState& p) {
	a.F("hp", p.hp); a.F("food", p.food); a.F("water", p.water); a.F("kg", p.kg); a.F("used", p.used); a.F("mood", p.mood); a.F("day", p.day); a.F("jail", p.jail); a.F("low", p.low); a.F("drinks", p.drinks); a.F("hot", p.hot); a.F("walked", p.walked); a.F("famDay", p.famDay); a.F("home", p.home); a.F("place", p.place); a.F("hair", p.hair); a.F("top", p.top); a.F("pants", p.pants); a.F("shoes", p.shoes); a.F("hat", p.hat); a.F("skin", p.skin); a.F("dye", p.dye); a.F("cloner", p.cloner); a.F("over", p.over); a.F("fem", p.fem); a.F("made", p.made); a.F("body", p.body);
	a.F("homes", p.homes); a.F("furn", p.furn); a.F("closet", p.closet); a.F("gigs", p.gigs); Lines(a, "log", p.log); a.F("tried", p.tried); a.F("cupOn", p.cup.on); a.F("cupCar", p.cup.car); a.F("cupTier", p.cup.tier); a.F("cupPrize", p.cup.prize); a.F("cupMine", p.cup.mine); a.F("cupRound", p.cup.round); Lines(a, "cupNames", p.cup.names);
	a.F("betKind", p.pending.kind); a.F("betT", p.pending.t); a.F("betI", p.pending.i); a.F("betCar", p.pending.car); a.F("betMine", p.pending.mine); a.F("betStake", p.pending.stake);
}
template <class A> void LoveFields(A& a, Love& l) { a.F("who", l.who); a.F("mood", l.mood); a.F("last", l.last); a.F("dated", l.dated); a.F("gift", l.gift); a.F("dates", l.dates); a.F("wed", l.wed); a.F("due", l.due); }
template <class A> void KidFields(A& a, Kid& k) { a.F("n", k.n); a.F("of", k.of); a.F("born", k.born); a.F("last", k.last); }
template <class A> void JobFields(A& a, JobLog& j) { a.F("id", j.id); a.F("n", j.n); a.F("last", j.last); }
template <class A> void SaveFields(A& a, SaveState& s) { a.F("cash", s.cash); a.F("updates", s.updates); a.F("medals", s.medals); a.F("showBest", s.showBest); a.F("stripBest", s.stripBest); a.F("ovalBest", s.ovalBest); a.F("crated", s.crated); a.F("xp", s.xp); a.F("car", s.car); a.F("beat", s.beat); a.F("mute", s.mute); a.F("bright", s.bright); a.F("buttons", s.buttons); a.F("pads", s.pads); a.F("padSize", s.padSize); a.F("steer", s.steer); a.F("difficulty", s.difficulty); a.F("races", s.races); a.F("name", s.name); a.F("fame", s.fame); a.F("deal", s.deal); a.F("dealLeft", s.dealLeft); a.F("dealCar", s.dealCar); a.F("dist", s.dist); a.F("bossWins", s.bossWins); a.F("bossTier", s.bossTier); a.F("bossCar", s.bossCar); a.F("bossDist", s.bossDist); a.F("venue", s.venue); a.F("burnout", s.burnout); a.F("dents", s.dents); a.F("vol", s.vol); a.F("keys", s.keys);
	Graphics& g = s.gfx; a.F("gScale", g.scale); a.F("gUpscaler", g.upscaler); a.F("gLight", g.light); a.F("gShadow", g.shadow); a.F("gEffects", g.effects); a.F("gSmoke", g.smoke); a.F("gReach", g.reach); a.F("gCrowd", g.crowd); a.F("gCap", g.cap); a.F("gShake", g.shake); a.F("gBlur", g.blur); a.F("gVsync", g.vsync); a.F("gFps", g.fps); }
int Fit(int v, size_t n) { return v < 0 || v >= static_cast<int>(n) ? 0 : v; }
bool Hex(const std::string& s) { return s.size() == 7 && s[0] == '#' && s.find_first_not_of("0123456789abcdefABCDEF", 1) == std::string::npos; }
}
std::string SaveState::Write() const {
	SaveState copy = *this; Writer w; w.o << "QML1\n"; SaveFields(w, copy); LifeState& p = copy.life; LifeFields(w, p); for (CarState& c : copy.own) { w.o << "[car]\n"; CarFields(w, c); } for (CarState& c : copy.motors) { w.o << "[motor]\n"; CarFields(w, c); } for (CarState& c : p.stolen) { w.o << "[stolen]\n"; CarFields(w, c); } for (Love& l : p.loves) { w.o << "[love]\n"; LoveFields(w, l); } for (Kid& k : p.kids) { w.o << "[kid]\n"; KidFields(w, k); } for (JobLog& j : p.jobs) { w.o << "[job]\n"; JobFields(w, j); } return w.o.str();
}
bool SaveState::Read(const std::string& text, SaveState& out) {
	std::istringstream in(text); std::string line; if (!std::getline(in, line) || line != "QML1") return false;
	std::vector<Reader> parts(1); std::vector<std::string> kinds(1);
	while (std::getline(in, line)) { if (!line.empty() && line[0] == '[') { parts.emplace_back(); kinds.push_back(line); continue; } const size_t p = line.find(' '); parts.back().m[line.substr(0, p)] = p == std::string::npos ? "" : line.substr(p + 1); }
	SaveState s; s.crated = false; SaveFields(parts[0], s); LifeState& p = s.life; LifeFields(parts[0], p); s.own.clear(); s.beat.resize(5, 0);
	if (s.difficulty < 0 || s.difficulty > 2) s.difficulty = 1;
	if (s.venue < 0 || s.venue > 3) s.venue = 0;
	if (s.dist < 0 || s.dist > 2) s.dist = 0;
	if (!(s.fame >= 0)) s.fame = 0;
	if (s.fame > 100) s.fame = 100;
	s.medals.resize(Shows.size(), 0); s.showBest.resize(Shows.size(), 0); for (int& v : s.medals) v = Fit(v, 4); for (double& v : s.showBest) if (!(v > 0 && v < 1000)) v = 0;
	if (s.deal < -1 || s.deal > 6) s.deal = -1;
	if (s.bossDist < 0 || s.bossDist > 2) s.bossDist = 0;
	if (s.bossWins < 0 || s.bossWins >= SeriesWins || s.bossTier < 0 || s.bossTier > 4) { s.bossWins = 0; s.bossTier = s.bossCar = -1; }
	if (!parts[0].m.count("races")) for (int& b : s.beat) if (b >= 4) b = LadderRaces; // tiers cleared when they had four races stay cleared
	s.races = LadderRaces; s.name = CleanName(s.name);
	{ const Graphics d; Graphics& g = s.gfx; const auto ok = [](int& v, int n, int other) { if (v < 0 || v >= n) v = other; }; ok(g.scale, 6, d.scale); ok(g.upscaler, 3, d.upscaler); ok(g.light, 4, d.light); ok(g.shadow, 4, d.shadow); ok(g.smoke, 4, d.smoke); ok(g.reach, 4, d.reach); ok(g.effects, 2, d.effects); ok(g.crowd, 3, d.crowd); ok(g.cap, 4, d.cap); ok(s.padSize, 3, 1); ok(s.steer, 3, 1); s.vol.resize(5, 8); for (int& v : s.vol) ok(v, 11, 8); { const std::vector<std::string> keys = StockKeys(); while (s.keys.size() < keys.size()) s.keys.push_back(keys[s.keys.size()]); s.keys.resize(keys.size()); } const std::vector<double> spots = StockPads(); s.pads.resize(spots.size(), -1); for (size_t i = 0; i < spots.size(); i++) if (!(s.pads[i] >= 0 && s.pads[i] <= 1)) s.pads[i] = spots[i]; }
	for (size_t i = 1; i < parts.size(); i++) { // a damaged or older save must never index outside a table
		if (kinds[i] == "[love]") { Love l; LoveFields(parts[i], l); if (Find(Girls, l.who) && l.mood == l.mood) p.loves.push_back(l); continue; }
		if (kinds[i] == "[kid]") { Kid k; KidFields(parts[i], k); if (Find(Girls, k.of)) p.kids.push_back(k); continue; }
		if (kinds[i] == "[job]") { JobLog j; JobFields(parts[i], j); if (Find(Jobs, j.id)) p.jobs.push_back(j); continue; }
		CarState c; CarFields(parts[i], c); if (c.id < 0 || c.id >= static_cast<int>(Cars.size())) continue; c.eng = NowCalled(c.eng); for (std::string& e : c.engines) e = NowCalled(e);
		c.up.resize(Parts.size(), 0); for (int& u : c.up) u = std::min(MaxStage, std::max(0, u)); c.mat.resize(Mats.size(), 0); for (size_t k = 0; k < Mats.size(); k++) c.mat[k] = Fit(c.mat[k], Mats[k].size());
		const std::vector<int> def = StockTune(); while (c.tune.size() < def.size()) c.tune.push_back(def[c.tune.size()]); for (size_t k = 0; k < def.size(); k++) c.tune[k] = Fit(c.tune[k], Tunes[k].opts.size());
		c.rad = Fit(c.rad, Radiators.size()); c.fan = Fit(c.fan, Fans.size()); c.fuel = Fit(c.fuel, Fuels.size()); c.rev = Fit(c.rev, Revs.size()); c.shift = Fit(c.shift, Shifts.size()); c.gears = std::min(7, std::max(4, c.gears)); if (!Hex(c.paint)) c.paint = "#e8383d"; if (!Hex(c.rim)) c.rim = "#cfd3dc";
		c.chutes = Fit(c.chutes, 3); c.chute = std::min(c.chutes, Fit(c.chute, 3)); c.pipes.resize(PipeDials.size(), 0); for (size_t k = 0; k < PipeDials.size(); k++) c.pipes[k] = Fit(c.pipes[k], PipeDials[k].names.size()); if (c.wheels < 0 || c.wheels >= static_cast<int>(WheelSizes.size())) c.wheels = 1; if (c.fronts < -1 || c.fronts >= static_cast<int>(WheelSizes.size())) c.fronts = -1; for (size_t k = 0; k < 2; k++) { if (c.wall[k] < 0 || c.wall[k] >= static_cast<int>(TireWalls.size())) c.wall[k] = 2; const auto In = [](double v, double lo, double hi) { return v >= lo && v <= hi ? v : 0; }; c.camber[k] = In(c.camber[k], -12, 4); c.toe[k] = In(c.toe[k], -3, 3); c.offset[k] = In(c.offset[k], -5, 12); } if (c.ride < 0 || c.ride >= static_cast<int>(RideHeights.size())) c.ride = 2;
		c.finish = Fit(c.finish, Finishes.size()); c.tint = Fit(c.tint, Tints.size()); c.tank = Fit(c.tank, Tanks.size()); c.rimStyle = Fit(c.rimStyle, RimStyles.size()); c.wing = Fit(c.wing, Wings.size()); c.stripe = Fit(c.stripe, 3); c.kit.resize(KitSlots, 0); for (size_t k = 0; k < KitSlots; k++) c.kit[k] = Fit(c.kit[k], Kits[k].size());
		if (c.decals.size() > MostDecals) c.decals.resize(MostDecals); for (Decal& d : c.decals) { const auto ok = [](double& v, double lo, double hi, double other) { if (!(v >= lo && v <= hi)) v = other; }; d.art = Fit(d.art, Vinyls.size()); d.place = Fit(d.place, 6); d.num = Fit(d.num, 100); ok(d.x, -1, 1, 0); ok(d.y, -1, 1, 0); ok(d.size, .05, 1.5, .5); ok(d.turn, -360, 360, 0); if (!Hex(d.hex)) d.hex = "#f2f2f2"; }
		if (!(c.tired >= 0 && c.tired < .5)) c.tired = 0;
		(kinds[i] == "[motor]" ? s.motors : kinds[i] == "[stolen]" ? p.stolen : s.own).push_back(c);
	}
	if (s.own.empty()) return false;
	if (s.motors.size() > static_cast<size_t>(MostMotors)) s.motors.resize(static_cast<size_t>(MostMotors));
	if (!s.crated) { s.crated = true; for (CarState& c : s.own) { if (!c.eng.empty() && s.motors.size() < static_cast<size_t>(MostMotors)) { CarState m; m.id = c.id; s.motors.push_back(m); } for (const std::string& e : c.engines) if (e != c.eng && FindEngine(e) && s.motors.size() < static_cast<size_t>(MostMotors)) { CarState m; m.id = c.id; m.eng = e; s.motors.push_back(m); } c.engines.clear(); } } // engines bought before there was an engine room
	const auto percent = [](double& v, double lo, double hi, double other) { if (!(v >= lo && v <= hi)) v = other; }; percent(p.hp, 0, 100, 100); percent(p.food, 0, 100, 100); percent(p.water, 0, 100, 100); percent(p.mood, 0, 100, 60); percent(p.kg, 60, 160, 75); percent(p.used, 0, 24, 0); p.day = std::max(1, p.day); p.jail = std::max(0, std::min(60, p.jail)); p.tried.resize(Spots.size(), 0); if (!p.body.empty()) { p.body.resize(TraitCount, 0); for (size_t k = 0; k < TraitCount; k++) p.body[k] = Fit(p.body[k], static_cast<size_t>(Traits[k].count)); } p.skin = Fit(p.skin, 5); p.dye = Fit(p.dye, Dyes.size()); if (!Find(Homes, p.home)) p.home.clear(); if (!Find(Places, p.place)) p.place = "home"; if (!Find(Hairs, p.hair)) p.hair = "crop"; if (!FindWear("top", p.top)) p.top = "tee"; if (!FindWear("pants", p.pants)) p.pants = "jeans"; if (!FindWear("shoes", p.shoes)) p.shoes = "sneaks"; if (!FindWear("hat", p.hat)) p.hat = "none";
	bool mine = false; for (const CarState& c : s.own) mine = mine || c.id == p.cup.mine; if (p.cup.tier < 0 || p.cup.tier > 4 || p.cup.round < 0 || p.cup.round > 2 || p.cup.names.size() != static_cast<size_t>(8 >> p.cup.round) || p.cup.prize >= HotCars || !mine) p.cup = Cup();
	Wager& b = p.pending; bool bet = false; for (const CarState& c : s.own) bet = bet || c.id == b.mine; if (b.kind < 0 || b.kind > 3 || b.t < 0 || b.t > 4 || (b.kind == Wager::Pink && (b.car < 0 || b.car >= HotCars)) || (b.kind == Wager::Tour && !p.cup.on) || !bet || !(b.stake >= 0 && b.stake < 1e7)) b = Wager();
	out = s; return true;
}
}
