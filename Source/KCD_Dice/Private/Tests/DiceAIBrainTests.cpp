// KCD 骰子游戏 - D3 AI 决策自动化测试
// 覆盖：必胜落袋、高风险落袋、低风险续掷、热骰贪婪、选骰合法性、同种子可复现

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Dice/DiceAIBrain.h"

#if WITH_DEV_AUTOMATION_TESTS

#define KCD_DICE_AI_TEST_FLAGS (EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

namespace
{
	FDiceAIContext MakeContext(int32 TurnScore, int32 MyTotal, int32 OpponentTotal, int32 TargetScore = 4000)
	{
		FDiceAIContext Context;
		Context.TurnScore = TurnScore;
		Context.MyTotal = MyTotal;
		Context.OpponentTotal = OpponentTotal;
		Context.TargetScore = TargetScore;
		return Context;
	}
}

// ---------- 落袋 / 续掷决策 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceAIBankTest, "KCD.Dice.AI.BankOrReroll", KCD_DICE_AI_TEST_FLAGS)
bool FDiceAIBankTest::RunTest(const FString& Parameters)
{
	FDiceProbabilityTable Table;
	Table.Build();
	FDiceAIBrain Brain(Table);
	Brain.SetDifficulty(EDiceAIDifficulty::Hard); // 无犯错率，决策确定
	FRandomStream Random(42);
	FString Reason;

	// 落袋即达标 → 必落袋
	FDiceAIContext WinCtx = MakeContext(150, 3900, 0);
	TestTrue(TEXT("落袋即获胜 → Bank"), Brain.DecideBankOrReroll(WinCtx, 2, Random, Reason));

	// 回合分 600 只剩 1 骰（P_bust=66.7%）→ 落袋
	FDiceAIContext RiskyCtx = MakeContext(600, 0, 0);
	TestTrue(TEXT("高回合分+1骰 → Bank"), Brain.DecideBankOrReroll(RiskyCtx, 1, Random, Reason));

	// 回合分 50 剩 6 骰（P_bust≈2%）→ 续掷
	FDiceAIContext SafeCtx = MakeContext(50, 0, 0);
	TestFalse(TEXT("低回合分+6骰 → Reroll"), Brain.DecideBankOrReroll(SafeCtx, 6, Random, Reason));

	// 热骰：回合分 1500 重掷 6 颗 → 续掷（爆掉率极低）
	FDiceAIContext HotCtx = MakeContext(1500, 0, 0);
	TestFalse(TEXT("热骰 1500 分 → Reroll"), Brain.DecideBankOrReroll(HotCtx, 0, Random, Reason));

	return true;
}

// ---------- 选骰决策 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceAISelectionTest, "KCD.Dice.AI.Selection", KCD_DICE_AI_TEST_FLAGS)
bool FDiceAISelectionTest::RunTest(const FString& Parameters)
{
	FDiceProbabilityTable Table;
	Table.Build();
	FDiceAIBrain Brain(Table);
	Brain.SetDifficulty(EDiceAIDifficulty::Hard);
	FDiceScoringEngine Engine;
	FRandomStream Random(42);
	FString Reason;

	// 唯一计分组合：三条 2，AI 必须选它
	FDiceAIContext Context = MakeContext(0, 0, 0);
	Context.CurrentFaces = { 2, 2, 2, 3, 4, 6 };
	const uint8 Mask = Brain.DecideSelection(Context, Random, Reason);
	TestNotEqual(TEXT("必须给出非空保留"), static_cast<int32>(Mask), 0);

	TArray<int32> Selected;
	for (int32 i = 0; i < Context.CurrentFaces.Num(); ++i)
	{
		if (Mask & (1 << i))
		{
			Selected.Add(Context.CurrentFaces[i]);
		}
	}
	TestEqual(TEXT("唯一合法组合为三条 2 = 200 分"), Engine.EvaluateSelection(Selected), 200);

	// 达标手优先：总分 3900 + 回合分 0，骰面 {1,5}，应选 1+5（150 分）直接达标
	FDiceAIContext WinCtx = MakeContext(0, 3900, 0);
	WinCtx.CurrentFaces = { 1, 5 };
	const uint8 WinMask = Brain.DecideSelection(WinCtx, Random, Reason);
	TestEqual(TEXT("达标手应保留全部两颗"), static_cast<int32>(WinMask), 0b11);

	return true;
}

// ---------- 同种子可复现 ----------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDiceAIDeterminismTest, "KCD.Dice.AI.Determinism", KCD_DICE_AI_TEST_FLAGS)
bool FDiceAIDeterminismTest::RunTest(const FString& Parameters)
{
	FDiceProbabilityTable Table;
	Table.Build();
	FRandomStream RandomA(777);
	FRandomStream RandomB(777);
	FString ReasonA, ReasonB;

	// 普通难度带犯错率，验证同种子下决策序列一致
	for (int32 i = 0; i < 20; ++i)
	{
		FDiceAIBrain BrainA(Table), BrainB(Table);
		BrainA.SetDifficulty(EDiceAIDifficulty::Normal);
		BrainB.SetDifficulty(EDiceAIDifficulty::Normal);

		FDiceAIContext Context = MakeContext(100 * i, 500, 800);
		Context.CurrentFaces = { 1, 1, 5, 2, 3, 6 };
		TestEqual(TEXT("同种子选骰一致"),
			static_cast<int32>(BrainA.DecideSelection(Context, RandomA, ReasonA)),
			static_cast<int32>(BrainB.DecideSelection(Context, RandomB, ReasonB)));
		TestEqual(TEXT("同种子落袋/续掷一致"),
			BrainA.DecideBankOrReroll(Context, 3, RandomA, ReasonA),
			BrainB.DecideBankOrReroll(Context, 3, RandomB, ReasonB));
	}
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS