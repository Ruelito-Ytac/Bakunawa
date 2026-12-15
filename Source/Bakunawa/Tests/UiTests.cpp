// The UI pass (plan docs/superpowers/plans/2026-12-15-ui-pass.md): fonts, the art kit, 9-slice panels, HUD logic,
// lane styles, settings, pause and menus, controller glyphs.
#include "Misc/AutomationTest.h"
#include "Engine/Font.h"
#include "Fonts/CompositeFont.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags UiFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiFontsTest, "Bakunawa.UI.Fonts", UiFlags)
bool FBakunawaUiFontsTest::RunTest(const FString&)
{
	// the HUD's three faces: Cinzel titles, Nunito body, Nunito Italic second lines (SIL OFL, Fonts/)
	for (const TCHAR* Path : { TEXT("/Game/Bakunawa/UI/Fonts/F_Title.F_Title"), TEXT("/Game/Bakunawa/UI/Fonts/F_Body.F_Body"),
		TEXT("/Game/Bakunawa/UI/Fonts/F_Italic.F_Italic") })
	{
		const UFont* F = LoadObject<UFont>(nullptr, Path);
		if (!TestNotNull(FString(Path) + TEXT(" loads"), F))
		{
			continue;
		}
		TestEqual(FString(Path) + TEXT(" is a runtime font"), F->FontCacheType, EFontCacheType::Runtime);
		TestTrue(FString(Path) + TEXT(" has a typeface"), F->GetCompositeFont() && F->GetCompositeFont()->DefaultTypeface.Fonts.Num() > 0
			&& F->GetCompositeFont()->DefaultTypeface.Fonts[0].Font.GetFontFaceAsset() != nullptr);
	}
	return true;
}

#endif
