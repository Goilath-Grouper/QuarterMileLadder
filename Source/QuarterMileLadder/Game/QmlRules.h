#pragma once

#include "QmlData.h"

#include <array>
#include <deque>
#include <random>

// Game rules: car stats, race physics, money, XP, wear and saving.
namespace QML {

constexpr double Finish = 402.3;
constexpr int MaxStage = 5;
extern const char* const TierNames[5];
extern const char* const TierCols[5];
extern const char* const Quality[5];

std::vector<int> StockTune();

// Exhaust tuning changes only the sound.
struct PipeDial { const char *title, *note; std::vector<const char*> names; };
extern const std::vector<PipeDial> PipeDials;
// Stance: rim is the wheel's share of the tire, tyre the change in overall size, lift is metres over stock.
struct WheelSize { const char* name; int inches; float tyre, rim; double kg, grip; };
struct TankDef { const char *n, *note; double size, kg, mult; int lv; }; // nitrous bottles
extern const std::vector<TankDef> Tanks;
struct TireWall { const char* name; float tall; double launch, corner, kg; }; // how much of the wheel is tire: tall is its sidewall against stock
struct RideHeight { const char* name; float lift; double kg, grip, drag, squat; };
extern const std::vector<WheelSize> WheelSizes;
extern const std::vector<RideHeight> RideHeights;
extern const std::vector<TireWall> TireWalls;

using Dents = std::array<double, 4>; // crash damage you can see, 0 to 1: front, rear, left, right

// Cooling. Every figure is relative to the stock radiator with the stock clutch fan.
struct RadiatorDef { const char *n, *note; double cool, kg, mult; int lv; };
struct FanDef { const char *n, *note; double cool, revs, hot, pow, kg, mult; int lv; }; // revs: extra air at full rpm; hot: extra air once the engine runs warm
extern const std::vector<RadiatorDef> Radiators;
extern const std::vector<FanDef> Fans;

struct Decal { int art = 0, place = 0, num = 7; double x = 0, y = 0, size = .5, turn = 0; std::string hex = "#f2f2f2"; }; // x, y and size run from -1 to 1 across the panel; turn is in degrees

struct CarState {
	int id = 0, sticker = 0;                           // sticker: 1 + the sponsor whose name it carries
	std::vector<int> up = std::vector<int>(16, 0);   // stage 0-5, same order as Parts
	std::string eng, dt;                             // empty means stock
	std::vector<std::string> engines, dts, mats;     // bought items; materials as "block:2"
	std::vector<int> fuels, mat = std::vector<int>(7, 0), tune = StockTune();
	int chute = 0, chutes = 0;                        // parachutes: fitted and bought, 0 none, 1 single, 2 twin
	bool autoBox = false, hasAuto = false, bar = false, hasBar = false, super = false;
	std::vector<int> rads, fans; int rad = 0, fan = 0; // cooling: bought, then fitted
	int fuel = 0, gears = 5, rev = 1, shift = 1;
	std::string paint = "#e8383d", rim = "#cfd3dc";
	int stripe = 0, wing = 0, rimStyle = 0, finish = 0, tint = 0, tank = 0;
	std::vector<int> pipes = std::vector<int>(4, 0); // exhaust sound: muffler, pipe size, crossover, pops
	int fronts = -1, wall[2] = {2, 2};                // front wheel size, -1 for the same as the back; and the tire-to-rim ratio, rear then front, as places in TireWalls
	double camber[2] = {0, 0}, toe[2] = {0, 0}, offset[2] = {0, 0}; // rear then front: degrees, minus leans the top in; degrees, plus points the fronts in; centimetres, plus pushes the wheel out
	int Size(int axle) const { return axle && fronts >= 0 ? fronts : wheels; }
	int wheels = 1, ride = 2;                         // wheel size and ride height, as places in WheelSizes and RideHeights
	std::vector<int> kit = std::vector<int>(6, 0); std::vector<std::string> looks; // body parts fitted by slot; bought ones as "kit0:2", "finish:3" or "rim:8"
	std::vector<Decal> decals;
	Dents body{};                                    // dents, until the next repair
	double dEngine = 0, dTrans = 0, dTires = 0;      // wear, 0 is new and 100 is broken
	int races = 0, wins = 0, shifts = 0, overheats = 0;
	double meters = 0, best = 0, earned = 0, repairs = 0;
	int odo = 0; double tired = 0;                   // junkers: miles on the clock, and the power they have lost
};

struct Lock;
struct Love { std::string who; double mood = 60; int last = 0, dated = 0, gift = 0, dates = 0, wed = 0, due = 0; };
struct Kid { std::string n, of; int born = 0, last = 0; };
struct JobLog { std::string id; int n = 0, last = 0; };
struct Cup { bool on = false, car = false; int tier = 0, prize = -1, mine = 0, round = 0; std::vector<std::string> names; }; // names: this round's field, you first
constexpr int LadderRaces = 6;                                    // six races a tier, the last against its boss
constexpr int NameFee = 2500, NameMax = 18;                      // the town hall fee for a new name
std::string CleanName(const std::string& s);
struct Distance { const char* name; double metres, hours, purse; };
inline constexpr Distance Distances[3] = {{"1/4 mile", Finish, 1, 1}, {"1/2 mile", 804.67, 1.4, 1.5}, {"1 mile", 1609.34, 2, 2.2}};
constexpr int SeriesWins = 3;                                     // a boss falls only after this many wins in a row
// part: the upgrade they fit for free and hold you to (-1: none); sticker: their name goes on the car
struct SponsorDef { const char *name, *sticker, *hex; int fame; double pay; int races; const char* part; };
inline constexpr SponsorDef Sponsors[7] = {
	{"Old Ember Smokehouse", "", "#c9824a", 8, 1.10, 4, ""}, {"Moonlight Mart", "MOONLIGHT", "#3dff9a", 18, 1.20, 5, ""}, {"Galewind", "GALEWIND", "#22e5ff", 30, 1.25, 5, "fuel"}, {"Stickshoe Tires", "STICKSHOE", "#ffd21f", 42, 1.30, 5, "tires"},
	{"Walt's Speed Shop", "WALT'S", "#ff8a1f", 55, 1.40, 6, "exhaust"}, {"Voltberry Energy", "VOLTBERRY", "#ff2bd6", 70, 1.60, 7, "turbo"}, {"Vinny's Auto Palace", "VINNY'S", "#ff5468", 85, 1.80, 8, ""}};
constexpr int TearUpFame = 15;
struct Venue { const char* name; const char* note; double grip, purse; };
constexpr int ShowVenue = 4;                                       // the sponsors' own strip, for their events only
inline constexpr Venue Venues[5] = {{"City Strip", "Grandstands, lights and the best grip.", 1, 1}, {"Harbor Docks", "Sea air between the containers. A touch less grip, 10% bigger stakes.", .97, 1.1}, {"Desert Airfield", "An old runway with dust on it. Less grip, 15% bigger stakes.", .94, 1.15}, {"Mountain Pass", "Cold road under the pines. Least grip, 20% bigger stakes.", .92, 1.2}, {"Gildenhand Raceway", "The sponsors' own strip: glued, floodlit and spotless.", 1.04, 1}};
// Sponsor races: beat the clock on the sponsors' own tracks. place: the distance for a drag race, otherwise which circuit. Times in seconds for gold, silver and bronze
struct ShowDef { const char *n, *brand, *hex, *note, *rival; bool drag; int place; double time[3]; int fee, purse; };
extern const std::vector<ShowDef> Shows;
constexpr double ShowFame = 70;
struct Wager { enum Kind { None, Cash, Pink, Tour, Show }; int kind = None, t = 0, i = 0, car = -1, mine = 0; double stake = 0; std::string name, label; int venue = 0, dist = 0; };
struct LifeState {
	double hp = 100, food = 100, water = 100, kg = 75, used = 0, mood = 60; int day = 1, jail = 0, low = 0, drinks = 0, hot = 0, walked = 0, famDay = 0;
	std::string home, place = "home", hair = "crop", top = "tee", pants = "jeans", shoes = "sneaks", hat = "none"; int skin = 1, dye = 1; bool cloner = false, over = false, fem = false, made = false; // made: the character creator has been used
	std::vector<int> body; // the creator's dials, see Traits in QmlLife.h; empty is the stock look
	std::vector<std::string> homes, furn, closet, gigs, log; std::vector<int> tried = std::vector<int>(5, 0); std::vector<Love> loves; std::vector<Kid> kids; std::vector<JobLog> jobs; std::vector<CarState> stolen; Cup cup; Wager pending;
};

int LostParts(const Dents& body);                // one bit each: wheels rear left, rear right, front left, front right; then doors, hood, trunk
int LostWheels(int parts);

// Picture settings. Each is a position in its list on the Settings tab.
struct Graphics {
	int scale = 0;    // auto, 100%, 67%, 58%, 50%, 33%
	int upscaler = 0; // TSR, basic, DLSS
	int light = 2;    // low, medium, high, ultra
	int shadow = 2;   // off, some, high, ultra
	int effects = 1;  // low, full
	int smoke = 2;    // smoke, dust and sparks: low, medium, high, ultra
	int reach = 1;    // how far off small things are drawn in town: near, medium, far, everything
	int crowd = 2;    // none, half, full
	int cap = 0;      // none, 30, 60, 120
	int shake = 1;    // the camera: none, light, full
	int blur = 0;     // motion blur: none, light, full
	bool vsync = false, fps = false;
	bool operator==(const Graphics&) const = default;
};
Graphics GraphicsPreset(int level, const Graphics& now); // 0 low to 3 ultra; keeps the frame settings

std::vector<double> StockPads(); // drag gas, nitrous, shifter; underground wheel, nitrous, brake, gas; drag wheel

enum KeyAction { KeyGas, KeyShift, KeyNitro, KeyLeft, KeyRight, KeyDriveGas, KeyBrake, KeyDriveNitro, KeyCamera, KeySkip, KeyUse, KeyDown, KeyChute, KeyActions };
extern const char* const KeyTitles[KeyActions];
std::vector<std::string> StockKeys(); // two for each action, by Unreal key name; "-" is none

// how hard life is: what you earn, the bills, how fast you get hungry, and how much knocks hurt
struct Difficulty { const char* name; const char* note; double pay, bill, drain, sour, hurt, wreck; };
inline constexpr Difficulty Difficulties[3] = {
	{"Easy", "Races and jobs pay 50% more. Half the car damage; food, water, mood and health drop slower; smaller bills.", 1.5, .6, .6, .6, .6, .5},
	{"Normal", "The game as it was built.", 1, 1, 1, 1, 1, 1},
	{"Hard", "Races and jobs pay 30% less. Cars take 60% more damage; food, water, mood and health drop faster; bigger bills.", .7, 1.4, 1.4, 1.4, 1.5, 1.6}};
struct SaveState {
	int cash = 500, xp = 0, car = 0;
	std::vector<int> beat = std::vector<int>(5, 0);
	std::vector<CarState> own = std::vector<CarState>(1);
	bool mute = false; int bright = 0;               // brightness steps up or down
	LifeState life;
	Graphics gfx; bool buttons = true;               // buttons: draw the pedals, shifter and wheel while racing
	std::vector<double> pads = StockPads(); int padSize = 1; // where the drawn controls sit: x and y of each middle, as a share of the screen
	std::vector<int> vol = {8, 8, 6, 8, 8}; std::vector<std::string> keys = StockKeys(); // volume out of 10: everything, engines, music, effects, announcer
	bool updates = true;                              // look for a newer version at the start
	std::vector<int> medals = std::vector<int>(8, 0); std::vector<double> showBest = std::vector<double>(8, 0); // sponsor races: 3 gold, 2 silver, 1 bronze; and the best time
	std::vector<CarState> motors; bool crated = true; // engines out of any car, each kept as the car it came with: only its engine fields count. crated: older saves have had theirs sorted out
	double stripBest = 0, ovalBest = 0; double fame = 0; int deal = -1, dealLeft = 0, dealCar = -1; int dist = 0, bossWins = 0, bossTier = -1, bossCar = -1, bossDist = 0; std::string name; int races = LadderRaces, difficulty = 1; int venue = 0; int steer = 1; bool burnout = true, dents = true; // steering feel (smooth, normal, quick); burnout before drag races; show crash damage
	std::string Write() const;
	static bool Read(const std::string& text, SaveState& out); // false when the text is not a usable save
};

struct Spec {
	double P = 0, kg = 0, grip = 0, drag = 1, low = 1, high = 1, heat = 1, wear = 1, tireWear = 1, nosPow = 1.35, nosTime = 1, nosHeat = 9, cool = 1, coolRevs = 0, coolHot = 0;
	double launch0 = .55, launch1 = .72, squat = 1, turn = 1, stop = 1, barCap = 99, bar = 0, lift = 0, lag = 0, shift = 0, lo = 0, torque = 1, nitro = 0, g1 = .3, nosFill = 0; // nitro: seconds of boost in full bottles; nosFill: how much of that comes back each second
	std::vector<double> gears; int rev = 8000, hp = 0; bool autoBox = false;
	int Top() const { return static_cast<int>(gears.size()) - 1; }
};

struct Runner {
	Spec s; double x = 0, v = 0, rpm = .15, cut = 0, boost = 0, bm = 1, nos = 0, t = 0, done = 0, hot = 1, amp = 0, lt = 0, ang = 0, skill = 0;
	int g = 0; bool nosOn = false, slam = false; double finish = Finish;
	explicit Runner(const Spec& spec) : s(spec), nos(spec.nitro) {}
};

int RoundInt(double v);
// The engine's breathing: share of peak power at each share of the rev limit, and what tuning does to it there.
double Breath(double rpm);
double Manners(const Spec& s, double rpm); // cam, rod and fuel tuning low down and up top, and turbo lag
double EngineHp(const Spec& s, double rpm); // horsepower at this share of the rev limit
int PartIndex(const std::string& id);
const EngineDef* FindEngine(const std::string& id); // "stock:5" is the one car number 5 left the factory with
constexpr int MostMotors = 24, FirstBike = 33; // three motorcycles and two four wheelers close the car list
int BikeKind(int car); // 0 a car, 1 motocross, 2 sports, 3 cruiser, 4 two-stroke quad, 5 four-stroke quad
const DriveDef& FindDrive(const std::string& id);
std::string DriveOf(const CarState& c);
double Litres(const CarState& c);
std::string EngineName(const CarState& c);

struct EngineKind { int cyl = 8; bool vee = true, flat = false, blown = false, turbo = false, diesel = false, plane = false, twostroke = false; }; // plane: flat-plane crank
EngineKind KindOf(const CarState& c);

Spec Build(const CarState& car, bool stock = false);
Spec Worn(const CarState& car);
bool Broken(const CarState& c);
int Rating(const CarState& c);
int ClassOf(const CarState& c);
int NextClassAt(int cls);
int StageCost(const CarState& c, int stage);
int StageLevel(int part, int stage);
int MultCost(const CarState& c, double mult);
int RepairCost(const CarState& c);
double Prize(int t, int i);
double ClassMod(int t, int cls);
int Level(int xp, int* into = nullptr, int* need = nullptr);

std::string Launch(Runner& r);
std::string Shift(Runner& r);
void Step(Runner& r, double dt);
void DriveRival(Runner& r);
Runner Rival(int car, int i);
double BestTime(const Spec& sp);
std::string Money(double v);
std::string Fixed(double v, int places);

// One race, from countdown to finish.
struct RaceSim {
	int tier, index; CarState* car; Runner me, them; std::string rival; Wager wager; int rivalCar = 0;
	double tough = 1; double clock = -3.5, temp = 80, hurtEngine = 0, hurtTrans = 0, hurtTires = 0;
	int shifts = 0; bool perfectLaunch = false, cooked = false, slammed = false, wheelied = false, over = false;
	std::deque<std::string> messages;
	// the burnout: hold the gas to heat the tires, let go in the green
	static constexpr double BurnTime = 8, BurnLo = .6, BurnHi = .82, BurnBest0 = .66, BurnBest1 = .76;
	double burn = 0, tire = 0, settle = 0; int burnXp = 0; // burn: seconds left to do it; tire: 0 cold to 1 cooked
	bool Warming() const { return burn > 0 || settle > 0; }
	void EndBurnout();
	// staging: creep up to the line on the gas and let go on it. Once one car is in, the other has ten seconds
	static constexpr double StageTime = 10, StageFrom = -3.8, StageLo = -.32, StageHi = .12;
	struct Stage { bool on = false, me = false, them = false, noShow = false, back = false; double left = StageTime, still = 0, wait = 0, gone = 0, stop = 0; } stage; // noShow: the rival never made it
	bool Staging() const { return stage.on && !Warming(); } void AskToStage();
	// steering and crashing; metres from the middle of your lane, right is positive
	static constexpr double LaneMid = 2.6, LineAt = -1.65, WallAt = 2.87, FarWallAt = -8.07, BlowTime = 3;
	bool parts = true; int lost = 0, rivalLost = 0; // parts: pieces can come off
	double steer = 0, side = 0, yaw = 0, rivalSide = 0, hp = 100, cook = 0, dnfAt = 0; bool dead = false, blown = false; std::string dnf; // dnf: why you are out
	Dents dent{}, rivalDent{}; std::deque<double> hits;

