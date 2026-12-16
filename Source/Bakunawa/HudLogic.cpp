#include "HudLogic.h"

namespace HudLogic
{
	namespace
	{
		/** Takes a trailing "(n/m)" off S into Count ("n/m"). A bracket that is not two numbers (a key hint like
		 *  "(J / click)") stays. */
		bool TakeFraction(FString& S, FString& Count)
		{
			S.TrimEndInline();
			int32 Open = INDEX_NONE;
			if (!S.EndsWith(TEXT(")")) || !S.FindLastChar(TEXT('('), Open))
			{
				return false;
			}
			FString A, B;
			if (!S.Mid(Open + 1, S.Len() - Open - 2).Split(TEXT("/"), &A, &B))
			{
				return false;
			}
			A.TrimStartAndEndInline();
			B.TrimStartAndEndInline();
			if (A.IsEmpty() || B.IsEmpty() || !A.IsNumeric() || !B.IsNumeric())
			{
				return false;
			}
			Count = A + TEXT("/") + B;
			S = S.Left(Open).TrimEnd();
			return true;
		}

		/** Cuts S at its last ": ", returning what came after ("" when there is none). */
		FString TakeAfterColon(FString& S)
		{
			const int32 C = S.Find(TEXT(": "), ESearchCase::CaseSensitive, ESearchDir::FromEnd);
			if (C == INDEX_NONE)
			{
				return FString();
			}
			const FString After = S.Mid(C + 2).TrimStartAndEnd();
			if (After.IsEmpty() || !FChar::IsDigit(After[0]))
			{
				return FString();   // a count starts with its number ("4 good hits"); a reason stays in the line
			}
			S = S.Left(C).TrimEnd();
			return After;
		}
	}

	FObjective SplitObjective(const FString& Obj)
	{
		FObjective O;
		if (!Obj.Split(TEXT(" · "), &O.Tagalog, &O.English))
		{
			O.English = Obj;
		}
		O.Tagalog.TrimStartAndEndInline();
		O.English.TrimStartAndEndInline();
		FString TlCount;
		const bool bEnFraction = TakeFraction(O.English, O.Count);
		const bool bTlFraction = TakeFraction(O.Tagalog, TlCount);
		if (!bEnFraction && bTlFraction)
		{
			O.Count = TlCount;
		}
		if (!bEnFraction && !bTlFraction)
		{
			O.Count = TakeAfterColon(O.English);
			if (!O.Count.IsEmpty())
			{
				TakeAfterColon(O.Tagalog);
			}
		}
		return O;
	}

	FString StepTitle(EStep Step)
	{
		switch (Step)
		{
		case EStep::FindLola: return TEXT("SI LOLA");
		case EStep::PullBangka: return TEXT("ANG BANGKA");
		case EStep::Legend: return TEXT("ANG ALAMAT");
		case EStep::TakePot: return TEXT("ANG PALAYOK");
		case EStep::DrumAlong: return TEXT("ANG TAMBOL");
		case EStep::Bell: return TEXT("ANG KAMPANA");
		case EStep::Wake: return TEXT("ANG MGA BAHAY");
		case EStep::Torch: return TEXT("ANG SULO");
		case EStep::PullCaloy: return TEXT("SI CALOY");
		case EStep::Shadow: return TEXT("ANG ANINO");
		case EStep::Lamps: return TEXT("ANG MGA ILAW");
		default: return FString();   // the day cards and the end
		}
	}

	FString TrackerTitle(EPlayMode Mode, bool bStoryDay, EStep Step)
	{
		switch (Mode)
		{
		case EPlayMode::Day:
		{
			const FString T = bStoryDay ? StepTitle(Step) : FString();
			return T.IsEmpty() ? FString(TEXT("KABANATA 0")) : FString(TEXT("KABANATA 0 · ")) + T;
		}
		case EPlayMode::Night: return TEXT("ANG GABI NG EKLIPSE");
		case EPlayMode::Match: return TEXT("BANTAY BUWAN");
		default: return FString();
		}
	}

