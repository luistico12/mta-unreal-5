#include "MTAStorage.h"
#include "MTAUnreal.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

using namespace mta;

namespace
{
	FString SaveDir()
	{
		return FPaths::ProjectSavedDir() / TEXT("SaveGames");
	}

	void EnsureSaveDir()
	{
		IFileManager::Get().MakeDirectory(*SaveDir(), true);
	}

	double GetNum(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, double Default)
	{
		double V = Default;
		if (Obj.IsValid() && Obj->TryGetNumberField(Key, V))
		{
			return V;
		}
		return Default;
	}

	bool GetBool(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, bool bDefault)
	{
		bool bV = bDefault;
		if (Obj.IsValid() && Obj->TryGetBoolField(Key, bV))
		{
			return bV;
		}
		return bDefault;
	}

	FString GetStr(const TSharedPtr<FJsonObject>& Obj, const TCHAR* Key, const FString& Default)
	{
		FString V = Default;
		if (Obj.IsValid() && Obj->TryGetStringField(Key, V))
		{
			return V;
		}
		return Default;
	}

	FString ToJsonString(const TSharedRef<FJsonObject>& Root)
	{
		FString Out;
		TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Out);
		FJsonSerializer::Serialize(Root, Writer);
		return Out;
	}

	bool ReadJsonFile(const FString& Path, TSharedPtr<FJsonObject>& OutRoot)
	{
		FString Text;
		if (!FFileHelper::LoadFileToString(Text, *Path))
		{
			return false;
		}
		TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		return FJsonSerializer::Deserialize(Reader, OutRoot) && OutRoot.IsValid();
	}
}

namespace MTAFmt
{
	FString Int(double Value)
	{
		return FString(UTF8_TO_TCHAR(FormatNumberDE(Value, 0).c_str()));
	}

	FString Num(double Value, int32 Decimals)
	{
		return FString(UTF8_TO_TCHAR(FormatNumberDE(Value, Decimals).c_str()));
	}

	FString Kg(double Value)
	{
		return FString(UTF8_TO_TCHAR(FormatNumberDE(Value, 1).c_str()));
	}

	FString Duration(double Seconds)
	{
		const int32 Total = FMath::Max(0, FMath::FloorToInt(Seconds));
		const int32 H = Total / 3600;
		const int32 M = (Total % 3600) / 60;
		return FString::Printf(TEXT("%d h %02d min"), H, M);
	}

	FString Date(int64 UnixSeconds)
	{
		if (UnixSeconds <= 0)
		{
			return TEXT("-");
		}
		return FDateTime::FromUnixTimestamp(UnixSeconds).ToString(TEXT("%d.%m.%Y %H:%M"));
	}

	FString Mult(double Value)
	{
		return Num(Value, 2);
	}
}

namespace MTASave
{
	FString SettingsPath()
	{
		return SaveDir() / TEXT("mta_settings.json");
	}

	FString SlotPath(int32 Slot)
	{
		return SaveDir() / FString::Printf(TEXT("mta_slot_%d.json"), FMath::Clamp(Slot, 0, SaveSlots - 1) + 1);
	}

