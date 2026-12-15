#include "Waves.h"

namespace Waves
{
	TArray<FWave> FromBeat(TArrayView<const FHitIn> Hits, int32 Banging, const FVector& CrowdFrom, double Now)
	{
		TArray<FWave> Out;
		const double Land = Now + Tune::WAVE_FLIGHT;
		for (const FHitIn& H : Hits)
		{
			FWave W;
			W.Kind = H.bBell ? EKind::Bell : EKind::Pot;
			W.Source = H.bPlayer ? ESource::Player : ESource::Friend;
			W.From = H.From;
			W.Noise = H.Noise;
			W.Push = H.Noise * float(Tune::K_PUSH);
			W.Call = H.Noise * float(Tune::KID_CALL_SHARE) * float(Tune::K_CALL);
			W.Flinch = H.Noise * float(Tune::K_PUSH) * 20.0f;
			W.LandT = Land;
			Out.Add(W);
		}
		bool bLed = false;
		for (const FHitIn& H : Hits)
		{
			bLed |= H.bBell && H.bPlayer;
		}
		if (Banging > 0)
		{
			FWave W;
			W.Kind = EKind::Village;
			W.Source = ESource::Villagers;
			W.From = CrowdFrom;
			W.bLed = bLed;
			W.Noise = Banging * Tune::VILLAGER_NOISE * (bLed ? Tune::BELL_LEAD : 1.0f);
			W.Push = W.Noise * float(Tune::K_PUSH);
			W.Call = W.Noise * float(Tune::K_CALL);
			W.Flinch = W.Noise * float(Tune::K_PUSH) * 20.0f;
			W.LandT = Land;
			Out.Add(W);
		}
		return Out;
	}

	float LandPush(const FWave& W, bool bBite)
	{
		return bBite ? W.Push : 0.0f;
	}

	FVector ArcPoint(const FVector& From, const FVector& To, float U)
	{
		const double Lift = FMath::Min(0.08 * FlatDist(From, To), 4.0);   // a low skim over the sea, kept in view
		const double Peak = FMath::Max(From.Y, To.Y) + Lift;
		// quadratic Bezier through From and To whose middle point (U = 0.5) is at Peak
		FVector Ctrl = (From + To) * 0.5;
		Ctrl.Y = 2.0 * Peak - 0.5 * (From.Y + To.Y);
		const double T = FMath::Clamp(U, 0.0f, 1.0f);
		return From * ((1 - T) * (1 - T)) + Ctrl * (2 * (1 - T) * T) + To * (T * T);
	}

	bool ChorusBeat(int32 Beat)
	{
		return Beat % 4 == 0;
	}

	float ChorusScale(int32 Banging)
	{
		return FMath::Min(0.8f + 0.05f * FMath::Max(Banging, 0), 2.0f);
	}

	void FShare::Add(const FWave& W)
	{
		switch (W.Source)
		{
		case ESource::Player: Player += W.Noise; break;
		case ESource::Friend: Friends += W.Noise; break;
		case ESource::Villagers: Villagers += W.Noise; break;
		}
		if (W.Kind == EKind::Bell)
		{
			Bell += W.Noise;
			PlayerBell += W.Source == ESource::Player ? W.Noise : 0.0f;
		}
		Total += W.Noise;
	}
}
