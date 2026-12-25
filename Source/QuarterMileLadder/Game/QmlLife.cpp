#include "QmlLife.h"

#include "QmlCircuit.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace QML {
const std::vector<FoodDef> Foods = {
	{"water", "Bottled water", 5, 0, 35, 0},
	{"sport", "Sports drink", 12, 0, 50, 0},
	{"soda", "Jumbo soda", 6, 0, 25, 0.4},
	{"salad", "Garden salad", 25, 25, 10, 0},
	{"chicken", "Chicken and rice", 40, 45, 0, 0.2},
	{"burger", "Burger and fries", 20, 45, 0, 1},
	{"pizza", "Large pizza", 35, 70, 0, 2.2},
	{"bbq", "All-you-can-eat BBQ", 60, 100, 0, 4}};
const std::vector<HomeDef> Homes = {
	{"trailer", "Rusty trailer", 3000, 20, 2, 1},
	{"apt", "City apartment", 12000, 35, 4, 2},
	{"house", "Suburban house", 45000, 52, 7, 3},
	{"villa", "Hillside villa", 180000, 70, 11, 4}};
const std::vector<FurnDef> Furns = {
	{"bed", "Comfy bed", 600, 12, "Better sleep"},
	{"sofa", "Leather sofa", 900, 8, "Somewhere to sit"},
	{"tv", "Big screen TV", 1500, 7, "Race replays all night"},
	{"fridge", "Stocked fridge", 2000, 5, "Meals cost 25% less"},
	{"tread", "Treadmill", 2500, 0, "Free hard workouts"},
	{"plant", "Potted plants", 300, 3, "A bit of green"},
	{"tub", "Hot tub", 14000, 18, "Pure luxury"}};
const std::vector<WearDef> Clothes = {
	{"top", "tee", "Plain tee", 0, "#22b8cc", 0},
	{"top", "flannel", "Flannel shirt", 90, "#b0413e", 5},
	{"top", "hoodie", "Shop hoodie", 160, "#4a4f66", 7},
	{"top", "leather", "Leather jacket", 650, "#1b1b22", 18},
	{"top", "racing", "Racing jacket", 1400, "#d5303e", 25},
	{"top", "suit", "Tailored suit", 3200, "#2c2f52", 40},
	{"pants", "jeans", "Blue jeans", 0, "#2c3550", 0},
	{"pants", "black", "Black jeans", 120, "#15151b", 6},
	{"pants", "cargo", "Cargo pants", 95, "#5c6b45", 4},
	{"pants", "slacks", "Dress slacks", 420, "#4a4a55", 14},
	{"shoes", "sneaks", "Old sneakers", 0, "#dddddd", 0},
	{"shoes", "boots", "Work boots", 150, "#7a5230", 6},
	{"shoes", "hitops", "High tops", 260, "#e0243c", 10},
	{"shoes", "loafers", "Italian loafers", 900, "#3a1d12", 18},
	{"hat", "none", "No hat", 0, "#000000", 0},
	{"hat", "cap", "Ball cap", 45, "#2f7bff", 3},
	{"hat", "beanie", "Beanie", 40, "#8b5cf6", 3},
	{"hat", "cowboy", "Cowboy hat", 380, "#b98a52", 10},
	{"hat", "shades", "Aviator shades", 240, "#111111", 12}};
const std::vector<HairDef> Hairs = {
	{"crop", "Short crop", 0},
	{"buzz", "Buzz cut", 15},
	{"mullet", "Mullet", 35},
	{"spikes", "Messy", 45},
	{"fade", "Fade", 40},
	{"sidepart", "Side part", 45},
	{"undercut", "Undercut", 55},
	{"slick", "Slicked back", 50},
	{"curly", "Curls", 55},
	{"cornrows", "Cornrows", 80},
	{"dreads", "Dreads", 90},
	{"topknot", "Top knot", 50},
	{"bob", "Bob", 50},
	{"pixie", "Pixie cut", 50},
	{"wavy", "Long waves", 65},
	{"pony", "Ponytail", 40},
	{"braid", "Braid", 60},
	{"bun", "Bun", 45},
	{"pigtails", "Pigtails", 50},
	{"long", "Long", 50},
	{"pompadour", "Pompadour", 60},
	{"mohawk", "Mohawk", 55},
	{"afro", "Afro", 55},
	{"bald", "Clean shave", 10}};
const std::vector<DyeDef> Dyes = {
	{"Black", "#17120f", 0},
	{"Brown", "#3a2718", 0},
	{"Blonde", "#e0b15a", 40},
	{"Red", "#a33d22", 40},
	{"Silver", "#c5c9d6", 60},
	{"Electric blue", "#2f7bff", 75},
	{"Hot pink", "#ff2bd6", 75}};
const std::vector<TraitDef> Traits = {
	{"Face shape", 0, 3, 0, "", ""}, {"Jaw", 0, 5, 2, "Narrow", "Wide"}, {"Chin", 0, 5, 2, "Short", "Long"}, {"Cheekbones", 0, 5, 2, "Flat", "High"},
	{"Nose size", 0, 5, 2, "Small", "Large"}, {"Nose width", 0, 5, 2, "Thin", "Broad"}, {"Lips", 0, 5, 2, "Thin", "Full"}, {"Eye size", 0, 5, 2, "Small", "Large"},
	{"Eye spacing", 0, 5, 2, "Close", "Wide"}, {"Eye color", 0, 4, 0, "", ""}, {"Eyebrows", 0, 5, 2, "Fine", "Heavy"}, {"Ears", 0, 5, 2, "Small", "Large"},
	{"Age", 0, 4, 0, "Young", "Older"}, {"Facial hair", 0, 11, 1, "", ""},
	{"Shoulders", 1, 5, 2, "Narrow", "Broad"}, {"Chest", 1, 5, 2, "Slight", "Full"}, {"Waist", 1, 5, 2, "Trim", "Thick"}, {"Hips", 1, 5, 2, "Narrow", "Wide"},
	{"Arms", 1, 5, 2, "Lean", "Muscular"}, {"Legs", 1, 5, 2, "Lean", "Muscular"}, {"Height", 2, 5, 2, "Short", "Tall"}};
const char* const EyeNames[4] = {"Brown", "Blue", "Green", "Dark"};
const char* const BeardNames[11] = {"Clean shaven", "Stubble", "Goatee", "Full beard", "Moustache", "Horseshoe", "Chin strap", "Van Dyke", "Long beard", "Mutton chops", "Soul patch"};
std::vector<int> StockBody() { std::vector<int> v; for (const TraitDef& t : Traits) v.push_back(t.stock); return v; }
const std::vector<CareDef> Care = {
	{"checkup", "Check-up and patch", "Health +35. 1 hour.", 0, 120, 0, 1, 35},
	{"treat", "Full treatment", "Health back to 100. 3 hours.", 0, 350, 0, 3, 100},
	{"drip", "IV drip", "Food and water back to 90. 1 hour.", 0, 80, 0, 1, 0},
	{"lipo", "Liposuction", "Take off up to 8 kg. 2 days in bed.", 1, 4500, 2, 0, 8},
	{"band", "Gastric surgery", "Take off up to 20 kg. 4 days in bed.", 1, 11000, 4, 0, 20},
	{"face", "Face surgery", "Change your face. 3 days in bed.", 2, 6000, 3, 0, 0},
	{"sculpt", "Body sculpting", "Shoulders, chest, waist, hips, arms and legs. 3 days in bed.", 2, 8000, 3, 0, 1},
	{"height", "Height surgery", "Taller or shorter. 8 days in bed.", 2, 20000, 8, 0, 2}};

const std::vector<PlaceDef> Places = {
	{"home", "Your place", 90, 250, "#22e5ff", "go", "life"},
	{"track", "Drag strip", 690, 60, "#ff2bd6", "go", "ladder"},
	{"walt", "Walt's Speed Shop", 520, 70, "#ffd21f", "go", "tune"},
	{"vinny", "Vinny's Auto Palace", 330, 55, "#ffb020", "go", "dealer"},
	{"park", "Central Park", 630, 172, "#3dff9a", "park", ""},
	{"earl", "Honest Earl's", 75, 70, "#c9a227", "go", "used"},
	{"alley", "Back alley", 75, 165, "#7a2a34", "go", "black"},
	{"hall", "Town Hall", 210, 265, "#e8d9a0", "hall", ""},
	{"hospital", "St. Piston Hospital", 590, 285, "#ff4d5e", "hospital", ""},
	{"police", "Police station", 720, 135, "#2f7bff", "police", ""},
	{"mart", "Moonlight Mart", 210, 170, "#3dff9a", "food", "water sport soda salad"},
	{"burger", "Burger Barn", 350, 200, "#ff8a1f", "food", "burger soda water"},
	{"pizza", "Slice City", 480, 250, "#ff5468", "food", "pizza soda water"},
	{"smoke", "Old Ember Smokehouse", 480, 205, "#c9824a", "food", "bbq chicken water"},
	{"green", "Green Fork", 190, 75, "#2fbf71", "food", "salad chicken water sport"},
	{"threads", "Thread Garage", 420, 135, "#4db5ff", "clothes", "top pants shoes"},
	{"hats", "Lid and Shade Co.", 515, 140, "#8b5cf6", "clothes", "hat"},
	{"salon", "Chop Shop Salon", 300, 285, "#ff7ae6", "salon", ""},
	{"gifts", "Heart and Spark Gifts", 725, 285, "#ff5468", "gifts", ""},
	{"piston", "The Rusty Piston", 130, 335, "#d9a520", "bar", ""},
	{"neon", "Neon Lounge", 660, 345, "#c44dff", "bar", ""}};
