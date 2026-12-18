// KCD 骰子游戏 - 爆掉概率与期望得分预计算表
//
// 对 n = 1..6 颗骰子穷举全部 6^n 种结果（按"计数向量 + 多重组合权重"
// 等价压缩，实际仅需枚举数百个状态），得到：
//   - 精确爆掉概率 P_bust(n)
//   - 最优保留组合得分的期望 E_gain(n)
// 这是 AI 期望值决策（D3）的数据基础。

#pragma once

#include "CoreMinimal.h"
#include "Dice/DiceTypes.h"

class FDiceScoringEngine;

class KCD_DICE_API FDiceProbabilityTable
{
public:
	/** 穷举预计算，启动时调用一次（毫秒级） */
	void Build();

	bool IsBuilt() const { return bBuilt; }

	/** NumDice 取值 1~6 */
	const FDiceOdds& GetOdds(int32 NumDice) const;

	double GetBustProbability(int32 NumDice) const;
	double GetExpectedBestGain(int32 NumDice) const;

	/** 将概率表打印到日志（调试用） */
	void DumpToLog() const;

private:
	/** 递归枚举计数向量：Counts[i] 为面值 i+1 的骰子数量 */
	void EnumerateOutcomes(int32 FaceIndex, int32 Remaining, int8 Counts[KCD::NumDiceFaces],
		int32 TotalDice, FDiceScoringEngine& Engine,
		int64& OutBustWeight, int64& OutGainWeightedSum, int64& OutTotalWeight) const;

	static int64 Factorial(int32 N);

	/** 下标 1~6 有效，0 号位不使用 */
	FDiceOdds Odds[KCD::MaxDiceCount + 1];
	bool bBuilt = false;
};