	FVector2D EdgeDir(const FVector& LocalCam)
	{
		FVector2D D(LocalCam.Y, -LocalCam.Z);
		if (LocalCam.X < 0.0)
		{
			// behind you: always a turn to one side (right when dead behind), tilted at most a quarter up or down
			const double Side = LocalCam.Y < 0.0 ? -1.0 : 1.0;
			const double Tilt = -LocalCam.Z / FMath::Max(FMath::Abs(LocalCam.Y) + FMath::Abs(LocalCam.Z), 1e-3);
			return FVector2D(Side, 0.25 * Tilt).GetSafeNormal();
		}
		if (D.Size() < 1e-3)
		{
			return FVector2D(0.0, 1.0);
		}
		return D.GetSafeNormal();
	}

	FVector2D EdgePoint(FVector2D Dir, float W, float H, float Inset, float TopInset, float BottomInset)
	{
		if (Dir.Size() < 1e-6)
		{
			Dir = FVector2D(0.0, 1.0);
		}
		Dir.Normalize();
		// from the screen centre to the frame [Inset, W - Inset] x [TopInset, H - BottomInset]
		const FVector2D Mid(W * 0.5f, H * 0.5f);
		const double ToX = W * 0.5 - Inset;
		const double ToY = Dir.Y >= 0.0 ? H * 0.5 - BottomInset : H * 0.5 - TopInset;
		const double T = FMath::Min(ToX / FMath::Max(FMath::Abs(Dir.X), 1e-6), FMath::Max(ToY, 0.0) / FMath::Max(FMath::Abs(Dir.Y), 1e-6));
		return Mid + Dir * T;
	}

	float BossFill(float Eaten) { return FMath::Clamp(1.0f - Eaten, 0.0f, 1.0f); }

	FTopLayout TopLayout(float W)
	{
		FTopLayout L;
		L.Tracker = FBox2D(FVector2D(32.0, 26.0), FVector2D(392.0, 150.0));
		L.Gising = FBox2D(FVector2D(32.0, 156.0), FVector2D(392.0, 186.0));
		L.Menu = FBox2D(FVector2D(W - 16.0 - 230.0, 16.0), FVector2D(W - 16.0, 62.0));
		// the boss bar: centred, at most 525 wide, keeping a 24 gap to the tracker and the menu hint
		constexpr double Gap = 24.0;
		const double Half = FMath::Min(262.5, FMath::Min(W * 0.5 - (L.Tracker.Max.X + Gap), (L.Menu.Min.X - Gap) - W * 0.5));
		L.Boss = FBox2D(FVector2D(W * 0.5 - Half, 14.0), FVector2D(W * 0.5 + Half, 104.0));
		return L;
	}

	FString JudgeWord(const FString& Judged)
	{
		// the game sends "<WORD>  <+n> ms": keep what comes before the two spaces
		const int32 At = Judged.Find(TEXT("  "));
		return At != INDEX_NONE && Judged.EndsWith(TEXT(" ms")) ? Judged.Left(At) : Judged;
	}

	FString LeadKeys(const FString& Prompt, TArray<FString>& OutKeys)
	{
		OutKeys.Reset();
		static const TCHAR* Named[] = { TEXT("CLICK"), TEXT("SPACE"), TEXT("LMB"), TEXT("RMB"), TEXT("ESC"), TEXT("ENTER"), TEXT("TAB") };
		TArray<FString> Keys;
		int32 I = 0;
		const int32 N = Prompt.Len();
		while (I < N)
		{
			int32 J = I;
			while (J < N && (FChar::IsUpper(Prompt[J]) || FChar::IsDigit(Prompt[J])))
			{
				++J;
			}
			const FString Tok = Prompt.Mid(I, J - I);
			bool bKey = !Tok.IsEmpty() && Tok.Len() <= 2;
			for (const TCHAR* K : Named)
			{
				bKey |= Tok == K;
			}
			if (!bKey || (J < N && FChar::IsAlpha(Prompt[J])))   // a key ends its word ("In", "THE" are words)
			{
				break;
			}
			Keys.Add(Tok);
			I = J;
			if (Prompt.Mid(I, 3) != TEXT(" / "))
			{
				break;
			}
			I += 3;
		}
		if (Keys.Num() == 0)
		{
			return Prompt;
		}
		FString Rest = Prompt.Mid(I).TrimStart();
		if (Rest.StartsWith(TEXT(":")))
		{
			Rest = Rest.Mid(1).TrimStart();
		}
		OutKeys = MoveTemp(Keys);
		return Rest;
	}