const std::vector<GirlDef> Girls = {
	{"roxy", "Roxy", 26, "piston", 0, "movie", "tools", "Rebuilds carburettors for fun.", 1, "pony", 3, "#2fbf71", "#2c3550", "#7a5230"},
	{"dani", "Dani", 28, "piston", 20, "burger", "tickets", "Never misses a race night.", 3, "long", 0, "#ffb020", "#15151b", "#dddddd"},
	{"jade", "Jade", 25, "neon", 35, "dance", "jewelry", "Owns the dance floor at Neon Lounge.", 0, "bob", 6, "#c44dff", "#2a1420", "#e0243c"},
	{"sienna", "Sienna", 29, "neon", 60, "dinner", "flowers", "Architect with expensive taste.", 2, "long", 1, "#e0243c", "#1a1233", "#111111"},
	{"ryder", "Ryder", 27, "piston", 0, "movie", "tools", "Builds turbo kits in his garage.", 1, "fade", 1, "#2fbf71", "#2c3550", "#dddddd", true, 1},
	{"marcus", "Marcus", 30, "piston", 20, "burger", "tickets", "Runs the lights at the drag strip.", 4, "cornrows", 0, "#ffb020", "#15151b", "#dddddd", true, 2},
	{"kai", "Kai", 26, "neon", 35, "dance", "jewelry", "Resident DJ at Neon Lounge.", 2, "undercut", 0, "#c44dff", "#2a1420", "#111111", true, 0},
	{"adrian", "Adrian", 32, "neon", 60, "dinner", "flowers", "Surgeon who drives far too carefully.", 0, "sidepart", 1, "#e0243c", "#1a1233", "#111111", true, 3}};
static std::string Theirs(const std::string& who, bool first = true) { const GirlDef* g = Find(Girls, who); const bool man = g && g->man; return first ? (man ? "His" : "Her") : (man ? "his" : "her"); }
const std::vector<DateDef> Dates = {
	{"park", "Walk in the park", 0, 1, 8, false},
	{"burger", "Burger night", 30, 1.5, 12, false},
	{"movie", "Drive-in movie", 45, 2.5, 16, true},
	{"dance", "Night of dancing", 80, 2.5, 17, false},
	{"dinner", "Fancy dinner", 250, 2, 22, false},
	{"cruise", "Night cruise", 20, 2, 18, true}};
const std::vector<GiftDef> Gifts = {
	{"chocolates", "Chocolates", 18, 6},
	{"flowers", "Flowers", 25, 7},
	{"plush", "Plush bear", 60, 9},
	{"tools", "Chrome tool set", 150, 10},
	{"tickets", "Concert tickets", 220, 14},
	{"jewelry", "Necklace", 600, 18}};
const std::vector<WeddingDef> Weddings = {
	{"court", "Courthouse wedding", 1000, 10},
	{"garden", "Garden wedding", 8000, 25},
	{"grand", "Grand wedding", 30000, 40}};
const std::vector<JobDef> Jobs = {
	{"wrench", "Walt's Speed Shop", false, 4, 1, 0, false, {{"Floor sweeper", 120, 0}, {"Apprentice", 220, 0}, {"Mechanic", 380, 0}, {"Lead tech", 650, 0}, {"Shop foreman", 1100, 0}}},
	{"pizza", "Slice City delivery", false, 3, 1, 0, true, {{"Delivery driver", 100, 0}, {"Senior driver", 180, 0}, {"Shift lead", 300, 0}, {"Store manager", 520, 0}, {"Franchise owner", 950, 0}}},
	{"crew", "The night crew", true, 3, 1, 0, false, {{"Lookout", 260, 0.14}, {"Runner", 520, 0.13}, {"Fixer", 1000, 0.12}, {"Lieutenant", 2000, 0.11}, {"Crew boss", 3800, 0.1}}},
	{"burger", "Burger Barn kitchen", false, 3, 1, 0, false, {{"Dishwasher", 90, 0}, {"Fry cook", 160, 0}, {"Grill lead", 270, 0}, {"Kitchen manager", 470, 0}, {"Store owner", 850, 0}}},
	{"hustle", "Parking lot hustler", true, 2, 1, 0, false, {{"Card shill", 150, 0.1}, {"Dice runner", 280, 0.1}, {"Table boss", 500, 0.09}, {"Back room host", 900, 0.09}, {"Casino king", 1700, 0.08}}},
	{"taxi", "City cab company", false, 4, 2, 0, true, {{"Night cabbie", 180, 0}, {"Day cabbie", 310, 0}, {"Airport driver", 520, 0}, {"Dispatcher", 850, 0}, {"Fleet owner", 1450, 0}}},
	{"sales", "Vinny's Auto Palace sales", false, 4, 3, 20, false, {{"Lot washer", 150, 0}, {"Junior salesman", 300, 0}, {"Salesman", 550, 0}, {"Sales manager", 950, 0}, {"General manager", 1600, 0}}},
	{"knockoff", "Knock-off parts ring", true, 3, 3, 0, false, {{"Box packer", 350, 0.13}, {"Label maker", 650, 0.12}, {"Swap meet seller", 1150, 0.12}, {"Distributor", 2100, 0.11}, {"Kingpin", 3900, 0.1}}},
	{"paint", "Body and paint shop", false, 4, 4, 0, false, {{"Sander", 200, 0}, {"Masker", 340, 0}, {"Painter", 580, 0}, {"Airbrush artist", 1000, 0}, {"Custom shop owner", 1800, 0}}},
	{"boost", "Race fixing syndicate", true, 3, 4, 0, false, {{"Bet taker", 420, 0.15}, {"Bookie", 800, 0.14}, {"Odds setter", 1500, 0.13}, {"Fixer in chief", 2800, 0.12}, {"The house", 5200, 0.11}}},
	{"chop", "Chop shop", true, 4, 5, 0, false, {{"Parts puller", 500, 0.18}, {"Wrench hand", 900, 0.17}, {"Lead cutter", 1700, 0.16}, {"Shop runner", 3200, 0.15}, {"Chop king", 6000, 0.14}}},
	{"medic", "Track safety crew", false, 3, 5, 0, false, {{"Flag marshal", 220, 0}, {"Fire crew", 390, 0}, {"Rescue tech", 660, 0}, {"Safety captain", 1100, 0}, {"Race director", 1900, 0}}},
	{"tow", "Towing and recovery", false, 3, 6, 0, true, {{"Tow helper", 200, 0}, {"Tow driver", 360, 0}, {"Recovery pro", 600, 0}, {"Fleet boss", 1000, 0}, {"Company owner", 1700, 0}}},
	{"runner", "Moonshine running", true, 3, 6, 0, true, {{"Loader", 480, 0.17}, {"Back road driver", 900, 0.16}, {"Route boss", 1700, 0.15}, {"Still owner", 3200, 0.14}, {"Moonshine baron", 6200, 0.13}}},
	{"media", "Car channel host", false, 3, 7, 35, false, {{"Camera helper", 260, 0}, {"Video editor", 480, 0}, {"Co-host", 900, 0}, {"Host", 1700, 0}, {"Network star", 3200, 0}}},
	{"wheel", "Wheelman for hire", true, 2, 8, 30, true, {{"Errand driver", 700, 0.18}, {"Courier", 1400, 0.17}, {"Wheelman", 2800, 0.16}, {"Ace wheelman", 5000, 0.15}, {"Ghost driver", 9000, 0.13}}},
	{"hacker", "Tuner hacker crew", true, 3, 9, 0, false, {{"Script runner", 800, 0.15}, {"Code cracker", 1500, 0.14}, {"System breaker", 2800, 0.13}, {"Mastermind", 5200, 0.12}, {"Ghost in the grid", 9800, 0.11}}},
	{"pro", "Factory race team", false, 5, 10, 20, true, {{"Tire changer", 400, 0}, {"Pit crew chief", 750, 0}, {"Test driver", 1400, 0}, {"Factory driver", 2600, 0}, {"Team principal", 4800, 0}}},
	{"fence", "Hot goods dealing", true, 4, 11, 45, false, {{"Go-between", 1100, 0.18}, {"Dealer", 2100, 0.17}, {"Broker", 4000, 0.16}, {"Art of the deal", 7500, 0.15}, {"Underworld banker", 13000, 0.14}}}};