	RaceSim(CarState* c, int t, int i, const Spec& mine, const Wager& w = Wager());
	void DoShift(); void DoDownshift();
	void DoNitro();
	void Tick(double dt, bool gas);
	bool Won() const { return dnf.empty() && me.done > 0 && (them.done <= 0 || me.done <= them.done); }
private:
	void Burnout(double dt, bool gas); void Creep(double dt, bool gas);
	void Swerve(double h); void Hit(double amount, const char* what); void Dnf(const std::string& why); double bumped = 0;
	void Heat(double dt);
	std::mt19937 rng; double left = 0;
};

struct CircuitSim;
struct RaceResult { bool win = false; std::string title, text; };

// Money, progress and purchases.
struct Career {
	std::string Driver() const { return S.name.empty() ? std::string("You") : S.name; }
	bool Christen(const std::string& name);   // the first name is free
	bool Rename(const std::string& name);     // later ones cost NameFee
	int CarePrice(int i) const;
	std::string CareBlock(int i) const;       // why the hospital says no, or empty
	bool Treat(int i);                        // healing and weight surgery
	bool Reshape(const LifeState& draft, int care); // care < 0: the free first creation
	void Recover(int days);
	bool Shave(int style);
	const Difficulty& Level_() const { return Difficulties[S.difficulty >= 0 && S.difficulty < 3 ? S.difficulty : 1]; }
	int Earn(double pay) const { return RoundInt(pay * Level_().pay); }
	SaveState S;
	int Lv() const { return Level(S.xp); }
	CarState* Owned(int id);
	CarState& Car();
	const CarState& Lead() const { for (const CarState& c : S.own) if (c.id == S.car) return c; return S.own.front(); } // the same car, just to look at
	bool TierOpen(int t) const { return t == 0 || S.beat[t - 1] >= LadderRaces; }
	int Reward(int t, int i) { return Earn(Prize(t, i) * ClassMod(t, ClassOf(Car())) * Distances[RaceDist()].purse * Boost(S.car)); }
	// fame and sponsors
	bool DealOn() const;                                  // a contract is running and you still own its car
	double Boost(int car) const { return DealOn() && S.dealCar == car ? Sponsors[S.deal].pay : 1; }
	bool Held(int part) const;                            // an upgrade the sponsor fitted to this car and holds you to
	std::string SponsorBlock(int i) const; bool Sign(int i); void TearUp(); void Fame(double by); std::string DealRace(int car);
	int showing = -1; std::string ShowLock(int i); bool PayShow(int i); int Medal(int i, double time) const; std::string ShowPay(int i, double time, bool out, int car); // sponsor races; showing: the one being run
	bool SeriesOn() const { return S.bossWins > 0 && S.bossTier >= 0; }
	int RaceDist() const { return SeriesOn() ? S.bossDist : S.dist; } // a boss series is run at one distance
	bool SeriesLock();                        // true, with a notice, while a boss series is under way
	void DropSeries() { S.bossWins = 0; S.bossTier = S.bossCar = -1; }
	std::string CarLock(int id) const;
	bool TakeCar(int id);
	bool BuyStage(int part);
	bool FitEngine(const std::string& id);    // buys a new one and puts what was in there on a stand; an empty id puts the car's own back
	bool Swappable(); void StoreMotor(); void DropIn(const CarState& motor); bool FitMotor(int i); int MotorValue(const CarState& motor) const; bool SellMotor(int i); int OwnMotor() const; // OwnMotor: where this car's first engine stands, or -1
	bool FitDrive(const std::string& id);
	bool FitAuto(bool on);
	bool ToggleBar(); bool FitChute(int i);
	bool FitFuel(int i);
	bool FitRadiator(int i);
	bool FitFan(int i);
	bool HasMat(int k, int i);
	bool FitMat(int k, int i);
	bool HasLook(const std::string& what) const; bool BuyLook(const std::string& what, double mult, int lv);
	bool FitKit(int slot, int i); bool FitFinish(int i); bool FitTint(int i); bool FitTank(int i); bool FitRims(int i); bool AddDecal(int art); void DropDecal(int i);
	void Repair();
	void Forfeit(RaceSim& R);
	RaceResult FinishRace(RaceSim& R);
	std::string CircuitLock(int i);               // why a street race is closed, or empty
	bool PayCircuit(int i);
	RaceResult FinishCircuit(CircuitSim& R, bool forfeit);

