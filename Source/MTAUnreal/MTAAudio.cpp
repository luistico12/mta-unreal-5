#include "MTAAudio.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/UObjectGlobals.h"

namespace MTAAudio
{
	namespace
	{
		constexpr int32 SampleRate = 22050;
		constexpr float TwoPi = 6.28318530718f;

		void AddTone(TArray<float>& Mix, float Delay, float Dur, float Freq0, float Freq1, float Vol, float Harmonic = 0.f)
		{
			if (Dur <= 0.f || Mix.Num() == 0)
			{
				return;
			}
			const int32 Start = int32(Delay * SampleRate);
			const int32 Count = FMath::Max(1, int32(Dur * SampleRate));
			double Phase = 0.0;
			for (int32 I = 0; I < Count; ++I)
			{
				const int32 Index = Start + I;
				if (Index < 0 || Index >= Mix.Num())
				{
					continue;
				}
				const float T = float(I) / float(Count);
				const float Freq = (Freq0 > 0.f && Freq1 > 0.f) ? Freq0 * FMath::Pow(Freq1 / Freq0, T) : FMath::Max(20.f, Freq0);
				Phase += (double(Freq) * double(TwoPi)) / double(SampleRate);
				const float Env = FMath::Sin(PI * T);
				float Wave = FMath::Sin(float(Phase));
				if (Harmonic > 0.f)
				{
					Wave = (1.f - Harmonic) * Wave + Harmonic * FMath::Sin(float(Phase) * 2.f + 0.3f);
				}
				Mix[Index] += Wave * Vol * Env;
			}
		}

		void AddNoise(TArray<float>& Mix, float Delay, float Dur, float Vol, float Smooth = 0.35f, uint32 Seed = 12345u)
		{
			if (Dur <= 0.f || Mix.Num() == 0)
			{
				return;
			}
			const int32 Start = int32(Delay * SampleRate);
			const int32 Count = FMath::Max(1, int32(Dur * SampleRate));
			uint32 State = Seed;
			float Last = 0.f;
			for (int32 I = 0; I < Count; ++I)
			{
				const int32 Index = Start + I;
				if (Index < 0 || Index >= Mix.Num())
				{
					continue;
				}
				State = State * 1664525u + 1013904223u;
				const float White = (float((State >> 9) & 0xFFFF) / 32767.5f) - 1.f;
				Last = Last * (1.f - Smooth) + White * Smooth;
				const float T = float(I) / float(Count);
				const float Env = FMath::Pow(1.f - T, 1.6f);
				Mix[Index] += Last * Vol * Env;
			}
		}

		void EnsureLength(TArray<float>& Mix, float Seconds)
		{
			Mix.Init(0.f, FMath::Max(1, int32(Seconds * SampleRate)));
		}

