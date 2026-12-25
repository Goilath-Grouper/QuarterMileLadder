#pragma once

#include "QmlModels.h"

// What holds the car up. The layout follows the drivetrain: driven wheels get axle shafts or a live axle, trucks ride on leaf springs.
namespace QML {
enum class Hold { Struts, Wishbones, LiveAxle, Leaves, Beam };    // Beam: the light twist beam under the back of a front-wheel-drive car
Hold HoldOf(const CarState& s, int axle, bool truck, bool old, int tier); // axle: 0 rear, 1 front
void AddSuspension(CarModel& m, const CarState& s, bool truck, bool old, int tier, float hubZ, const float tireW[2]);
// Places the parts: body is where the body has moved to, hub the middle of each wheel (rear left, rear right, front left, front right).
void Hang(const CarModel& m, const Xf& body, const Xf& ground, const Xf hub[4], Xf out[CarModel::Links]);
}
