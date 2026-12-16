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
	FRingLook Ring(float U, int32 K, float Scale)
	{
		FRingLook L;
		L.U = U - SOUND_RING_GAP * float(K);
		if (L.U <= 0.0f)
		{
			L.U = 0.0f;
			return L;   // not out yet
		}
		// it fades in off the drummer (no glare in front of the camera), dims a little as it reaches the head, and each
		// ring behind is fainter: a ")))" train that grows on the way
		const float In = FMath::SmoothStep(0.0f, 0.18f, L.U);
		const float Out = 1.0f - 0.35f * FMath::SmoothStep(0.85f, 1.0f, L.U);
		L.Alpha = In * Out * (1.0f - 0.3f * float(K));
		L.Radius = Scale * (0.4f + 1.4f * L.U);
		L.Width = Scale * (0.08f + 0.08f * L.U);
		return L;
	}

	FRingLook Core(float U, float Scale)
	{
		FRingLook L;
		L.U = U;
		L.Alpha = FMath::SmoothStep(0.0f, 0.12f, U);
		L.Radius = Scale * 0.3f * (1.0f + 0.5f * U);
		L.Width = 0.0f;
		return L;
	}

	FRingLook Impact(float Age, float Scale)
	{
		FRingLook L;
		const float T = FMath::Clamp(Age / SOUND_IMPACT_SECS, 0.0f, 1.0f);
		L.U = 1.0f;
		L.Radius = Scale * (2.5f + 6.0f * T);
		L.Width = Scale * 0.35f * (1.0f - 0.5f * T);
		L.Alpha = FMath::Square(1.0f - T);
		return L;
	}
}