	// ---- life around the racing, in QmlLife.cpp
	std::string notice;                          // the latest news, shown at the top of the page
	int ride = -1;                               // a stolen car picked for the underground, or -1 for your own
	CarState& Ride() { return ride >= 0 && ride < static_cast<int>(S.life.stolen.size()) ? S.life.stolen[static_cast<size_t>(ride)] : Car(); }
	Spec MySpec(const CarState& c) const;        // your car with you in it, as you are today
	double Luck();                               // 0 to 1
	std::string Feel(int by, const std::string& why); std::string Hospital(); int MoodXP(int base) const;
	std::string AfterRace(int tier, bool slammed, double hours);
	int Comfort() const; double ExtraKg() const; double Dazed() const; int MaxHours() const; double HoursLeft() const; double Hour() const { return 8 + S.life.used; } int DayPhase() const; // 0 day, 1 dusk, 2 night
	bool Locked() const { return S.life.over || S.life.jail > 0; }
	void EndDay(); void ServeDay(); int Bail() const; void PayBail(); void Restart();
	bool MayRace(double hours, const CarState& c); std::string Police(int tier, bool hot); std::string Fine(int amount); std::string Arrest(int days, const std::string& why);
	// food, home and body
	int FoodPrice(const std::string& id) const; bool Eat(const std::string& id); void Tap(); void Soup(); bool Train(bool hard); bool TakeHome(const std::string& id); bool BuyFurn(const std::string& id); bool Owns(const std::string& furn) const;
	// town and people
	int Style() const; bool GoTo(const std::string& id); bool Walk(); bool Dress(const std::string& slot, const std::string& id); bool HasWear(const std::string& slot, const std::string& id) const; bool Cut(const std::string& id); bool Dye(int i); bool Drink(int i);
	Love* With(const std::string& who); const Love* With(const std::string& who) const; const Love* Spouse() const; const Love* Expecting() const; int Happy(double mood) const;
	std::string AskBlock(const std::string& who) const; bool Ask(const std::string& who); std::string DateBlock(const std::string& who, const std::string& date) const; bool Date(const std::string& who, const std::string& date); bool Gift(const std::string& who, const std::string& gift); bool GiveCar(const std::string& who, int car); int CarJoy(int car) const; bool Leave(const std::string& who);
	std::string WedBlock(const std::string& who) const; bool Wed(const std::string& who, const std::string& how); std::string BabyBlock(const std::string& who) const; bool Baby(const std::string& who); bool FamilyTime();
	// work
	JobLog& JobOf(const std::string& id); std::string WorkBlock(double hours, int lv, int style, bool drive) const; bool Work(const std::string& id, double score = .75); // score: how the shift's game went, 0 to 1
	 bool Gig(const std::string& id);
	// wagers and cups
	bool TierFree(int t) { return t == ClassOf(Car()) || (t > ClassOf(Car()) && TierOpen(t)); } std::vector<int> PinkCars(int t); bool Bet(int t, int i, Wager& out); bool BetPink(int t, int car, Wager& out); void SettleAbandoned();
	int CupFee(int t) const; int CupCash(int t) const; int CupCar(int t) const; bool EnterCup(bool car, int t); bool CupRace(Wager& out); void DropCup(); bool CupLock();
	// other ways to get and lose cars
	struct Junk { int car, odo, price, engine, trans, tires; double tired; }; std::vector<Junk> UsedStock() const; bool BuyUsed(int car); double HotRisk(int car) const; bool BuyHot(int car); int SellValue(int car); bool Sell(int car);
	int SpotCar(int spot) const; std::string SpotBlock(int spot) const; bool Lift(int spot, Lock& out); void EndLift(const Lock& l); int FencePrice(int i) const; bool Fence(int i); bool BuyCloner();
private:
	bool Pay(int cost, int level);
	void Wear(RaceSim& R, int& e, int& t, int& w); std::string Settle(const Wager& w, bool win); std::string CupResult(bool win); std::string LoveNight(); std::string FamilyNight(); void Gain(int xp, std::string& text); void HerMood(const std::string& who, double by); std::string Payday(int pay, double risk, bool& caught); void ClockIn(double hours, bool drive); std::mt19937 luck{std::random_device{}()};
};
}
