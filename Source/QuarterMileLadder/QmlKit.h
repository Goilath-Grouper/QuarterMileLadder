#pragma once

#include "CoreMinimal.h"
#include "Game/QmlLife.h"
#include "QmlUpdate.h"
#include "Game/QmlShift.h"

// Colours and text helpers shared by the menu pages.
namespace QmlKit
{
	inline const TCHAR* const Ink = TEXT("#ffffff");
	inline const TCHAR* const Dim = TEXT("#b0a5d0");
	inline const TCHAR* const Hot = TEXT("#ff2bd6");
	inline const TCHAR* const Cyan = TEXT("#22e5ff");
	inline const TCHAR* const Good = TEXT("#3ddc84");
	inline const TCHAR* const Bad = TEXT("#ff5468");
	inline const TCHAR* const Amber = TEXT("#ffb020");
	inline const TCHAR* const Night = TEXT("#0a0716");
	inline const TCHAR* const Card = TEXT("#171030");
	inline const TCHAR* const Edge = TEXT("#33285c");

	inline FString Str(const std::string& S) { return FString(UTF8_TO_TCHAR(S.c_str())); }
	inline FString Str(double V, int32 Places) { return Str(QML::Fixed(V, Places)); }
	inline FString Cash(double V) { return Str(QML::Money(V)); }
	inline FString Tier(int32 T) { return Str(std::string(QML::TierNames[T])); }
	inline FString TierHex(int32 T) { return Str(std::string(QML::TierCols[T])); }
	inline FLinearColor Colour(const FString& Hex, float Alpha = 1.f) { FLinearColor C = FLinearColor::FromSRGBColor(FColor::FromHex(Hex)); C.A = Alpha; return C; }
}
