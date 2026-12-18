// KCD 骰子游戏 - AI 决策大脑实现

#include "Dice/DiceAIBrain.h"

FDiceAIBrain::FDiceAIBrain(const FDiceProbabilityTable& InTable)
	: Table(InTable)
{
}

void FDiceAIBrain::SetDifficulty(EDiceAIDifficulty Difficulty)
{
	Profile = GetProfileForDifficulty(Difficulty);
}

FDiceAIProfile FDiceAIBrain::GetProfileForDifficulty(EDiceAIDifficulty Difficulty)
{
	FDiceAIProfile Result;
	switch (Difficulty)
	{
	case EDiceAIDifficulty::Easy:
		Result.Caution = 1.2f;
		Result.MistakeChance = 0.25f;
		break;
	case EDiceAIDifficulty::Hard:
		Result.Caution = 0.95f;
		Result.MistakeChance = 0.0f;
		break;
	case EDiceAIDifficulty::Normal:
	default:
		Result.Caution = 1.0f;
		Result.MistakeChance = 0.08f;
		break;
	}
	return Result;
}

float FDiceAIBrain::GetAdjustedCaution(const FDiceAIContext& Context) const
{
	float Caution = Profile.Caution;

	// 落后更贪、领先更稳（按分差占目标分的比例线性修正）
	const float LeadRatio = static_cast<float>(Context.MyTotal - Context.OpponentTotal)
		/ FMath::Max(Context.TargetScore, 1);
	Caution *= FMath::Clamp(1.0f - LeadRatio, 0.5f, 1.5f);

	// 对手距目标分不足一个大回合的期望收益（约 800 分）且自己无法直接达标：
	// 背水一战，大幅降低风险厌恶
	constexpr int32 EndgameThreatThreshold = 800;
	if (Context.TargetScore - Context.OpponentTotal <= EndgameThreatThreshold
		&& Context.MyTotal + Context.TurnScore < Context.TargetScore)
	{
		Caution *= 0.25f;
	}
	return Caution;
}

double FDiceAIBrain::EvaluateContinuation(int32 LockedTurnScore, int32 DiceToRoll, float Caution) const
{
	if (DiceToRoll <= 0)
	{
		DiceToRoll = KCD::MaxDiceCount; // 热骰：重掷全部 6 颗
	}
	const double P = Table.GetBustProbability(DiceToRoll);
	const double E = Table.GetExpectedBestGain(DiceToRoll);

	// 风险中性 EV = (1-P)*(L+E)（爆掉记 0）；Caution 偏移额外放大/缩小爆掉损失
	return (1.0 - P) * (LockedTurnScore + E) - (Caution - 1.0) * P * LockedTurnScore;
}

uint8 FDiceAIBrain::DecideSelection(const FDiceAIContext& Context, FRandomStream& Random, FString& OutReason)
{
	const TArray<FDiceSelection> Selections = Engine.EnumerateSelections(Context.CurrentFaces);
	if (Selections.Num() == 0)
	{
		OutReason = TEXT("无合法保留组合（爆掉，由规则层处理）");
		return 0;
	}

	const float Caution = GetAdjustedCaution(Context);
	const int32 NumDice = Context.CurrentFaces.Num();

	// 对每个候选保留组合估值：max(落袋价值, 续掷期望)
	struct FCandidate
	{
		uint8 Mask;
		int32 Score;
		int32 Remaining;
		double Value;
	};
	TArray<FCandidate> Candidates;
	Candidates.Reserve(Selections.Num());

	for (const FDiceSelection& Sel : Selections)
	{
		const int32 Locked = Context.TurnScore + Sel.Score;
		int32 Remaining = NumDice - FMath::CountBits(static_cast<uint64>(Sel.Mask));
		if (Remaining == 0)
		{
			Remaining = KCD::MaxDiceCount; // 热骰续掷 = 重掷 6 颗
		}

		double Value;
		if (Context.MyTotal + Locked >= Context.TargetScore)
		{
			// 直接达标的落袋是必胜手，价值置顶
			Value = 1e9 + Sel.Score;
		}
		else
		{
			const double BankValue = Locked;
			const double ContinueValue = EvaluateContinuation(Locked, Remaining, Caution);
			Value = FMath::Max(BankValue, ContinueValue);
		}
		Candidates.Add({ Sel.Mask, Sel.Score, Remaining, Value });
	}

	Candidates.Sort([](const FCandidate& A, const FCandidate& B) { return A.Value > B.Value; });

	int32 ChosenIndex = 0;
	// 模拟人类犯错：一定概率改选第 2/3 优解
	if (Candidates.Num() > 1 && Random.FRand() < Profile.MistakeChance)
	{
		ChosenIndex = Random.RandRange(1, FMath::Min(2, Candidates.Num() - 1));
	}
	const FCandidate& Chosen = Candidates[ChosenIndex];

	OutReason = FString::Printf(
		TEXT("保留掩码%d +%d分 → 锁定%d 剩%d骰 P_bust=%.1f%% 价值=%.0f（候选%d个，Caution=%.2f）%s"),
		Chosen.Mask, Chosen.Score, Context.TurnScore + Chosen.Score, Chosen.Remaining,
		Table.GetBustProbability(Chosen.Remaining) * 100.0, Chosen.Value, Candidates.Num(), Caution,
		ChosenIndex > 0 ? TEXT(" [次优解：模拟犯错]") : TEXT(""));

	return Chosen.Mask;
}

bool FDiceAIBrain::DecideBankOrReroll(const FDiceAIContext& Context, int32 DiceToRoll, FRandomStream& Random, FString& OutReason)
{
	// 必胜落袋优先
	if (Context.MyTotal + Context.TurnScore >= Context.TargetScore)
	{
		OutReason = TEXT("落袋即达标获胜，直接落袋");
		return true;
	}

	const float Caution = GetAdjustedCaution(Context);
	const int32 RollCount = DiceToRoll > 0 ? DiceToRoll : KCD::MaxDiceCount;
	const double ContinueValue = EvaluateContinuation(Context.TurnScore, RollCount, Caution);
	const double BankValue = Context.TurnScore;

	bool bBank = ContinueValue <= BankValue;
	if (Random.FRand() < Profile.MistakeChance)
	{
		bBank = !bBank; // 模拟犯错：反向决策
		OutReason = FString::Printf(
			TEXT("回合分%d 剩%d骰 P_bust=%.1f%% 继续EV=%.0f vs 落袋%.0f → %s [模拟犯错反转]"),
			Context.TurnScore, RollCount, Table.GetBustProbability(RollCount) * 100.0,
			ContinueValue, BankValue, bBank ? TEXT("落袋") : TEXT("续掷"));
		return bBank;
	}

	OutReason = FString::Printf(
		TEXT("回合分%d 剩%d骰 P_bust=%.1f%% 继续EV=%.0f vs 落袋%.0f → %s（Caution=%.2f）"),
		Context.TurnScore, RollCount, Table.GetBustProbability(RollCount) * 100.0,
		ContinueValue, BankValue, bBank ? TEXT("落袋") : TEXT("续掷"), Caution);
	return bBank;
}