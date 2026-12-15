#include "PlayMode.h"

namespace PlayMode
{
	EPlayMode Resolve(const FString& Sim, const FString& UrlMode)
	{
		if (Sim == TEXT("good") || Sim == TEXT("ok") || Sim == TEXT("none") || Sim == TEXT("bellonly") || Sim == TEXT("wakeall"))
		{
			return EPlayMode::Match;
		}
		if (Sim == TEXT("story"))
		{
			return UrlMode == TEXT("night") ? EPlayMode::Night : EPlayMode::Day;
		}
		// -sim=menu starts at the menu (Sim alone) and follows a pick (the reload's ?mode=), like a player
		if (UrlMode == TEXT("day"))
		{
			return EPlayMode::Day;
		}
		if (UrlMode == TEXT("night"))
		{
			return EPlayMode::Night;
		}
		if (UrlMode == TEXT("match"))
		{
			return EPlayMode::Match;
		}
		return EPlayMode::Menu;
	}

	const TCHAR* Option(EPlayMode M)
	{
		switch (M)
		{
		case EPlayMode::Day: return TEXT("mode=day");
		case EPlayMode::Night: return TEXT("mode=night");
		case EPlayMode::Match: return TEXT("mode=match");
		default: return TEXT("mode=menu");
		}
	}
}
