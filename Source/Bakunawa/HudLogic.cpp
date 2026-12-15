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
			D.Y = FMath::Abs(D.Y) * 0.2;   // behind you: point sideways, not up or down
		}
		if (D.Size() < 1e-3)
		{
			return FVector2D(0.0, 1.0);
		}
		return D.GetSafeNormal();
	}

	FVector2D EdgePoint(FVector2D Dir, float W, float H, float Inset)
	{
		if (Dir.Size() < 1e-6)
		{
			Dir = FVector2D(0.0, 1.0);
		}
		Dir.Normalize();
		const FVector2D Mid(W * 0.5f, H * 0.5f);
		const double T = FMath::Min((W * 0.5 - Inset) / FMath::Max(FMath::Abs(Dir.X), 1e-6), (H * 0.5 - Inset) / FMath::Max(FMath::Abs(Dir.Y), 1e-6));
		return Mid + Dir * T;
	}

	float BossFill(float Eaten) { return FMath::Clamp(1.0f - Eaten, 0.0f, 1.0f); }
}
