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
		// quadratic Bezier through From and To whose middle point (U = 0.5) sits Lift over the chord's middle
		FVector Ctrl = (From + To) * 0.5;
		Ctrl.Y += 2.0 * Lift;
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
	namespace
	{
		/** The lead front's sphere radius (m), U of the way out. */
		float Lead(float U, float Scale)
		{
			return Scale * (1.1f + 1.4f * U);
		}
		// in off the drummer (no glare in front of the camera), and out before the head, breaking up in its noise
		// from three quarters of the way: the hit plays alone there (fronts still flying piled into a ball of rings
		// over it, v4 shots)
		float FlyIn(float U)
		{
			return FMath::SmoothStep(0.0f, 0.03f, U);
		}
		float FlyOut(float U)
		{
			return 1.0f - FMath::SmoothStep(0.78f, 0.95f, U);
		}
		float FlyErode(float U)
		{
			// its edges wearing a little from 30% of the way (v4.4 grill), breaking up near the head
			return 0.25f * FMath::SmoothStep(0.3f, 0.6f, U) + 0.75f * FMath::SmoothStep(0.6f, 0.92f, U);
		}
		/** A steady 0..1 number for spark I (the same burst every time). */
		float Hash(int32 I, float Salt)
		{
			const float X = FMath::Sin(float(I) * 12.9898f + Salt * 78.233f) * 43758.5453f;
			return X - FMath::FloorToFloat(X);
		}
	}

	FFxLook Front(float U, int32 K, float Scale)
	{
		// the fronts fly together on concentric spheres, each SOUND_FRONT_STEP of the lead's radius smaller, and
		// ranked: each much fainter and thinner than the one before (equal rings read as a bullseye, v4 grill)
		static constexpr float RANK_ALPHA[] = { 1.0f, 0.55f, 0.3f };
		static constexpr float RANK_WIDTH[] = { 1.0f, 0.7f, 0.45f };
		const int32 R = FMath::Clamp(K, 0, int32(UE_ARRAY_COUNT(RANK_ALPHA)) - 1);
		FFxLook L;
		L.U = FMath::Clamp(U, 0.0f, 1.0f);
		L.Size = Lead(L.U, Scale) * (1.0f - SOUND_FRONT_STEP * float(K));
		L.Alpha = FlyIn(L.U) * FlyOut(L.U) * RANK_ALPHA[R];
		L.Width = RANK_WIDTH[R];
		L.Erode = FlyErode(L.U);
		return L;
	}

	int32 Fronts(bool bLoud)
	{
		return bLoud ? SOUND_FRONTS : 1;
	}

	FFxLook Source(float U, float Scale)
	{
		// a ring on the ground that spreads off the drum or bell as the wave leaves (your beat sent it), eroding
		FFxLook L;
		const float T = FMath::Clamp(U / SOUND_SOURCE_U, 0.0f, 1.0f);
		L.Size = Scale * (0.3f + 1.5f * (1.0f - FMath::Cube(1.0f - T)));   // a pot's to 1.8 m
		L.Alpha = 0.9f * (1.0f - FMath::SmoothStep(0.35f, 1.0f, T));
		L.Erode = 0.8f * FMath::SmoothStep(0.1f, 1.0f, T);
		L.Width = 1.0f - 0.8f * FMath::SmoothStep(0.0f, 0.6f, T);   // thick, thinning as it spreads
		return L;
	}

	FFxLook Flash(float Age, float Scale)
	{
		// a soft glare, white-hot at once and held 0.04 s, swelling 2.5 times over 0.1 s and gone by 0.15 s (a
		// rayed star read as the objective markers' icon, v4.2 grill); a splat stretched 1.8 to 1 across the flight
		// (FlashWidth: round head-on) with an X glare for its first frames (a disc read as a second moon or an eye,
		// v4.3 grill; a third of the fronts' size, an eye on the head, v4.4)
		FFxLook L;
		L.U = 1.0f;
		L.Size = Scale * 4.0f * (1.0f + 1.5f * FMath::SmoothStep(0.0f, 0.1f, Age));
		L.Alpha = 1.0f - FMath::SmoothStep(0.04f, 0.15f, Age);
		L.Width = 1.0f / 1.8f;
		L.Rays = 1.0f - FMath::SmoothStep(0.0f, 0.1f, Age);
		return L;
	}

	FFxLook Ring(float Age, int32 K, float Scale)
	{
		// out fast and easing to full size in 0.2 s, thick and thinning as it goes, fading and breaking up over its
		// life; the echo starts SOUND_ECHO_SECS later, smaller and at half strength, and ends with it
		FFxLook L;
		L.U = 1.0f;
		const float A = Age - SOUND_ECHO_SECS * float(K);
		if (A < 0.0f)
		{
			return L;
		}
		const float Life = SOUND_IMPACT_SECS - SOUND_ECHO_SECS * float(K);
		const float T = FMath::Clamp(A / Life, 0.0f, 1.0f);
		const float G = 1.0f - FMath::Square(FMath::Square(1.0f - FMath::Clamp(A / 0.25f, 0.0f, 1.0f)));
		// a pot's 3.9 m to 13.4 m, clear of the flash's glow from the start and twice it by 0.05 s (inside it, it
		// never showed, v4.2 grill; hugging it, it made an eye's iris, v4.4, then a framed medallion, v4.5)
		L.Size = Scale * (K > 0 ? 0.75f : 1.0f) * (3.9f + 9.5f * G);
		L.Alpha = (K > 0 ? 0.5f : 1.0f) * (1.0f - FMath::SmoothStep(0.3f, 1.0f, T));
		L.Erode = 0.9f * FMath::SmoothStep(0.4f, 1.0f, T);
		// a thick burst for its first frames, then 1 to 0.45 (as hair only a faint arc of it showed on the pale sky,
		// v4.3 grill)
		L.Width = 1.0f - 0.55f * G + 0.4f * (1.0f - FMath::SmoothStep(0.02f, 0.05f, A));
		return L;
	}

	FFxLook Spark(float Age, int32 I, float Scale)
	{
		// evenly round with some jitter, streaking out of the hit itself: thrown at 15-27 m/s (a pot's) and dragged
		// to a stop 1.5-3 m out (5 m out they read as shooting stars, v4 grill), each streak as long as it flies in
		// 0.05 s, so long at first and shortening, its tail at the centre to start with (dashes out there with no
		// link to the centre read as confetti, v4.2 grill); faster ones longer (equal ones read as a daisy)
		FFxLook L;
		L.U = 1.0f;
		const float T = FMath::Clamp(Age / SOUND_IMPACT_SECS, 0.0f, 1.0f);
		L.Spin = 2.0f * PI * (float(I) + 0.55f * (Hash(I, 1.0f) - 0.5f)) / float(SOUND_SPARKS);
		// thrown one after another over 50 ms (all at once, 12 rays out of one point drew a sun icon, v4.3 shots)
		const float A = Age - SparkBirth(I);
		if (A < 0.0f)
		{
			return L;
		}
		const float H = FMath::Frac(float(I) * 0.618034f);   // spread evenly over the sparks, not clumped
		const float Speed0 = 15.0f + 12.0f * H, Drag = 8.0f;
		const float Fly = Speed0 / Drag * (1.0f - FMath::Exp(-Drag * A));
		const float Len = FMath::Max(Speed0 * FMath::Exp(-Drag * A) * 0.05f * (0.75f + 0.5f * H), 0.04f);
		L.Size = Scale * Len;
		L.Back = Scale * (Fly + 0.5f * Len);   // the sprite's middle: its tail where it has got to
		L.Alpha = 1.0f - FMath::SmoothStep(0.45f, 1.0f, T);
		return L;
	}

	float SparkBirth(int32 I)
	{
		// over the first 50 ms, spread evenly (another sequence than their speeds', so fast and slow both come early)
		return 0.05f * FMath::Frac(float(I) * 0.7548777f);
	}

	float HeadOnInner(float CosAxis)
	{
		return 1.0f - FMath::SmoothStep(FMath::Cos(FMath::DegreesToRadians(35.0f)), FMath::Cos(FMath::DegreesToRadians(25.0f)), CosAxis);
	}

	float FlashWidth(float Share)
	{
		return FMath::Lerp(1.0f, Flash(0.0f, 1.0f).Width, FMath::SmoothStep(0.3f, 0.5f, Share));
	}

	float FrontFloor(float U, bool bLoud)
	{
		return (bLoud ? SOUND_ARC_MIN_SCREEN : 0.5f * SOUND_ARC_MIN_SCREEN) * (1.0f - FMath::SmoothStep(0.3f, 0.5f, U));
	}

	float PathAt(float U)
	{
		return FMath::Pow(FMath::Clamp(U, 0.0f, 1.0f), 1.6f);
	}

	float TopFade(float YNdc)
	{
		return 1.0f - FMath::SmoothStep(0.7f, 0.8f, YNdc);
	}

	float ScreenShrink(float Size, float MaxSpan, float Dist, float TanHalfFov)
	{
		if (Dist <= 0.0f || Size <= 0.0f)
		{
			return 1.0f;
		}
		return FMath::Min(1.0f, MaxSpan * 2.0f * Dist * TanHalfFov / Size);
	}

	float ScreenGrow(float Size, float Scale, float MinSpan, float Dist, float TanHalfFov)
	{
		if (Dist <= 0.0f || Size <= 0.0f)
		{
			return 1.0f;
		}
		const float Want = MinSpan * FMath::Sqrt(FMath::Max(Scale, 0.0f)) * 2.0f * Dist * TanHalfFov;
		return FMath::Max(1.0f, Want / Size);
	}
}
