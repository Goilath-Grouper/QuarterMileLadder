#pragma once

#include "Game/QmlRules.h"

// The graphics settings that belong to Unreal as a whole. The ones that belong to the scene are in QmlStage.
namespace QmlGraphics
{
	void Apply(const QML::Graphics& Settings);
	void Restore();       // puts back whatever Unreal had before, so the editor is left as it was
	bool DlssInstalled(); // NVIDIA's plugin is in the project
	bool DlssWorks();     // and this graphics card can use it
}