const std::vector<GigDef> Gigs = {
	{"move", "Help a neighbour move", "Heavy boxes, decent tip.", false, 3, 1, 0, false, 200, 0},
	{"wash", "Charity car wash", "Good cause, good mood.", false, 2, 1, 0, false, 150, 0},
	{"flyer", "Stick up illegal race flyers", "Easy money, mostly.", true, 2, 1, 0, false, 300, 0.12},
	{"dogs", "Dog walking marathon", "Six dogs, one leash hand.", false, 2, 1, 0, false, 120, 0},
	{"tip", "Sell a fake race tip", "Somebody will believe anything.", true, 2, 1, 0, false, 400, 0.18},
	{"snow", "Holiday light parade", "Drive a float through downtown.", false, 3, 2, 0, true, 600, 0},
	{"tags", "Paint the water tower", "Your crew wants its name up high.", true, 3, 2, 0, false, 800, 0.2},
	{"judge", "Judge a burnout contest", "Clipboard, earplugs, free lunch.", false, 3, 3, 0, false, 900, 0},
	{"rig", "Rig a carnival raffle", "The big teddy bear was never on offer.", true, 3, 3, 0, false, 1800, 0.25},
	{"show", "County car show", "Show off your ride and yourself.", false, 4, 4, 25, true, 2500, 0},
	{"repo", "Borrow a mayor's limo", "A rival wants it gone for one night.", true, 3, 4, 0, true, 3500, 0.3},
	{"model", "Calendar photo shoot", "Lean on a hood and look cool.", false, 3, 5, 40, false, 3000, 0},
	{"deliver", "Cross-state car delivery", "A collector wants it driven, not shipped.", false, 8, 6, 0, true, 5500, 0},
	{"ad", "Star in a car commercial", "They need a face with some style.", false, 5, 7, 55, true, 8000, 0},
	{"getaway", "Gallery getaway", "Wait outside. Drive fast. Forget faces.", true, 4, 7, 0, true, 9000, 0.38},
	{"convoy", "Midnight convoy", "Unmarked trucks. No questions.", true, 5, 8, 0, true, 14000, 0.4},
	{"stunt", "Movie stunt jump", "One jump, one take. It can hurt.", false, 4, 9, 0, true, 15000, 0},
	{"train", "Midnight freight job", "A boxcar of crate engines goes missing.", true, 6, 10, 0, true, 28000, 0.45},
	{"heist", "The big casino getaway", "One night that could set you up for life.", true, 4, 12, 40, true, 60000, 0.55},
	{"legend", "Exhibition run for charity", "A packed stadium wants a show.", false, 4, 12, 30, true, 25000, 0},
	{"vault", "The mayor's vault", "Black tie on the way in, rubber on the way out.", true, 6, 14, 60, true, 120000, 0.6}};
const std::vector<SpotDef> Spots = {
	{"mall", "Mall parking lot", 1, 3, 0, 1, 0.3, 0.75},
	{"earllot", "Honest Earl's lot", 3, 4, 1, 2, 0.3, 0.9},
	{"stadium", "Stadium parking lot", 4, 4, 0, 2, 0.35, 1},
	{"vinnylot", "Vinny's dealership", 6, 5, 2, 3, 0.45, 1.15},
	{"luxury", "Hightower Motors dealership", 12, 6, 3, 4, 0.55, 1.35}};
const char* const Skins[5] = {"#f6d0b1", "#e2a67e", "#c98e66", "#8d5a3b", "#5b3826"};
const char* const Sharks[5] = {"Knuckles Nolan", "Big Sal", "Two-Lane Tanya", "Ace Delgado", "Mama Vroom"};
const char* const Rounds[3] = {"Quarter-final", "Semi-final", "Final"};
const double RaceHours[5] = {1, 1.5, 2, 2.5, 3};
const int Promotions[5] = {0, 3, 8, 15, 25};

namespace {
const char* const Field[12] = {"Turbo Tess", "Diesel Dan", "Lowrider Lou", "Quarter Quinn", "Boost Bailey", "Slick Rhodes", "Axle Alvarez", "Nitro Nadia", "Gearhead Gus", "Burnout Bex", "Clutch Carter", "Piston Pete"};
const char* const KidNames[16] = {"Ava", "Leo", "Mia", "Max", "Nora", "Eli", "Zoe", "Jax", "Ruby", "Finn", "Luna", "Cole", "Ivy", "Axel", "Hazel", "Dash"};
const double HotRisks[4] = {.25, .35, .45, .3};
constexpr int NewCarFrom = 0;
double Pin(double v) { return std::max(0.0, std::min(100.0, v)); }
template <class T> bool In(const std::vector<T>& l, const T& v) { return std::find(l.begin(), l.end(), v) != l.end(); }
double Seeded(double n) { const double x = std::sin(n * 12.9898) * 43758.5453; return x - std::floor(x); }
double Worth(const CarState& c) { return 1 - (c.dEngine + c.dTrans + c.dTires) / 600; }
std::string Lower(std::string s) { for (char& c : s) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c); return s; }
std::string Signed(int v) { return (v > 0 ? "+" : "") + std::to_string(v); }
CarState Fresh(int id) { CarState c; c.id = id; return c; }
const char* const DrunkText = "You have been drinking. No driving until you have slept.";
}
const WearDef* FindWear(const std::string& slot, const std::string& id) { for (const WearDef& w : Clothes) if (slot == w.slot && id == w.id) return &w; return nullptr; }
const char* MoodName(double mood) { return mood >= 75 ? "Fired up" : mood >= 55 ? "Good" : mood >= 30 ? "Meh" : "Miserable"; }
std::string ClockText(double hour) { const int m = RoundInt(std::fmod(hour, 24) * 60), h = m / 60 % 24; char t[16]; std::snprintf(t, sizeof t, "%d:%02d %s", h % 12 ? h % 12 : 12, m % 60, h < 12 ? "AM" : "PM"); return t; }
int RankOf(int shifts) { int r = 0; for (int i = 0; i < 5; i++) if (shifts >= Promotions[i]) r = i; return r; }

/* ---- you ---- */
double Career::Luck() { return std::uniform_real_distribution<double>(0, 1)(luck); }
bool Career::Owns(const std::string& furn) const { return !S.life.home.empty() && In(S.life.furn, furn); }
int Career::Happy(double mood) const { int n = 0; for (const Love& l : S.life.loves) n += l.mood >= mood; return n; }
int Career::Comfort() const { const LifeState& p = S.life; const HomeDef* h = Find(Homes, p.home); int c = (Spouse() ? 8 : 0) + 3 * static_cast<int>(p.kids.size()) + 8 * Happy(50) + (h ? h->comfort : 5); if (h) for (const std::string& f : p.furn) if (const FurnDef* d = Find(Furns, f)) c += d->comfort; return std::min(100, c); }
double Career::ExtraKg() const { return std::max(0.0, S.life.kg - 75); }
double Career::Dazed() const { const LifeState& p = S.life; return std::min(1.0, std::max(0.0, 60 - p.hp) / 60 + (p.food < 20 ? .3 : 0) + (p.water < 20 ? .3 : 0) + (p.mood < 30 ? .25 : 0)); }
int Career::MaxHours() const { int h = 12; for (int m : {25, 45, 65, 85}) h += Comfort() >= m; return h; }
double Career::HoursLeft() const { return std::max(0.0, MaxHours() - S.life.used); }
int Career::DayPhase() const { return Hour() < 17 ? 0 : Hour() < 20 ? 1 : 2; }
Spec Career::MySpec(const CarState& c) const { Spec s = Worn(c); const double z = Dazed(); s.lo = std::min(.93, s.lo + .05 * z); s.launch0 += .035 * z; s.launch1 -= .035 * z; s.kg += ExtraKg(); return s; }
std::string Career::Feel(int by, const std::string& why) { if (by < 0) by = std::min(-1, RoundInt(by * Level_().sour)); if (!by) return ""; LifeState& p = S.life; p.mood = Pin(p.mood + by); p.log.insert(p.log.begin(), "Day " + std::to_string(p.day) + ": " + why + " (" + Signed(by) + ")"); if (p.log.size() > 10) p.log.resize(10); return " Mood " + Signed(by) + "."; }
int Career::MoodXP(int base) const { return S.life.mood >= 75 ? RoundInt(base * .1) : S.life.mood < 30 ? -RoundInt(base * .25) : 0; }
std::string Career::Hospital() { LifeState& p = S.life; if (p.hp > 0) return ""; const int bill = std::min(S.cash, RoundInt((S.cash * .25 + 200) * Level_().bill)); S.cash -= bill; p.hp = p.food = p.water = 50; return "\nYou passed out and woke up in hospital. Bill: " + Money(bill) + "."; }
std::string Career::AfterRace(int tier, bool slammed, double hours) {
	LifeState& p = S.life; p.used += hours > 0 ? hours : RaceHours[tier]; p.food = Pin(p.food - 5 * Level_().drain); p.water = Pin(p.water - 7 * Level_().drain); p.kg = std::max(70.0, p.kg - .15);
	double h = 0; if (p.food <= 0) h -= 12 * Level_().hurt; if (p.water <= 0) h -= 15 * Level_().hurt; if (slammed) h -= 5 * Level_().hurt; if (p.food > 30 && p.water > 30 && !slammed) h += Comfort() * .05; p.hp = Pin(p.hp + h); return Hospital();
}
void Career::Gain(int xp, std::string& text) { const int more = xp + MoodXP(xp), before = Lv(); S.xp += more; const int after = Lv(); text += "\n" + Signed(more) + " XP"; if (after > before) { int bonus = 0; for (int l = before + 1; l <= after; l++) bonus += 250 * l; S.cash += bonus; text += "   |   Level up! You are level " + std::to_string(after) + ". Bonus " + Money(bonus) + "."; } }

