#pragma once

#include "QmlAnnouncer.h"
#include "QmlCircuit.h"
#include "QmlModels.h"
#include "QmlPeople.h"
#include "QmlScenes.h"
#include "QmlWorld.h"

#include <array>
#include <map>
#include <optional>

// Runs the show: which screen is up, where every object and the camera are, and when to play sounds.
namespace QML {
enum class Sound { Click, Beep, Go, Shift, Bad, Nitro, Win, Lose, Crash, Horn };

struct Obj { MeshPtr mesh; Xf at; float scale = 1; bool on = false; bool keep = false; std::array<float, 6> cloud{{-1, 0, 0, 0, 0, 0}}; std::shared_ptr<const Live> live; bool hop = false; Xf from; }; // cloud: for smoke, its age from 0 to 1, how thick it is, which pattern, and its colour; keep: it will be wanted again soon, so only move it out of sight while it is off; hop: it was put here rather than moved here, and from is where the last picture should have shown it; live: the mesh bends, and these are its points now
struct Cam { V3 pos, aim; float fov = 60, roll = 0; };            // fov is horizontal, in degrees
enum class Scene { Room, Strip, City, Town, Inside, Yard, House, World };
struct LampDef { V3 pos, dir; const char* hex; float candela, radius, cone; bool shadow; Scene scene; int car = -1; bool on = true; bool fine = false; }; // fine: casts shadows too when they are set to Ultra
// car 0-3 rides along, -1 stays put

// Photo mode: everything you can set about a picture. Angles are in degrees, distances in metres.
struct Photo {
	bool on = false; int place = 0, light = 0, filter = 0, pose = 1; bool hero = false, clean = false, grid = false, spin = false; // light: 0 day, 1 dusk, 2 night; clean hides the menus
	float yaw = 215, pitch = 8, dist = 7.5f, x = 0, y = 0, z = .65f, fov = 45, roll = 0, turn = 0, wheels = 0, blur = 0, focus = 0, bright = 0, contrast = 1, colour = 1, bloom = .8f, edge = .3f, side = 0; // focus: metres in front of or behind the car; side: moves the middle of the view right, clear of the menu
};
extern const char* const PhotoPlaces[9]; extern const char* const PhotoFilters[9]; extern const char* const PhotoPoses[4];

class Director {
public:
	Career career; std::optional<RaceSim> race; std::optional<CircuitSim> street; RaceResult result;
	float intro = 0; int introCar = 0; bool done = false; bool gasHeld = false;
	int view = 0; bool openDoors = false, openHood = false, openTrunk = false; Controls wheel; // view: 0 chase, 1 driver's seat, 2 overhead (underground only)                        // street race view and input
	std::optional<Roam> roam; Photo photo;                        // driving around town; taking pictures
	std::function<void(int, const std::function<void(int)>&)> crew; // runs a job for 0 to n-1 on several threads, when the engine offers it
	std::vector<LampDef> lamps; std::vector<Obj> objs; Cam cam; std::vector<Sound> sounds; std::vector<std::string> calls; Announcer pa;

