// KCD 骰子游戏 - AI 期望值决策大脑（纯 C++，可单测）
//
// 决策模型（单步期望值 + 局面修正）：
//   继续价值 = (1 - P_bust(r)) * (L + E_gain(r)) - (Caution - 1) * P_bust(r) * L
//   其中 L 为锁定后的回合分，r 为续掷骰数，P_bust / E_gain 来自预计算概率表。
//   Caution = 1 风险中性；>1 厌恶风险（保守），<1 低估风险（赌徒）。
//
// 局面修正：落后更贪、领先更稳、对手逼近赛点时背水一战；
// 难度差异 = 风险系数 + 一定概率选次优解（模拟人类犯错，而非数值作弊）。

#pragma once

#include "CoreMinimal.h"
#include "Dice/DiceTypes.h"
#include "Dice/DiceScoringEngine.h"
#include "Dice/DiceProbabilityTable.h"
#include "DiceAIBrain.generated.h"

UENUM(BlueprintType)
enum class EDiceAIDifficulty : uint8
{
	Easy	UMETA(DisplayName = "简单"),
	Normal	UMETA(DisplayName = "普通"),
	Hard	UMETA(DisplayName = "困难")
};

/** AI 性格参数 */
struct KCD_DICE_API FDiceAIProfile
{
	/** 风险厌恶系数：1 = 风险中性，>1 保守，<1 贪婪 */
	float Caution = 1.0f;

	/** 犯错的概率：以此概率放弃最优解，改选次优解 */
	float MistakeChance = 0.0f;
};

/** 决策所需的局面快照 */
struct KCD_DICE_API FDiceAIContext
{
	TArray<int32> CurrentFaces;
	int32 TurnScore = 0;
	int32 MyTotal = 0;
	int32 OpponentTotal = 0;
	int32 TargetScore = KCD::DefaultTargetScore;
};

class KCD_DICE_API FDiceAIBrain
{
public:
	explicit FDiceAIBrain(const FDiceProbabilityTable& InTable);

	void SetDifficulty(EDiceAIDifficulty Difficulty);
	static FDiceAIProfile GetProfileForDifficulty(EDiceAIDifficulty Difficulty);

	/**
	 * Selecting 阶段：枚举所有合法保留组合，选期望价值最高者。
	 * 返回保留位掩码；OutReason 输出决策依据（供日志与评审展示）。
	 */
	uint8 DecideSelection(const FDiceAIContext& Context, FRandomStream& Random, FString& OutReason);

	/**
	 * BankOrReroll 阶段：比较落袋价值与续掷期望。
	 * 返回 true = 落袋，false = 续掷。
	 */
	bool DecideBankOrReroll(const FDiceAIContext& Context, int32 DiceToRoll, FRandomStream& Random, FString& OutReason);

private:
	/** 结合领先/落后与赛点威胁修正风险系数 */
	float GetAdjustedCaution(const FDiceAIContext& Context) const;

	/** 续掷的单步期望价值（DiceToRoll = 0 视为热骰重掷 6 颗） */
	double EvaluateContinuation(int32 LockedTurnScore, int32 DiceToRoll, float Caution) const;

	FDiceScoringEngine Engine;
	const FDiceProbabilityTable& Table;
	FDiceAIProfile Profile;
};