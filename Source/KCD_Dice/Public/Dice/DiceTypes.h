// KCD 骰子游戏 - 基础类型定义（纯 C++，不依赖 UObject，便于单元测试）

#pragma once

#include "CoreMinimal.h"

namespace KCD
{
	/** 骰子面数（1~6） */
	constexpr int32 NumDiceFaces = 6;

	/** 单次掷骰的最大骰子数 */
	constexpr int32 MaxDiceCount = 6;

	/** 默认目标分数 */
	constexpr int32 DefaultTargetScore = 4000;

	/** 非法保留组合的标记分数（所选骰子无法全部计入计分组合） */
	constexpr int32 InvalidScore = -1;
}

/**
 * 一个合法的"保留组合"：用位掩码标记本次掷骰中被保留的骰子下标。
 * 例如 Mask = 0b000101 表示保留第 0、2 颗骰子。
 */
struct KCD_DICE_API FDiceSelection
{
	/** 保留骰子的位掩码（bit i = 保留第 i 颗） */
	uint8 Mask = 0;

	/** 该组合的计分 */
	int32 Score = 0;

	bool Contains(int32 DiceIndex) const
	{
		return (Mask & (1 << DiceIndex)) != 0;
	}

	TArray<int32> GetIndices() const
	{
		TArray<int32> Indices;
		for (int32 i = 0; i < KCD::MaxDiceCount; ++i)
		{
			if (Contains(i))
			{
				Indices.Add(i);
			}
		}
		return Indices;
	}
};

/**
 * 某个剩余骰子数量下的概率统计（由 FDiceProbabilityTable 穷举预计算）。
 */
struct KCD_DICE_API FDiceOdds
{
	/** 爆掉概率：掷出后不存在任何计分组合的概率 */
	double BustProbability = 0.0;

	/** 单次掷骰"最优保留组合"得分的期望（爆掉记 0 分） */
	double ExpectedBestGain = 0.0;

	/** 未爆掉条件下的期望得分 = ExpectedBestGain / (1 - BustProbability) */
	double GetConditionalExpectedGain() const
	{
		return BustProbability < 1.0 ? ExpectedBestGain / (1.0 - BustProbability) : 0.0;
	}
};