	Director();
	void Menu();
	void Preview(const CarState& c);
	void StartRace(int tier, int index) { Wager w; w.t = tier; w.i = index; w.dist = career.RaceDist(); StartRace(w); }
	void StartRace(const Wager& w);                               // the ladder, a wager or a tournament round
	void StartRoam(const std::string& target = "");               // out on the streets, with a marker over the place you picked
	bool Park();                                                  // go into the shop you have stopped at
	void LeaveRoam();
	void StartPhoto(); void EndPhoto(); void SetPhoto();          // SetPhoto: call after changing the place, light, pose or person
	bool Out() const { return Racing() || roam.has_value(); }
	void Visit(Set s, const std::string& with = "");              // which place stands behind the menu, and who you are looking at
	Set Place() const { return set; }
	bool HasBed() const { return show.model.tonneau; }
	// the creator and the surgery screens show a face that is not saved yet
	std::optional<LifeState> draft; bool faceCam = false; float viewYaw = .15f, eyeZ = 1.62f;
	bool Outdoors() const { const Scene s = Where(); return s != Scene::Room && s != Scene::Inside && s != Scene::House; }
	int phase = 2;                                                // light outside: 0 day, 1 dusk, 2 night
	bool Project(const V3& at, float aspect, float& sx, float& sy) const; // where a point is on screen, 0 to 1
	void StartStreet(int circuit);
	void StartShow(int i);                                        // a sponsor race, on the strip or a circuit
	void SkipIntro() { if (Racing() && intro > 0) intro = 0; else if (Burning() && race->burn > 0) race->burn = 0; }
	bool Burning() const { return race && intro <= 0 && race->Warming(); }
	bool Racing() const { return race.has_value() || street.has_value(); }
	Scene Where() const { if (podiumUp) return Scene::Room; if (roam) return Scene::World; if (photo.on) { const Scene l[9] = {Scene::Room, Scene::Strip, Scene::City, Scene::World, Scene::World, Scene::Yard, Scene::Yard, Scene::Yard, Scene::Room}; return l[photo.place]; } if (race) return Scene::Strip; if (street) return Scene::City; return set == Set::Town ? Scene::Town : set == Set::Home ? Scene::House : set == Set::Mood ? Scene::Yard : set == Set::Wardrobe || set == Set::Gala || set == Set::Hospital || set == Set::Jail || set == Set::Date || set == Set::Under || set == Set::Arena || set == Set::JobOffice || set == Set::Cartel || set == Set::Meet || set == Set::Bookie ? Scene::Inside : set == Set::UsedLot || set == Set::Alley ? Scene::Yard : Scene::Room; }
	std::string Offer() const;                                    // what the use button would do here: a shop, a ferry, or nothing
	bool Ferry();                                                 // get on, or skip the crossing; false if this isn't about a ferry
	V3 TownTag(size_t place, float wide, float tall, float boxW, float boxH) const; // where a shop's name goes on the map picture: over the shop, moved along if two would touch
	float Shake() const { constexpr float much[3] = {0, .4f, 1}; return much[std::max(0, std::min(2, career.S.gfx.shake))]; }
	bool bare = false; float opened = 0;                          // bare: the menu is folded away; opened: how far the view has moved over to the middle
	void NextView() { view = (view + 1) % (street ? 3 : 2); }
	void Crowd();                                                 // shows as many people as the settings ask for
	bool LampOn(const LampDef& l) const;
	Xf LampAt(const LampDef& l) const;                            // p is the place, x the direction
	void DoShift() { if (race && intro <= 0) race->DoShift(); }
	void DoDownshift() { if (race && intro <= 0) race->DoDownshift(); }
	void PullChute();
	void Backfire(int bangs);                                     // flames out of your pipes, to go with that many pops
	void DoNitro() { if (race && intro <= 0) race->DoNitro(); }
	void Forfeit();
	void Update(float dt);
	Xf CarAt(int which) const;                                    // 0 is you, the rest are rivals
	bool wantSave = false;                                        // set when there is something new to save

private:
	// what the driver is doing; one frame's worth
	struct Drive { float distance = 0, wheelie = 0, steer = 0, push = 0, lean = 0; bool nitro = false; int gear = 0; bool hold = false, down = false; }; // down: a bike lying on its side; push: -1 braking to 1 hard acceleration; hold: hand resting on the lever
	int chuteAt = 0; float chuteOut = 0; void Canopy(float dt);
	int treeAt = 0, bursts = 0; float lit[2] = {0, 0}; void Burst(float dt);
	enum Bone { Body, Wheel0, Flame = 5, Inside, DoorL, DoorR, Hood, Trunk, Helm, Lever, Legs, Torso, Head, UpperL, LowerL, UpperR, LowerR, Under, Bones = Under + CarModel::Links };
	struct Rig { CarModel model; int first = 0, gear = 0; float reach = 0, shift = 0, lean = 0, kick = 0, turn = 0, swing[3] = {0, 0, 0}; bool boosting = false; float extra = 0; bool front = false, rear = true; float dip[3] = {0, 0, 0}, dipV[3] = {0, 0, 0}, up = 0; int id = -1; Dents shown{}; int lost = 0, flying = 0; V3 was, vel; bool moved = false; float tip = 0, over = 0; };                // tip: how far a bike leans, over: fallen // body, four wheels, flame
	struct Piece { V3 p, v, mid; float yaw = 0, pitch = 0, roll = 0, spin = 0, turn = 0; }; // a door, lid or wheel that has come off
	std::array<std::array<Piece, 8>, 5> loose; static int BoneOf(int piece) { return piece < 4 ? Wheel0 + piece : piece < 6 ? DoorL + piece - 4 : piece == 6 ? Hood : Trunk; }
	bool TearOff(Rig& r, int lost, bool fly); void Tumble(Rig& r, const Xf& at, float dt);
	MeshPtr skies[3]; int greetLamp = -1; MeshPtr strips[5][3]; float stripEnd = StripEnd; void Venue_(int v, int dist); int backdrop = 0, folk[5] = {0, 0, 0, 0, 0}; Set set = Set::Showroom; std::string dressed, with_; bool podiumUp = false; void Winner(const Xf& at, bool you); Figure posed[5]; std::vector<std::pair<std::string, Figure>> wardrobe; void Dressed(int slot, const Look& l); void Fidget(float dt); bool due[5] = {}; float rested[5] = {9, 9, 9, 9, 9}; Xf headAt[5]; void Step(float dt); void Stand(int slot, const Look& l, const Xf& at, float scale = 1);
	struct Dancer { int look = 0, step = 0; V3 home; Xf street; }; // step: how far round the dance this one is; everybody with the same look is on a different step, so each pose is needed exactly once
	static constexpr int DanceLooks = 8, DanceSteps = 12, WalkLooks = 8, WalkSteps = 12, FlagSteps = 10, SwimLooks = 6; int swimmers = 0; void Swim(); int dancers = 0, lights = 0; std::vector<Xf> flagHands; void Hire(Scene s); void Ended();
	std::vector<DriverModel> people; std::map<int, DriverModel> riders; // the same four, dressed for a bike
	struct Bit { int obj; V3 vel; float life = 0, size = 1, spin = 0, turn = 0, lean = 0, whole = 1; };
	int Add(const MeshPtr& m); void Fit(Rig& r, const CarState& s); void Show(const Rig& r, bool on); void Pose(Rig& r, const Xf& at, const Drive& d, float dt); void Driver(Rig& r, const Xf& body, const Drive& d, float dt); void Seat(const Rig& r, const V3& ahead);
	mutable std::vector<V3> tags; mutable V3 tagsFor, tagsFrom; static constexpr int Boats = 6, Gulls = 12, HarbourParts = 9 + Boats + Gulls; /* the last is the airliner */ int harbour = 0, landed = -1; MeshPtr gull[3]; void Harbour(const Roam* r); void Go(Scene s); void RoamUpdate(float dt); void PhotoUpdate(float dt); void NearLamps(const V3& at); void Thin(); int detail = 0; Xf photoAt; int townLife = 0; void TownLife(); static constexpr int TownCars = 30, TownWalkers = 40, TownBirds = 7; static constexpr int TownMovers = TownCars + TownWalkers + TownBirds + 12; MeshPtr movers[12][24]; int townObj = 0, beacon = 0, rain = 0, traffic = 0, people_ = 0; float held = 0, ended = 0; void Animate(float dt); void Bits(float dt); void Dance(); void StreetUpdate(float dt); void TurnWheel(float dt, double pace); void Damage(Rig& r, const Dents& d); void Smolder(const V3& hood, double hp, bool dead, float dt); void BurnUpdate(float dt); void Podium(); void Spark(const V3& at, int count); void Lamps(); enum Cloud_ { White, Soot, Dust }; void Puff(const V3& at, float size, int kind = White, const V3& push = V3()); void Party(const V3& at); float Rand(float a, float b);
	Rig cars[Grid], show; std::vector<int> world, room, bulbs; std::vector<Dancer> crowd; std::vector<Bit> puffs, confetti, sparks, flames, shards, scrapes; size_t nextFlame = 0, nextShard = 0, nextScrape = 0; float jolt = 0; float owed = 0; void Skid(float dt); std::map<std::string, std::array<MeshPtr, 10>> bits_; void Shatter(const V3& at, const V3& vel, const std::string& paint, int count); void Scrape(const V3& at, const V3& along); int sky = 0, city = 0, built = -1, podium = 0; float camYaw = 0, hands = 0, steerNow = 0, push = 0, lean[Grid] = {0, 0, 0, 0}, rolled[Grid] = {0, 0, 0, 0}, speed[Grid] = {0, 0, 0, 0}; size_t nextSpark = 0; int flagger = 0, arms[2] = {0, 0}; size_t nextPuff = 0; int beat = 0; float time = 0, after = 0, turn = 2.5f; bool snap = true; std::mt19937 rng;
};
}
