// Automation tests for the look: pack assets, dressing layout. Run: Tools/run.ps1 -Tests -Filter Bakunawa.Look
#include "Misc/AutomationTest.h"
#include "Look.h"

#if WITH_AUTOMATION_TESTS

static constexpr EAutomationTestFlags LookTestFlags =
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter;

// Every pack asset the game loads by path must exist (a typo or a moved asset shows up here, not as a grey hole).
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBakunawaLookAssetsLoad, "Bakunawa.Look.AssetsLoad", LookTestFlags)
bool FBakunawaLookAssetsLoad::RunTest(const FString&)
{
	TestTrue(TEXT("the list is not empty"), UE_ARRAY_COUNT(Look::All) > 0);
	for (const TCHAR* Path : Look::All)
	{
		TestNotNull(FString::Printf(TEXT("loads %s"), Path), LoadObject<UObject>(nullptr, Path));
	}
	return true;
}

#endif
