// Every Fab pack asset the game loads by path, listed once. Tools/fab_assets.py reads the "/Game/..." strings in
// this file to make /Game/Bakunawa/PAL_Fab (a PrimaryAssetLabel that makes the cooker ship exactly these assets and
// their dependencies) and to set the material usage flags they need. Packs and licences: docs/third-party-assets.md.
#pragma once

#include "CoreMinimal.h"
#include "UObject/UObjectGlobals.h"

namespace Look
{
	// Lowpoly Handpainted Environment (Yevheniia Yaremko): rocks along the shore
	inline constexpr const TCHAR* Rock1 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Rock_1.Rock_1");
	inline constexpr const TCHAR* Rock2 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Rock_2.Rock_2");
	inline constexpr const TCHAR* Rock3 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Rock_3.Rock_3");
	inline constexpr const TCHAR* Rock4 = TEXT("/Game/HandPaintedEnvironment/Assets/Models/Rock_4.Rock_4");

	inline constexpr const TCHAR* All[] = { Rock1, Rock2, Rock3, Rock4 };

	/** Loads once and keeps it for the whole run; logs a missing asset once and returns null. */
	template <class T>
	T* Get(const TCHAR* Path)
	{
		static TMap<FString, TObjectPtr<UObject>> Cache;
		if (const TObjectPtr<UObject>* Hit = Cache.Find(Path))
		{
			return Cast<T>(Hit->Get());
		}
		UObject* O = LoadObject<T>(nullptr, Path);
		if (O)
		{
			O->AddToRoot();
		}
		else
		{
			UE_LOG(LogTemp, Error, TEXT("Look: missing %s"), Path);
		}
		Cache.Add(Path, O);
		return Cast<T>(O);
	}
}
