// KCD 骰子游戏 - 计分引擎（纯 C++）
//
// 计分规则（参考《天国：拯救》Farkle 变体）：
//   单颗 1 = 100，单颗 5 = 50
//   三条 1 = 1000，三条 N = N * 100
//   四条/五条/六条：在三条基础上每多一颗翻倍（四条 2 = 400，五条 2 = 800，六条 1 = 8000）
//   顺子 1-5 = 500，顺子 2-6 = 700，全顺 1-6 = 1500
//
// 实现方式：对"骰面计数向量"做带记忆化的递归拆分，
// 状态空间仅 7^6 = 117649，穷举/枚举均可瞬时完成。

#pragma once

#include "CoreMinimal.h"
#include "Dice/DiceTypes.h"

class KCD_DICE_API FDiceScoringEngine
{
public:
	FDiceScoringEngine();

	/** 骰面是否合法（1~6） */
	static bool IsValidFace(int32 Face);

	/** N 条同点数的计分：Count < 3 或参数非法时返回 0 */
	static int32 GetKindScore(int32 Face, int32 Count);

	/** 本次掷骰是否存在任意计分组合（false 即"爆掉"） */
	bool HasAnyScore(TArrayView<const int32> Faces);

	/**
	 * 评估一个"保留组合"：所选骰子必须能全部拆入计分组合。
	 * 返回最优拆分下的总分；无法全部计分时返回 KCD::InvalidScore(-1)。
	 * 例：{1,1,1,1} 返回 2000（按四条计，优于三条+单颗的 1100）。
	 */
	int32 EvaluateSelection(TArrayView<const int32> Faces);

	/**
	 * 本次掷骰可得的最大即时分（允许丢弃不计分的骰子）。
	 * 返回 0 表示爆掉。供 AI 与概率表使用。
	 */
	int32 ComputeBestGain(TArrayView<const int32> Faces);

	/** 枚举本次掷骰所有合法的保留组合（含分数），供玩家校验与 AI 决策 */
	TArray<FDiceSelection> EnumerateSelections(TArrayView<const int32> Faces);

	/** 掷 NumDice 颗均匀骰子（可播种随机流，保证可复现） */
	static TArray<int32> RollDice(int32 NumDice, FRandomStream& Random);

private:
	/** 记忆化数组大小：7^6（每面计数 0~6 的七进制编码） */
	static constexpr int32 MemoSize = 117649;
	static constexpr int32 MemoUnknown = MIN_int32;

	/**
	 * 递归求解计数向量的最优拆分。
	 * bAllowSkip = true：允许丢弃骰子（求最大即时分，爆掉为 0）；
	 * bAllowSkip = false：必须用完所有骰子（校验保留组合，非法为 -1）。
	 */
	int32 Solve(const int8 InCounts[KCD::NumDiceFaces], bool bAllowSkip);

	static int32 EncodeCounts(const int8 Counts[KCD::NumDiceFaces]);
	static bool ToCounts(TArrayView<const int32> Faces, int8 OutCounts[KCD::NumDiceFaces]);

	/** 两张记忆化表：精确拆分区 / 允许丢弃区 */
	TArray<int32> ExactMemo;
	TArray<int32> BestGainMemo;
};