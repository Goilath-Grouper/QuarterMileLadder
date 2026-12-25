#include "QmlAnnouncer.h"

#include "QmlData.h"
#include "QmlLife.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>
#include <sstream>

namespace QML {
namespace {
const char* const AdText[] = {
	"Tonight's racing is brought to you by Walt's Speed Shop. If it isn't broken, Walt hasn't tuned it yet.",
	"Hungry? Burger Barn is open late. Ask for the Double Clutch, with extra pickles.",
	"Galewind carburetors, and fuel injection. More air, more fuel, more trouble.",
	"Vinny's Auto Palace. Every car has a story, and Vinny will tell you most of it.",
	"Old Ember Smokehouse. The only place in town where smoke is a good sign.",
	"Honest Earl's used cars. It says honest right there on the sign.",
	"Moonlight Mart. Cold drinks, hot coffee, and no questions about the tire smell.",
	"Slice City Pizza. Delivered in thirty minutes, or eleven seconds if one of our racers brings it.",
	"Need a trim? Chop Shop Salon takes a little off the top, and leaves your doors alone.",
	"Forgot an anniversary? Heart and Spark Gifts is open now. Drive safely. But hurry.",
	"The Rusty Piston. Cold drinks and tall tales. Leave the car keys at home, folks.",
	"Thread Garage. Look fast, even when you are not.",
	"The snack stand is open behind the start line. Hot dogs, nachos, and earplugs.",
	"Lid and Shade Company. Hats and shades for people who never look back."};
std::string Short(double v, int places) { char t[32]; std::snprintf(t, sizeof t, "%.*f", places, v); return t; }
std::string Words(int n) {
	static const char* const low[20] = {"zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"};
	static const char* const tens[10] = {"", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"};
	if (n < 20) return low[n]; if (n < 100) return std::string(tens[n / 10]) + (n % 10 ? std::string(" ") + low[n % 10] : std::string());
	return Words(n / 100) + " hundred" + (n % 100 ? " " + Words(n % 100) : std::string());
}
// Numbers come as whole sentences, so they are said the way a person would say them.
int Near(int n, int step) { return (n + step / 2) / step * step; }
constexpr int FirstTenth = 40, LastTenth = 300, FirstMph = 60, LastMph = 320;
int Tenths(double seconds) { return RoundInt(seconds * 10); }
std::string TimeSay(int tenths) { return "In " + Words(tenths / 10) + " point " + (tenths % 10 ? Words(tenths % 10) : std::string("oh")) + " seconds."; }
std::string SpeedSay(int mph) { return "Through the traps at " + Words(Near(mph, 2)) + " miles an hour!"; }
// first names he has been recorded saying
const char* const Known =
	"Aaron Abby Abel Abigail Abraham Ace Adam Addison Adrian Aiden Aisha Al Alan Albert Alberto Alejandro Alex Alexa Alexander Alexandra Alexis Alfred Ali Alice Alicia Alyssa Amanda Amber Amelia Amir Amy Ana Andre Andrea Andrew "
	"Andy Angel Angela Angelo Anita Ann Anna Anne Annie Anthony Antonio April Ariana Ariel Arthur Ash Asher Ashley Ashton Audrey Austin Autumn Ava Avery Axel Bailey Barbara Barry Beau Becky Bella Ben Benjamin Benny Bernard Beth "
	"Betty Bill Billy Blake Bo Bob Bobby Boss Brad Bradley Brady Brandon Brandy Brayden Brenda Brendan Brent Brett Brian Brianna Brittany Brock Brody Brooke Brooklyn Bruce Bryan Bryce Buddy Caleb Calvin Cam Cameron Camila Carl "
	"Carla Carlos Carmen Carol Caroline Carter Casey Cassie Catherine Cecilia Cesar Chad Champ Chance Charles Charlie Charlotte Chase Chelsea Cheryl Chloe Chris Christian Christina Christine Christopher Chuck Cindy Claire Clark "
	"Clay Clayton Cliff Clint Clyde Cody Cole Colin Colton Connie Connor Cooper Corey Courtney Craig Crystal Curtis Cynthia Daisy Dakota Dale Dallas Damian Damon Dan Dana Daniel Danielle Danny Darius Darlene Darrell Darren Dave "
	"David Dawn Dean Deandre Debbie Deborah Dennis Derek Derrick Desmond Destiny Devin Diana Diane Diego Dominic Don Donald Donna Donnie Doris Dorothy Doug Douglas Drake Drew Duane Duke Dustin Dwayne Dylan Earl Eddie Edgar Eduardo "
	"Edward Edwin Elena Eli Elias Elijah Elizabeth Ella Ellen Ellie Elliot Emily Emma Emmanuel Enrique Eric Erica Erik Erin Ernesto Ernie Ethan Eugene Eva Evan Eve Evelyn Everett Ezekiel Ezra Faith Felix Fernando Finn Floyd "
	"Frances Francisco Frank Frankie Fred Freddy Gabe Gabriel Gabriella Garrett Gary Gavin Gene George Gerald Gianna Gilbert Gina Glen Gloria Gordon Grace Grant Grayson Greg Gregory Griffin Gus Guy Hailey Hank Hannah Harley "
	"Harold Harper Harrison Harry Harvey Hazel Heather Hector Heidi Helen Henry Herbert Holly Hope Howard Hudson Hugo Hunter Ian Ibrahim Isaac Isabel Isabella Isaiah Isla Ivan Ivy Jace Jack Jackie Jackson Jacob Jaden Jake Jamal "
	"James Jamie Jan Jane Janet Janice Jared Jasmine Jason Jasper Javier Jax Jay Jayden Jeff Jeffrey Jenna Jennifer Jenny Jeremiah Jeremy Jerome Jerry Jesse Jessica Jesus Jill Jim Jimmy Jo Joan Joanna Joaquin Jocelyn Joe Joel "
	"Joey John Johnny Jon Jonah Jonathan Jordan Jorge Jose Joseph Josh Joshua Josiah Joy Joyce Juan Judith Judy Julia Julian Julie Julio Justin Kai Kaitlyn Kara Karen Karl Kate Katherine Kathleen Kathy Katie Kayla Keith Kelly "
	"Kelsey Ken Kendra Kenneth Kenny Kevin Khalil Kim Kimberly Kirk Kobe Kris Kristen Kurt Kyle Kylie Lance Landon Larry Laura Lauren Lawrence Layla Leah Lee Leo Leon Leonard Leslie Levi Lewis Liam Lillian Lily Linda Lindsey "
	"Lisa Lloyd Logan Lonnie Lori Louis Lucas Lucia Lucy Luis Luke Luna Mackenzie Maddie Madison Malcolm Malik Manny Manuel Marcus Margaret Maria Marie Mario Marissa Mark Marlon Marshall Martha Martin Marvin Mary Mason Mateo "
	"Matt Matthew Maurice Max Maya Megan Melanie Melissa Melvin Mia Michael Michelle Miguel Mike Miles Milo Miranda Mitch Mohammed Molly Monica Morgan Moses Myles Naomi Natalie Nate Nathan Nathaniel Neil Nevaeh Nicholas Nick "
	"Nicole Nina Noah Noel Nolan Nora Norman Olive Oliver Olivia Omar Oscar Otis Owen Pablo Paige Pamela Parker Pat Patricia Patrick Patty Paul Paula Pedro Penny Perry Pete Peter Phil Philip Phoebe Phoenix Preston Quentin Quinn "
	"Racer Rachel Rafael Ralph Ramon Randall Randy Raul Ray Raymond Rebecca Reese Reggie Regina Rene Rex Rhonda Ricardo Rich Richard Rick Ricky Riley Rita Rob Robert Roberto Robin Rocco Rocky Rod Rodney Roger Roland Roman Ron "
	"Ronald Ronnie Rosa Rose Rosie Ross Roy Ruby Rudy Russ Russell Ruth Ryan Ryder Sabrina Sadie Sally Sam Samantha Samuel Sandra Sandy Santiago Sara Sarah Savannah Sawyer Scarlett Scott Sean Sebastian Sergio Seth Shane Shannon "
	"Sharon Shawn Sheila Shelby Shelly Sherry Shirley Sierra Silas Simon Skylar Sofia Sophia Sophie Spencer Stacy Stan Stanley Stella Stephanie Stephen Steve Steven Stuart Sue Summer Susan Sydney Sylvia Tamara Tammy Tanner Tanya "
	"Tara Taylor Ted Teresa Terrance Terry Theo Theodore Theresa Thomas Tiffany Tim Timothy Tina Todd Tom Tommy Toni Tony Tonya Tracy Travis Trent Trevor Trey Trinity Tristan Troy Tucker Ty Tyler Tyrone Tyson Valerie Vanessa "
	"Vernon Veronica Vic Victor Victoria Vince Vincent Violet Virginia Wade Walter Wanda Warren Wayne Wendy Wes Wesley Wesson Whitney Will William Willie Wyatt Xavier Yolanda Zach Zachary Zane Zoe ";
const std::set<std::string>& KnownNames() { static const std::set<std::string> all = [] { std::set<std::string> s; std::istringstream in(Known); std::string n; while (in >> n) s.insert(n); return s; }(); return all; }
std::string FirstName(const std::string& full) { // the way the recordings spell it, or nothing if there is no recording
	std::istringstream in(full); std::string n; in >> n; for (size_t i = 0; i < n.size(); i++) { const bool low = n[i] >= 'a' && n[i] <= 'z', high = n[i] >= 'A' && n[i] <= 'Z'; if (!i && low) n[i] = static_cast<char>(n[i] - 32); if (i && high) n[i] = static_cast<char>(n[i] + 32); } return KnownNames().count(n) ? n : std::string();
}
const char* const Home = "our hometown driver";
std::string Person(const std::string& who) { return who.rfind("Owner of", 0) == 0 ? std::string("the car's owner") : who; }
std::string Big(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 32); return s; }
const char* const Gone[3] = {"Oh no! That car is out of it!", "That run is over early, folks.", "Did not finish!"};
const char* const Blew = "The engine has let go! Bring out the brooms, this one is over.";
const char* const Away[2] = {"And they're off!", "There they go!"};
const char* const Wood = "And yes, folks, that is real wood.";
const char* const Calls[] = {"Here come the burnouts. Let's see some smoke!", "Heat those tires up, racers.", "Both cars are staged.", "Drivers, watch the tree.", "Side by side at the half!",
	"In the right lane, it's our hometown driver!", "Photo finish! And I do mean close!"};
}
static std::string LaneSay(const std::string& who) { return "In the left lane, please welcome, " + who + "!"; }
static std::string YouSay(const std::string& who) { return "In the right lane, it's " + who + "!"; }
static std::string CarSay(const std::string& car) { return "Driving the " + car + "."; }
static std::string WinSay(int i, const std::string& who) { return i == 0 ? "Your winner is, " + who + "!" : "The win light is on for " + who + "!"; }
static std::string LeadSay(const std::string& who) { return Big(who) + " leads, at the half!"; }
Announcer::Announcer() : rng(std::random_device{}()) {}
int Announcer::Ads() { return static_cast<int>(sizeof AdText / sizeof AdText[0]); }
std::string Announcer::Ad(int i) { return AdText[i]; }
void Announcer::Hush() { queue.clear(); now.clear(); left = 0; spoken.clear(); spoken.push_back({"", true, {}}); }
void Announcer::Put(Line line, bool cut) { if (cut) { queue.clear(); left = 0; now.clear(); } line.cut = cut; queue.push_back(std::move(line)); }
void Announcer::Say(const std::string& text, bool cut) { Put({text, cut, {text}}, cut); }
void Announcer::Read() { // every ad gets its turn before any comes round again
	if (deck.empty()) { for (int i = 0; i < Ads(); i++) deck.push_back(i); std::shuffle(deck.begin(), deck.end(), rng); }
	Say(Ad(deck.back())); deck.pop_back();
}
Announcer::Line Announcer::Introduce(const CarState& c, const Spec& s, const std::string& name, bool you, int pick) {
	const CarDef& d = Cars[static_cast<size_t>(c.id)]; Line o; (void)pick;
	const std::string who = Person(name);
	o.clips = {you ? std::string("In the right lane, it's our hometown driver!") : LaneSay(who), CarSay(d.n)}; (void)s; // just the driver and the car
	if (d.n.find("Mahogany") != std::string::npos) o.clips.push_back(Wood);
	o.text = (you ? std::string("In the right lane, our hometown driver in the ") : "In the left lane, " + who + " in the ") + d.n + "!" + (d.n.find("Mahogany") != std::string::npos ? std::string(" ") + Wood : std::string());
	return o;
}
void Announcer::Result(const RaceSim& R) {
	const std::string them = Person(R.rival);
	if (!R.dnf.empty()) {
		if (R.blown) { Say(Blew, true); return; }
		const int i = Pick(3); Put({std::string(Gone[i]) + " The win goes to " + them + ".", true, {Gone[i], WinSay(1, them)}}, true); return;
	}
	const bool won = R.Won(); const Runner& w = won ? R.me : R.them; const double gap = std::abs(R.me.done - R.them.done), mph = w.v * 2.23694;
	const std::string who = won ? std::string(Home) : them, time = Short(w.done, 2); Line o;
	const bool tight = R.me.done > 0 && R.them.done > 0 && gap < .08; const int i = Pick(2);
	if (tight) o.clips.push_back("Photo finish! And I do mean close!"); o.clips.push_back(WinSay(i, who));
	o.text = (tight ? std::string("Photo finish! ") : std::string()) + (i == 0 ? "Your winner is " : "The win light is on for ") + who + ", in " + time + " seconds!";
	const int tenths = Tenths(w.done); if (tenths >= FirstTenth && tenths <= LastTenth) o.clips.push_back(TimeSay(tenths));
	if (mph > 60) { const int m = RoundInt(mph); o.text += " " + std::to_string(m) + " miles an hour."; if (m >= FirstMph && m <= LastMph) o.clips.push_back(SpeedSay(m)); }
	Put(std::move(o), true);
}
std::vector<std::string> Announcer::Script() {
	std::set<std::string> all;
	for (const char* c : Calls) all.insert(c);
	for (const char* c : Gone) all.insert(c);
	for (const char* c : Away) all.insert(c);
	all.insert(Wood);
	all.insert(Blew);
	for (const char* c : AdText) all.insert(c);
	std::vector<std::string> who = {Home, Person("Owner of")}; for (const std::string& n : RacerNames()) who.push_back(Person(n));
	for (const std::string& n : who) { if (n != Home) all.insert(LaneSay(n)); all.insert(WinSay(0, n)); all.insert(WinSay(1, n)); all.insert(LeadSay(n)); }
	for (size_t i = 0; i < Cars.size(); i++) { all.insert(CarSay(Cars[i].n)); }
	for (const std::string& n : KnownNames()) { all.insert(YouSay(n)); all.insert(WinSay(0, n)); }
	for (int t = FirstTenth; t <= LastTenth; t++) all.insert(TimeSay(t));
	for (int m = FirstMph; m <= LastMph; m++) all.insert(SpeedSay(m));
	return std::vector<std::string>(all.begin(), all.end());
}
void Announcer::Follow(const RaceSim* race, float intro, bool done, float dt) {
	if (!race) { if (seen) { seen = 0; Hush(); } return; }
	const RaceSim& R = *race; // seen: how much of this race he has covered
	if (seen > 0 && !done && seen >= 7) seen = 0; // another race straight after the last
	if (seen == 0) { Hush(); seen = 1; half = false; lead = false; CarState other; other.id = R.rivalCar; Put(Introduce(other, R.them.s, R.rival, false, Pick(60))); Put(Introduce(*R.car, R.me.s, "", true, Pick(60))); }
	if (seen == 1 && intro <= 0) { seen = 2; if (R.Warming()) { burnt = true; if (races++ % 2 == 0) Read(); else Say(Calls[Pick(2)]); } else { burnt = false; races++; } }
	if (seen == 2 && intro <= 0 && !R.Warming() && !R.stage.on && R.clock > -3.4) { seen = 3; Say(Calls[2 + Pick(2)], true); }
	if (seen == 3 && R.clock > .25) { seen = 4; Say(Away[Pick(2)], true); lead = R.me.x > R.them.x; }
	if (seen == 4 && !half && !done && std::max(R.me.x, R.them.x) > R.me.finish / 2) { half = true; lead = R.me.x > R.them.x; const double gap = std::abs(R.me.x - R.them.x); if (gap < 3) Say("Side by side at the half!", true); else { const std::string who = lead ? std::string(Home) : Person(R.rival); Put({Big(who) + " leads at the half!", true, {LeadSay(who)}}, true); } }
	if (done && seen < 7) { seen = 7; Result(R); if (races % (burnt ? 3 : 2) == 0) Read(); }
	left -= dt; if (left > 0) return;
	now.clear(); if (queue.empty()) return;
	Line next = queue.front(); queue.pop_front();
	if (!driver.empty()) for (const char* phrase : {"our hometown driver", "Our hometown driver"}) { const size_t at = next.text.find(phrase); if (at != std::string::npos) next.text.replace(at, std::string(phrase).size(), driver); }
	if (const std::string you = FirstName(driver); !you.empty()) for (std::string& c : next.clips) { if (c == YouSay(Home)) c = YouSay(you); else if (c == WinSay(0, Home) || c == WinSay(1, Home)) c = WinSay(0, you); }
	now = next.text; left = .9f + .064f * static_cast<float>(now.size()); spoken.push_back(next);
}
}