		void BuildSfx(ESfx Sound, TArray<float>& Mix)
		{
			Mix.Reset();
			switch (Sound)
			{
			case ESfx::Click:
				EnsureLength(Mix, 0.08f); AddTone(Mix, 0.f, 0.06f, 520.f, 470.f, 0.24f, 0.2f);
				break;
			case ESfx::Hover:
				EnsureLength(Mix, 0.06f); AddTone(Mix, 0.f, 0.04f, 680.f, 680.f, 0.10f);
				break;
			case ESfx::Open:
				EnsureLength(Mix, 0.2f); AddTone(Mix, 0.f, 0.08f, 420.f, 420.f, 0.2f, 0.2f); AddTone(Mix, 0.06f, 0.1f, 630.f, 630.f, 0.18f, 0.2f);
				break;
			case ESfx::Close:
				EnsureLength(Mix, 0.18f); AddTone(Mix, 0.f, 0.08f, 520.f, 520.f, 0.2f, 0.2f); AddTone(Mix, 0.05f, 0.1f, 340.f, 340.f, 0.18f, 0.2f);
				break;
			case ESfx::Deny:
				EnsureLength(Mix, 0.2f); AddTone(Mix, 0.f, 0.15f, 190.f, 125.f, 0.26f, 0.5f); AddTone(Mix, 0.09f, 0.1f, 150.f, 110.f, 0.2f, 0.5f);
				break;
			case ESfx::Buy:
				EnsureLength(Mix, 0.34f); AddTone(Mix, 0.f, 0.09f, 520.f, 520.f, 0.2f, 0.25f); AddTone(Mix, 0.07f, 0.09f, 700.f, 700.f, 0.2f, 0.25f); AddTone(Mix, 0.14f, 0.16f, 950.f, 950.f, 0.22f, 0.25f);
				break;
			case ESfx::Sell:
				EnsureLength(Mix, 0.36f); AddTone(Mix, 0.f, 0.1f, 660.f, 660.f, 0.2f, 0.2f); AddTone(Mix, 0.08f, 0.1f, 830.f, 830.f, 0.2f, 0.2f); AddTone(Mix, 0.16f, 0.16f, 1100.f, 1100.f, 0.22f, 0.2f);
				break;
			case ESfx::Swing:
				EnsureLength(Mix, 0.16f); AddNoise(Mix, 0.f, 0.13f, 0.38f, 0.25f, 11u); AddTone(Mix, 0.f, 0.1f, 420.f, 200.f, 0.1f);
				break;
			case ESfx::SwingHeavy:
				EnsureLength(Mix, 0.24f); AddNoise(Mix, 0.f, 0.2f, 0.5f, 0.2f, 22u); AddTone(Mix, 0.f, 0.16f, 160.f, 70.f, 0.28f, 0.3f);
				break;
			case ESfx::RockBreak:
				EnsureLength(Mix, 0.26f); AddNoise(Mix, 0.f, 0.22f, 0.55f, 0.3f, 33u); AddTone(Mix, 0.f, 0.22f, 95.f, 55.f, 0.3f, 0.3f);
				break;
			case ESfx::DrillTick:
				EnsureLength(Mix, 0.1f); AddNoise(Mix, 0.f, 0.08f, 0.3f, 0.4f, 44u); AddTone(Mix, 0.f, 0.08f, 110.f, 95.f, 0.22f, 0.5f);
				break;
			case ESfx::BeamTick:
				EnsureLength(Mix, 0.11f); AddTone(Mix, 0.f, 0.09f, 880.f, 700.f, 0.16f, 0.35f); AddTone(Mix, 0.f, 0.09f, 1320.f, 1050.f, 0.08f);
				break;
			case ESfx::Launch:
				EnsureLength(Mix, 0.26f); AddTone(Mix, 0.f, 0.22f, 280.f, 920.f, 0.2f, 0.3f); AddNoise(Mix, 0.f, 0.22f, 0.2f, 0.3f, 55u);
				break;
			case ESfx::Loot:
				EnsureLength(Mix, 0.18f); AddTone(Mix, 0.f, 0.08f, 780.f, 980.f, 0.16f, 0.2f); AddTone(Mix, 0.06f, 0.1f, 1150.f, 1250.f, 0.14f, 0.2f);
				break;
			case ESfx::Jump:
				EnsureLength(Mix, 0.14f); AddTone(Mix, 0.f, 0.12f, 290.f, 520.f, 0.2f, 0.2f);
				break;
			case ESfx::Land:
				EnsureLength(Mix, 0.2f); AddTone(Mix, 0.f, 0.17f, 100.f, 52.f, 0.34f, 0.25f); AddNoise(Mix, 0.f, 0.1f, 0.24f, 0.3f, 66u);
				break;
			case ESfx::Step:
				EnsureLength(Mix, 0.07f); AddNoise(Mix, 0.f, 0.05f, 0.2f, 0.3f, 77u); AddTone(Mix, 0.f, 0.05f, 120.f, 80.f, 0.12f);
				break;
			case ESfx::Gun:
				EnsureLength(Mix, 0.22f); AddTone(Mix, 0.f, 0.17f, 230.f, 75.f, 0.36f, 0.4f); AddNoise(Mix, 0.f, 0.13f, 0.35f, 0.35f, 88u);
				break;
			case ESfx::GunBeam:
				EnsureLength(Mix, 0.22f); AddTone(Mix, 0.f, 0.2f, 1500.f, 320.f, 0.22f, 0.35f); AddTone(Mix, 0.f, 0.2f, 2200.f, 520.f, 0.08f);
				break;
			case ESfx::Explosion:
				EnsureLength(Mix, 0.5f); AddNoise(Mix, 0.f, 0.45f, 0.6f, 0.25f, 99u); AddTone(Mix, 0.f, 0.4f, 85.f, 38.f, 0.42f, 0.3f);
				break;
			case ESfx::Alarm:
				EnsureLength(Mix, 0.42f); AddTone(Mix, 0.f, 0.16f, 700.f, 700.f, 0.22f, 0.5f); AddTone(Mix, 0.18f, 0.16f, 470.f, 470.f, 0.22f, 0.5f);
				break;
			case ESfx::Respawn:
				EnsureLength(Mix, 0.5f); AddTone(Mix, 0.f, 0.45f, 190.f, 620.f, 0.2f, 0.25f); AddTone(Mix, 0.15f, 0.33f, 280.f, 820.f, 0.12f);
				break;
			case ESfx::Win:
				EnsureLength(Mix, 0.72f);
				AddTone(Mix, 0.f, 0.16f, 523.f, 523.f, 0.2f, 0.25f); AddTone(Mix, 0.13f, 0.16f, 659.f, 659.f, 0.2f, 0.25f);
				AddTone(Mix, 0.26f, 0.16f, 784.f, 784.f, 0.2f, 0.25f); AddTone(Mix, 0.39f, 0.3f, 1047.f, 1047.f, 0.22f, 0.25f);
				break;
			case ESfx::Wormhole:
				EnsureLength(Mix, 1.05f); AddTone(Mix, 0.f, 0.95f, 75.f, 640.f, 0.24f, 0.35f); AddTone(Mix, 0.f, 0.95f, 320.f, 70.f, 0.16f, 0.2f); AddNoise(Mix, 0.f, 0.9f, 0.16f, 0.4f, 111u);
				break;
			default:
				EnsureLength(Mix, 0.05f); AddTone(Mix, 0.f, 0.04f, 500.f, 500.f, 0.15f);
				break;
			}
		}
	}

