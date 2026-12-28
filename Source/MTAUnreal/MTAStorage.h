// Save slots, settings persistence and German number formatting helpers.
// Saves live as JSON files in Saved/SaveGames so they survive editor restarts
// and can be inspected with a text editor.
#pragma once

#include "CoreMinimal.h"
#include "Core/MTAData.h"

struct FMTASlotInfo
{
	bool bValid = false;
	double Credits = 0.0;
	int32 Day = 1;
	int32 AsteroidLevel = 0;
	double Total = 0.0;
	int32 ImpactIn = -1; // -1 = no deadline
	bool bImpactEarth = false;
	bool bCustom = false;
	double Playtime = 0.0;
	int64 SavedAt = 0;
	double Progress = 0.0;
};

namespace MTASave
{
	FString SettingsPath();
	FString SlotPath(int32 Slot);
	bool SaveSettings(const mta::FSettings& Settings, int32 LastSlot);
	bool LoadSettings(mta::FSettings& OutSettings, int32& OutLastSlot);
	bool SaveRun(int32 Slot, const mta::FState& State, const FString& Terrain);
	bool LoadRun(int32 Slot, mta::FState& OutState, FString& OutTerrain);
	bool GetSlotInfo(int32 Slot, FMTASlotInfo& OutInfo);
	void DeleteSlot(int32 Slot);
}

namespace MTAFmt
{
	FString Int(double Value);
	FString Num(double Value, int32 Decimals);
	FString Kg(double Value);
	FString Duration(double Seconds);
	FString Date(int64 UnixSeconds);
	FString Mult(double Value);
}
