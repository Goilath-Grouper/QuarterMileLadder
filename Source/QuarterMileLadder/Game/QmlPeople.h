#pragma once

#include "QmlBody.h"
#include "QmlScenes.h"

// Dressed, posed people made from the sculpted body.
namespace QML {
Stance StandingStance(int pose, bool fem);                        // the poses Look::pose names
Stance WalkingStance(float phase, bool fem);                      // phase 0 to 1 is one full stride
Stance DancingStance(int kind, float beat);                       // beat 0 to 1 is one bar, and loops
Stance FlaggerStance(float up);                                   // arms from down (0) to overhead (1)
struct Bust;                                                      // a grown body that several poses can share
std::shared_ptr<const Bust> Cast(const Look& l);
// where the eyes, hair and hat ended up among each surface's triangles (as indexes into Part::t)
struct HeadRange { size_t from[SurfaceCount] = {}, to[SurfaceCount] = {}; };
enum Expression { Blinking, Yawning, Smiling, Raising, Expressions };
MeshPtr Dress(const Look& l, const Bust& b, const Stance& s, int detail, HeadRange* range = nullptr); // detail: 0 crowd, 1 across a street, 2 close up
struct Troupe { std::vector<MeshPtr> mesh; int looks = 0, frames = 0; }; // every look in every step of its loop
Troupe MakeTroupe(int looks, int frames, int detail, bool dancing);
Troupe MakeSwimmers(int looks, int frames);
Troupe MakeFlagger(int frames, std::vector<Xf>& hands);           // from arms down to arms up; two hands for each step
MeshPtr MakeFlag();
// Somebody standing about. The body, clothes and face are one surface that bends with the skeleton; hair, hat and eyes ride on the head.
struct Figure {
	enum { Body, Head, Limb, Limbs = 12, Pieces = Limb + Limbs }; MeshPtr piece[2]; int pose = 0; bool fem = false; float tall = 1;
	std::shared_ptr<const Bust> bust; std::vector<Xf> bind;       // the skeleton the meshes were built around
	std::vector<unsigned char> bone[SurfaceCount]; std::vector<float> weight[SurfaceCount]; std::vector<int> faces[SurfaceCount]; // four bones a point; which points the face moves
	MeshPtr limb[Limbs]; std::shared_ptr<Live> bent[Limbs]; std::vector<int> from[Limbs][SurfaceCount]; Xf joint[Limbs]; // the body cut up by the bones that carry it, so each part can be moved as a whole and the picture knows how fast it goes
	std::vector<unsigned char> lid; V3 eye[2]; float ball = 0; std::shared_ptr<Live> live; }; // lid: which eyeball a point must stay outside of
Figure MakePosed(const Look& l);
void Mime(float time, float seed, int pose, float face[Expressions]); // when to blink, yawn and smile, each 0 to 1
Stance HabitStance(int kind, bool fem);                            // one of the things people do while they wait
Stance Moment(int pose, bool fem, float time, float seed);        // how they are standing right now
void Flex(Figure& f, const Stance& s, const float face[Expressions], Xf& head); // bends the body; head is where the riding pieces go
DriverModel MakeRacer(const char* suitHex, const char* trimHex, int bike = 0); // bike: astride one of the bikes, see BikeKind
}
