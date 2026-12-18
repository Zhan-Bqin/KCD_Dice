// KCD 骰子游戏 - D1 自动化测试
// 覆盖：计分表全规则、非法组合、爆掉判定、最优即时分、组合枚举、概率表、掷骰可复现性
// 运行方式：编辑器 Session Frontend → Automation → 勾选 KCD.Dice 分组

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Dice/DiceScoringEngine.h"
#include "Dice/DiceProbabilityTable.h"

#if WITH_DEV_AUTOMATION_TESTS

// UE 5.5+：EAutomationTestFlags 为 enum class，上下文掩码使用全局常量
#define KCD_DICE_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

// ---------- 单颗计分 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceSinglesTest, "KCD.Dice.Scoring.Singles", KCD_DICE_TEST_FLAGS)
bool FDiceSinglesTest::RunTest(const FString& Parameters)
{
	FDiceScoringEngine Engine;

	TestEqual(TEXT("单颗 1 = 100"), Engine.EvaluateSelection(TArray<int32>{1}), 100);
	TestEqual(TEXT("单颗 5 = 50"), Engine.EvaluateSelection(TArray<int32>{5}), 50);
	TestEqual(TEXT("1+5 = 150"), Engine.EvaluateSelection(TArray<int32>{1, 5}), 150);
	TestEqual(TEXT("1+1+5 = 250"), Engine.EvaluateSelection(TArray<int32>{1, 1, 5}), 250);

	TestEqual(TEXT("单颗 2 非法"), Engine.EvaluateSelection(TArray<int32>{2}), KCD::InvalidScore);
	TestEqual(TEXT("2,3,4,6 非法"), Engine.EvaluateSelection(TArray<int32>{2, 3, 4, 6}), KCD::InvalidScore);
	TestEqual(TEXT("1,2 非法（2 无法计分）"), Engine.EvaluateSelection(TArray<int32>{1, 2}), KCD::InvalidScore);
	return true;
}

// ---------- N 条计分 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceKindsTest, "KCD.Dice.Scoring.Kinds", KCD_DICE_TEST_FLAGS)
bool FDiceKindsTest::RunTest(const FString& Parameters)
{
	FDiceScoringEngine Engine;

	TestEqual(TEXT("三条 1 = 1000"), Engine.EvaluateSelection(TArray<int32>{1, 1, 1}), 1000);
	for (int32 Face = 2; Face <= 6; ++Face)
	{
		TestEqual(*FString::Printf(TEXT("三条 %d = %d"), Face, Face * 100),
			Engine.EvaluateSelection(TArray<int32>{Face, Face, Face}), Face * 100);
	}

	TestEqual(TEXT("四条 2 = 400"), Engine.EvaluateSelection(TArray<int32>{2, 2, 2, 2}), 400);
	TestEqual(TEXT("五条 2 = 800"), Engine.EvaluateSelection(TArray<int32>{2, 2, 2, 2, 2}), 800);
	TestEqual(TEXT("六条 2 = 1600"), Engine.EvaluateSelection(TArray<int32>{2, 2, 2, 2, 2, 2}), 1600);
	TestEqual(TEXT("四条 1 = 2000（优于三条+单颗 1100）"), Engine.EvaluateSelection(TArray<int32>{1, 1, 1, 1}), 2000);
	TestEqual(TEXT("六条 1 = 8000"), Engine.EvaluateSelection(TArray<int32>{1, 1, 1, 1, 1, 1}), 8000);

	TestEqual(TEXT("对子非法"), Engine.EvaluateSelection(TArray<int32>{2, 2}), KCD::InvalidScore);
	return true;
}

// ---------- 顺子计分 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceStraightsTest, "KCD.Dice.Scoring.Straights", KCD_DICE_TEST_FLAGS)
bool FDiceStraightsTest::RunTest(const FString& Parameters)
{
	FDiceScoringEngine Engine;

	TestEqual(TEXT("顺子 1-5 = 500"), Engine.EvaluateSelection(TArray<int32>{1, 2, 3, 4, 5}), 500);
	TestEqual(TEXT("顺子 2-6 = 700"), Engine.EvaluateSelection(TArray<int32>{2, 3, 4, 5, 6}), 700);
	TestEqual(TEXT("全顺 1-6 = 1500（乱序输入）"), Engine.EvaluateSelection(TArray<int32>{6, 3, 1, 5, 2, 4}), 1500);
	return true;
}

