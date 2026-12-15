#include "BakunawaToolLib.h"

#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Fonts/CompositeFont.h"

bool UBakunawaToolLib::SetFontFace(UFont* Font, UFontFace* Face)
{
	if (!Font || !Face)
	{
		return false;
	}
	Font->FontCacheType = EFontCacheType::Runtime;
	FTypeface& Typeface = Font->GetMutableInternalCompositeFont().DefaultTypeface;
	Typeface.Fonts.Reset();
	FTypefaceEntry& Entry = Typeface.Fonts.AddDefaulted_GetRef();
	Entry.Name = TEXT("Regular");
	Entry.Font = FFontData(Face);
	Font->MarkPackageDirty();
	return true;
}
