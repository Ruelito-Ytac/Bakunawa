#include "Guide.h"

namespace Guide
{
	EGuide Pick(const FGuideIn& In)
	{
		if (In.bCall)
		{
			return EGuide::Call;
		}
		if (!In.bBite)
		{
			return EGuide::None;
		}
		if (In.bInjured && In.InjuredDist <= Tune::GUIDE_HEAL_R)
		{
			return EGuide::Heal;
		}
		if (In.bFrozenTorch && In.TorchDist <= Tune::GUIDE_TORCH_R)
		{
			return EGuide::Torch;
		}
		// waking stops when the target is reached, or when half the moon is gone (the bell then, whatever is awake)
		const bool bBellFirst = In.bBellFirst || In.Eaten >= Tune::GUIDE_BELL_EATEN;
		if (In.bWakeDoor && In.Awake < FMath::Min(In.Target, In.Houses) && !bBellFirst)
		{
			return EGuide::Wake;
		}
		return In.bAtBell ? EGuide::RingBell : EGuide::GoBell;
	}

	FGuideOut Describe(EGuide G, const FGuideIn& In)
	{
		FGuideOut O;
		O.Kind = G;
		switch (G)
		{
		case EGuide::Heal:
			O.Objective = TEXT("Tulungan ang sugatan · Help the injured");
			O.bMarker = true;
			O.MarkerG = In.InjuredG;
			O.MarkerLabel = In.InjuredName;
			O.bReach = In.InjuredDist <= Tune::HEAL_R;
			break;
		case EGuide::Torch:
			O.Objective = TEXT("Sindihan muli ang sulo · Relight the torch");
			O.bMarker = true;
			O.MarkerG = In.TorchG;
			O.MarkerLabel = TEXT("Sulo");
			O.bReach = In.TorchDist <= Tune::TORCH_USE_R;
			break;
		case EGuide::Wake:
			O.Objective = FString::Printf(TEXT("Gisingin ang mga bahay · Wake the houses (%d/%d)"), In.Awake, FMath::Min(In.Target, In.Houses));
			O.bMarker = true;
			O.MarkerG = In.WakeDoorG;
			O.MarkerLabel = TEXT("Bahay");
			O.bReach = FlatDist(In.PlayerG, In.WakeDoorG) < Tune::WAKE_R;
			break;
		case EGuide::GoBell:
			O.Objective = TEXT("Pumunta sa kampana · Go to the bell");
			O.bMarker = true;
			O.MarkerG = Tune::BELL_POS;
			O.MarkerLabel = TEXT("Kampana");
			break;
		case EGuide::RingBell:
			O.Objective = TEXT("Patunugin ang kampana · Ring the bell");
			O.bMarker = true;
			O.MarkerG = Tune::BELL_POS;
			O.MarkerLabel = TEXT("Kampana");
			O.bReach = true;
			break;
		default:
			break;
		}
		if (!Valid(G, In))
		{
			O.bMarker = false;   // never a marker at a gone target's zero position
			O.bReach = false;
		}
		return O;
	}

	bool Valid(EGuide G, const FGuideIn& In)
	{
		switch (G)
		{
		case EGuide::Heal: return In.bInjured;
		case EGuide::Torch: return In.bFrozenTorch;
		case EGuide::Wake: return In.bWakeDoor;
		default: return true;
		}
	}

	EGuide Hold(FHold& H, EGuide Want, const FGuideIn& In, double Now)
	{
		if (Want != H.Shown && !Valid(H.Shown, In))
		{
			H.Shown = Want;
			H.Since = Now;
			return Want;
		}
		return Hold(H, Want, Now);
	}

	EGuide Hold(FHold& H, EGuide Want, double Now)
	{
		if (Want == H.Shown)
		{
			return H.Shown;
		}
		const bool bAtOnce = Want == EGuide::Call || Want == EGuide::None || H.Shown == EGuide::Call || H.Shown == EGuide::None;
		if (bAtOnce || Now - H.Since >= Tune::GUIDE_HOLD - 1e-9)
		{
			H.Shown = Want;
			H.Since = Now;
		}
		return H.Shown;
	}

	EBellTip BellTip(EGuide Shown, const FGuideIn& In)
	{
		if (Shown != EGuide::GoBell)
		{
			return EBellTip::None;
		}
		if (In.Awake >= FMath::Min(In.Target, In.Houses))
		{
			return EBellTip::Awake;
		}
		// the same moon rule as Pick: half the moon gone sends you to the bell, houses or not
		return In.bBellFirst || In.Eaten >= Tune::GUIDE_BELL_EATEN ? EBellTip::Moon : EBellTip::None;
	}
}