/* ---- days ---- */
void Career::EndDay() {
	LifeState& p = S.life; const int com = Comfort(); p.food = Pin(p.food - 25 * Level_().drain); p.water = Pin(p.water - 30 * Level_().drain); const bool starved = p.food <= 0 || p.water <= 0; double h = 8 + com * .6; if (p.food <= 0) h = -15 * Level_().hurt; if (p.water <= 0) h = -20 * Level_().hurt; p.hp = Pin(p.hp + RoundInt(h)); int d = RoundInt((com - 35) / 6.0); if (starved) d -= 8;
	p.day++; p.used = 0; const std::string love = LoveNight(); Feel(d, d > 0 ? "slept in comfort" : starved ? "went to bed hungry or thirsty" : "a rough night"); if (p.jail) { Feel(-8, "a day in jail"); p.jail--; }
	p.low = p.mood < 10 ? p.low + 1 : 0; if (p.low >= 10) p.over = true;
	notice = "Day " + std::to_string(p.day) + " begins. Food -25, water -30, health " + Signed(RoundInt(h)) + ", mood " + Signed(d) + "." + love + Hospital();
}
int Career::Bail() const { return S.life.jail * (400 + 150 * Level(S.xp)); }
void Career::ServeDay() { LifeState& p = S.life; if (!p.jail || p.over) return; p.food = std::max(p.food, 85.0); p.water = std::max(p.water, 90.0); EndDay(); if (!p.jail) notice = "You are out. Stay out of trouble. " + notice; }
void Career::PayBail() { if (!S.life.jail || S.cash < Bail()) return; S.cash -= Bail(); S.life.jail = 0; notice = "Bail posted. You are free."; }
void Career::Restart() { SaveState fresh; fresh.mute = S.mute; fresh.bright = S.bright; fresh.gfx = S.gfx; fresh.buttons = S.buttons; fresh.pads = S.pads; fresh.padSize = S.padSize; fresh.steer = S.steer; fresh.burnout = S.burnout; fresh.dents = S.dents; fresh.vol = S.vol; fresh.keys = S.keys; S = fresh; notice.clear(); ride = -1; }
bool Career::MayRace(double hours, const CarState& c) {
	if (S.life.drinks) { notice = DrunkText; return false; }
	if (HoursLeft() < hours) { notice = "This race takes " + Fixed(hours, 1) + " hours and you have " + Fixed(HoursLeft(), 1) + " left today. Go to bed to start a new day."; return false; }
	if (Broken(c) || (S.dents && LostWheels(LostParts(c.body)))) { notice = Broken(c) ? "Your car is broken down. Repair it first." : "Your car is missing a wheel. Repair it first."; return false; }
	return true;
}

/* ---- police ---- */
std::string Career::Arrest(int days, const std::string& why) { S.life.jail = days; Feel(-15, why); return "\nArrested! " + std::to_string(days) + " days in jail."; }
std::string Career::Fine(int amount) { amount = RoundInt(amount * Level_().bill); const int paid = std::min(S.cash, amount); S.cash -= paid; Feel(-6, "paid a police fine"); return paid < amount ? "\nFined " + Money(amount) + ". You could only pay " + Money(paid) + "." + Arrest(2, "could not pay a fine") : "\nPolice fined you " + Money(amount) + "."; }
std::string Career::Police(int tier, bool hot) { if (Luck() >= .08 + (hot ? .15 : 0)) return ""; const std::string lead = std::string("\nPolice broke up the meet") + (hot ? " and spotted your black market car" : "") + "."; return lead + (Luck() < .65 ? Fine(250 * (tier + 1) * (tier + 1)) : Arrest(2 + static_cast<int>(Luck() * 3), "arrested for street racing")); }

/* ---- food, home and body ---- */
int Career::FoodPrice(const std::string& id) const { const FoodDef* f = Find(Foods, id); return f ? RoundInt(f->cost * (Owns("fridge") && f->food > 0 ? .75 : 1)) : 0; }
bool Career::Eat(const std::string& id) { const FoodDef* f = Find(Foods, id); const int cost = FoodPrice(id); if (!f || S.cash < cost) return false; LifeState& p = S.life; S.cash -= cost; const double over = f->food > 0 ? std::max(0.0, p.food + f->food - 100) : 0; p.kg = std::min(160.0, p.kg + f->kg + over / 25); p.food = Pin(p.food + f->food); p.water = Pin(p.water + f->water); return true; }
void Career::Tap() { S.life.water = Pin(S.life.water + (S.life.home.empty() ? 15 : 30)); }
void Career::Soup() { if (S.cash < 20 && S.life.food < 70) S.life.food = Pin(S.life.food + 30); }
bool Career::Train(bool hard) { LifeState& p = S.life; const double hours = hard ? 1.5 : 1; const bool own = Owns("tread"); if (HoursLeft() < hours || p.kg <= 75 || p.food < 20 || p.water < (hard ? 30 : 20)) return false; if (hard && !own) { if (S.cash < 40) return false; S.cash -= 40; } p.used += hours; p.kg = std::max(75.0, p.kg - (hard ? 2 : .8)); p.food = Pin(p.food - (hard ? 15 : 8)); p.water = Pin(p.water - (hard ? 25 : 15)); return true; }
bool Career::TakeHome(const std::string& id) { const HomeDef* h = Find(Homes, id); if (!h) return false; if (!In(S.life.homes, id)) { if (Lv() < h->lv || S.cash < h->cost) return false; S.cash -= h->cost; S.life.homes.push_back(id); } S.life.home = id; return true; }
bool Career::BuyFurn(const std::string& id) { const FurnDef* f = Find(Furns, id); if (!f || S.life.home.empty() || In(S.life.furn, id) || S.cash < f->cost) return false; S.cash -= f->cost; S.life.furn.push_back(id); return true; }

/* ---- hospital and looks ---- */
int Career::CarePrice(int i) const {
	const CareDef& d = Care[static_cast<size_t>(i)]; return RoundInt(d.cost * Level_().bill / 10) * 10;
}
std::string Career::CareBlock(int i) const {
	const CareDef& d = Care[static_cast<size_t>(i)]; const LifeState& p = S.life; const std::string id = d.id;
	if (p.jail || p.over) return "Not now";
	if (id == "checkup" || id == "treat") { if (p.hp >= 100) return "You are healthy"; }
	if (id == "drip" && p.food >= 90 && p.water >= 90) return "No need";
	if (d.kind == 1 && p.kg <= 75) return "At race weight";
	if (d.days && (p.cup.on || SeriesOn())) return "Finish the tournament first";
	if (d.hours > 0 && HoursLeft() < d.hours) return "Too late today";
	if (S.cash < CarePrice(i)) return "Not enough cash";
	return "";
}
// days in a ward: fed and watered, so the calendar moves on without starving you
void Career::Recover(int days) {
	LifeState& p = S.life; for (int i = 0; i < days && !p.over; i++) { p.food = 100; p.water = 100; EndDay(); }
	p.food = 80; p.water = 85; p.hp = std::min(p.hp, 80.0);
}
bool Career::Treat(int i) {
	const CareDef& d = Care[static_cast<size_t>(i)]; LifeState& p = S.life; if (d.kind == 2 || !CareBlock(i).empty()) return false;
	const std::string id = d.id; S.cash -= CarePrice(i); p.used += d.hours;
	if (d.kind == 1) { const double off = std::min<double>(d.amount, p.kg - 75); Recover(d.days); p.kg -= off; notice = "Surgery went well. You are " + std::to_string(RoundInt(off)) + " kg lighter. " + std::to_string(d.days) + " days have passed."; }
	else if (id == "drip") { p.food = std::max(p.food, 90.0); p.water = std::max(p.water, 90.0); notice = "The drip is done. Food and water topped up."; }
	else { p.hp = std::min(100.0, p.hp + d.amount); notice = "Patched up. Health " + std::to_string(RoundInt(p.hp)) + "."; }
	return true;
}
// Takes the looks from 'draft'. care < 0 is the free first creation; otherwise it is an operation and only its own dials change.
bool Career::Reshape(const LifeState& draft, int care) {
	LifeState& p = S.life; std::vector<int> body = draft.body; body.resize(TraitCount, 0); for (size_t k = 0; k < TraitCount; k++) body[k] = std::max(0, std::min(Traits[k].count - 1, body[k]));
	if (care < 0) {
		if (p.made) return false;
		p.body = body; p.fem = draft.fem; p.skin = std::max(0, std::min(4, draft.skin)); p.dye = std::max(0, std::min(static_cast<int>(Dyes.size()) - 1, draft.dye)); if (Find(Hairs, draft.hair)) p.hair = draft.hair; p.made = true; return true;
	}
	const CareDef& d = Care[static_cast<size_t>(care)]; if (d.kind != 2 || !CareBlock(care).empty()) return false;
	if (p.body.size() != TraitCount) p.body = StockBody();
	std::vector<int> next = p.body; bool any = false; for (size_t k = 0; k < TraitCount; k++) if (Traits[k].group == d.amount && k != FacialHair && next[k] != body[k]) { next[k] = body[k]; any = true; }
	if (!any) return false;
	S.cash -= CarePrice(care); Recover(d.days); p.body = next; notice = std::string(d.n) + " is done. " + std::to_string(d.days) + " days have passed.";
	return true;
}
bool Career::Shave(int style) {
	LifeState& p = S.life; if (p.body.size() != TraitCount) p.body = StockBody(); if (p.fem || style < 0 || style > 10 || p.body[FacialHair] == style || S.cash < 15) return false;
	S.cash -= 15; p.body[FacialHair] = style; return true;
}