	float BannerY(float BandLeft, const FBox2D& Tracker, float BossBottom)
	{
		const float Under = BossBottom + 18.0f;
		// the toast sits under the tracker (12 below, ~32 tall): clear both
		return Tracker.bIsValid && BandLeft < float(Tracker.Max.X) + 16.0f ? FMath::Max(Under, float(Tracker.Max.Y) + 60.0f) : Under;
	}

	float BossHp(float CallMeter)
	{
		return FMath::Clamp(1.0f - CallMeter, 0.0f, 1.0f);
	}

	void FHpTrail::Step(float Hp, float Dt)
	{
		if (Hp >= Shown)
		{
			Shown = Hp;   // a heal (or nothing lost): no trail
			Hold = 0.0f;
		}
		else
		{
			if (Hp < LastHp - 1e-6f)
			{
				Hold = 0.45f;   // a new hit: the trail waits where the HP was
			}
			else
			{
				Hold -= Dt;
			}
			if (Hold <= 0.0f)
			{
				Shown = FMath::Max(Hp, Shown - Dt * FMath::Max(0.35f, (Shown - Hp) * 4.0f));
			}
		}
		LastHp = Hp;
	}

	float MoonShadowHalf(float X, float R, float Eaten)
	{
		// the shadow's centre slides from 2R right of the moon's (just touching) to the moon's own centre
		const float D = 2.0f * R * (1.0f - FMath::Clamp(Eaten, 0.0f, 1.0f));
		const float Half = FMath::Sqrt(FMath::Max(0.0f, R * R - X * X));
		const float Dx = X - D;
		if (FMath::Abs(Dx) >= R)
		{
			return 0.0f;
		}
		return FMath::Min(Half, FMath::Sqrt(R * R - Dx * Dx));
	}

	TArray<FString> KeyRow(const TArray<FString>& Keys)
	{
		TArray<FString> Row;
		for (const FString& K : Keys)
		{
			if (Row.Num() > 0)
			{
				Row.Add(KEY_OR);
			}
			Row.Add(K);
		}
		return Row;
	}

	bool TagBlocked(FVector2D P, bool bAlert, const FBox2D& Tracker, float W)
	{
		const FTopLayout L = TopLayout(W);
		if (L.Menu.ExpandBy(12.0).IsInside(P))
		{
			return true;
		}
		if (bAlert)
		{
			return false;
		}
		return L.Boss.ExpandBy(12.0).IsInside(P) || (Tracker.bIsValid && Tracker.ExpandBy(12.0).IsInside(P));
	}

	FString DayCount(EStep Step, const FStoryIn& In)
	{
		int32 Have = 0, Need = 0;
		switch (Step)
		{
		case EStep::PullBangka: Have = In.Pulls; Need = Story::PULLS_NEEDED; break;
		case EStep::DrumAlong: Have = In.GoodHits; Need = Story::HITS_NEEDED; break;
		case EStep::Bell: Have = In.BellHits; Need = Story::BELL_HITS_NEEDED; break;
		case EStep::Lamps: Have = In.Lamps; Need = Story::LAMPS_NEEDED; break;
		default: return FString();
		}
		return FString::Printf(TEXT("(%d/%d)"), FMath::Clamp(Have, 0, Need), Need);
	}

	FString WithCount(const FString& Objective, const FString& Count)
	{
		return Count.IsEmpty() ? Objective : Objective + TEXT(" ") + Count;
	}

	FBadgeLook SideBadge(bool bMainOn, float DistToMainM)
	{
		FBadgeLook L;
		if (bMainOn && DistToMainM > 5.0f)   // a house's Zz sits a few metres from its door, where the marker stands
		{
			L.Scale = 0.75f;
			L.Alpha = 0.5f;
		}
		return L;
	}

	bool BeamSpan(float IconBottomY, float FootY, float Floor, float& OutTop, float& OutBottom)
	{
		OutTop = IconBottomY;
		OutBottom = FMath::Min(FootY, Floor);
		return OutBottom - OutTop >= 24.0f;
	}

	FBox2D CornerRibbon(const FBox2D& Box, const FBox2D& Text)
	{
		const float H = 28.0f, W = 116.0f;
		const float Top = float(Box.Min.Y) - H * 0.5f;
		return FBox2D(FVector2D(Text.Min.X - 6.0f, Top), FVector2D(Text.Min.X - 6.0f + W, Top + H));
	}
}