	bool SaveSettings(const FSettings& Settings, int32 LastSlot)
	{
		EnsureSaveDir();
		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetNumberField(TEXT("quality"), Settings.Quality);
		Root->SetNumberField(TEXT("renderScale"), Settings.RenderScale);
		Root->SetNumberField(TEXT("fov"), Settings.Fov);
		Root->SetNumberField(TEXT("fpsLimit"), Settings.FpsLimit);
		Root->SetNumberField(TEXT("sensitivity"), Settings.Sensitivity);
		Root->SetNumberField(TEXT("volume"), Settings.Volume);
		Root->SetBoolField(TEXT("sfx"), Settings.bSfx);
		Root->SetBoolField(TEXT("shake"), Settings.bShake);
		Root->SetBoolField(TEXT("bob"), Settings.bBob);
		Root->SetBoolField(TEXT("autosave"), Settings.bAutosave);
		Root->SetNumberField(TEXT("lastSlot"), LastSlot);
		return FFileHelper::SaveStringToFile(ToJsonString(Root), *SettingsPath(), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	bool LoadSettings(FSettings& OutSettings, int32& OutLastSlot)
	{
		TSharedPtr<FJsonObject> Root;
		if (!ReadJsonFile(SettingsPath(), Root))
		{
			return false;
		}
		FSettings S;
		S.Quality = FMath::RoundToInt(GetNum(Root, TEXT("quality"), S.Quality));
		S.RenderScale = FMath::RoundToInt(GetNum(Root, TEXT("renderScale"), S.RenderScale));
		S.Fov = FMath::RoundToInt(GetNum(Root, TEXT("fov"), S.Fov));
		S.FpsLimit = FMath::RoundToInt(GetNum(Root, TEXT("fpsLimit"), S.FpsLimit));
		S.Sensitivity = GetNum(Root, TEXT("sensitivity"), S.Sensitivity);
		S.Volume = FMath::RoundToInt(GetNum(Root, TEXT("volume"), S.Volume));
		S.bSfx = GetBool(Root, TEXT("sfx"), S.bSfx);
		S.bShake = GetBool(Root, TEXT("shake"), S.bShake);
		S.bBob = GetBool(Root, TEXT("bob"), S.bBob);
		S.bAutosave = GetBool(Root, TEXT("autosave"), S.bAutosave);
		OutSettings = SanitizedSettings(S);
		OutLastSlot = FMath::RoundToInt(GetNum(Root, TEXT("lastSlot"), -1.0));
		if (OutLastSlot < 0 || OutLastSlot >= SaveSlots)
		{
			OutLastSlot = -1;
		}
		return true;
	}

	bool SaveRun(int32 Slot, const FState& StateIn, const FString& Terrain)
	{
		if (Slot < 0 || Slot >= SaveSlots)
		{
			return false;
		}
		EnsureSaveDir();
		FState S = SanitizedState(StateIn);

		TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
		Root->SetNumberField(TEXT("version"), 1);
		Root->SetNumberField(TEXT("slot"), Slot);
		Root->SetNumberField(TEXT("savedAt"), double(FDateTime::UtcNow().ToUnixTimestamp()));
		Root->SetNumberField(TEXT("credits"), S.Credits);
		Root->SetNumberField(TEXT("asteroidLevel"), S.AsteroidLevel);
		Root->SetNumberField(TEXT("progress"), S.Progress);
		Root->SetNumberField(TEXT("restDays"), S.RestDays);
		Root->SetNumberField(TEXT("tool"), S.ToolIndex);

		TArray<TSharedPtr<FJsonValue>> UpArr;
		UpArr.Reserve(NumUpgrades);
		for (int32 I = 0; I < NumUpgrades; ++I)
		{
			UpArr.Add(MakeShared<FJsonValueNumber>(double(S.Upgrades[I])));
		}
		Root->SetArrayField(TEXT("upgrades"), UpArr);

		TArray<TSharedPtr<FJsonValue>> CargoArr;
		CargoArr.Reserve(ItemCount);
		for (int32 I = 0; I < ItemCount; ++I)
		{
			CargoArr.Add(MakeShared<FJsonValueNumber>(double(S.Cargo[I])));
		}
		Root->SetArrayField(TEXT("cargo"), CargoArr);

		TArray<TSharedPtr<FJsonValue>> ShipArr;
		ShipArr.Reserve(ItemCount);
		for (int32 I = 0; I < ItemCount; ++I)
		{
			ShipArr.Add(MakeShared<FJsonValueNumber>(double(S.ShipCargo[I])));
		}
		Root->SetArrayField(TEXT("shipCargo"), ShipArr);

		TSharedRef<FJsonObject> StatsObj = MakeShared<FJsonObject>();
		StatsObj->SetNumberField(TEXT("playtime"), S.Stats.Playtime);
		StatsObj->SetNumberField(TEXT("sold"), S.Stats.Sold);
		StatsObj->SetNumberField(TEXT("mined"), S.Stats.Mined);
		StatsObj->SetNumberField(TEXT("dug"), S.Stats.Dug);
		StatsObj->SetNumberField(TEXT("shipDug"), S.Stats.ShipDug);
		StatsObj->SetNumberField(TEXT("lostCargo"), S.Stats.LostCargo);
		StatsObj->SetNumberField(TEXT("deaths"), double(S.Stats.Deaths));
		StatsObj->SetNumberField(TEXT("earned"), S.Stats.Earned);
		Root->SetObjectField(TEXT("stats"), StatsObj);

		if (S.Custom)
		{
			TSharedRef<FJsonObject> CObj = MakeShared<FJsonObject>();
			CObj->SetBoolField(TEXT("deadlineOn"), S.Custom->bDeadlineOn);
			CObj->SetNumberField(TEXT("days"), S.Custom->Days);
			CObj->SetNumberField(TEXT("sizeM3"), S.Custom->SizeM3);
			CObj->SetStringField(TEXT("difficulty"), FString(UTF8_TO_TCHAR(S.Custom->Difficulty.c_str())));
			Root->SetObjectField(TEXT("custom"), CObj);
		}
		else
		{
			Root->SetField(TEXT("custom"), MakeShared<FJsonValueNull>());
		}
		Root->SetStringField(TEXT("terrain"), Terrain);

		return FFileHelper::SaveStringToFile(ToJsonString(Root), *SlotPath(Slot), FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	bool LoadRun(int32 Slot, FState& OutState, FString& OutTerrain)
	{
		if (Slot < 0 || Slot >= SaveSlots)
		{
			return false;
		}
		TSharedPtr<FJsonObject> Root;
		if (!ReadJsonFile(SlotPath(Slot), Root))
		{
			return false;
		}
		FState S = NewState();
		S.Credits = GetNum(Root, TEXT("credits"), 0.0);
		S.AsteroidLevel = FMath::RoundToInt(GetNum(Root, TEXT("asteroidLevel"), 0.0));
		S.Progress = GetNum(Root, TEXT("progress"), 0.0);
		S.RestDays = FMath::RoundToInt(GetNum(Root, TEXT("restDays"), 0.0));
		S.ToolIndex = FMath::RoundToInt(GetNum(Root, TEXT("tool"), 0.0));
		S.Slot = Slot;

		const TArray<TSharedPtr<FJsonValue>>* UpArr = nullptr;
		if (Root->TryGetArrayField(TEXT("upgrades"), UpArr) && UpArr)
		{
			for (int32 I = 0; I < UpArr->Num() && I < NumUpgrades; ++I)
			{
				if ((*UpArr)[I].IsValid())
				{
					S.Upgrades[I] = FMath::RoundToInt((*UpArr)[I]->AsNumber());
				}
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* CargoArr = nullptr;
		if (Root->TryGetArrayField(TEXT("cargo"), CargoArr) && CargoArr)
		{
			for (int32 I = 0; I < CargoArr->Num() && I < ItemCount; ++I)
			{
				if ((*CargoArr)[I].IsValid())
				{
					S.Cargo[I] = FMath::RoundToInt((*CargoArr)[I]->AsNumber());
				}
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* ShipArr = nullptr;
		if (Root->TryGetArrayField(TEXT("shipCargo"), ShipArr) && ShipArr)
		{
			for (int32 I = 0; I < ShipArr->Num() && I < ItemCount; ++I)
			{
				if ((*ShipArr)[I].IsValid())
				{
					S.ShipCargo[I] = FMath::RoundToInt((*ShipArr)[I]->AsNumber());
				}
			}
		}

		const TSharedPtr<FJsonObject>* StatsObj = nullptr;
		if (Root->TryGetObjectField(TEXT("stats"), StatsObj) && StatsObj && StatsObj->IsValid())
		{
			S.Stats.Playtime = GetNum(*StatsObj, TEXT("playtime"), 0.0);
			S.Stats.Sold = GetNum(*StatsObj, TEXT("sold"), 0.0);
			S.Stats.Mined = GetNum(*StatsObj, TEXT("mined"), 0.0);
			S.Stats.Dug = GetNum(*StatsObj, TEXT("dug"), 0.0);
			S.Stats.ShipDug = GetNum(*StatsObj, TEXT("shipDug"), 0.0);
			S.Stats.LostCargo = GetNum(*StatsObj, TEXT("lostCargo"), 0.0);
			S.Stats.Deaths = FMath::RoundToInt(GetNum(*StatsObj, TEXT("deaths"), 0.0));
			S.Stats.Earned = GetNum(*StatsObj, TEXT("earned"), 0.0);
		}

		const TSharedPtr<FJsonObject>* CustomObj = nullptr;
		if (Root->TryGetObjectField(TEXT("custom"), CustomObj) && CustomObj && CustomObj->IsValid())
		{
			FCustomRules C;
			C.bDeadlineOn = GetBool(*CustomObj, TEXT("deadlineOn"), true);
			C.Days = FMath::RoundToInt(GetNum(*CustomObj, TEXT("days"), 90.0));
			C.SizeM3 = FMath::RoundToInt(GetNum(*CustomObj, TEXT("sizeM3"), 5000000.0));
			const FString DiffStr = GetStr(*CustomObj, TEXT("difficulty"), TEXT("normal"));
			C.Difficulty = std::string(TCHAR_TO_UTF8(*DiffStr));
			S.Custom = C;
		}
		// SanitizedState clamps everything and validates that the tool is owned.
		S = SanitizedState(S);
		S.Slot = Slot;
		OutState = S;
		OutTerrain = GetStr(Root, TEXT("terrain"), FString());
		return true;
	}

	bool GetSlotInfo(int32 Slot, FMTASlotInfo& OutInfo)
	{
		OutInfo = FMTASlotInfo();
		FState S;
		FString Terrain;
		if (!LoadRun(Slot, S, Terrain))
		{
			return false;
		}
		OutInfo.bValid = true;
		OutInfo.Credits = S.Credits;
		OutInfo.AsteroidLevel = S.AsteroidLevel;
		OutInfo.Total = double(RunTotal(S));
		OutInfo.Progress = S.Progress;
		OutInfo.Playtime = S.Stats.Playtime;
		OutInfo.bCustom = S.Custom.has_value();
		const FClock Clock = RunClock(S);
		OutInfo.Day = Clock.Day;
		OutInfo.bImpactEarth = RunIsImpact(S);
		OutInfo.ImpactIn = Clock.ImpactIn ? *Clock.ImpactIn : -1;
		if (S.Slot >= 0 && S.Slot < SaveSlots)
		{
			// LoadRun does not expose savedAt through FState; read it directly.
			TSharedPtr<FJsonObject> Root;
			if (ReadJsonFile(SlotPath(Slot), Root))
			{
				OutInfo.SavedAt = int64(GetNum(Root, TEXT("savedAt"), 0.0));
			}
		}
		return true;
	}

	void DeleteSlot(int32 Slot)
	{
		if (Slot < 0 || Slot >= SaveSlots)
		{
			return;
		}
		IFileManager::Get().Delete(*SlotPath(Slot), false, true, true);
	}
}