/* ---- town ---- */
int Career::Style() const { const LifeState& p = S.life; int n = p.hair == "crop" ? 0 : 6; const std::pair<const char*, std::string> on[4] = {{"top", p.top}, {"pants", p.pants}, {"shoes", p.shoes}, {"hat", p.hat}}; for (const auto& q : on) if (const WearDef* w = FindWear(q.first, q.second)) n += w->style; return n; }
bool Career::GoTo(const std::string& id) { LifeState& p = S.life; if (!Find(Places, id)) return false; if (id != p.place && id != "home") { if (HoursLeft() < TripHours) { notice = "It is too late to head out. Go to bed."; return false; } p.used += TripHours; } p.place = id; return true; }
bool Career::Walk() { LifeState& p = S.life; if (p.walked == p.day || HoursLeft() < 1) return false; p.walked = p.day; p.used += 1; Feel(6, "a walk in the park"); notice = "Fresh air. Mood +6."; return true; }
bool Career::HasWear(const std::string& slot, const std::string& id) const { const WearDef* w = FindWear(slot, id); return w && (!w->cost || In(S.life.closet, slot + "." + id)); }
bool Career::Dress(const std::string& slot, const std::string& id) { const WearDef* w = FindWear(slot, id); if (!w) return false; if (!HasWear(slot, id)) { if (S.cash < w->cost) return false; S.cash -= w->cost; S.life.closet.push_back(slot + "." + id); } (slot == "top" ? S.life.top : slot == "pants" ? S.life.pants : slot == "shoes" ? S.life.shoes : S.life.hat) = id; return true; }
bool Career::Cut(const std::string& id) { const HairDef* h = Find(Hairs, id); if (!h || S.life.hair == id || S.cash < h->cost) return false; S.cash -= h->cost; S.life.hair = id; return true; }
bool Career::Dye(int i) { const DyeDef& d = Dyes[static_cast<size_t>(i)]; if (S.life.dye == i || S.cash < d.cost) return false; S.cash -= d.cost; S.life.dye = i; return true; }
bool Career::Drink(int i) { const int menu[3][3] = {{8, 6, 3}, {18, 10, 5}, {5, 2, 0}}; const int* d = menu[i]; LifeState& p = S.life; if (S.cash < d[0] || (d[2] && p.drinks >= 3)) return false; S.cash -= d[0]; Feel(d[1], "a drink at the bar"); if (d[2]) { p.drinks++; p.hp = Pin(p.hp - d[2]); p.water = Pin(p.water - 5); notice = "Cheers. Mood +" + std::to_string(d[1]) + ". " + DrunkText + Hospital(); } else { p.water = Pin(p.water + 15); notice = "Refreshing. Mood +2."; } return true; }

/* ---- people ---- */
Love* Career::With(const std::string& who) { for (Love& l : S.life.loves) if (l.who == who) return &l; return nullptr; }
const Love* Career::With(const std::string& who) const { for (const Love& l : S.life.loves) if (l.who == who) return &l; return nullptr; }
const Love* Career::Spouse() const { for (const Love& l : S.life.loves) if (l.wed) return &l; return nullptr; }
const Love* Career::Expecting() const { for (const Love& l : S.life.loves) if (l.due) return &l; return nullptr; }
void Career::HerMood(const std::string& who, double by) { if (Love* l = With(who)) l->mood = Pin(l->mood + by); }
std::string Career::AskBlock(const std::string& who) const { const GirlDef* g = Find(Girls, who); return !g || g->man != S.life.fem ? "Not interested" : With(who) ? "Dating" : Spouse() ? "You are married" : Style() < g->need ? "Needs style " + std::to_string(g->need) + " (yours: " + std::to_string(Style()) + ")" : S.life.mood < 40 ? "Your mood is too low" : HoursLeft() < 1 ? "Not enough hours" : ""; }
bool Career::Ask(const std::string& who) { if (!AskBlock(who).empty()) return false; const GirlDef* g = Find(Girls, who); S.life.used += 1; Love l; l.who = who; l.last = S.life.day; S.life.loves.push_back(l); Feel(10, std::string(g->n) + " said yes"); notice = std::string(g->n) + " said yes. Look after " + (g->man ? "him" : "her") + " under Life, Relationships."; return true; }
std::string Career::DateBlock(const std::string& who, const std::string& date) const { const Love* l = With(who); const DateDef* d = Find(Dates, date); if (!l || !d) return "-"; for (const CarState& c : S.own) if (c.id == S.car && d->drive && Broken(c)) return "Car broken"; return l->dated == S.life.day ? "Dated today" : S.cash < d->cost ? "Too expensive" : HoursLeft() < d->hours ? "Not enough hours" : d->drive && S.life.drinks ? "Sleep it off" : ""; }
bool Career::Date(const std::string& who, const std::string& date) {
	if (!DateBlock(who, date).empty()) return false;
	const GirlDef* g = Find(Girls, who); const DateDef* d = Find(Dates, date); LifeState& p = S.life; Love* l = With(who); S.cash -= d->cost; p.used += d->hours; l->dated = l->last = p.day; l->dates++; const int up = d->up + (date == g->date ? 10 : 0); HerMood(who, up); Feel(5, Lower(d->n) + " with " + g->n); if (date == "burger" || date == "dinner") { p.food = Pin(p.food + 40); p.water = Pin(p.water + 20); p.kg = std::min(160.0, p.kg + (date == "burger" ? .6 : .3)); }
	notice = std::string(d->n) + " with " + g->n + (date == g->date ? ", " + Theirs(who, false) + " favorite" : std::string()) + ". " + Theirs(who) + " mood +" + std::to_string(up) + "."; return true;
}
bool Career::Gift(const std::string& who, const std::string& gift) { Love* l = With(who); const GiftDef* d = Find(Gifts, gift); const GirlDef* g = Find(Girls, who); if (!l || !d || !g || l->gift == S.life.day || S.cash < d->cost) return false; S.cash -= d->cost; l->gift = S.life.day; const int up = d->up + (gift == g->gift ? 10 : 0); HerMood(who, up); notice = std::string(g->n) + " loved the " + Lower(d->n) + ". " + Theirs(who) + " mood +" + std::to_string(up) + "."; return true; }
int Career::CarJoy(int car) const { return std::min(50, RoundInt(25 + Cars[static_cast<size_t>(car)].price / 8000.0)); }
bool Career::GiveCar(const std::string& who, int car) { if (!With(who) || car == S.car || !Owned(car) || CupLock()) return false; const int up = CarJoy(car); S.own.erase(std::remove_if(S.own.begin(), S.own.end(), [&](const CarState& c) { return c.id == car; }), S.own.end()); HerMood(who, up); const std::string n = Find(Girls, who)->n; Feel(8, "gave " + n + " a car"); notice = n + " is over the moon with the " + Cars[static_cast<size_t>(car)].n + ". " + Theirs(who) + " mood +" + std::to_string(up) + "."; return true; }
bool Career::Leave(const std::string& who) { const Love* l = With(who); if (!l || l->due) return false; const bool wed = l->wed > 0; const int cut = wed ? RoundInt(S.cash * .3) : 0; S.cash -= cut; S.life.loves.erase(S.life.loves.begin() + (l - S.life.loves.data())); Feel(wed ? -20 : -10, (wed ? "divorced " : "broke up with ") + std::string(Find(Girls, who)->n)); if (cut) notice = "The divorce cost you " + Money(cut) + "."; return true; }
std::string Career::WedBlock(const std::string& who) const { const Love* l = With(who); return !l ? "-" : Spouse() ? "You are already married" : l->dates < 3 ? "3 dates first (" + std::to_string(l->dates) + "/3)" : l->mood < 80 ? Theirs(who) + " mood 80 needed" : S.life.home.empty() ? "Buy a home first" : HoursLeft() < 3 ? "Not enough hours" : ""; }
bool Career::Wed(const std::string& who, const std::string& how) {
	const WeddingDef* w = Find(Weddings, how); if (!w || !WedBlock(who).empty() || S.cash < w->cost) return false;
	std::string ended; std::vector<Love> keep; for (const Love& l : S.life.loves) { if (l.who == who) keep.push_back(l); else ended += (ended.empty() ? "" : " and ") + std::string(Find(Girls, l.who)->n); } S.life.loves = keep; S.cash -= w->cost; S.life.used += 3; Love* l = With(who); l->wed = l->last = S.life.day; HerMood(who, w->up); const std::string n = Find(Girls, who)->n; Feel(w->up, "married " + n); notice = std::string(w->n) + ": you married " + n + "!" + (ended.empty() ? "" : " You ended things with " + ended + "."); return true;
}
std::string Career::BabyBlock(const std::string& who) const { const Love* l = With(who); const HomeDef* h = Find(Homes, S.life.home); return !l ? "-" : Expecting() ? "A baby is already on the way" : l->dates < 3 ? "3 dates first (" + std::to_string(l->dates) + "/3)" : l->mood < 70 ? Theirs(who) + " mood 70 needed" : !h ? "Buy a home first" : static_cast<int>(S.life.kids.size()) >= h->room ? "Get a bigger home" : S.cash < BabyCost ? "Need " + Money(BabyCost) : ""; }
bool Career::Baby(const std::string& who) { if (!BabyBlock(who).empty()) return false; S.cash -= BabyCost; Love* l = With(who); l->due = S.life.day + 9; HerMood(who, 10); Feel(10, "a baby on the way"); notice = "You and " + std::string(Find(Girls, who)->n) + " are expecting. The baby arrives on day " + std::to_string(l->due) + "."; return true; }
bool Career::FamilyTime() { LifeState& p = S.life; if (p.kids.empty() || p.famDay == p.day || HoursLeft() < 2) return false; p.famDay = p.day; p.used += 2; for (Kid& k : p.kids) k.last = p.day; for (Love& l : p.loves) if (l.wed) { l.mood = Pin(l.mood + 8); l.last = p.day; } Feel(8, "family time"); notice = "A great afternoon with the kids. Mood +8."; return true; }
// moods drift every night, and a neglected partner leaves
std::string Career::LoveNight() {
	LifeState& p = S.life; const bool many = p.loves.size() > 1; std::string msg; std::vector<Love> stay;
	for (Love l : p.loves) { l.mood = Pin(l.mood - (l.wed ? 4 : many ? 14 : 8) - (p.day - l.last > 3 ? 5 : 0)); if (l.mood > 0) { stay.push_back(l); continue; } if (l.due) { l.mood = 5; stay.push_back(l); continue; } const int cut = l.wed ? RoundInt(S.cash * .3) : 0; S.cash -= cut; const std::string n = Find(Girls, l.who)->n; Feel(-20, n + (l.wed ? " divorced you" : " broke up with you")); msg += "\n" + n + (l.wed ? " divorced you and took " + Money(cut) : std::string(" broke up with you")) + "."; }
	p.loves = stay; int d = 4 * Happy(60); for (const Love& l : p.loves) if (l.mood < 30) d -= 4; Feel(d, d > 0 ? "your love life" : "trouble at home"); p.drinks = 0; return msg + FamilyNight();
}
std::string Career::FamilyNight() {
	LifeState& p = S.life; std::string msg;
	for (Love& l : p.loves) if (l.due && p.day >= l.due) { l.due = 0; std::vector<std::string> open; for (const char* n : KidNames) { bool used = false; for (const Kid& k : p.kids) used = used || k.n == n; if (!used) open.push_back(n); } if (open.empty()) open.push_back("Junior"); Kid k; k.n = open[static_cast<size_t>(Luck() * static_cast<double>(open.size())) % open.size()]; k.of = l.who; k.born = k.last = p.day; p.kids.push_back(k); Feel(15, k.n + " was born"); msg += "\n" + std::string(Find(Girls, l.who)->n) + " had the baby. Welcome, " + k.n + "!"; }
	if (p.kids.empty()) return msg;
	int bill = 0, missed = 0; for (const Kid& k : p.kids) { bill += With(k.of) ? KidCost : SupportCost; missed += p.day - k.last > 3; } const int paid = std::min(S.cash, bill); S.cash -= paid;
	if (paid < bill) { Feel(-6, "could not cover the kids' bills"); for (Love& l : p.loves) if (l.wed) l.mood = Pin(l.mood - 10); msg += "\nYou could not cover the kids' bills."; } else msg += "\nKids' bills: " + Money(bill) + ".";
	const int d = std::min(6, 2 * (static_cast<int>(p.kids.size()) - missed)) - 2 * missed; Feel(d, d > 0 ? "your kids" : "missing your kids"); return msg;
}