	void PlaySfx(UObject* WorldContext, TArray<TObjectPtr<USoundWaveProcedural>>& Pool, ESfx Sound, float Volume, float Pitch)
	{
		if (!WorldContext || Volume <= 0.002f)
		{
			return;
		}
		TArray<float> Mix;
		BuildSfx(Sound, Mix);
		if (Mix.Num() <= 0)
		{
			return;
		}
		TArray<uint8> Pcm;
		Pcm.SetNumZeroed(Mix.Num() * 2);
		for (int32 I = 0; I < Mix.Num(); ++I)
		{
			const float V = FMath::Clamp(Mix[I] * 0.9f, -1.f, 1.f);
			const int16 S = int16(FMath::RoundToInt(V * 32760.f));
			const uint16 U = uint16(S);
			Pcm[I * 2] = uint8(U & 0xFF);
			Pcm[I * 2 + 1] = uint8((U >> 8) & 0xFF);
		}

		USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(WorldContext);
		if (!Wave)
		{
			return;
		}
		Wave->SetSampleRate(SampleRate);
		Wave->NumChannels = 1;
		Wave->Duration = float(Mix.Num()) / float(SampleRate) + 0.06f;
		Wave->bLooping = false;
		Wave->QueueAudio(Pcm.GetData(), Pcm.Num());

		Pool.Add(Wave);
		while (Pool.Num() > 40)
		{
			Pool.RemoveAt(0);
		}
		UGameplayStatics::PlaySound2D(WorldContext, Wave, FMath::Clamp(Volume, 0.f, 1.f), FMath::Clamp(Pitch, 0.5f, 2.f));
	}
}