// ---------- 混合组合与最优拆分 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceMixedTest, "KCD.Dice.Scoring.Mixed", KCD_DICE_TEST_FLAGS)
bool FDiceMixedTest::RunTest(const FString& Parameters)
{
	FDiceScoringEngine Engine;

	TestEqual(TEXT("111+55 = 1100"), Engine.EvaluateSelection(TArray<int32>{1, 1, 1, 5, 5}), 1100);
	TestEqual(TEXT("222+333 = 500"), Engine.EvaluateSelection(TArray<int32>{2, 2, 2, 3, 3, 3}), 500);
	TestEqual(TEXT("1111+55 = 2100"), Engine.EvaluateSelection(TArray<int32>{1, 1, 1, 1, 5, 5}), 2100);
	TestEqual(TEXT("555+1 = 600"), Engine.EvaluateSelection(TArray<int32>{5, 5, 5, 1}), 600);
	TestEqual(TEXT("111+222 = 1200"), Engine.EvaluateSelection(TArray<int32>{1, 1, 1, 2, 2, 2}), 1200);
	TestEqual(TEXT("115522 非法（对 2 无法计分）"), Engine.EvaluateSelection(TArray<int32>{1, 1, 5, 5, 2, 2}), KCD::InvalidScore);
	return true;
}

// ---------- 爆掉判定 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceBustTest, "KCD.Dice.Scoring.Bust", KCD_DICE_TEST_FLAGS)
bool FDiceBustTest::RunTest(const FString& Parameters)
{
	FDiceScoringEngine Engine;

	TestFalse(TEXT("223346 爆掉"), Engine.HasAnyScore(TArray<int32>{2, 2, 3, 3, 4, 6}));
	TestFalse(TEXT("234623 爆掉"), Engine.HasAnyScore(TArray<int32>{2, 3, 4, 6, 2, 3}));
	TestFalse(TEXT("单颗 3 爆掉"), Engine.HasAnyScore(TArray<int32>{3}));

	TestTrue(TEXT("含 1 不爆"), Engine.HasAnyScore(TArray<int32>{1, 2, 3, 4, 6, 6}));
	TestTrue(TEXT("三条 2 不爆"), Engine.HasAnyScore(TArray<int32>{2, 2, 2, 3, 4, 6}));
	TestTrue(TEXT("顺子 2-6 不爆"), Engine.HasAnyScore(TArray<int32>{2, 3, 4, 5, 6, 2}));
	return true;
}

// ---------- 最大即时分（允许丢弃不计分骰） ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceBestGainTest, "KCD.Dice.Scoring.BestGain", KCD_DICE_TEST_FLAGS)
bool FDiceBestGainTest::RunTest(const FString& Parameters)
{
	FDiceScoringEngine Engine;

	TestEqual(TEXT("122253 最优 = 200+100+50 = 350"), Engine.ComputeBestGain(TArray<int32>{1, 2, 2, 2, 5, 3}), 350);
	TestEqual(TEXT("111155 最优 = 2100"), Engine.ComputeBestGain(TArray<int32>{1, 1, 1, 1, 5, 5}), 2100);
	TestEqual(TEXT("全顺最优 = 1500"), Engine.ComputeBestGain(TArray<int32>{1, 2, 3, 4, 5, 6}), 1500);
	TestEqual(TEXT("115522 最优 = 300（丢弃对 2）"), Engine.ComputeBestGain(TArray<int32>{1, 1, 5, 5, 2, 2}), 300);
	TestEqual(TEXT("爆掉 = 0"), Engine.ComputeBestGain(TArray<int32>{2, 2, 3, 3, 4, 6}), 0);
	return true;
}