/* ---- work ---- */
JobLog& Career::JobOf(const std::string& id) { for (JobLog& j : S.life.jobs) if (j.id == id) return j; JobLog j; j.id = id; S.life.jobs.push_back(j); return S.life.jobs.back(); }
std::string Career::WorkBlock(double hours, int lv, int style, bool drive) const { if (Level(S.xp) < lv) return "Level " + std::to_string(lv); if (Style() < style) return "Style " + std::to_string(style); if (HoursLeft() < hours) return "Not enough hours"; if (S.life.drinks) return "Sleep it off first"; if (drive) for (const CarState& c : S.own) if (c.id == S.car && Broken(c)) return "Car broken down"; return ""; }
void Career::ClockIn(double hours, bool drive) { LifeState& p = S.life; p.used += hours; p.food = Pin(p.food - 2 * hours * Level_().drain); p.water = Pin(p.water - 3 * hours * Level_().drain); if (drive) { CarState& c = Car(); const double w = hours * Level_().wreck; c.dEngine = std::min(100.0, c.dEngine + w); c.dTrans = std::min(100.0, c.dTrans + w); c.dTires = std::min(100.0, c.dTires + 2 * w); } }
std::string Career::Payday(int pay, double risk, bool& caught) {
	pay = Earn(pay);
	caught = risk > 0 && Luck() < risk; if (!caught) { S.cash += pay; return "You earned " + Money(pay) + "."; }
	if (Luck() < .5) { S.cash += pay; return "You earned " + Money(pay) + ", but someone talked." + Fine(RoundInt(pay * .8 + 200)); }
	return "The job went wrong and you got nothing." + Arrest(2 + static_cast<int>(Luck() * 4) + RoundInt(risk * 4), "arrested on a job");
}
bool Career::Work(const std::string& id, double score) {
	const JobDef* d = Find(Jobs, id); JobLog& j = JobOf(id); if (!d || j.last == S.life.day || !WorkBlock(d->hours, d->lv, d->style, d->drive).empty()) return false;
	const int before = RankOf(j.n); j.last = S.life.day; ClockIn(d->hours, d->drive); bool caught = false; const std::string out = Payday(RoundInt(d->rank[before].pay * (.4 + .8 * score)), d->rank[before].risk * (1.35 - .6 * score), caught); j.n = caught ? std::max(0, j.n - 2) : score >= .35 ? j.n + 1 : j.n; const int now = RankOf(j.n); notice = std::string(d->n) + " shift as " + d->rank[before].n + ". " + out + (!caught && score < .35 ? " That shift won't count toward a promotion." : score >= .9 ? " The boss noticed." : "");
	if (now > before) { Feel(8, std::string("promoted to ") + d->rank[now].n); notice += "\nPromoted to " + std::string(d->rank[now].n) + "! Shifts now pay " + Money(d->rank[now].pay) + "."; } return true;
}
bool Career::Gig(const std::string& id) {
	const GigDef* g = Find(Gigs, id); if (!g || In(S.life.gigs, id) || !WorkBlock(g->hours, g->lv, g->style, g->drive).empty()) return false;
	ClockIn(g->hours, g->drive); bool caught = false; notice = std::string(g->n) + ": " + Payday(g->pay, g->risk, caught); if (!S.life.jail) { S.life.gigs.push_back(id); if (!caught) notice += Feel(6, Lower(g->n)); } // a botched gig can be tried again another day
	if (id == "stunt") { const int hurt = RoundInt((10 + Luck() * 30) * Level_().hurt); S.life.hp = Pin(S.life.hp - hurt); notice += " The landing cost " + std::to_string(hurt) + " health." + Hospital(); } return true;
}

