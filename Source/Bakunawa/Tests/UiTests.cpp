// The UI pass (plan docs/superpowers/plans/2026-12-15-ui-pass.md): fonts, the art kit, 9-slice panels, HUD logic,
// lane styles, settings, pause and menus, controller glyphs.
#include "Misc/AutomationTest.h"
#include "Engine/Font.h"
#include "Fonts/CompositeFont.h"
#include "Engine/Texture2D.h"
#include "UiKit.h"
#include "HudLogic.h"
#include "Glyphs.h"
#include "BeatClock.h"
#include "BakunawaGame.h"
#include "MenuUi.h"
#include "HAL/FileManager.h"
#include "Settings.h"
#include "Story.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags UiFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

namespace
{
	/** 2D points compared through the FVector overload (it has a tolerance and prints the values). */
	FVector V3(const FVector2D& V) { return FVector(V.X, V.Y, 0.0); }
}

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
	TestEqual(TEXT("kit size"), UiKit::All().Num(), 32);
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiNineSliceTest, "Bakunawa.UI.NineSlice", UiFlags)
bool FBakunawaUiNineSliceTest::RunTest(const FString&)
{
	const FBox2D Dest(FVector2D(100, 50), FVector2D(500, 250));
	const TArray<UiKit::FSlice> S = UiKit::NineSlice(Dest, FVector2D(512, 512), 96.0f, 40.0f);
	if (!TestEqual(TEXT("nine pieces"), S.Num(), 9))
	{
		return false;
	}
	// the pieces tile Dest with no gaps: total area and the outer corners
	double Area = 0.0;
	for (const UiKit::FSlice& P : S)
	{
		Area += P.Dest.GetArea();
	}
	TestEqual(TEXT("pieces cover Dest"), Area, double(Dest.GetArea()), 0.01);
	TestEqual(TEXT("top-left starts at Dest.Min"), V3(S[0].Dest.Min), V3(Dest.Min), 1e-6f);
	TestEqual(TEXT("bottom-right ends at Dest.Max"), V3(S[8].Dest.Max), V3(Dest.Max), 1e-6f);
	TestEqual(TEXT("rows meet"), S[0].Dest.Max.Y, S[3].Dest.Min.Y);
	TestEqual(TEXT("columns meet"), S[0].Dest.Max.X, S[1].Dest.Min.X);
	// corners are DestMargin big and show MarginPx of the picture
	TestEqual(TEXT("corner size"), V3(S[0].Dest.GetSize()), V3(FVector2D(40, 40)), 1e-6f);
	TestEqual(TEXT("corner size (bottom-right)"), V3(S[8].Dest.GetSize()), V3(FVector2D(40, 40)), 1e-6f);
	TestEqual(TEXT("corner UV0"), V3(S[0].UV0), V3(FVector2D(0, 0)), 1e-6f);
	TestEqual(TEXT("corner UV1"), V3(S[0].UV1), V3(FVector2D(96.0 / 512.0, 96.0 / 512.0)), 1e-6f);
	TestEqual(TEXT("last corner UV"), V3(S[8].UV0), V3(FVector2D(1.0 - 96.0 / 512.0, 1.0 - 96.0 / 512.0)), 1e-6f);
	TestEqual(TEXT("last corner UV1"), V3(S[8].UV1), V3(FVector2D(1, 1)), 1e-6f);
	// the middle stretches
	TestEqual(TEXT("middle size"), V3(S[4].Dest.GetSize()), V3(FVector2D(400 - 80, 200 - 80)), 1e-6f);
	TestEqual(TEXT("middle UV0"), V3(S[4].UV0), V3(FVector2D(96.0 / 512.0, 96.0 / 512.0)), 1e-6f);
	// narrower than two margins: corners take half the width each, the middle column is zero wide
	const TArray<UiKit::FSlice> N = UiKit::NineSlice(FBox2D(FVector2D(0, 0), FVector2D(60, 200)), FVector2D(512, 512), 96.0f, 40.0f);
	if (TestEqual(TEXT("narrow: nine pieces"), N.Num(), 9))
	{
		TestEqual(TEXT("narrow: corner width"), N[0].Dest.GetSize().X, 30.0);
		TestEqual(TEXT("narrow: corner height"), N[0].Dest.GetSize().Y, 40.0);
		TestEqual(TEXT("narrow: middle column zero"), N[4].Dest.GetSize().X, 0.0);
		TestEqual(TEXT("narrow: right corner ends at the edge"), N[2].Dest.Max.X, 60.0);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiObjectiveSplitTest, "Bakunawa.UI.ObjectiveSplit", UiFlags)
bool FBakunawaUiObjectiveSplitTest::RunTest(const FString&)
{
	using namespace HudLogic;
	const FObjective A = SplitObjective(TEXT("Patunugin ang kampana sa kumpas: 4 na tama · Ring the bell on the beat: 4 good hits"));
	TestEqual(TEXT("bell: Tagalog"), A.Tagalog, FString(TEXT("Patunugin ang kampana sa kumpas")));
	TestEqual(TEXT("bell: English"), A.English, FString(TEXT("Ring the bell on the beat")));
	TestEqual(TEXT("bell: Count"), A.Count, FString(TEXT("4 good hits")));
	const FObjective B = SplitObjective(TEXT("Gisingin ang mga bahay (2/6) · Wake the houses (2/6)"));
	TestEqual(TEXT("n/m: Tagalog"), B.Tagalog, FString(TEXT("Gisingin ang mga bahay")));
	TestEqual(TEXT("n/m: English"), B.English, FString(TEXT("Wake the houses")));
	TestEqual(TEXT("n/m: Count"), B.Count, FString(TEXT("2/6")));
	const FObjective C = SplitObjective(TEXT("Go to the bell"));
	TestEqual(TEXT("no dot: English"), C.English, FString(TEXT("Go to the bell")));
	TestTrue(TEXT("no dot: no Tagalog"), C.Tagalog.IsEmpty());
	TestTrue(TEXT("no dot: no Count"), C.Count.IsEmpty());
	const FObjective D = SplitObjective(TEXT("Hilahin ang bangka sa kumpas (J / click) · Pull the boat on the beat (J / click)"));
	TestEqual(TEXT("key hint is not a count"), D.English, FString(TEXT("Pull the boat on the beat (J / click)")));
	TestTrue(TEXT("key hint: no Count"), D.Count.IsEmpty());
	// a reason after the colon is not a count: it stays in the line (the GoBell objective wrapped a word a line)
	const FObjective E = SplitObjective(TEXT("Pumunta sa kampana · Go to the bell: it hits the Bakunawa hardest"));
	TestEqual(TEXT("a reason: English"), E.English, FString(TEXT("Go to the bell: it hits the Bakunawa hardest")));
	TestTrue(TEXT("a reason: no Count"), E.Count.IsEmpty());
	for (int32 I = 0; I <= int32(EStep::Done); ++I)
	{
		const FString Obj = Story::Objective(EStep(I));
		if (Obj.IsEmpty())
		{
			continue;
		}
		const FObjective O = SplitObjective(Obj);
		TestFalse(FString::Printf(TEXT("step %d Tagalog"), I), O.Tagalog.IsEmpty());
		TestFalse(FString::Printf(TEXT("step %d English"), I), O.English.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiEdgeArrowTest, "Bakunawa.UI.EdgeArrow", UiFlags)
bool FBakunawaUiEdgeArrowTest::RunTest(const FString&)
{
	using namespace HudLogic;
	TestTrue(TEXT("ahead and right points right"), EdgeDir(FVector(500, 300, 0)).X > 0.9);
	TestTrue(TEXT("left points left"), EdgeDir(FVector(500, -300, 0)).X < -0.9);
	TestTrue(TEXT("above points up"), EdgeDir(FVector(500, 0, 300)).Y < -0.9);
	// behind you: always a turn to one side (the badge never sits on the lane at the bottom), tilted at most a quarter
	const FVector2D B = EdgeDir(FVector(-100, 50, 300));
	TestTrue(TEXT("behind+above+right points right"), B.X > 0.95);
	TestTrue(TEXT("behind+above tilts up a little"), B.Y < 0.0 && B.Y > -0.25);
	TestEqual(TEXT("unit length"), B.Size(), 1.0, 1e-4);
	TestTrue(TEXT("behind+left points left"), EdgeDir(FVector(-100, -50, -300)).X < -0.95);
	TestEqual(TEXT("dead behind points right"), V3(EdgeDir(FVector(-100, 0, 0))), V3(FVector2D(1, 0)), 1e-4f);
	TestEqual(TEXT("dead ahead (centre) points down"), V3(EdgeDir(FVector(100, 0, 0))), V3(FVector2D(0, 1)), 1e-4f);
	// the edge frame keeps a taller margin at the bottom (the lane and the prompt live there)
	const float W = 1600, H = 900, In = 70, Top = 230, Bot = 200;
	for (int32 K = 0; K < 16; ++K)
	{
		const float A = K * PI / 8.0f;
		const FVector2D P = EdgePoint(FVector2D(FMath::Cos(A), FMath::Sin(A)), W, H, In, Top, Bot);
		TestTrue(FString::Printf(TEXT("dir %d inside x"), K), P.X >= In - 0.01f && P.X <= W - In + 0.01f);
		TestTrue(FString::Printf(TEXT("dir %d inside y"), K), P.Y >= Top - 0.01f && P.Y <= H - Bot + 0.01f);
		const bool bOnFrame = FMath::IsNearlyEqual(P.X, double(In), 0.05) || FMath::IsNearlyEqual(P.X, double(W - In), 0.05)
			|| FMath::IsNearlyEqual(P.Y, double(Top), 0.05) || FMath::IsNearlyEqual(P.Y, double(H - Bot), 0.05);
		TestTrue(FString::Printf(TEXT("dir %d on the inset frame"), K), bOnFrame);
	}
	TestEqual(TEXT("straight down stops above the lane"), V3(EdgePoint(FVector2D(0, 1), W, H, In, Top, Bot)), V3(FVector2D(W * 0.5f, H - Bot)), 1e-3f);
	TestEqual(TEXT("straight up stops under the boss bar"), V3(EdgePoint(FVector2D(0, -1), W, H, In, Top, Bot)), V3(FVector2D(W * 0.5f, Top)), 1e-3f);
	TestEqual(TEXT("straight right"), V3(EdgePoint(FVector2D(1, 0), W, H, In, Top, Bot)), V3(FVector2D(W - In, H * 0.5f)), 1e-3f);
	TestEqual(TEXT("BossFill(-0.2)"), BossFill(-0.2f), 1.0f);
	TestEqual(TEXT("BossFill(0.25)"), BossFill(0.25f), 0.75f);
	TestEqual(TEXT("BossFill(1.3)"), BossFill(1.3f), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiTitlesTest, "Bakunawa.UI.Titles", UiFlags)
bool FBakunawaUiTitlesTest::RunTest(const FString&)
{
	using namespace HudLogic;
	TestEqual(TEXT("day bell"), TrackerTitle(EPlayMode::Day, true, EStep::Bell), FString(TEXT("KABANATA 0 · ANG KAMPANA")));
	TestEqual(TEXT("day lamps"), TrackerTitle(EPlayMode::Day, true, EStep::Lamps), FString(TEXT("KABANATA 0 · ANG MGA ILAW")));
	TestEqual(TEXT("day card: chapter only"), TrackerTitle(EPlayMode::Day, true, EStep::MorningCard), FString(TEXT("KABANATA 0")));
	TestEqual(TEXT("story night"), TrackerTitle(EPlayMode::Night, false, EStep::Done), FString(TEXT("ANG GABI NG EKLIPSE")));
	TestEqual(TEXT("match"), TrackerTitle(EPlayMode::Match, false, EStep::Done), FString(TEXT("BANTAY BUWAN")));
	TestTrue(TEXT("menu: none"), TrackerTitle(EPlayMode::Menu, false, EStep::Done).IsEmpty());
	TestEqual(TEXT("bell title"), StepTitle(EStep::Bell), FString(TEXT("ANG KAMPANA")));
	TestTrue(TEXT("cards have no title"), StepTitle(EStep::DuskCard).IsEmpty());
	// every step with an objective has a title
	for (int32 I = 0; I <= int32(EStep::Done); ++I)
	{
		if (*Story::Objective(EStep(I)))
		{
			TestFalse(FString::Printf(TEXT("step %d has a title"), I), StepTitle(EStep(I)).IsEmpty());
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiLeadKeysTest, "Bakunawa.UI.LeadKeys", UiFlags)
bool FBakunawaUiLeadKeysTest::RunTest(const FString&)
{
	// the bottom prompt's glyph chips: the keys a prompt starts with, and what is left to say
	struct FCase { const TCHAR* In; TArray<FString> Keys; const TCHAR* Rest; };
	const FCase Cases[] = {
		{ TEXT("CLICK / J sa kumpas: hila! · on the beat: pull!"), { TEXT("CLICK"), TEXT("J") }, TEXT("sa kumpas: hila! · on the beat: pull!") },
		{ TEXT("CLICK: relight the torch"), { TEXT("CLICK") }, TEXT("relight the torch") },
		{ TEXT("CLICK / SPACE: pull Ana out of the water!"), { TEXT("CLICK"), TEXT("SPACE") }, TEXT("pull Ana out of the water!") },
		{ TEXT("X / RT: on the beat"), { TEXT("X"), TEXT("RT") }, TEXT("on the beat") },
		{ TEXT("In the water! Swim to the edge"), {}, TEXT("In the water! Swim to the edge") },
		{ TEXT("THE CALL — hit all 4 beats with your friends!"), {}, TEXT("THE CALL — hit all 4 beats with your friends!") },
		{ TEXT("Find houses with Zzz · bang your pot on the beat at the door"), {}, TEXT("Find houses with Zzz · bang your pot on the beat at the door") },
	};
	for (const FCase& C : Cases)
	{
		TArray<FString> Keys;
		const FString Rest = HudLogic::LeadKeys(C.In, Keys);
		TestEqual(FString::Printf(TEXT("%s: rest"), C.In), Rest, FString(C.Rest));
		TestEqual(FString::Printf(TEXT("%s: keys"), C.In), FString::Join(Keys, TEXT(",")), FString::Join(C.Keys, TEXT(",")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiLaneStylesTest, "Bakunawa.UI.LaneStyles", UiFlags)
bool FBakunawaUiLaneStylesTest::RunTest(const FString&)
{
	// each lane style draws its own kit base, and has a word for the settings file and the command line
	struct FCase { ELaneStyle Style; const TCHAR* Kit; const TCHAR* Name; };
	const FCase Cases[] = {
		{ ELaneStyle::Banig, TEXT("LaneBanig"), TEXT("banig") },
		{ ELaneStyle::Narra, TEXT("LaneNarra"), TEXT("narra") },
		{ ELaneStyle::Glass, TEXT("LaneGlass"), TEXT("glass") },
	};
	for (const FCase& C : Cases)
	{
		TestEqual(FString::Printf(TEXT("%s: base"), C.Name), FString(UiKit::LaneBase(C.Style)), FString(C.Kit));
		bool bInKit = false;
		for (const UiKit::FAsset& A : UiKit::All())
		{
			bInKit |= FCString::Strcmp(A.Name, C.Kit) == 0;
		}
		TestTrue(FString::Printf(TEXT("%s: base is in the kit"), C.Name), bInKit);
		TestEqual(FString::Printf(TEXT("%s: name"), C.Name), FString(UiKit::LaneStyleName(C.Style)), FString(C.Name));
		ELaneStyle Back = C.Style == ELaneStyle::Banig ? ELaneStyle::Glass : ELaneStyle::Banig;
		TestTrue(FString::Printf(TEXT("%s: read back (any case)"), C.Name), UiKit::LaneStyleFrom(FString(C.Name).ToUpper(), Back));
		TestEqual(FString::Printf(TEXT("%s: round trip"), C.Name), int32(Back), int32(C.Style));
	}
	ELaneStyle S = ELaneStyle::Narra;
	TestFalse(TEXT("an unknown word is refused"), UiKit::LaneStyleFrom(TEXT("plaid"), S));
	TestEqual(TEXT("and leaves the style alone"), int32(S), int32(ELaneStyle::Narra));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiJudgeWordTest, "Bakunawa.UI.JudgeWord", UiFlags)
bool FBakunawaUiJudgeWordTest::RunTest(const FString&)
{
	// in play the judge shows its word only; the game still sends the timing with it
	TestEqual(TEXT("perfect"), HudLogic::JudgeWord(TEXT("PERFECT  +12 ms")), FString(TEXT("PERFECT")));
	TestEqual(TEXT("good, early"), HudLogic::JudgeWord(TEXT("GOOD  -40 ms")), FString(TEXT("GOOD")));
	TestEqual(TEXT("miss"), HudLogic::JudgeWord(TEXT("MISS  +0 ms")), FString(TEXT("MISS")));
	TestEqual(TEXT("a bare word"), HudLogic::JudgeWord(TEXT("MISS")), FString(TEXT("MISS")));
	TestEqual(TEXT("empty"), HudLogic::JudgeWord(TEXT("")), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiTopLayoutTest, "Bakunawa.UI.TopLayout", UiFlags)
bool FBakunawaUiTopLayoutTest::RunTest(const FString&)
{
	// the night's top row at 4:3, 16:9 and 21:9 (design height 900): nothing overlaps, nothing leaves the screen
	for (const float W : { 1200.0f, 1600.0f, 2100.0f })
	{
		const HudLogic::FTopLayout L = HudLogic::TopLayout(W);
		const FBox2D Boxes[4] = { L.Tracker, L.Boss, L.Gising, L.Menu };
		const TCHAR* Names[4] = { TEXT("tracker"), TEXT("boss"), TEXT("gising"), TEXT("menu") };
		for (int32 I = 0; I < 4; ++I)
		{
			TestTrue(FString::Printf(TEXT("W %.0f: %s has a size"), W, Names[I]), Boxes[I].GetSize().X > 40.0 && Boxes[I].GetSize().Y > 16.0);
			TestTrue(FString::Printf(TEXT("W %.0f: %s inside"), W, Names[I]), Boxes[I].Min.X >= 16.0 && Boxes[I].Max.X <= W - 16.0 && Boxes[I].Min.Y >= 0.0);
			for (int32 J = I + 1; J < 4; ++J)
			{
				TestFalse(FString::Printf(TEXT("W %.0f: %s and %s overlap"), W, Names[I], Names[J]), Boxes[I].Intersect(Boxes[J]));
			}
		}
		TestEqual(FString::Printf(TEXT("W %.0f: boss centred"), W), L.Boss.GetCenter().X, double(W) * 0.5, 0.01);
		TestTrue(FString::Printf(TEXT("W %.0f: gising under the tracker"), W), L.Gising.Min.Y >= L.Tracker.Max.Y);
	}
	TestTrue(TEXT("the boss bar is narrower at 4:3"), HudLogic::TopLayout(1200.0f).Boss.GetSize().X < HudLogic::TopLayout(1600.0f).Boss.GetSize().X);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiSettingsFileTest, "Bakunawa.UI.SettingsFile", UiFlags)
bool FBakunawaUiSettingsFileTest::RunTest(const FString&)
{
	using namespace Settings;
	auto Same = [this](const TCHAR* What, const FSettings& A, const FSettings& B)
	{
		TestEqual(FString::Printf(TEXT("%s: lane"), What), int32(A.Lane), int32(B.Lane));
		TestEqual(FString::Printf(TEXT("%s: prompts"), What), int32(A.Prompts), int32(B.Prompts));
		TestEqual(FString::Printf(TEXT("%s: offset"), What), A.OffsetMs, B.OffsetMs);
		TestEqual(FString::Printf(TEXT("%s: volume"), What), A.VolumePct, B.VolumePct);
	};
	FSettings Odd;
	Odd.Lane = ELaneStyle::Glass;
	Odd.Prompts = EPrompts::Controller;
	Odd.OffsetMs = -70;
	Odd.VolumePct = 35;
	Same(TEXT("round trip"), Parse(Format(Odd)), Odd);
	Same(TEXT("empty gives the defaults"), Parse(TEXT("")), FSettings());
	// a file saved by a Windows editor: a BOM (as the UTF-8 bytes read raw), CRLF line ends
	FSettings Narra;
	Narra.Lane = ELaneStyle::Narra;
	Narra.VolumePct = 55;
	Same(TEXT("BOM + CRLF"), Parse(TEXT("\xEF\xBB\xBFlane=narra\r\nvolume=55\r\n")), Narra);
	Same(TEXT("BOM as one character"), Parse(FString(TEXT("\uFEFF")) + TEXT("lane=narra\nvolume=55\n")), Narra);
	// garbage keeps the defaults; the offset is clamped
	FSettings Clamped;
	Clamped.OffsetMs = 200;
	Same(TEXT("garbage"), Parse(TEXT("lane=Z\nvolume=abc\noffset_ms=999\nfoo=1")), Clamped);
	TestEqual(TEXT("offset -999 clamps"), Parse(TEXT("offset_ms=-999")).OffsetMs, -200);
	TestEqual(TEXT("offset rounds to 10 ms"), Parse(TEXT("offset_ms=37")).OffsetMs, 40);
	TestEqual(TEXT("volume clamps"), Parse(TEXT("volume=140")).VolumePct, 100);
	// a real file in a test slot
	const FString Slot = TEXT("BakunawaTestSettings");
	IFileManager::Get().Delete(*FilePath(Slot));
	Same(TEXT("no file gives the defaults"), Load(Slot), FSettings());
	Save(Odd, Slot);
	TestTrue(TEXT("the file is there"), FilePath(Slot).EndsWith(TEXT("SaveGames/BakunawaTestSettings_Settings.txt")) && IFileManager::Get().FileExists(*FilePath(Slot)));
	Same(TEXT("save then load"), Load(Slot), Odd);
	IFileManager::Get().Delete(*FilePath(Slot));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiPauseMenuTest, "Bakunawa.UI.PauseMenu", UiFlags)
bool FBakunawaUiPauseMenuTest::RunTest(const FString&)
{
	using namespace MenuUi;
	TestEqual(TEXT("no restart: three items"), PauseItems(false).Num(), 3);
	TestFalse(TEXT("no restart: no Ulitin"), FString::Join(PauseItems(false), TEXT("|")).Contains(TEXT("Ulitin")));
	TestEqual(TEXT("with restart: four items"), PauseItems(true).Num(), 4);
	for (const bool bRestart : { false, true })
	{
		FPause P;
		P.bCanRestart = bRestart;
		const int32 N = PauseItems(bRestart).Num();
		PauseNav(P, EUiNav::Up);
		TestEqual(TEXT("Up from the top wraps to the bottom"), P.Sel, N - 1);
		PauseNav(P, EUiNav::Down);
		TestEqual(TEXT("Down from the bottom wraps to the top"), P.Sel, 0);
		TestEqual(TEXT("Select on the first resumes"), int32(PauseNav(P, EUiNav::Select)), int32(EPauseAct::Resume));
		PauseNav(P, EUiNav::Down);
		TestEqual(TEXT("Select on the second opens Settings"), int32(PauseNav(P, EUiNav::Select)), int32(EPauseAct::Settings));
		P.Sel = N - 1;
		TestEqual(TEXT("Select on the last goes to the title"), int32(PauseNav(P, EUiNav::Select)), int32(EPauseAct::Title));
		TestEqual(TEXT("Back resumes"), int32(PauseNav(P, EUiNav::Back)), int32(EPauseAct::Resume));
		for (const float W : { 1200.0f, 1600.0f, 2100.0f })
		{
			for (int32 I = 0; I < N; ++I)
			{
				TestEqual(FString::Printf(TEXT("W %.0f: item %d's centre hits it"), W, I), HitPause(PauseRect(I, W).GetCenter(), W, bRestart), I);
			}
			TestEqual(TEXT("the screen's middle is no item"), HitPause(FVector2D(W * 0.5f, 450.0f), W, bRestart), -1);
		}
	}
	TestEqual(TEXT("restart's place"), int32(PauseAction(2, true)), int32(EPauseAct::Restart));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiSettingsNavTest, "Bakunawa.UI.SettingsNav", UiFlags)
bool FBakunawaUiSettingsNavTest::RunTest(const FString&)
{
	using namespace MenuUi;
	Settings::FSettings S;
	FSettingsUi U;
	U.Row = ROW_LANE;
	SettingsNav(U, S, EUiNav::Right);
	TestEqual(TEXT("lane A -> B"), int32(S.Lane), int32(ELaneStyle::Narra));
	SettingsNav(U, S, EUiNav::Right);
	TestEqual(TEXT("lane B -> C"), int32(S.Lane), int32(ELaneStyle::Glass));
	SettingsNav(U, S, EUiNav::Right);
	TestEqual(TEXT("lane C -> A"), int32(S.Lane), int32(ELaneStyle::Banig));
	U.Row = ROW_TIMING;
	S.OffsetMs = 190;
	SettingsNav(U, S, EUiNav::Right);
	TestEqual(TEXT("offset +10"), S.OffsetMs, 200);
	SettingsNav(U, S, EUiNav::Right);
	TestEqual(TEXT("offset clamps at 200"), S.OffsetMs, 200);
	U.Row = ROW_VOLUME;
	S.VolumePct = 10;
	SettingsNav(U, S, EUiNav::Left);
	TestEqual(TEXT("volume -10"), S.VolumePct, 0);
	SettingsNav(U, S, EUiNav::Left);
	TestEqual(TEXT("volume clamps at 0"), S.VolumePct, 0);
	SettingsNav(U, S, EUiNav::Down);
	TestEqual(TEXT("Down from the last row wraps"), U.Row, ROW_LANE);
	TestTrue(TEXT("Back closes"), SettingsNav(U, S, EUiNav::Back));
	TestFalse(TEXT("Right does not close"), SettingsNav(U, S, EUiNav::Right));
	// the mouse: a lane card, a prompts segment, the slider's ends and middle
	for (const float W : { 1200.0f, 1600.0f, 2100.0f })
	{
		Settings::FSettings M;
		FSettingsUi Mu;
		TestTrue(TEXT("click card C"), SettingsClick(Mu, M, LaneCard(2, W).GetCenter(), W));
		TestEqual(TEXT("card C is glass"), int32(M.Lane), int32(ELaneStyle::Glass));
		TestEqual(TEXT("the click picked the lane row"), Mu.Row, ROW_LANE);
		SettingsClick(Mu, M, PromptSeg(2, W).GetCenter(), W);
		TestEqual(TEXT("the third segment is Controller"), int32(M.Prompts), int32(EPrompts::Controller));
		const FBox2D T = Slider(ROW_TIMING, W);
		SettingsClick(Mu, M, FVector2D(T.Max.X, T.GetCenter().Y), W);
		TestEqual(TEXT("the timing slider's right end"), M.OffsetMs, 200);
		SettingsClick(Mu, M, T.GetCenter(), W);
		TestEqual(TEXT("the timing slider's middle"), M.OffsetMs, 0);
		const FBox2D V = Slider(ROW_VOLUME, W);
		SettingsClick(Mu, M, FVector2D(V.Min.X, V.GetCenter().Y), W);
		TestEqual(TEXT("the volume slider's left end"), M.VolumePct, 0);
		TestTrue(TEXT("the panel fits the screen"), SettingsPanel(W).Min.X >= 16.0 && SettingsPanel(W).Max.X <= W - 16.0);
		TestTrue(TEXT("the gear is on the screen"), GearRect(W).Max.X <= W && GearRect(W).Min.Y >= 0.0);
		TestEqual(TEXT("rows do not overlap"), HitSettings(SettingsRow(1, W).GetCenter(), W), 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiPauseHoldTest, "Bakunawa.UI.PauseHold", UiFlags)
bool FBakunawaUiPauseHoldTest::RunTest(const FString&)
{
	TestTrue(TEXT("a paused day holds"), ABakunawaGame::ShouldHold(EPlayMode::Day, false, true));
	TestTrue(TEXT("a paused night holds"), ABakunawaGame::ShouldHold(EPlayMode::Night, false, true));
	TestTrue(TEXT("a paused match holds"), ABakunawaGame::ShouldHold(EPlayMode::Match, false, true));
	TestTrue(TEXT("a page at night holds (as today)"), ABakunawaGame::ShouldHold(EPlayMode::Night, true, false));
	TestFalse(TEXT("a page by day does not hold (as today)"), ABakunawaGame::ShouldHold(EPlayMode::Day, true, false));
	TestFalse(TEXT("play does not hold"), ABakunawaGame::ShouldHold(EPlayMode::Match, false, false));
	// the drum's clock stands still while held; after it, the next beat to sound is the one that was due
	FBeatClock B;
	double Clock = B.BeatTime(7) + 0.3;
	while (Clock >= B.BeatTime(B.NextN))
	{
		++B.NextN;
	}
	const int32 Due = B.NextN;
	for (int32 I = 0; I < 600; ++I)   // ten seconds paused
	{
		Clock = ABakunawaGame::StepClock(Clock, 1.0f / 60.0f, true);
	}
	TestEqual(TEXT("the clock held"), Clock, B.BeatTime(7) + 0.3, 1e-9);
	TArray<int32> Sounded;
	for (int32 I = 0; I < 60; ++I)   // one second of play
	{
		Clock = ABakunawaGame::StepClock(Clock, 1.0f / 60.0f, false);
		while (Clock >= B.BeatTime(B.NextN))
		{
			Sounded.Add(B.NextN++);
		}
	}
	TestTrue(TEXT("beats sound after the pause"), Sounded.Num() >= 1);
	TestEqual(TEXT("the first is the one that was due"), Sounded.Num() > 0 ? Sounded[0] : -1, Due);
	for (int32 I = 1; I < Sounded.Num(); ++I)
	{
		TestEqual(TEXT("none skipped or doubled"), Sounded[I], Sounded[I - 1] + 1);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiDeviceTrackTest, "Bakunawa.UI.DeviceTrack", UiFlags)
bool FBakunawaUiDeviceTrackTest::RunTest(const FString&)
{
	const EDevice Kb = EDevice::KeyboardMouse, Pad = EDevice::Pad;
	TestEqual(TEXT("a pad face button -> pad"), int32(Glyphs::Track(Kb, EKeys::Gamepad_FaceButton_Bottom, 1.0f)), int32(Pad));
	TestEqual(TEXT("a stick at 0.1 changes nothing"), int32(Glyphs::Track(Kb, EKeys::Gamepad_LeftX, 0.1f)), int32(Kb));
	TestEqual(TEXT("a stick at 0.5 -> pad"), int32(Glyphs::Track(Kb, EKeys::Gamepad_LeftX, 0.5f)), int32(Pad));
	TestEqual(TEXT("a trigger pressed -> pad"), int32(Glyphs::Track(Kb, EKeys::Gamepad_RightTriggerAxis, 0.9f)), int32(Pad));
	TestEqual(TEXT("the mouse moved 2 px changes nothing"), int32(Glyphs::Track(Pad, EKeys::Mouse2D, 2.0f)), int32(Pad));
	TestEqual(TEXT("the mouse moved 8 px -> keyboard and mouse"), int32(Glyphs::Track(Pad, EKeys::Mouse2D, 8.0f)), int32(Kb));
	TestEqual(TEXT("W -> keyboard and mouse"), int32(Glyphs::Track(Pad, EKeys::W, 1.0f)), int32(Kb));
	TestEqual(TEXT("a click -> keyboard and mouse"), int32(Glyphs::Track(Pad, EKeys::LeftMouseButton, 1.0f)), int32(Kb));
	TestEqual(TEXT("Settings: Controller"), int32(Glyphs::Effective(EPrompts::Controller, Kb)), int32(Pad));
	TestEqual(TEXT("Settings: Keyboard"), int32(Glyphs::Effective(EPrompts::Keyboard, Pad)), int32(Kb));
	TestEqual(TEXT("Settings: Auto follows the last"), int32(Glyphs::Effective(EPrompts::Auto, Pad)), int32(Pad));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiGlyphsTest, "Bakunawa.UI.Glyphs", UiFlags)
bool FBakunawaUiGlyphsTest::RunTest(const FString&)
{
	auto Labels = [](EAction A, EDevice D)
	{
		TArray<FString> L;
		for (const Glyphs::FGlyph& G : Glyphs::For(A, D))
		{
			L.Add(G.Label);
		}
		return FString::Join(L, TEXT(","));
	};
	TestEqual(TEXT("bang on a pad"), Labels(EAction::Bang, EDevice::Pad), FString(TEXT("X,RT")));
	TestEqual(TEXT("bang on the keyboard"), Labels(EAction::Bang, EDevice::KeyboardMouse), FString(TEXT("LMB,J")));
	TestEqual(TEXT("jump on the keyboard"), Labels(EAction::JumpPull, EDevice::KeyboardMouse), FString(TEXT("Space")));
	TestEqual(TEXT("jump on a pad"), Labels(EAction::JumpPull, EDevice::Pad), FString(TEXT("A")));
	TestEqual(TEXT("words: bang on a pad"), Glyphs::Words(EAction::Bang, EDevice::Pad), FString(TEXT("X / RT")));
	TestEqual(TEXT("words: bang on the keyboard"), Glyphs::Words(EAction::Bang, EDevice::KeyboardMouse), FString(TEXT("CLICK / J")));
	const TArray<Glyphs::FGlyph> Jump = Glyphs::For(EAction::JumpPull, EDevice::Pad);
	TestEqual(TEXT("a round pad button's kit"), Jump.Num() > 0 ? FString(Jump[0].Kit) : FString(), FString(TEXT("PadRound")));
	// the game's lines, said for a pad
	ABakunawaGame::FPromptIn Sw;
	Sw.Swimmer = TEXT("Ana");
	const FString Kb = ABakunawaGame::PromptText(Sw);
	const FString Pad = Glyphs::ForDevice(Kb, EDevice::Pad);
	TestTrue(TEXT("a swimmer on the keyboard: CLICK"), Kb.Contains(TEXT("CLICK")));
	TestTrue(TEXT("a swimmer on a pad: A"), Pad.StartsWith(TEXT("A:")));
	TestFalse(TEXT("a swimmer on a pad: no CLICK"), Pad.Contains(TEXT("CLICK"), ESearchCase::IgnoreCase));
	TestEqual(TEXT("the keyboard line is unchanged"), Glyphs::ForDevice(Kb, EDevice::KeyboardMouse), Kb);
	TestEqual(TEXT("said twice is said once"), Glyphs::ForDevice(Pad, EDevice::Pad), Pad);
	const FString Boat = Glyphs::ForDevice(TEXT("Hilahin ang bangka sa kumpas (J / click) · Pull the boat on the beat (J / click)"), EDevice::Pad);
	TestFalse(TEXT("the boat objective on a pad: no click"), Boat.Contains(TEXT("click"), ESearchCase::IgnoreCase));
	TestTrue(TEXT("the boat objective on a pad: X / RT"), Boat.Contains(TEXT("(X / RT)")));
	TestEqual(TEXT("the lamp prompt's keys on a pad"), Glyphs::ForDevice(TEXT("CLICK / J sa kumpas"), EDevice::Pad), FString(TEXT("X / RT sa kumpas")));
	TArray<FString> Keys;
	HudLogic::LeadKeys(Glyphs::ForDevice(TEXT("CLICK / J sa kumpas: hila!"), EDevice::Pad), Keys);
	TestEqual(TEXT("the prompt pill reads pad chips"), FString::Join(Keys, TEXT(",")), FString(TEXT("X,RT")));
	TestEqual(TEXT("chip: RT is a trigger"), FString(Glyphs::ChipKit(TEXT("RT"), EDevice::Pad)), FString(TEXT("PadTrigger")));
	TestEqual(TEXT("chip: A on a pad is round"), FString(Glyphs::ChipKit(TEXT("A"), EDevice::Pad)), FString(TEXT("PadRound")));
	TestEqual(TEXT("chip: A on the keyboard is a key"), FString(Glyphs::ChipKit(TEXT("A"), EDevice::KeyboardMouse)), FString(TEXT("KeyCap")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiPadTwinTest, "Bakunawa.UI.PadTwin", UiFlags)
bool FBakunawaUiPadTwinTest::RunTest(const FString&)
{
	using Glyphs::PadTwin;
	TestFalse(TEXT("Y in play does nothing (it sits next to X)"), PadTwin(EKeys::Gamepad_FaceButton_Top, false, false, false).IsValid());
	TestTrue(TEXT("Y on the end screen restarts"), PadTwin(EKeys::Gamepad_FaceButton_Top, false, false, true) == EKeys::R);
	TestTrue(TEXT("Y on the title opens Settings"), PadTwin(EKeys::Gamepad_FaceButton_Top, false, true, false) == EKeys::S);
	TestFalse(TEXT("Y inside Settings does nothing"), PadTwin(EKeys::Gamepad_FaceButton_Top, true, true, false).IsValid());
	TestTrue(TEXT("X is the beat"), PadTwin(EKeys::Gamepad_FaceButton_Left, false, false, false) == EKeys::J);
	TestTrue(TEXT("RT is the beat"), PadTwin(EKeys::Gamepad_RightTrigger, false, false, false) == EKeys::J);
	TestTrue(TEXT("Menu pauses"), PadTwin(EKeys::Gamepad_Special_Right, false, false, false) == EKeys::Escape);
	TestFalse(TEXT("B in play does nothing"), PadTwin(EKeys::Gamepad_FaceButton_Right, false, false, false).IsValid());
	TestTrue(TEXT("B in a menu goes back"), PadTwin(EKeys::Gamepad_FaceButton_Right, true, false, false) == EKeys::Escape);
	TestTrue(TEXT("A in a menu picks"), PadTwin(EKeys::Gamepad_FaceButton_Bottom, true, false, false) == EKeys::Enter);
	TestTrue(TEXT("the D-pad is the arrows"), PadTwin(EKeys::Gamepad_DPad_Up, true, false, false) == EKeys::Up);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiResumeClickTest, "Bakunawa.UI.ResumeClick", UiFlags)
bool FBakunawaUiResumeClickTest::RunTest(const FString&)
{
	using namespace MenuUi;
	TestEqual(TEXT("a menu's click"), int32(ClickRole(true, true, true)), int32(EClick::Menu));
	TestEqual(TEXT("the first click after a resume only takes the mouse"), int32(ClickRole(false, true, true)), int32(EClick::CaptureOnly));
	TestEqual(TEXT("a captured click is a beat"), int32(ClickRole(false, true, false)), int32(EClick::Beat));
	TestEqual(TEXT("a free mouse's click only takes it back"), int32(ClickRole(false, false, false)), int32(EClick::CaptureOnly));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiBannerClearsTrackerTest, "Bakunawa.UI.BannerClearsTracker", UiFlags)
bool FBakunawaUiBannerClearsTrackerTest::RunTest(const FString&)
{
	const FBox2D Tracker(FVector2D(32, 26), FVector2D(450, 200));
	const float Boss = 104.0f;
	TestTrue(TEXT("a long banner over the tracker goes under it and its toast"), HudLogic::BannerY(150.0f, Tracker, Boss) >= 200.0f + 50.0f);
	TestEqual(TEXT("a short banner stays under the boss bar"), HudLogic::BannerY(600.0f, Tracker, Boss), Boss + 18.0f);
	TestEqual(TEXT("no tracker: under the boss bar"), HudLogic::BannerY(150.0f, FBox2D(ForceInit), Boss), Boss + 18.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiKitColoursTest, "Bakunawa.UI.KitColours", UiFlags)
bool FBakunawaUiKitColoursTest::RunTest(const FString&)
{
	// the mockup's gold #f0c870 must show as that gold, not as the cream a linear 0.94/0.78/0.44 gives (248,229,177)
	const FColor G = UiKit::Srgb(0xf0c870).ToFColor(true);
	TestTrue(TEXT("gold shows as #f0c870"), FMath::Abs(G.R - 240) <= 1 && FMath::Abs(G.G - 200) <= 1 && FMath::Abs(G.B - 112) <= 1);
	const FLinearColor P = UiKit::Srgb(0x101222);
	TestTrue(TEXT("the panel is near black in linear"), P.R < 0.01f && P.B < 0.02f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiSliderSelectTest, "Bakunawa.UI.SliderSelect", UiFlags)
bool FBakunawaUiSliderSelectTest::RunTest(const FString&)
{
	using namespace MenuUi;
	Settings::FSettings S;
	FSettingsUi U;
	U.Row = ROW_TIMING;
	SettingsNav(U, S, EUiNav::Select);
	TestEqual(TEXT("A / Enter on the timing row keeps the offset (A is the pad's natural tap)"), S.OffsetMs, 0);
	U.Row = ROW_VOLUME;
	S.VolumePct = 50;
	SettingsNav(U, S, EUiNav::Select);
	TestEqual(TEXT("A / Enter on the volume row keeps it"), S.VolumePct, 50);
	U.Row = ROW_LANE;
	SettingsNav(U, S, EUiNav::Select);
	TestEqual(TEXT("A / Enter on the lane row still steps the style"), int32(S.Lane), int32(ELaneStyle::Narra));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiBossHpTest, "Bakunawa.UI.BossHp", UiFlags)
bool FBakunawaUiBossHpTest::RunTest(const FString&)
{
	using namespace HudLogic;
	TestEqual(TEXT("full HP before any wave"), BossHp(0.0f), 1.0f);
	TestEqual(TEXT("IBALIK 43% is 57% HP"), BossHp(0.43f), 0.57f, 1e-5f);
	TestEqual(TEXT("THE CALL at 0 HP"), BossHp(1.0f), 0.0f);
	TestEqual(TEXT("clamped above"), BossHp(-0.2f), 1.0f);
	TestEqual(TEXT("clamped below"), BossHp(1.3f), 0.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiHpTrailTest, "Bakunawa.UI.HpTrail", UiFlags)
bool FBakunawaUiHpTrailTest::RunTest(const FString&)
{
	HudLogic::FHpTrail T;
	T.Step(0.8f, 0.1f);
	TestEqual(TEXT("a hit: the trail holds where the HP was"), T.Shown, 1.0f);
	for (int32 I = 0; I < 3; ++I) T.Step(0.8f, 0.1f);
	TestEqual(TEXT("still holding at 0.4 s"), T.Shown, 1.0f);
	for (int32 I = 0; I < 3; ++I) T.Step(0.8f, 0.1f);
	TestTrue(TEXT("then it drains"), T.Shown < 1.0f && T.Shown > 0.8f);
	for (int32 I = 0; I < 30; ++I) T.Step(0.8f, 0.1f);
	TestEqual(TEXT("and reaches the HP"), T.Shown, 0.8f, 1e-5f);
	T.Step(0.9f, 0.1f);
	TestEqual(TEXT("a heal moves it up at once"), T.Shown, 0.9f, 1e-5f);
	T.Step(0.85f, 0.1f);
	TestEqual(TEXT("a new hit holds again"), T.Shown, 0.9f, 1e-5f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiMoonIconTest, "Bakunawa.UI.MoonIcon", UiFlags)
bool FBakunawaUiMoonIconTest::RunTest(const FString&)
{
	using HudLogic::MoonShadowHalf;
	const float R = 10.0f;
	for (float X = -9.5f; X <= 9.5f; X += 1.0f)
	{
		const float Half = FMath::Sqrt(R * R - X * X);
		TestEqual(FString::Printf(TEXT("whole moon: no shadow at %g"), X), MoonShadowHalf(X, R, 0.0f), 0.0f);
		TestEqual(FString::Printf(TEXT("all eaten: all shadow at %g"), X), MoonShadowHalf(X, R, 1.0f), Half, 1e-3f);
	}
	TestTrue(TEXT("half eaten: the right edge is in shadow"), MoonShadowHalf(9.5f, R, 0.5f) > 0.0f);
	TestEqual(TEXT("half eaten: the left edge is lit"), MoonShadowHalf(-9.5f, R, 0.5f), 0.0f);
	TestTrue(TEXT("more eaten, more shadow in the middle"), MoonShadowHalf(0.0f, R, 0.8f) > MoonShadowHalf(0.0f, R, 0.6f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiKeyRowTest, "Bakunawa.UI.KeyRow", UiFlags)
bool FBakunawaUiKeyRowTest::RunTest(const FString&)
{
	using HudLogic::KeyRow;
	const auto Row = [](const TArray<FString>& Keys) { return FString::Join(KeyRow(Keys), TEXT(",")); };
	TestEqual(TEXT("mouse or space"), Row({ TEXT("CLICK"), TEXT("SPACE") }), FString(TEXT("CLICK,or,SPACE")));
	TestEqual(TEXT("the pad's two beat buttons"), Row({ TEXT("X"), TEXT("RT") }), FString(TEXT("X,or,RT")));
	TestEqual(TEXT("one key stays one chip"), Row({ TEXT("CLICK") }), FString(TEXT("CLICK")));
	TestEqual(TEXT("no keys, no row"), Row({}), FString());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiTagBlockedTest, "Bakunawa.UI.TagBlocked", UiFlags)
bool FBakunawaUiTagBlockedTest::RunTest(const FString&)
{
	using HudLogic::TagBlocked;
	const float W = 1600.0f;
	const HudLogic::FTopLayout L = HudLogic::TopLayout(W);
	const FBox2D Tracker(FVector2D(32, 26), FVector2D(450, 200));
	const FVector2D InMenu = L.Menu.GetCenter(), InBoss = L.Boss.GetCenter(), InTracker = Tracker.GetCenter();
	TestTrue(TEXT("a house's Zz over the pause hint"), TagBlocked(InMenu, false, Tracker, W));
	TestTrue(TEXT("even an alert over the pause hint"), TagBlocked(InMenu, true, Tracker, W));
	TestTrue(TEXT("a tag over the boss bar"), TagBlocked(InBoss, false, Tracker, W));
	TestFalse(TEXT("an alert over the boss bar still shows"), TagBlocked(InBoss, true, Tracker, W));
	TestTrue(TEXT("a tag over the tracker"), TagBlocked(InTracker, false, Tracker, W));
	TestFalse(TEXT("an alert over the tracker still shows"), TagBlocked(InTracker, true, Tracker, W));
	TestFalse(TEXT("mid-screen is clear"), TagBlocked(FVector2D(W * 0.5f, 450.0f), false, Tracker, W));
	TestFalse(TEXT("no tracker: its corner is clear"), TagBlocked(InTracker, false, FBox2D(ForceInit), W));
	return true;
}

// The main task stands out (the user, 2026-12-16: "i got confuse where's the main priority"): the tracker says WHAT in one
// short line with a live count, the marker is the amber MainQuest over a light beam, and the other world badges step back.
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiDayCountTest, "Bakunawa.UI.DayCount", UiFlags)
bool FBakunawaUiDayCountTest::RunTest(const FString&)
{
	using HudLogic::DayCount;
	FStoryIn In;
	In.Lamps = 2;
	TestEqual(TEXT("lamps so far"), DayCount(EStep::Lamps, In), FString(TEXT("(2/4)")));
	In.Pulls = 1;
	TestEqual(TEXT("boat pulls"), DayCount(EStep::PullBangka, In), FString(TEXT("(1/4)")));
	In.GoodHits = 3;
	TestEqual(TEXT("drum hits"), DayCount(EStep::DrumAlong, In), FString(TEXT("(3/4)")));
	In.BellHits = 9;
	TestEqual(TEXT("never past the goal"), DayCount(EStep::Bell, In), FString(TEXT("(4/4)")));
	TestEqual(TEXT("a step with no count"), DayCount(EStep::Wake, In), FString());
	TestEqual(TEXT("finding Lola has no count"), DayCount(EStep::FindLola, In), FString());
	// the count lands in the tracker's gold count, the English stays the short line
	const HudLogic::FObjective O = HudLogic::SplitObjective(HudLogic::WithCount(Story::Objective(EStep::Lamps), TEXT("(2/4)")));
	TestEqual(TEXT("the lamps line"), O.English, FString(TEXT("Light the village lamps")));
	TestEqual(TEXT("its count (the tracker drops the brackets)"), O.Count, FString(TEXT("2/4")));
	TestEqual(TEXT("no count, no change"), HudLogic::WithCount(TEXT("A · B"), FString()), FString(TEXT("A · B")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiTrackerWordsTest, "Bakunawa.UI.TrackerWords", UiFlags)
bool FBakunawaUiTrackerWordsTest::RunTest(const FString&)
{
	// every task's tracker line is short (one line at the tracker's size) and names no keys: the prompt does that
	for (int32 I = 0; I < int32(EStep::Done); ++I)
	{
		const FString Obj = Story::Objective(EStep(I));
		if (Obj.IsEmpty())
		{
			continue;
		}
		const HudLogic::FObjective O = HudLogic::SplitObjective(Obj);
		const FString Name = FString::Printf(TEXT("step %d "), I);
		TestTrue(Name + TEXT("is short: ") + O.English, O.English.Len() <= 24);
		TestTrue(Name + TEXT("names no key"), !Obj.Contains(TEXT("click"), ESearchCase::IgnoreCase) && !Obj.Contains(TEXT("(J")));
		TestTrue(Name + TEXT("has no built-in count"), O.Count.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiSideBadgeTest, "Bakunawa.UI.SideBadge", UiFlags)
bool FBakunawaUiSideBadgeTest::RunTest(const FString&)
{
	using HudLogic::SideBadge;
	const HudLogic::FBadgeLook Off = SideBadge(false, 30.0f);
	TestTrue(TEXT("no main task: full size and strength"), Off.Scale == 1.0f && Off.Alpha == 1.0f);
	const HudLogic::FBadgeLook Far = SideBadge(true, 30.0f);
	TestTrue(TEXT("a main task: other badges smaller"), Far.Scale < 0.85f && Far.Scale >= 0.6f);
	TestTrue(TEXT("... and dimmer"), Far.Alpha <= 0.6f && Far.Alpha >= 0.35f);
	const HudLogic::FBadgeLook At = SideBadge(true, 1.5f);
	TestTrue(TEXT("the badge at the main target stays whole"), At.Scale == 1.0f && At.Alpha == 1.0f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiBeamTest, "Bakunawa.UI.Beam", UiFlags)
bool FBakunawaUiBeamTest::RunTest(const FString&)
{
	using HudLogic::BeamSpan;
	float Top = 0.0f, Bottom = 0.0f;
	TestTrue(TEXT("a target below its marker gets a beam"), BeamSpan(300.0f, 520.0f, 900.0f, Top, Bottom));
	TestEqual(TEXT("from under the icon"), Top, 300.0f);
	TestEqual(TEXT("down to the ground"), Bottom, 520.0f);
	TestTrue(TEXT("a ground point below the screen"), BeamSpan(300.0f, 1400.0f, 900.0f, Top, Bottom));
	TestEqual(TEXT("stops at the screen's bottom"), Bottom, 900.0f);
	TestFalse(TEXT("too short to read: none"), BeamSpan(300.0f, 312.0f, 900.0f, Top, Bottom));
	TestFalse(TEXT("ground above the icon (looking down steeply): none"), BeamSpan(300.0f, 250.0f, 900.0f, Top, Bottom));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaUiCornerNameTest, "Bakunawa.UI.CornerName", UiFlags)
bool FBakunawaUiCornerNameTest::RunTest(const FString&)
{
	// Lola's corner line wears the story pages' red LOLA ribbon on the box's top edge, over the text column
	const FBox2D Box(FVector2D(20, 560), FVector2D(660, 700)), TextBox(FVector2D(148, 576), FVector2D(644, 684));
	const FBox2D R = HudLogic::CornerRibbon(Box, TextBox);
	TestTrue(TEXT("straddles the box's top edge"), R.Min.Y < Box.Min.Y && R.Max.Y > Box.Min.Y);
	TestTrue(TEXT("starts at the text column"), FMath::Abs(R.Min.X - TextBox.Min.X) <= 8.0);
	TestTrue(TEXT("clear of the shifted text"), R.Max.Y <= TextBox.Min.Y + HudLogic::CORNER_NAME_GAP);
	TestTrue(TEXT("wide enough for LOLA"), R.GetSize().X >= 100.0 && R.GetSize().Y >= 24.0);
	return true;
}

#endif