// ---------- 保留组合枚举 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceEnumerateTest, "KCD.Dice.Scoring.Enumerate", KCD_DICE_TEST_FLAGS)
bool FDiceEnumerateTest::RunTest(const FString& Parameters)
{
	FDiceScoringEngine Engine;

	// {1,5}：留 1（100）、留 5（50）、留 1+5（150），共 3 种
	const TArray<FDiceSelection> Selections = Engine.EnumerateSelections(TArray<int32>{1, 5});
	TestEqual(TEXT("{1,5} 共 3 种合法组合"), Selections.Num(), 3);
	for (const FDiceSelection& Sel : Selections)
	{
		switch (Sel.Mask)
		{
		case 0b01: TestEqual(TEXT("留第 0 颗 = 100"), Sel.Score, 100); break;
		case 0b10: TestEqual(TEXT("留第 1 颗 = 50"), Sel.Score, 50); break;
		case 0b11: TestEqual(TEXT("留两颗 = 150"), Sel.Score, 150); break;
		default: AddError(TEXT("出现意外掩码")); break;
		}
	}

	TestEqual(TEXT("{2,3} 无合法组合"), Engine.EnumerateSelections(TArray<int32>{2, 3}).Num(), 0);
	TestEqual(TEXT("{1,1} 共 3 种（两颗同点但下标不同）"), Engine.EnumerateSelections(TArray<int32>{1, 1}).Num(), 3);
	return true;
}

// ---------- 概率表 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceProbabilityTest, "KCD.Dice.Probability", KCD_DICE_TEST_FLAGS)
bool FDiceProbabilityTest::RunTest(const FString& Parameters)
{
	FDiceProbabilityTable Table;
	Table.Build();
	TestTrue(TEXT("Build 完成"), Table.IsBuilt());

	// 解析解对照：
	// 1 颗：无 1/5 即爆 → 4/6
	// 2 颗：两颗都非 1/5 → (4/6)^2 = 4/9
	// 3 颗：全非 1/5 且无三条 → (4^3 - 4) / 6^3 = 60/216
	TestTrue(TEXT("P_bust(1) = 4/6"), FMath::IsNearlyEqual(Table.GetBustProbability(1), 4.0 / 6.0, 1e-9));
	TestTrue(TEXT("P_bust(2) = 4/9"), FMath::IsNearlyEqual(Table.GetBustProbability(2), 4.0 / 9.0, 1e-9));
	TestTrue(TEXT("P_bust(3) = 60/216"), FMath::IsNearlyEqual(Table.GetBustProbability(3), 60.0 / 216.0, 1e-9));

	// 1 颗期望即时分 = (100 + 50) / 6 = 25
	TestTrue(TEXT("E_gain(1) = 25"), FMath::IsNearlyEqual(Table.GetExpectedBestGain(1), 25.0, 1e-9));

	for (int32 N = 1; N <= 6; ++N)
	{
		const double P = Table.GetBustProbability(N);
		TestTrue(*FString::Printf(TEXT("P_bust(%d) 在 (0,1) 内"), N), P > 0.0 && P < 1.0);
		TestTrue(*FString::Printf(TEXT("E_gain(%d) > 0"), N), Table.GetExpectedBestGain(N) > 0.0);
		if (N > 1)
		{
			TestTrue(*FString::Printf(TEXT("P_bust(%d) < P_bust(%d) 单调递减"), N, N - 1),
				P < Table.GetBustProbability(N - 1));
		}
	}
	TestTrue(TEXT("P_bust(6) < 10%"), Table.GetBustProbability(6) < 0.1);

	Table.DumpToLog();
	return true;
}

// ---------- 掷骰可复现性 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceRollTest, "KCD.Dice.Roll", KCD_DICE_TEST_FLAGS)
bool FDiceRollTest::RunTest(const FString& Parameters)
{
	FRandomStream RandomA(1234);
	FRandomStream RandomB(1234);

	for (int32 NumDice = 1; NumDice <= 6; ++NumDice)
	{
		const TArray<int32> RollA = FDiceScoringEngine::RollDice(NumDice, RandomA);
		const TArray<int32> RollB = FDiceScoringEngine::RollDice(NumDice, RandomB);
		TestEqual(TEXT("骰子数量正确"), RollA.Num(), NumDice);
		TestTrue(TEXT("相同种子结果一致"), RollA == RollB);
		for (const int32 Face : RollA)
		{
			TestTrue(TEXT("骰面在 1~6"), FDiceScoringEngine::IsValidFace(Face));
		}
	}

	TestEqual(TEXT("非法骰数返回空"), FDiceScoringEngine::RollDice(0, RandomA).Num(), 0);
	TestEqual(TEXT("非法骰数返回空"), FDiceScoringEngine::RollDice(7, RandomA).Num(), 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS