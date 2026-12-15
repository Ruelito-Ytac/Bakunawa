// Small editor-script helpers (Tools/make_assets.py calls them through unreal.BakunawaToolLib): things Unreal Python
// cannot set itself because the engine keeps those fields out of the editor's reach.
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "BakunawaToolLib.generated.h"

class UFont;
class UFontFace;

UCLASS()
class UBakunawaToolLib : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/** Makes Font a runtime font whose only typeface is Face (the font step: F_Title, F_Body, F_Italic). Python
	 *  cannot reach UFont's composite font entries (plain UPROPERTY()s). Marks the font's package dirty. */
	UFUNCTION(BlueprintCallable, Category = "Bakunawa|Tools")
	static bool SetFontFace(UFont* Font, UFontFace* Face);
};
