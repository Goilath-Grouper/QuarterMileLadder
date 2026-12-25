#include "QmlShift.h"

#include <algorithm>
#include <cmath>
#include <functional>

namespace QML {
// What each job is on each rung of the ladder. Words by kind of game: Stop and Fill, the things worked on; Catch, Drive and Spot, wanted things | things to avoid;
// Repeat and Order, the buttons; Sort, bin:thing,thing;bin:thing,thing; Wipe, the surface; Pairs, the cards; Count, change or stock:the things.
const std::vector<ShiftJob> ShiftJobs = {
	{"wrench", {
		{"Sweep the shop floor", "Hold and drag the broom over the dirt", Duty::Wipe, "#7a6a52", "Shop floor"},
		{"Fetch the tools the mechanics shout for", "Tap the tools in the order on the list", Duty::Order, "#c8a03a", "10mm socket;Ratchet;Breaker bar;Pliers;Feeler gauge;Torque wrench;Hammer;Drain pan"},
		{"Torque the head bolts", "Stop the needle in the green", Duty::Stop, "#ffb020", "Head bolt;Main cap;Rod bolt;Manifold bolt;Wheel nut;Cam gear bolt"},
		{"Diagnose the misfire from the scan tool", "Watch the cylinders fire, then repeat the order", Duty::Repeat, "#22e5ff", "Cyl 1;Cyl 2;Cyl 3;Cyl 4;Cyl 5;Cyl 6"},
		{"Send every car to the right bay", "Pick the bay each job belongs in", Duty::Sort, "#3ddc84", "Engine bay:Blown gasket,Rod knock,Low oil pressure;Alignment:Pulls left,Worn tie rod,Uneven tires;Electrical:Dead battery,No headlights,Blown fuse"}}},
	{"pizza", {
		{"Deliver before it goes cold", "Steer between lanes, grab the tips, miss the traffic", Duty::Drive, "#ff7a1a", "Tip;Address|Bus;Taxi;Pothole"},
		{"Load the delivery bags", "Tap the boxes in the order on the ticket", Duty::Order, "#e8383d", "Pepperoni;Margherita;Hawaiian;Meat feast;Veggie;Garlic bread;Wings;Cola"},
		{"Match the drivers to the routes", "Pick the side of town each address is on", Duty::Sort, "#ffb020", "Northside:12 North Pier,North Mill 40,Upper North 7;Downtown:Downtown 88,Neon Lounge,City Hall;South Beach:South Dock 3,Beach Row 15,Airport Road"},
		{"Cash up the till", "Work out the right change", Duty::Count, "#3ddc84", "change:pizza;family deal;calzone;party order"},
		{"Fire up the new oven line", "Stop each pizza when it is baked just right", Duty::Stop, "#ff5468", "Thin crust;Deep pan;Stuffed crust;Calzone;Party pizza;House special"}}},
	{"crew", {
		{"Watch the street for police", "Tap every patrol, leave the neighbors alone", Duty::Spot, "#4d8dff", "Patrol car;Officer;Unmarked van|Jogger;Dog walker;Mail truck;Tourist"},
		{"Run packages across town", "Steer between lanes, grab the packages, dodge the law", Duty::Drive, "#7a5cff", "Package|Police;Roadblock;Truck"},
		{"Fix the security panel", "Watch the lights, then repeat the pattern", Duty::Repeat, "#ff2bd6", "Red;Blue;Green;White;Amber;Violet"},
		{"Split the take between the crew", "Work out each count", Duty::Count, "#3ddc84", "stock:envelope;crate;duffel bag;case"},
		{"Remember who owes what", "Turn over the cards and find the pairs", Duty::Pairs, "#ffb020", "Lefty;Big Tone;The Twins;Smokes;Duchess;Knuckles;Preacher;Mouse"}}},
	{"burger", {
		{"Wash the dinner plates", "Hold and drag the sponge over the grease", Duty::Wipe, "#8fd3ff", "Dinner plates"},
		{"Pull the fries at the right moment", "Stop the timer in the green", Duty::Stop, "#ffd21f", "Fries;Onion rings;Nuggets;Curly fries;Hash browns;Mozzarella sticks"},
		{"Build the burgers", "Tap the layers in the order on the ticket", Duty::Order, "#c8793a", "Bottom bun;Patty;Cheese;Lettuce;Tomato;Pickles;Bacon;Top bun"},
		{"Run the pass", "Send each plate to its station", Duty::Sort, "#ff7a1a", "Grill:Double patty,Steak melt,Hot dog;Fryer:Fries,Nuggets,Onion rings;Cold bar:Milkshake,Side salad,Soda"},
		{"Order stock for the week", "Work out each count", Duty::Count, "#3ddc84", "stock:box of buns;tray of patties;sack of potatoes;crate of soda"}}},
	{"hustle", {
		{"Follow the queen", "Turn over the cards and find the pairs", Duty::Pairs, "#e8383d", "Queen;King;Jack;Ace;Joker;Ten;Nine;Eight"},
		{"Roll on the right beat", "Stop the dice in the green", Duty::Stop, "#ffffff", "Lucky seven;Hard eight;Boxcars;Yo eleven;Snake eyes;Easy six"},
		{"Keep the table honest enough", "Tap the cheats, leave the players", Duty::Spot, "#3ddc84", "Marked card;Loaded dice;Hidden ace|Chip stack;Cold drink;Lucky charm;Regular"},
		{"Look after the back room", "Bring the drinks in the order they were called", Duty::Order, "#c44dff", "Whiskey;Soda;Cigar;New deck;Ice;Chips;Peanuts;Coffee"},
		{"Pay out the winners", "Work out the right change", Duty::Count, "#ffd21f", "change:round of cards;dice bet;roulette spin;high table"}}},
	{"taxi", {
		{"Drive the bar close shift", "Steer between lanes, pick up fares, miss the drunks", Duty::Drive, "#ffd21f", "Fare|Drunk;Bus;Pothole"},
		{"Take the fares and make change", "Work out the right change", Duty::Count, "#3ddc84", "change:short hop;crosstown ride;station run;hotel run"},
		{"Load the airport luggage", "Move the cart, catch the bags, let the trash go by", Duty::Catch, "#4d8dff", "Suitcase;Backpack;Golf bag;Duffel|Trash bag;Loose bottle;Wet floor sign"},
		{"Send out the cabs", "Give each call to the right cab", Duty::Sort, "#ff7a1a", "Airport cab:Flight at 6,Terminal pickup,Lost luggage run;City cab:Theater ride,Hotel to bank,Dinner for two;Van:Party of six,Drum kit,Wheelchair lift"},
		{"Keep the whole fleet on time", "Tap the cabs in trouble, leave the rest", Duty::Spot, "#22e5ff", "Flat tire;Out of gas;Lost driver;Overheating|On time;Parked;Full fare;On break"}}},
	{"sales", {
		{"Wash the front row", "Hold and drag over the dirt", Duty::Wipe, "#2f7bff", "Front row cars"},
		{"Find the car the customer wants", "Turn over the cards and find the pairs", Duty::Pairs, "#22e5ff", "Red coupe;Work truck;Wagon;Convertible;Hatchback;Muscle car;Van;Sedan"},
		{"Close the deal at the right moment", "Stop when the customer is ready to sign", Duty::Stop, "#3ddc84", "The handshake;The trade-in;The extras;The warranty;The financing;The signature"},
		{"Price the inventory", "Work out each count", Duty::Count, "#ffb020", "stock:used tire;set of mats;alloy wheel;detail kit"},
		{"Run the showroom floor", "Send each visitor to the right desk", Duty::Sort, "#ff2bd6", "Sales:Wants a V8,Test drive,First car;Service:Oil change,Squeaky brakes,Recall notice;Finance:Needs a loan,Lease is up,Bad credit"}}},
	{"knockoff", {
		{"Pack the crates", "Move the crate, catch the parts, not the junk", Duty::Catch, "#c8793a", "Air filter;Spark plug;Badge;Shift knob|Brick;Banana peel;Real receipt"},
		{"Stamp the labels straight", "Stop the press in the green", Duty::Stop, "#ff2bd6", "Filter label;Oil label;Rim sticker;Box seal;Serial tag;Hologram"},
		{"Work the swap meet table", "Work out the right change", Duty::Count, "#ffd21f", "change:chrome badge;race seat;gauge set;steering wheel"},
		{"Load the right trucks", "Pick the truck each crate goes on", Duty::Sort, "#ff7a1a", "Coast truck:Dock 9 crate,Beach shop crate,Pier crate;City truck:Downtown crate,Mall kiosk crate,City Hall lot crate;Desert truck:Dune rally crate,Dry lake crate,Canyon crate"},
		{"Spot the raid coming", "Tap the trouble, leave the customers", Duty::Spot, "#ff5468", "Inspector;Wire tap;Raid van|Buyer;Courier;Forklift;Night guard"}}},
	{"paint", {
		{"Sand the primer smooth", "Hold and drag over the rough spots", Duty::Wipe, "#9aa0aa", "Primer"},
		{"Mask the trim", "Tape the parts in the order on the sheet", Duty::Order, "#4d8dff", "Windshield;Side glass;Door handle;Headlight;Badge;Mirror;Grille;Window trim"},
		{"Mix and pour the paint", "Hold to pour, let go on the line", Duty::Fill, "#e8383d", "Base coat;Pearl;Candy red;Reducer;Hardener;Clear coat"},
		{"Airbrush the flames", "Watch the strokes, then repeat them", Duty::Repeat, "#ff7a1a", "Red;Orange;Yellow;White;Black;Gold"},
		{"Plan the custom builds", "Match each customer to a style", Duty::Sort, "#c44dff", "Lowrider:Gold leaf,Candy flake,Hydraulics;Hot rod:Flames,Flat black,Pinstripes;Show car:Mirror chrome,Pearl white,Glass finish"}}},
	{"boost", {
		{"Take the bets", "Work out the right change", Duty::Count, "#3ddc84", "change:lane bet;double or nothing;pink slip fee;side bet"},
		{"Keep the book", "Turn over the cards and find the pairs", Duty::Pairs, "#ffd21f", "Lane one;Lane two;Long shot;Favorite;Late scratch;Dead heat;Side bet;House cut"},
		{"Set the odds", "Stop the line where both sides will bet", Duty::Stop, "#22e5ff", "Heat one;Heat two;Quarterfinal;Semifinal;Grudge race;Final"},
		{"Pay the right people", "Sort who gets paid and who gets told", Duty::Sort, "#ff2bd6", "Pay him:The starter,Lane judge,Tire man;Lean on him:Late payer,Loud mouth,Double crosser;Leave him:Honest cop,Old timer,Kid with a camera"},
		{"Watch every table at once", "Tap the cheats, leave the regulars", Duty::Spot, "#ff5468", "Cheat;Snitch;Card counter|High roller;Regular;Waiter;Singer"}}},
	{"chop", {
		{"Pull parts before sunrise", "Take the parts in the order on the list", Duty::Order, "#ff7a1a", "Hood;Doors;Seats;Radio;Wheels;Engine;Gearbox;Headlights"},
		{"Break the bolts loose", "Stop the wrench in the green", Duty::Stop, "#ffb020", "Engine mount;Lug nut;Axle nut;Door hinge;Seat rail;Subframe bolt"},
		{"Cut along the line", "Hold and drag the torch over the seams", Duty::Wipe, "#22e5ff", "Cut line"},
		{"Move the haul between shops", "Steer between lanes, grab the parts, dodge the law", Duty::Drive, "#c44dff", "Engine;Wheels|Police;Checkpoint;Truck"},
		{"Run the yard", "Send each part to the right pile", Duty::Sort, "#3ddc84", "Sell:Clean engine,Leather seats,Big turbo;Melt:Bent frame,Rusty door,Cracked block;Burn:Number plate,Log book,VIN tag"}}},
	{"medic", {
		{"Wave the right flag", "Watch the flags, then repeat them", Duty::Repeat, "#ffd21f", "Green;Yellow;Red;White;Blue;Black"},
		{"Put out the pit fires", "Tap the fires, leave the crew alone", Duty::Spot, "#ff7a1a", "Fire;Fuel leak;Smoke|Mechanic;Tire stack;Toolbox;Fan"},
		{"Cut the driver free", "Do the steps in the order the captain calls", Duty::Order, "#e8383d", "Cut power;Brace neck;Cut belt;Open door;Pull pin;Lift out;Cover;Stretcher"},
		{"Sort the injured", "Send each driver to the right place", Duty::Sort, "#ff5468", "Hospital:Broken arm,Knocked out,Bad burn;First aid:Small cut,Bruised knee,Dust in eye;Back to pits:Just shaken,Lost glove,Wants a rematch"},
		{"Run the starting lights", "Stop the light in the green", Duty::Stop, "#3ddc84", "Heat one;Heat two;Heat three;Semifinal;Final;Exhibition run"}}},
	{"tow", {
		{"Hook up the chains", "Attach the gear in the order called", Duty::Order, "#ffb020", "Chain;Hook;Wheel strap;Dolly;Winch cable;Beacon;Safety pin;Wood block"},
		{"Get to the breakdown", "Steer between lanes, grab the flares, miss the traffic", Duty::Drive, "#ff7a1a", "Flare;Stranded car|Bus;Pothole;Rubberneck"},
		{"Winch it out of the ditch", "Hold the winch, let go on the line", Duty::Fill, "#9aa0aa", "Hatchback;Pickup;Delivery van;School bus;Camper;Cement truck"},
		{"Send out the trucks", "Pick the truck each call needs", Duty::Sort, "#4d8dff", "Flatbed:Low sports car,Show car,Broken axle;Wheel lift:Parked on hydrant,Dead battery,Blocked drive;Heavy wrecker:City bus,Rolled truck,Tractor"},
		{"Do the company books", "Work out each count", Duty::Count, "#3ddc84", "stock:city tow;highway tow;storage day;winch job"}}},
	{"runner", {
		{"Load the jars", "Move the crate, catch the jars, not the trouble", Duty::Catch, "#c8793a", "Jar;Jug;Cork;Barrel|Raccoon;Rock;Badge"},
		{"Drive the back roads", "Steer between lanes, grab the jars, dodge the law", Duty::Drive, "#3ddc84", "Jar;Shortcut|Sheriff;Deer;Fallen tree"},
		{"Plan the routes", "Watch the route, then repeat it", Duty::Repeat, "#ffb020", "Creek;Mill;Bridge;Ridge;Church;Barn"},
		{"Run the still", "Hold to pour, let go on the line", Duty::Fill, "#ffd9a0", "Corn mash;Peach;Apple pie;White lightning;Cherry;Aged oak"},
		{"Keep the whole county sweet", "Sort who gets what", Duty::Sort, "#c44dff", "Free jar:The sheriff,The judge,The preacher;Sell to:Dance hall,Fishing camp,Race crowd;Avoid:Tax man,New deputy,Rival still"}}},
	{"media", {
		{"Keep the car in frame", "Stop the focus in the green", Duty::Stop, "#22e5ff", "Wide shot;Wheel close-up;Engine bay;Rolling shot;Interior;Drone shot"},
		{"Cut the episode together", "Place the clips in script order", Duty::Order, "#ff2bd6", "Intro;Cold start;Walk around;Burnout;Dyno pull;Interview;Race;Outro"},
		{"Keep up with the host", "Watch the cues, then repeat them", Duty::Repeat, "#ffb020", "Laugh;Point;Nod;Wave;Look;Clap"},
		{"Host the live chat", "Tap the good questions, leave the trolls", Duty::Spot, "#3ddc84", "Good question;New fan;Sponsor|Troll;Spam;Bot;Caps lock"},
		{"Pick the shows for the season", "Send each idea to the right slot", Duty::Sort, "#c44dff", "Prime time:Live drag final,Engine swap race,Supercar test;Late night:Junkyard ghost,Outlaw stories,Night cruise;Web only:Oil change tips,Sticker unboxing,Tire facts"}}},
	{"wheel", {
		{"Run the errands", "Steer between lanes, make the stops, miss the traffic", Duty::Drive, "#ffb020", "Drop-off|Truck;Taxi;Pothole"},
		{"Take the sealed courier job", "Steer between lanes, grab the cases, dodge the law", Duty::Drive, "#ff7a1a", "Case|Police;Bus;Roadworks"},
		{"Time the pickup", "Stop at the curb in the green", Duty::Stop, "#ff2bd6", "Back door;Side alley;Roof ramp;Loading dock;Garage;Tunnel mouth"},
		{"Learn the escape route", "Watch the turns, then repeat them", Duty::Repeat, "#22e5ff", "Left;Right;Straight;Tunnel;Ramp;Alley"},
		{"Disappear completely", "Steer between lanes, grab the new plates, dodge everyone", Duty::Drive, "#c44dff", "New plates;Cloak|Police;Helicopter;Spike strip"}}},
	{"hacker", {
		{"Clear the error log", "Tap the bugs, leave the good code", Duty::Spot, "#3ddc84", "Bug;Crash;Leak|Backup;Fuel map;Timer;Sensor"},
		{"Copy the key code", "Watch the keys, then repeat them", Duty::Repeat, "#22e5ff", "K1;K2;K3;K4;K5;K6"},
		{"Match the fuel maps", "Turn over the cards and find the pairs", Duty::Pairs, "#ff2bd6", "Map A7;Map B2;Map C9;Map D4;Map E1;Map F8;Map G3;Map H6"},
		{"Slip past the firewall", "Stop the signal in the gap", Duty::Stop, "#ff5468", "Gate one;Gate two;Gate three;Core lock;Trace timer;Root door"},
		{"Route the whole network", "Pick where each signal goes", Duty::Sort, "#c44dff", "Decoy:Fake ping,Old address,Empty file;Vault:Boost codes,Key master,Race data;Erase:Login trace,Camera log,Door record"}}},
	{"pro", {
		{"Change four tires fast", "Stop the wheel gun in the green", Duty::Stop, "#ff7a1a", "Front left;Front right;Rear left;Rear right;Second stop;Final stop"},
		{"Call the pit stop", "Run the steps in the order called", Duty::Order, "#ffd21f", "Jack up;Gun off;Tires off;Tires on;Fuel;Wing turn;Jack down;Go"},
		{"Learn the test track", "Steer between lanes, hit the apexes, miss the cones", Duty::Drive, "#22e5ff", "Apex|Cone;Gravel;Oil"},
		{"Fuel for the final stint", "Hold to fuel, let go on the line", Duty::Fill, "#3ddc84", "Qualifying;Stint one;Stint two;Stint three;Splash and dash;Final lap"},
		{"Run the race from the pit wall", "Decide what to do with each call", Duty::Sort, "#c44dff", "Pit now:Tires gone,Fuel low,Rain coming;Push:Clear track,Fresh tires,Rival pitting;Save the car:Engine hot,Big lead,Brakes fading"}}},
	{"fence", {
		{"Meet the seller", "Tap your contacts, avoid the wires", Duty::Spot, "#ffb020", "Contact;Red scarf;Signal|Undercover;Camera;Beat cop;Reporter"},
		{"Tell real from fake", "Pick the right box for each piece", Duty::Sort, "#22e5ff", "Real:Hallmarked gold,Signed print,Solid chrome;Fake:Green gold,Misspelled logo,Plastic chrome"},
		{"Find a buyer for everything", "Turn over the cards and find the pairs", Duty::Pairs, "#ff2bd6", "Watch;Painting;Rare coin;Race trophy;Diamond;Vintage wine;Old map;Gold bar"},
		{"Close the deal of the year", "Stop at the price they will both take", Duty::Stop, "#3ddc84", "The opener;The counter;The bluff;The walkout;The return;The handshake"},
		{"Balance the underworld's books", "Work out each count", Duty::Count, "#ffd21f", "stock:gold bar;loose diamond;bearer bond;rare coin"}}}};

static std::vector<std::string> Cut(const std::string& s, char by) { std::vector<std::string> l; size_t from = 0; while (from <= s.size()) { const size_t to = std::min(s.size(), s.find(by, from)); if (to > from) l.push_back(s.substr(from, to - from)); from = to + 1; } return l; }
constexpr int GridX = 25, GridY = 9, Lanes = 5; constexpr float Belt = 400, CarY = 372;

bool Duty::Start(const std::string& id, int rank_, unsigned seed) {
	const ShiftJob* j = nullptr; for (const ShiftJob& q : ShiftJobs) if (id == q.id) j = &q; if (!j) return false;
	*this = Duty(); job = id; rank = std::max(0, std::min(4, rank_)); game = &j->rank[rank]; kind = game->kind; dice.seed(seed); const std::string w = game->words; const float hard = static_cast<float>(rank); says = game->how;
	if (kind == Sort) { for (const std::string& one : Cut(w, ';')) { const size_t c = one.find(':'); a.push_back(one.substr(0, c)); bins.push_back(Cut(one.substr(c + 1), ',')); } }
	else if (kind == Count) { b = {w.substr(0, w.find(':'))}; a = Cut(w.substr(w.find(':') + 1), ';'); }
	else { const size_t bar = w.find('|'); a = Cut(w.substr(0, bar), ';'); if (bar != std::string::npos) b = Cut(w.substr(bar + 1), ';'); }
	const float times[Kinds] = {24, 28, 40, 28, 30, 30, 26, 34, 26, 48, 40}; full = left = static_cast<double>(times[kind]); // seconds
	switch (kind) {
	case Stop: goal = 7; speed = .62f + .1f * hard; break;
	case Catch: goal = 12 + rank; break;
	case Repeat: goal = 3; code.clear(); choices = std::min(6, 4 + rank / 2); break;
	case Sort: goal = 11 + rank; break;
	case Fill: goal = 5; speed = .42f + .05f * hard; break;
	case Drive: goal = 8; lane = 2; break;
	case Spot: goal = 13 + rank; bits.assign(8, Bit()); break;
	case Order: goal = 4; break;
	case Wipe: goal = 100; grid.assign(static_cast<size_t>(GridX * GridY), 0); for (int k = 0; k < 9 + rank; k++) { const int cx = 1 + Any(GridX - 2), cy = 1 + Any(GridY - 2), r = 1 + Any(3); for (int gx = 0; gx < GridX; gx++) for (int gy = 0; gy < GridY; gy++) if ((gx - cx) * (gx - cx) + (gy - cy) * (gy - cy) * 2 <= r * r + 1) grid[static_cast<size_t>(gy * GridX + gx)] = static_cast<char>(k % 3 ? 1 : 2); } last = 0; for (char c : grid) last += c; break;
	case Pairs: { goal = rank < 2 ? 6 : 8; std::shuffle(a.begin(), a.end(), dice); for (int i = 0; i < goal * 2; i++) code.push_back(i / 2); std::shuffle(code.begin(), code.end(), dice); grid.assign(code.size(), 0); wait = 2.2f; says = "Look carefully..."; break; }
	case Count: goal = 7; break;
	default: break;
	}
	Next(); return true;
}
double Duty::Score() const {
	if (kind == Wipe) return last ? std::max(0.0, std::min(1.0, good / 100.0 / .95)) : 0; // a corner or two may stay dirty
	return std::max(0.0, std::min(1.0, (good - bad * (kind == Pairs ? .12 : kind == Drive ? .45 : .5)) / static_cast<double>(goal)));
}
void Duty::Win(const std::string& word) { good++; chime = Nice; flash = .25f; bright = true; if (!word.empty()) says = word; if (good >= goal) Finish(); }
void Duty::Miss(const std::string& word) { bad++; chime = Wrong; flash = .25f; bright = false; if (!word.empty()) says = word; }
void Duty::Finish() { over = 1; held = false; const double s = Score(); says = s >= .9 ? "Outstanding work!" : s >= .65 ? "Good shift." : s >= .35 ? "You got through it." : "The boss is not happy."; }
// sets up the next thing to do
void Duty::Next() {
	if (over) return; const float hard = static_cast<float>(rank);
	if (kind == Stop) { width = std::max(.075f, .17f - .016f * hard - .008f * static_cast<float>(step)); zone = Luck(.1f, .9f - width); x = 0; way = 1; ask = a[static_cast<size_t>(step) % a.size()]; step++; }
	if (kind == Repeat) { if (code.empty()) for (int i = 0; i < 3 + rank / 2; i++) code.push_back(Any(static_cast<size_t>(choices))); else code.push_back(Any(static_cast<size_t>(choices))); at = -1; step = 0; wait = .7f; pick = -1; says = "Watch..."; }
	if (kind == Sort) { const int was = answer; answer = Any(bins.size()); const auto& l = bins[static_cast<size_t>(answer)]; std::string now; for (int k = 0; k < 4 && (now.empty() || (now == ask && was == answer)); k++) now = l[static_cast<size_t>(Any(l.size()))]; ask = now; x = 0; }
	if (kind == Fill) { level = 0; width = std::max(.05f, .11f - .012f * hard); zone = Luck(.45f, .93f - width); ask = a[static_cast<size_t>(step) % a.size()]; step++; held = false; wait = 0; }
	if (kind == Order) { choices = std::min(8, static_cast<int>(a.size())); std::vector<int> all; for (int i = 0; i < choices; i++) all.push_back(i); std::shuffle(all.begin(), all.end(), dice); code.assign(all.begin(), all.begin() + std::min(choices, 3 + (rank + step) / 2)); std::shuffle(all.begin(), all.end(), dice); grid.assign(all.begin(), all.end()); at = 0; step++; }
	if (kind == Count) {
		const std::string& what = a[static_cast<size_t>(Any(a.size()))]; choices = 4; int right = 0; if (b[0] == "change") { const int cost = 3 + Any(static_cast<size_t>(18 + 22 * rank)), note = cost < 20 ? 20 : cost < 50 ? 50 : cost < 100 ? 100 : 200; right = note - cost; ask = "One " + what + " is $" + std::to_string(cost) + ". They hand you $" + std::to_string(note) + ". Change?"; } else { const int n = 2 + Any(static_cast<size_t>(4 + rank)), each = 5 * (2 + Any(static_cast<size_t>(5 + 3 * rank))); right = n * each; ask = std::to_string(n) + " x " + what + " at $" + std::to_string(each) + " each. Total?"; }
		answer = Any(4); code.assign(4, 0); for (int i = 0; i < 4; i++) { int v = right; while (i != answer && (v == right || v <= 0 || std::count(code.begin(), code.begin() + i, v))) v = right + (Any(2) ? 1 : -1) * (b[0] == "change" ? 1 + Any(10) : 5 * (1 + Any(6))); code[static_cast<size_t>(i)] = v; } }
}
Duty::Bit Duty::Slot(int i, int n) const { // where the buttons are
	Bit s; const int across = kind == Pairs ? (n > 12 ? 8 : 6) : n > 6 ? 4 : n; const int rows = (n + across - 1) / across; const float top = kind == Pairs ? 40.f : kind == Order ? 190.f : kind == Spot ? 40.f : 250.f, gap = 16, tall = kind == Pairs ? 180.f : kind == Spot ? 180.f : rows > 1 ? 110.f : 150.f;
	s.w = (Wide - 40 - gap * static_cast<float>(across - 1)) / static_cast<float>(across); s.h = tall; s.x = 20 + static_cast<float>(i % across) * (s.w + gap); s.y = top + static_cast<float>(i / across) * (tall + gap); return s;
}
void Duty::Press(int i) {
	if (over || i < 0) return;
	if (kind == Repeat) { if (at < static_cast<int>(code.size()) || i >= choices) return; pick = i; wait = .22f; if (code[static_cast<size_t>(step)] == i) { step++; chime = Tick_; if (step == static_cast<int>(code.size())) { Win("Correct!"); Next(); says = "Correct! Watch the next one..."; } } else { Miss("Not that one. Watch again..."); at = -1; step = 0; wait = .9f; } }
	if (kind == Sort && i < static_cast<int>(bins.size())) { if (i == answer) Win("Right"); else Miss("Wrong: " + ask + " goes to " + a[static_cast<size_t>(answer)]); Next(); }
	if (kind == Order && i < choices) { const int what = grid[static_cast<size_t>(i)]; if (what == code[static_cast<size_t>(at)]) { at++; chime = Tick_; if (at == static_cast<int>(code.size())) { Win("Ticket done"); Next(); } } else { bool had = false; for (int k = 0; k < at; k++) had = had || code[static_cast<size_t>(k)] == what; if (!had) Miss("Next is " + a[static_cast<size_t>(code[static_cast<size_t>(at)])]); } }
	if (kind == Count && i < 4) { if (i == answer) Win("Right"); else Miss("No, it was $" + std::to_string(code[static_cast<size_t>(answer)])); Next(); }
	if (kind == Spot && i < static_cast<int>(bits.size())) { Bit& q = bits[static_cast<size_t>(i)]; if (q.life <= 0) return; if (q.good) Win("Got it"); else Miss("Leave the " + q.name + " alone"); q.life = 0; }
	if (kind == Pairs && wait <= 0 && i < static_cast<int>(code.size()) && !grid[static_cast<size_t>(i)] && i != pick) { if (pick < 0) { pick = i; answer = -1; chime = Tick_; } else if (code[static_cast<size_t>(pick)] == code[static_cast<size_t>(i)]) { grid[static_cast<size_t>(pick)] = grid[static_cast<size_t>(i)] = 1; pick = -1; Win("A pair"); } else { answer = i; wait = .8f; Miss(); } }
}
void Duty::Choice(int i) { Press(i); }
void Duty::Point(float x_, float y_) { px = x_; py = y_; }
void Duty::Down(float x_, float y_) {
	px = x_; py = y_; if (over) return; if (kind == Drive) { const int want = static_cast<int>(px / (Wide / Lanes)); lane = std::max(0, std::min(Lanes - 1, want)); return; } if (kind == Stop || kind == Fill || kind == Wipe || kind == Catch) { Hit(true); return; }
	const int n = kind == Sort ? static_cast<int>(bins.size()) : kind == Pairs ? static_cast<int>(code.size()) : kind == Spot ? static_cast<int>(bits.size()) : choices; for (int i = 0; i < n; i++) { const Bit s = Slot(i, n); if (px >= s.x && px <= s.x + s.w && py >= s.y && py <= s.y + s.h) { Press(i); return; } }
}
void Duty::Up() { Hit(false); }
void Duty::Hit(bool on) {
	if (over) return; const bool fresh = on && !held; held = on;
	if (kind == Stop && fresh) { if (x >= zone && x <= zone + width) Win(std::abs(x - zone - width / 2) < width * .2f ? "Dead center!" : "Good"); else Miss("Missed it"); Next(); }
	if (kind == Fill && !on && level > .02f && wait <= 0) { if (level >= zone && level <= zone + width) Win("Right on the line"); else Miss(level < zone ? "Too little" : "Too much"); wait = .5f; }
}
void Duty::Tick(double dt) {
	if (over) return; const float t = static_cast<float>(dt), hard = static_cast<float>(rank); left -= dt; flash = std::max(0.f, flash - t); road += t;
	if (left <= 0) { left = 0; Finish(); return; }
	switch (kind) {
	case Stop: x += way * speed * t; if (x > 1) { x = 1; way = -1; } if (x < 0) { x = 0; way = 1; } break;
	case Fill: if (wait > 0) { wait -= t; if (wait <= 0) Next(); } else if (held) { level += speed * (.55f + level) * t; if (level >= 1) { Miss("It ran over"); held = false; wait = .5f; } } break;
	case Repeat: if (wait > 0) { wait -= t; if (wait <= 0) { if (pick >= 0) pick = -1; if (at < static_cast<int>(code.size())) { at++; wait = at < static_cast<int>(code.size()) ? std::max(.34f, .72f - .07f * hard) : 0; chime = Tick_; if (at == static_cast<int>(code.size())) { says = "Your turn"; chime = Quiet; } } } } break;
	case Pairs: if (wait > 0) { wait -= t; if (wait <= 0) { pick = answer = -1; says = game->how; } } break;
	case Wipe: {
		if (lean != 0) px = std::max(0.f, std::min(Wide, px + lean * 500 * t)); if (held) { int was = 0, now = 0; const float r = 62; for (int gx = 0; gx < GridX; gx++) for (int gy = 0; gy < GridY; gy++) { char& c = grid[static_cast<size_t>(gy * GridX + gx)]; const float dx = (static_cast<float>(gx) + .5f) * Wide / GridX - px, dy = (static_cast<float>(gy) + .5f) * Tall / GridY - py; was += c; if (c && dx * dx + dy * dy < r * r && Luck(0, 1) < (11 - hard) * t) { c--; } now += c; } if (now < was && step++ % 9 == 0) chime = Tick_; }
		int rest = 0; for (char c : grid) rest += c; good = last ? 100 - rest * 100 / last : 100; if (good >= 98) { chime = Nice; Finish(); } break; }
	case Catch: {
		if (lean != 0) px += lean * 760 * t; px = std::max(80.f, std::min(Wide - 80, px)); wait -= t; if (wait <= 0) { wait = .95f - .07f * hard; Bit q; q.good = Luck(0, 1) < .72f || b.empty(); const auto& l = q.good ? a : b; q.name = l[static_cast<size_t>(Any(l.size()))]; q.w = 130; q.h = 46; q.x = Luck(20, Wide - 150); q.y = -50; q.v = 170 + 24 * hard + Luck(0, 60); bits.push_back(q); }
		for (Bit& q : bits) { q.y += q.v * t; if (!q.done && q.y + q.h > Belt && q.y < Belt + 20) { if (std::abs(q.x + q.w / 2 - px) < 92) { q.done = true; if (q.good) Win("Caught it"); else Miss("Not the " + q.name); if (over) return; } } } bits.erase(std::remove_if(bits.begin(), bits.end(), [](const Bit& q) { return q.done || q.y > Tall; }), bits.end()); break; }
	case Drive: {
		if (lean == 0) at = 0; else if (!at) { at = 1; lane = std::max(0, std::min(Lanes - 1, lane + (lean > 0 ? 1 : -1))); } const float each = Wide / Lanes, want = (static_cast<float>(lane) + .5f) * each; if (step == 0) { x = want; step = 1; } x += (want - x) * std::min(1.f, 12 * t);
		wait -= t; if (wait <= 0) { wait = .78f - .06f * hard; const int free = Any(Lanes); const int n = 1 + (Luck(0, 1) < .3f + .1f * hard ? 1 : 0); for (int k = 0; k < n; k++) { Bit q; q.what = (free + 1 + k * 2 + Any(2)) % Lanes; if (q.what == free) continue; q.good = false; const auto& l = b; q.name = l[static_cast<size_t>(Any(l.size()))]; q.w = 132; q.h = 84; q.x = (static_cast<float>(q.what) + .5f) * each - q.w / 2; q.y = -90; q.v = 250 + 30 * hard; bits.push_back(q); } if (Luck(0, 1) < .62f) { Bit q; q.what = free; q.name = a[static_cast<size_t>(Any(a.size()))]; q.w = 118; q.h = 46; q.x = (static_cast<float>(free) + .5f) * each - q.w / 2; q.y = -70; q.v = 250 + 30 * hard; bits.push_back(q); } }
		for (Bit& q : bits) { q.y += q.v * t; if (!q.done && q.y + q.h > CarY && q.y < CarY + 74 && std::abs(q.x + q.w / 2 - x) < q.w / 2 + 34) { q.done = true; if (q.good) Win(q.name + "!"); else Miss("Hit: " + q.name); if (over) return; } } bits.erase(std::remove_if(bits.begin(), bits.end(), [](const Bit& q) { return q.done || q.y > Tall; }), bits.end()); break; }
	case Spot: {
		for (Bit& q : bits) if (q.life > 0) { q.life -= t; if (q.life <= 0 && q.good) Miss(q.name + " got away"); }
		wait -= t; if (wait <= 0) { wait = .82f - .07f * hard; const size_t i = static_cast<size_t>(Any(bits.size())); if (bits[i].life <= 0) { Bit q; q.good = Luck(0, 1) < .68f; const auto& l = q.good ? a : b; q.name = l[static_cast<size_t>(Any(l.size()))]; q.life = q.v = 1.75f - .12f * hard; bits[i] = q; } } break; }
	default: break;
	}
}
void Duty::Draw(std::vector<Mark>& out) const {
	const std::string hue = game ? game->hex : "#22e5ff"; const auto Box = [&](float x_, float y_, float w, float h, const std::string& hex, float alpha = 1) { Mark m; m.x = x_; m.y = y_; m.w = w; m.h = h; m.hex = hex; m.alpha = alpha; out.push_back(m); }; const auto Round = [&](float x_, float y_, float w, float h, const std::string& hex, float alpha = 1) { Box(x_, y_, w, h, hex, alpha); out.back().type = Mark::Round; };
	const auto Words = [&](float x_, float y_, const std::string& s, int size, const std::string& hex = "#ffffff") { Mark m; m.type = Mark::Words; m.x = x_; m.y = y_; m.text = s; m.size = size; m.hex = hex; out.push_back(m); }; const auto Tag = [&](const Bit& q, const std::string& back, const std::string& ink, int size) { Box(q.x, q.y, q.w, q.h, back); Words(q.x + q.w / 2, q.y + q.h / 2, q.name, size, ink); };
	Box(0, 0, Wide, Tall, "#120c26"); const std::string dark = "#2c2450", ink = "#0a0716", ok = "#3ddc84", no = "#ff5468";
	const auto Buttons = [&](int n, const std::function<std::string(int)>& name, const std::function<std::string(int)>& hex, int size) { for (int i = 0; i < n; i++) { const Bit s = Slot(i, n); const std::string h = hex(i); Box(s.x, s.y, s.w, s.h, h); Words(s.x + s.w / 2, s.y + s.h / 2, name(i), size, h == dark || h == "#1d1638" ? "#ffffff" : ink); Words(s.x + 20, s.y + 20, std::to_string(i + 1), 12, h == dark || h == "#1d1638" ? "#8d82b8" : ink); } };
	switch (kind) {
	case Stop: Words(500, 90, ask, 36, hue); Words(500, 145, std::to_string(std::min(goal, good + 1)) + " of " + std::to_string(goal), 18, "#b0a5d0"); Box(60, 210, 880, 100, dark); for (int i = 1; i < 20; i++) Box(60 + 44 * static_cast<float>(i) - 1, 292, 2, 18, "#5a4c94"); Box(60 + 880 * zone, 210, 880 * width, 100, ok, .9f); Box(60 + 880 * (zone + width * .3f), 210, 880 * width * .4f, 100, "#a8ffcb", .8f); Box(60 + 880 * x - 5, 196, 10, 128, "#ffffff"); break;
	case Fill: { Words(700, 110, ask, 32, hue); Words(700, 165, held ? "Let go on the line" : "Hold to start", 20, "#b0a5d0"); Words(700, 215, std::to_string(std::min(goal, good + 1)) + " of " + std::to_string(goal), 18, "#b0a5d0"); Box(250, 30, 240, 400, "#ffffff", .12f); const float h = 380 * std::min(1.f, level); Box(260, 420 - h, 220, h, hue); Box(240, 420 - 380 * (zone + width), 260, 380 * width, ok, .55f); Words(545, 420 - 380 * (zone + width / 2), "FILL", 16, ok); break; }
	case Repeat: { Words(500, 100, at < static_cast<int>(code.size()) ? "WATCH" : "YOUR TURN", 40, at < static_cast<int>(code.size()) ? "#ffb020" : ok); for (size_t i = 0; i < code.size(); i++) Round(500 - static_cast<float>(code.size()) * 18 + static_cast<float>(i) * 36, 160, 22, 22, static_cast<int>(i) < step ? ok : dark); const int lit_ = pick >= 0 ? pick : at >= 0 && at < static_cast<int>(code.size()) && wait > .1f ? code[static_cast<size_t>(at)] : -1; Buttons(choices, [&](int i) { return a[static_cast<size_t>(i)]; }, [&](int i) { return i == lit_ ? hue : dark; }, 22); break; }
	case Sort: { Box(250, 40, 500, 130, hue); Words(500, 105, ask, 32, ink); Words(500, 210, "Where does it go?", 18, "#b0a5d0"); Buttons(static_cast<int>(bins.size()), [&](int i) { return a[static_cast<size_t>(i)]; }, [&](int) { return dark; }, 26); break; }
	case Order: { const int n = static_cast<int>(code.size()); const float w = 960.f / static_cast<float>(n); Words(500, 26, "TICKET " + std::to_string(step), 18, hue); for (int i = 0; i < n; i++) { const float x0 = 20 + w * static_cast<float>(i); Box(x0 + 4, 54, w - 8, 84, i < at ? "#1f5a3a" : i == at ? hue : "#1d1638"); Words(x0 + w / 2, 96, a[static_cast<size_t>(code[static_cast<size_t>(i)])], n > 5 ? 15 : 19, i == at ? ink : "#ffffff"); } Buttons(choices, [&](int i) { return a[static_cast<size_t>(grid[static_cast<size_t>(i)])]; }, [&](int) { return dark; }, 20); break; }
	case Count: { Words(500, 110, ask, 28, "#ffffff"); Words(500, 175, std::to_string(std::min(goal, good + 1)) + " of " + std::to_string(goal), 18, "#b0a5d0"); Buttons(4, [&](int i) { return "$" + std::to_string(code[static_cast<size_t>(i)]); }, [&](int) { return hue; }, 36); break; }
	case Spot: for (int i = 0; i < static_cast<int>(bits.size()); i++) { const Bit s = Slot(i, static_cast<int>(bits.size())); const Bit& q = bits[static_cast<size_t>(i)]; Box(s.x, s.y, s.w, s.h, "#1d1638"); Words(s.x + 20, s.y + 20, std::to_string(i + 1), 12, "#8d82b8"); if (q.life > 0) { const float grow = std::min(1.f, (q.v - q.life) * 9), w = s.w * (.55f + .4f * grow), h = s.h * (.45f + .3f * grow); Box(s.x + (s.w - w) / 2, s.y + (s.h - h) / 2, w, h, hue); Words(s.x + s.w / 2, s.y + s.h / 2, q.name, 20, ink); Box(s.x + (s.w - w) / 2, s.y + s.h - 14, w * q.life / q.v, 6, "#ffffff", .7f); } } break;
	case Pairs: { const int n = static_cast<int>(code.size()); for (int i = 0; i < n; i++) { const Bit s = Slot(i, n); const bool found = grid[static_cast<size_t>(i)] != 0, up = found || i == pick || i == answer || (good == 0 && bad == 0 && pick < 0 && wait > 0); Box(s.x, s.y, s.w, s.h, found ? "#1f5a3a" : up ? hue : dark); if (up) Words(s.x + s.w / 2, s.y + s.h / 2, a[static_cast<size_t>(code[static_cast<size_t>(i)]) % a.size()], 14, found ? "#ffffff" : ink); else Words(s.x + s.w / 2, s.y + s.h / 2, "?", 34, "#5a4c94"); } break; }
	case Wipe: { Box(0, 0, Wide, Tall, hue, .55f); for (int gx = 0; gx < GridX; gx++) for (int gy = 0; gy < GridY; gy++) if (const char c = grid[static_cast<size_t>(gy * GridX + gx)]) { const float cw = Wide / GridX, ch = Tall / GridY; Round(static_cast<float>(gx) * cw - 6, static_cast<float>(gy) * ch - 6, cw + 12, ch + 12, "#1c120a", c > 1 ? .85f : .5f); } Round(px - 62, py - 62, 124, 124, "#ffffff", held ? .5f : .25f); Words(500, 26, a[0] + "  " + std::to_string(good) + "%", 22); break; }
	case Catch: { for (const Bit& q : bits) Tag(q, q.good ? hue : no, ink, 15); Box(px - 100, Belt, 200, 40, "#ffffff"); Box(px - 100, Belt - 22, 12, 60, "#ffffff"); Box(px + 88, Belt - 22, 12, 60, "#ffffff"); Words(px, Belt + 20, std::to_string(good) + " / " + std::to_string(goal), 18, ink); break; }
	case Drive: { Box(0, 0, Wide, Tall, "#23242b"); const float each = Wide / Lanes; for (int i = 1; i < Lanes; i++) for (int k = -1; k < 6; k++) Box(static_cast<float>(i) * each - 4, static_cast<float>(k) * 92 + std::fmod(road * (250 + 30 * static_cast<float>(rank)), 92.f), 8, 46, "#e8e8ee", .5f); for (const Bit& q : bits) { if (q.y < -40) continue; if (q.good) { Round(q.x, q.y, q.w, q.h, ok); Words(q.x + q.w / 2, q.y + q.h / 2, q.name, 15, ink); } else { Box(q.x, q.y, q.w, q.h, no); Words(q.x + q.w / 2, q.y + q.h / 2, q.name, 16, ink); } } Box(x - 34, CarY, 68, 80, hue); Box(x - 26, CarY + 20, 52, 18, "#0b0e14"); Box(x - 26, CarY + 54, 52, 12, "#0b0e14"); Round(x - 32, CarY - 4, 18, 10, "#ffffff"); Round(x + 14, CarY - 4, 18, 10, "#ffffff"); break; }
	default: break;
	}
	if (flash > 0 && kind != Wipe) { const float f = flash / .25f; const std::string hex = bright ? ok : no; Box(0, 0, Wide, 8, hex, f); Box(0, Tall - 8, Wide, 8, hex, f); Box(0, 0, 8, Tall, hex, f); Box(Wide - 8, 0, 8, Tall, hex, f); }
}
}
