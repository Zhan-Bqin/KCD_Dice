// KCD 骰子游戏 - 概率表实现

#include "Dice/DiceProbabilityTable.h"
#include "Dice/DiceScoringEngine.h"

void FDiceProbabilityTable::Build()
{
	FDiceScoringEngine Engine;

	for (int32 N = 1; N <= KCD::MaxDiceCount; ++N)
	{
		int8 Counts[KCD::NumDiceFaces] = { 0 };
		int64 BustWeight = 0;
		int64 GainWeightedSum = 0;
		int64 TotalWeight = 0;

		EnumerateOutcomes(0, N, Counts, N, Engine, BustWeight, GainWeightedSum, TotalWeight);

		// TotalWeight 应等于 6^N
		Odds[N].BustProbability = static_cast<double>(BustWeight) / static_cast<double>(TotalWeight);
		Odds[N].ExpectedBestGain = static_cast<double>(GainWeightedSum) / static_cast<double>(TotalWeight);
	}

	bBuilt = true;
}

void FDiceProbabilityTable::EnumerateOutcomes(int32 FaceIndex, int32 Remaining, int8 Counts[KCD::NumDiceFaces],
	int32 TotalDice, FDiceScoringEngine& Engine,
	int64& OutBustWeight, int64& OutGainWeightedSum, int64& OutTotalWeight) const
{
	if (FaceIndex == KCD::NumDiceFaces - 1)
	{
		// 最后一个面值吃掉剩余数量，形成一个完整的计数向量
		Counts[FaceIndex] = static_cast<int8>(Remaining);

		// 该计数向量对应的排列数（多重组合权重）：TotalDice! / ∏ Counts[i]!
		int64 Weight = Factorial(TotalDice);
		for (int32 f = 0; f < KCD::NumDiceFaces; ++f)
		{
			Weight /= Factorial(Counts[f]);
		}

		// 展开成骰面数组供引擎求最优即时分
		TArray<int32> Faces;
		Faces.Reserve(TotalDice);
		for (int32 f = 0; f < KCD::NumDiceFaces; ++f)
		{
			for (int32 k = 0; k < Counts[f]; ++k)
			{
				Faces.Add(f + 1);
			}
		}

		const int32 BestGain = Engine.ComputeBestGain(Faces);
		OutTotalWeight += Weight;
		if (BestGain == 0)
		{
			OutBustWeight += Weight;
		}
		OutGainWeightedSum += Weight * BestGain;

		Counts[FaceIndex] = 0;
		return;
	}

	for (int32 C = 0; C <= Remaining; ++C)
	{
		Counts[FaceIndex] = static_cast<int8>(C);
		EnumerateOutcomes(FaceIndex + 1, Remaining - C, Counts, TotalDice, Engine,
			OutBustWeight, OutGainWeightedSum, OutTotalWeight);
	}
	Counts[FaceIndex] = 0;
}

int64 FDiceProbabilityTable::Factorial(int32 N)
{
	int64 Result = 1;
	for (int32 i = 2; i <= N; ++i)
	{
		Result *= i;
	}
	return Result;
}

const FDiceOdds& FDiceProbabilityTable::GetOdds(int32 NumDice) const
{
	checkf(bBuilt, TEXT("FDiceProbabilityTable::GetOdds - 请先调用 Build()"));
	checkf(NumDice >= 1 && NumDice <= KCD::MaxDiceCount, TEXT("NumDice 必须在 1~6 之间"));
	return Odds[NumDice];
}

double FDiceProbabilityTable::GetBustProbability(int32 NumDice) const
{
	return GetOdds(NumDice).BustProbability;
}

double FDiceProbabilityTable::GetExpectedBestGain(int32 NumDice) const
{
	return GetOdds(NumDice).ExpectedBestGain;
}

void FDiceProbabilityTable::DumpToLog() const
{
	if (!bBuilt)
	{
		UE_LOG(LogTemp, Warning, TEXT("[DiceProbabilityTable] 尚未 Build"));
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("[DiceProbabilityTable] 骰数 | 爆掉概率 | 期望即时分 | 未爆条件期望"));
	for (int32 N = 1; N <= KCD::MaxDiceCount; ++N)
	{
		const FDiceOdds& O = Odds[N];
		UE_LOG(LogTemp, Display, TEXT("  %d   | %7.4f%% | %9.2f | %9.2f"),
			N, O.BustProbability * 100.0, O.ExpectedBestGain, O.GetConditionalExpectedGain());
	}
}