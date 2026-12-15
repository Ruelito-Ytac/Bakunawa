// The UI pass (plan docs/superpowers/plans/2026-12-15-ui-pass.md): fonts, the art kit, 9-slice panels, HUD logic,
// lane styles, settings, pause and menus, controller glyphs.
#include "Misc/AutomationTest.h"
#include "Engine/Font.h"
#include "Fonts/CompositeFont.h"
#include "Engine/Texture2D.h"
#include "UiKit.h"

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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiKitTest, "Bakunawa.UI.Kit", UiFlags)
bool FBakunawaUiKitTest::RunTest(const FString&)
{
	// every kit picture is imported at exactly its listed size, as a UI texture; names are unique
	TestEqual(TEXT("path"), UiKit::Path(TEXT("Gong")), FString(TEXT("/Game/Bakunawa/UI/Kit/T_UI_Gong.T_UI_Gong")));
	TestEqual(TEXT("kit size"), UiKit::All().Num(), 29);
	TSet<FString> Names;
	for (const UiKit::FAsset& A : UiKit::All())
	{
		TestFalse(FString(A.Name) + TEXT(" is unique"), Names.Contains(A.Name));
		Names.Add(A.Name);
		const UTexture2D* T = LoadObject<UTexture2D>(nullptr, *UiKit::Path(A.Name));
		if (!TestNotNull(FString(A.Name) + TEXT(" loads"), T))
		{
			continue;
		}
		TestEqual(FString(A.Name) + TEXT(" size"), T->GetImportedSize(), FIntPoint(A.W, A.H));
		TestEqual(FString(A.Name) + TEXT(" is a UI texture"), int32(T->LODGroup), int32(TEXTUREGROUP_UI));
#if WITH_EDITORONLY_DATA
		TestEqual(FString(A.Name) + TEXT(" has no mips"), int32(T->MipGenSettings), int32(TMGS_NoMipmaps));
#endif
	}
	return true;
}

#endif