/* ---- wagers ---- */
std::vector<int> Career::PinkCars(int t) { std::vector<int> l; for (int i = NewCarFrom; i < HotCars; i++) if (Cars[static_cast<size_t>(i)].tier == t && !Owned(i) && Lv() >= Cars[static_cast<size_t>(i)].lv) l.push_back(i); return l; }
std::vector<std::string> RacerNames() {
	std::vector<std::string> all; for (const auto& tier : Rivals) all.insert(all.end(), tier.begin(), tier.end()); all.insert(all.end(), Sharks, Sharks + 5); all.insert(all.end(), Field, Field + 12); for (const char* n : {"Valentina Cross", "Sterling Ashdown III", "Mika Starling"}) all.push_back(n); return all; // the last three only race for the sponsors
}
bool Career::Bet(int t, int i, Wager& out) { const double share[4] = {.5, 1, 2, 4}; static const int step[4] = {0, 2, 4, 5}; if (CupLock() || !TierFree(t) || !MayRace(RaceHours[t] * Distances[S.dist].hours, Car())) return false; out = Wager(); out.kind = Wager::Cash; out.t = t; out.i = step[i]; out.venue = S.venue; out.dist = S.dist; out.stake = Prize(t, 0) * share[i] * Venues[S.venue].purse * Distances[S.dist].purse; out.mine = S.car; out.name = Sharks[t]; out.label = Money(out.stake) + " CASH WAGER"; S.life.pending = out; return true; }
bool Career::BetPink(int t, int car, Wager& out) { if (CupLock() || S.own.size() < 2 || !TierFree(t) || !In(PinkCars(t), car) || !MayRace(RaceHours[t] * Distances[S.dist].hours, Car())) return false; if (DealOn() && S.car == S.dealCar) { notice = "Your sponsor will not let you bet the car with their name on it."; return false; } out = Wager(); out.kind = Wager::Pink; out.t = t; out.i = 3; out.venue = S.venue; out.dist = S.dist; out.car = car; out.mine = S.car; out.name = "Owner of the " + Cars[static_cast<size_t>(car)].n; out.label = "PINK SLIP RACE"; S.life.pending = out; return true; }
std::string Career::Settle(const Wager& w, bool win) {
	if (w.kind == Wager::Pink) { if (win) { S.own.push_back(Fresh(w.car)); return "You won the " + Cars[static_cast<size_t>(w.car)].n + "! It is in your garage."; } S.own.erase(std::remove_if(S.own.begin(), S.own.end(), [&](const CarState& c) { return c.id == w.mine; }), S.own.end()); if (S.own.empty()) S.own.push_back(Fresh(0)); S.car = S.own[0].id; return "You handed over the pink slip for your " + Cars[static_cast<size_t>(w.mine)].n + ". You are now driving the " + Cars[static_cast<size_t>(S.car)].n + "."; }
	const int stake = RoundInt(w.stake); if (win) { const int got = Earn(stake); S.cash += got; return "You collected " + Money(got) + "."; } if (S.cash >= stake) { S.cash -= stake; return "You paid " + Money(stake) + "."; }
	const double f = static_cast<double>(stake - S.cash) / stake; std::string s = "You could only pay " + Money(S.cash) + " of " + Money(stake) + ". " + Sharks[w.t]; S.cash = 0;
	if (Luck() < .5) { const int d = RoundInt((20 + 40 * f + Luck() * 15) * Level_().hurt); S.life.hp = Pin(S.life.hp - d); return s + "'s crew roughed you up: -" + std::to_string(d) + " health." + Hospital(); }
	const int n = RoundInt((25 + 45 * f + Luck() * 20) * Level_().wreck); CarState* c = Owned(w.mine); if (!c) c = &Car(); c->dEngine = std::min(100.0, c->dEngine + n); c->dTrans = std::min(100.0, c->dTrans + n); c->dTires = std::min(100.0, c->dTires + n); for (double& z : c->body) z = std::min(1.0, z + .3 + Luck() * .5); return s + "'s crew took bats to your " + Cars[static_cast<size_t>(c->id)].n + ": -" + std::to_string(n) + "% condition.";
}
void Career::SettleAbandoned() { const Wager w = S.life.pending; S.life.pending = Wager(); if (w.kind == Wager::None) return; notice = "You left in the middle of a race, so it counts as a loss.\n" + (w.kind == Wager::Tour ? CupResult(false) : Settle(w, false)); }

/* ---- cups ---- */
int Career::CupFee(int t) const { return RoundInt(Prize(t, 0) * .5); }
int Career::CupCash(int t) const { return RoundInt(Prize(t, 0) * 5); }
int Career::CupCar(int t) const { std::vector<int> l; for (int i = 0; i < HotCars; i++) { const CarDef& c = Cars[static_cast<size_t>(i)]; bool own = false; for (const CarState& q : S.own) own = own || q.id == i; if (c.tier == t && !own && c.price > 0 && c.lv <= Level(S.xp) + 3) l.push_back(i); } return l.empty() ? -1 : l[static_cast<size_t>(S.life.day) % l.size()]; }
void Career::Fame(double by) { S.fame = std::max(0.0, std::min(100.0, S.fame + by)); }
bool Career::DealOn() const { if (S.deal < 0) return false; for (const CarState& c : S.own) if (c.id == S.dealCar) return true; return false; }
bool Career::Held(int part) const { return DealOn() && S.car == S.dealCar && part == PartIndex(Sponsors[S.deal].part); }
std::string Career::SponsorBlock(int i) const {
	if (DealOn()) return S.deal == i ? "Signed" : "Under contract";
	const SponsorDef& d = Sponsors[i]; if (S.fame < d.fame) return "Needs fame " + std::to_string(d.fame);
	const int part = PartIndex(d.part); if (part >= 0) for (const CarState& c : S.own) if (c.id == S.car && c.up[static_cast<size_t>(part)] >= MaxStage) return "Already maxed out";
	return "";
}
bool Career::Sign(int i) {
	if (i < 0 || i > 6 || !SponsorBlock(i).empty()) return false; const SponsorDef& d = Sponsors[i]; CarState& c = Car();
	for (CarState& o : S.own) o.sticker = 0;
	S.deal = i; S.dealLeft = d.races; S.dealCar = c.id; if (d.sticker[0]) c.sticker = i + 1;
	const int part = PartIndex(d.part); if (part >= 0) c.up[static_cast<size_t>(part)]++;
	notice = std::string("Signed with ") + d.name + " for " + std::to_string(d.races) + " races."; return true;
}
void Career::TearUp() {
	if (!DealOn()) return; const int part = PartIndex(Sponsors[S.deal].part);
	for (CarState& c : S.own) if (c.id == S.dealCar) { c.sticker = 0; if (part >= 0 && c.up[static_cast<size_t>(part)] > 0) c.up[static_cast<size_t>(part)]--; } // they take their parts back
	S.deal = -1; Fame(-TearUpFame); notice = "Contract torn up. Word gets around: fame -" + std::to_string(TearUpFame) + ".";
}
std::string Career::DealRace(int car) {
	if (!DealOn() || car != S.dealCar) return "";
	const std::string who = Sponsors[S.deal].name;
	if (--S.dealLeft > 0) return "\n" + who + " contract: " + std::to_string(S.dealLeft) + " race" + (S.dealLeft > 1 ? "s" : "") + " left.";
	for (CarState& c : S.own) if (c.id == S.dealCar) c.sticker = 0;
	S.deal = -1; return "\nYour " + who + " contract is complete. Any free upgrade is yours to keep.";
}
bool Career::SeriesLock() { if (!SeriesOn()) return false; notice = std::string("You are in a boss series against ") + Rivals[S.bossTier][LadderRaces - 1] + ". Finish it or give up on the Ladder first."; return true; }
bool Career::CupLock() { if (SeriesLock()) return true; if (!S.life.cup.on) return false; notice = "You are locked into a tournament. Finish it or drop out under Racing, Tournaments."; return true; }
bool Career::EnterCup(bool car, int t) { const int prize = CupCar(t); if (SeriesLock() || S.life.cup.on || !TierFree(t) || S.cash < CupFee(t) || (car && prize < 0)) return false; S.cash -= CupFee(t); std::vector<std::string> names(Field, Field + 12); std::shuffle(names.begin(), names.end(), luck); names.resize(7); names.insert(names.begin(), "YOU"); Cup c; c.on = true; c.car = car; c.tier = t; c.prize = prize; c.mine = S.car; c.names = names; S.life.cup = c; return true; }
bool Career::CupRace(Wager& out) { const Cup& c = S.life.cup; if (!c.on || c.names.size() < 2) return false; S.car = c.mine; if (ClassOf(Car()) > c.tier) { notice = std::string("Your car is now class ") + TierNames[ClassOf(Car())] + ", too fast for this bracket. Change it back or drop out."; return false; } if (!MayRace(RaceHours[c.tier], Car())) return false; out = Wager(); out.kind = Wager::Tour; out.t = c.tier; out.i = c.round == 0 ? 2 : c.round == 1 ? 4 : 5; out.mine = S.car; out.name = c.names[1]; out.label = std::string(Rounds[c.round]) + ", CLASS " + TierNames[c.tier] + (c.car ? " CAR CUP" : " CASH CUP"); S.life.pending = out; return true; }
void Career::DropCup() { S.life.cup = Cup(); Feel(-10, "dropped out of a tournament"); }
std::string Career::CupResult(bool win) {
	Cup& c = S.life.cup; if (!win) { const std::string r = Lower(Rounds[c.round]); S.life.cup = Cup(); return "You are out in the " + r + ". The entry fee is gone."; }
	std::vector<std::string> next = {"YOU"}; for (size_t i = 2; i + 1 < c.names.size(); i += 2) next.push_back(c.names[i + (Luck() < .5 ? 0 : 1)]); if (next.size() > 1) { c.names = next; c.round++; return "You are through to the " + Lower(Rounds[c.round]) + ". Next up: " + next[1] + "."; }
	const Cup done = c; S.life.cup = Cup(); if (done.car && done.prize >= 0 && !Owned(done.prize)) { S.own.push_back(Fresh(done.prize)); return "Champion! The " + Cars[static_cast<size_t>(done.prize)].n + " is yours."; } const int purse = Earn(CupCash(done.tier) * Boost(done.mine)); S.cash += purse; return "Champion! You won " + Money(purse) + ".";
}

