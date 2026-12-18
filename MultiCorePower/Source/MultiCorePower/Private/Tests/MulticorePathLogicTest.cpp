#include "Misc/AutomationTest.h"
#include "MulticorePathLogic.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMulticoreOutletCapTest, "MultiCorePower.PathLogic.OutletAllowsOnlyOneMoreTrunk",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FMulticoreOutletCapTest::RunTest(const FString&)
{
    const FGuid BoxA = FGuid::NewGuid(), BoxB = FGuid::NewGuid(), BoxC = FGuid::NewGuid(), Outlet = FGuid::NewGuid();
    auto IsBox = [&](const FGuid& G) { return G == BoxA || G == BoxB || G == BoxC; };

    TArray<FMulticoreEdge> E;
    TestTrue(TEXT("first trunk to an empty outlet is legal"), MulticorePath::CheckNewSpan(BoxA, Outlet, E, IsBox) == EMulticoreReject::None);
    E.Add({FGuid::NewGuid(), BoxA, Outlet});
    TestTrue(TEXT("exactly one more trunk is legal"), MulticorePath::CheckNewSpan(Outlet, BoxB, E, IsBox) == EMulticoreReject::None);
    E.Add({FGuid::NewGuid(), Outlet, BoxB});
    TestTrue(TEXT("a third trunk on the same outlet is rejected"), MulticorePath::CheckNewSpan(Outlet, BoxC, E, IsBox) == EMulticoreReject::OutletFull);

    const FMulticorePathResult R = MulticorePath::Analyse(BoxA, E, IsBox);
    TestEqual(TEXT("A - outlet - B is a complete route"), R.State, EMulticoreRouteState::Complete);
    return true;
}

#endif
