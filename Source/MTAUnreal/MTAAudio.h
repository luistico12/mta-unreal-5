// Procedural sound effects. Every sound is synthesised into a small mono PCM
// buffer and played through USoundWaveProcedural - no audio assets needed.
#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectPtr.h"

class UObject;
class USoundWaveProcedural;

namespace MTAAudio
{
	enum class ESfx : uint8
	{
		Click, Hover, Open, Close, Deny, Buy, Sell, Swing, SwingHeavy, RockBreak,
		DrillTick, BeamTick, Launch, Loot, Jump, Land, Step, Gun, GunBeam,
		Explosion, Alarm, Respawn, Win, Wormhole
	};

	// Volume is 0..1 (already multiplied by the user's master volume).
	void PlaySfx(UObject* WorldContext, TArray<TObjectPtr<USoundWaveProcedural>>& Pool, ESfx Sound, float Volume, float Pitch = 1.f);
}