/* ---- dealers ---- */
std::vector<Career::Junk> Career::UsedStock() const { // five a day, sold three levels early and with no boss needed
	const int d = S.life.day; std::vector<int> l; for (int i = 0; i < HotCars; i++) if (Cars[static_cast<size_t>(i)].tier <= 2 && Cars[static_cast<size_t>(i)].lv <= Level(S.xp) + 3) l.push_back(i); std::sort(l.begin(), l.end(), [&](int a, int b) { return Seeded(d * 97 + a) < Seeded(d * 97 + b); }); if (l.size() > 5) l.resize(5);
	std::vector<Junk> out; for (int i : l) { const auto r = [&](int n) { return Seeded(d * 31 + i * 7 + n); }; const int odo = RoundInt(120000 + r(1) * 160000), base = Cars[static_cast<size_t>(i)].price ? Cars[static_cast<size_t>(i)].price : 2000; Junk j; j.car = i; j.odo = odo; j.price = RoundInt(base * (.45 - odo / 1e6) / 50) * 50; j.engine = RoundInt(35 + r(2) * 40); j.trans = RoundInt(30 + r(3) * 40); j.tires = RoundInt(40 + r(4) * 45); j.tired = RoundInt(odo / 28000.0) / 100.0; out.push_back(j); } return out;
}
bool Career::BuyUsed(int car) { if (CupLock()) return false; for (const Junk& j : UsedStock()) if (j.car == car && !Owned(car) && S.cash >= j.price) { S.cash -= j.price; CarState c = Fresh(car); c.paint = "#8a5a3c"; c.rim = "#5c606e"; c.dEngine = j.engine; c.dTrans = j.trans; c.dTires = j.tires; c.odo = j.odo; c.tired = j.tired; for (size_t i = 0; i < 4; i++) c.body[i] = Seeded(car * 5.0 + static_cast<double>(i) + S.life.day) * .5; S.own.push_back(c); S.car = car; notice = "The " + Cars[static_cast<size_t>(car)].n + " is yours, rattles and all."; return true; } return false; }
double Career::HotRisk(int car) const { return std::min(.8, HotRisks[car - HotCars] + .08 * S.life.hot); }
bool Career::BuyHot(int car) {
	const CarDef& d = Cars[static_cast<size_t>(car)]; if (CupLock() || Owned(car) || S.cash < d.price || Lv() < d.lv) return false; const double risk = HotRisk(car); S.cash -= d.price; S.life.hot++; CarState c = Fresh(car); c.paint = "#2b2d36"; c.rim = "#ff2f48";
	if (Luck() >= risk) { S.own.push_back(c); S.car = car; notice = "Clean deal. The " + d.n + " is yours. Do not ask where it came from."; } else if (Luck() < .55) { S.own.push_back(c); S.car = car; notice = "You got the " + d.n + ", but the police traced the deal." + Fine(RoundInt(d.price * .25)); } else notice = "It was a sting. Police seized the " + d.n + " and your money." + Arrest(3 + static_cast<int>(Luck() * 5), "arrested buying a hot car"); return true;
}
int Career::SellValue(int car) { const CarState* c = Owned(car); if (!c) return 0; const CarDef& d = Cars[static_cast<size_t>(car)]; const double base = c->odo ? (d.price ? d.price : 2000) * .15 : d.price * (d.brand == "black" && car >= HotCars ? .5 : .55); double parts = 0; for (int n : c->up) for (int s = 1; s <= n; s++) parts += StageCost(*c, s); return RoundInt((base * Worth(*c) + parts * .3 * Worth(*c)) / 10) * 10; }
bool Career::Sell(int car) { if (DealOn() && car == S.dealCar) { notice = std::string("That car is under contract to ") + Sponsors[S.deal].name + "."; return false; } if (CupLock() || !Owned(car) || S.own.size() < 2) return false; const int v = SellValue(car); S.cash += v; S.own.erase(std::remove_if(S.own.begin(), S.own.end(), [&](const CarState& c) { return c.id == car; }), S.own.end()); if (S.car == car) S.car = S.own[0].id; notice = "Sold the " + Cars[static_cast<size_t>(car)].n + " for " + Money(v) + "."; return true; }

/* ---- car theft ---- */
int Career::SpotCar(int spot) const { const SpotDef& d = Spots[static_cast<size_t>(spot)]; std::vector<int> l; for (int i = 0; i < HotCars; i++) { const int t = Cars[static_cast<size_t>(i)].tier; bool have = false; for (const CarState& c : S.life.stolen) have = have || c.id == i; if (t >= d.best && t <= d.worst && !have) l.push_back(i); } return l.empty() ? -1 : l[static_cast<size_t>(Seeded(S.life.day * 31 + spot * 17 + 5) * static_cast<double>(l.size())) % l.size()]; }
std::string Career::SpotBlock(int spot) const { const SpotDef& d = Spots[static_cast<size_t>(spot)]; const int car = SpotCar(spot); return Level(S.xp) < d.lv ? "Level " + std::to_string(d.lv) : S.life.tried[static_cast<size_t>(spot)] == S.life.day ? "Too hot until tomorrow" : static_cast<int>(S.life.stolen.size()) >= StashRoom ? "Stash is full" : HoursLeft() < 1 ? "Not enough hours" : S.life.drinks ? "Sleep it off first" : car < 0 ? "Nothing worth taking" : Cars[static_cast<size_t>(car)].tier >= 3 && !S.life.cloner ? "Needs a key cloner" : ""; }
bool Career::Lift(int spot, Lock& out) { if (!SpotBlock(spot).empty()) return false; const SpotDef& d = Spots[static_cast<size_t>(spot)]; out = Lock(); out.spot = spot; out.car = SpotCar(spot); out.time = 7 + 2.6 * d.pins; out.says = "Set pin 1"; for (int i = 0; i < d.pins; i++) { Lock::Pin p; p.x = Luck(); p.zone = .12 + Luck() * .6; p.wide = std::max(.06, .165 - .014 * d.pins - .008 * i); p.speed = d.speed * (1.15 + Luck() * .55 + .08 * i); if (i > 0) { p.drift = (Luck() < .5 ? -1 : 1) * (.03 + .035 * i); p.lo = std::max(.04, p.zone - .16); p.hi = std::min(.96 - p.wide, p.zone + .16); } out.pins.push_back(p); } S.life.tried[static_cast<size_t>(spot)] = S.life.day; S.life.used += 1; return true; }
void Lock::Tick(double dt) { if (over) return; time -= dt; Pin& p = pins[static_cast<size_t>(done)]; p.x += p.speed * p.way * dt; if (p.x > 1) { p.x = 1; p.way = -1; } if (p.x < 0) { p.x = 0; p.way = 1; } if (p.drift != 0) { p.zone += p.drift * dt; if (p.zone < p.lo) { p.zone = p.lo; p.drift = std::abs(p.drift); } if (p.zone > p.hi) { p.zone = p.hi; p.drift = -std::abs(p.drift); } } if (time <= 0) { over = -1; says = "You took too long"; } }
void Lock::Set() { if (over) return; Pin& p = pins[static_cast<size_t>(done)]; if (p.x >= p.zone && p.x <= p.zone + p.wide) { p.x = p.zone + p.wide / 2; done++; if (done == static_cast<int>(pins.size())) { over = 1; says = "Open!"; } else says = "Click! Pin " + std::to_string(done + 1); } else { picks--; const bool slip = done > 0; if (slip) done--; says = std::string(slip ? "Snap! The last pin slipped back. " : "Snap! ") + std::to_string(picks) + (picks == 1 ? " pick left" : " picks left"); if (!picks) { over = -1; says = "Your last pick snapped"; } } }
void Career::EndLift(const Lock& l) {
	const SpotDef& d = Spots[static_cast<size_t>(l.spot)]; const std::string n = Cars[static_cast<size_t>(l.car)].n;
	if (l.over > 0) { CarState c = Fresh(l.car); c.paint = "#3a3d48"; if (l.spot == 1) { c.dEngine = 30; c.dTrans = 25; c.dTires = 40; } S.life.stolen.push_back(c); Feel(8, "got away with a car"); const int xp = 20 + 10 * d.pins; S.xp += xp; notice = "The " + n + " is in your stash. +" + std::to_string(xp) + " XP."; }
	else if (Luck() < d.risk) notice = l.says + " and the alarm went off at the " + d.n + "." + Arrest(2 + static_cast<int>(Luck() * 3), "arrested stealing a car"); else { Feel(-6, "a botched break-in"); notice = l.says + ", the alarm went off, and you ran for it. You got away."; }
}
int Career::FencePrice(int i) const { const CarState& c = S.life.stolen[static_cast<size_t>(i)]; const int p = Cars[static_cast<size_t>(c.id)].price; return RoundInt((p ? p : 2000) * .2 * Worth(c) / 10) * 10; }
bool Career::Fence(int i) { if (i < 0 || i >= static_cast<int>(S.life.stolen.size())) return false; const int v = FencePrice(i); const std::string n = Cars[static_cast<size_t>(S.life.stolen[static_cast<size_t>(i)].id)].n; S.life.stolen.erase(S.life.stolen.begin() + i); ride = -1; if (Luck() < .1) { notice = "The buyer was a cop. Police seized the " + n + "." + Arrest(2 + static_cast<int>(Luck() * 3), "arrested fencing a car"); return true; } S.cash += v; notice = "The Broker paid " + Money(v) + " for the " + n + ". No questions."; return true; }
bool Career::BuyCloner() { if (S.life.cloner || S.cash < ClonerCost || Lv() < ClonerLevel) return false; S.cash -= ClonerCost; if (Luck() < .1) { notice = "It was a sting. Police took your money and the cloner." + Arrest(2 + static_cast<int>(Luck() * 3), "arrested buying a key cloner"); return true; } S.life.cloner = true; notice = "The key cloner is yours. Class A and S cars are open to you."; return true; }
}
