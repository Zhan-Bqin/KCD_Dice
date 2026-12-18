// KCD 骰子游戏 - 计分引擎实现

#include "Dice/DiceScoringEngine.h"

FDiceScoringEngine::FDiceScoringEngine()
{
	ExactMemo.Init(MemoUnknown, MemoSize);
	BestGainMemo.Init(MemoUnknown, MemoSize);
}

bool FDiceScoringEngine::IsValidFace(int32 Face)
{
	return Face >= 1 && Face <= KCD::NumDiceFaces;
}

int32 FDiceScoringEngine::GetKindScore(int32 Face, int32 Count)
{
	if (!IsValidFace(Face) || Count < 3 || Count > KCD::MaxDiceCount)
	{
		return 0;
	}
	// 三条 1 = 1000，三条 N = N * 100；每多一颗翻倍
	const int32 Base = (Face == 1) ? 1000 : Face * 100;
	return Base << (Count - 3);
}

bool FDiceScoringEngine::ToCounts(TArrayView<const int32> Faces, int8 OutCounts[KCD::NumDiceFaces])
{
	if (Faces.Num() > KCD::MaxDiceCount)
	{
		return false;
	}
	FMemory::Memzero(OutCounts, KCD::NumDiceFaces * sizeof(int8));
	for (const int32 Face : Faces)
	{
		if (!IsValidFace(Face))
		{
			return false;
		}
		++OutCounts[Face - 1];
	}
	return true;
}

int32 FDiceScoringEngine::EncodeCounts(const int8 Counts[KCD::NumDiceFaces])
{
	// 七进制编码：每面计数 0~6，键值范围 [0, 7^6)
	int32 Key = 0;
	for (int32 i = KCD::NumDiceFaces - 1; i >= 0; --i)
	{
		Key = Key * 7 + Counts[i];
	}
	return Key;
}

int32 FDiceScoringEngine::Solve(const int8 InCounts[KCD::NumDiceFaces], bool bAllowSkip)
{
	const int32 Key = EncodeCounts(InCounts);
	TArray<int32>& Memo = bAllowSkip ? BestGainMemo : ExactMemo;
	if (Memo[Key] != MemoUnknown)
	{
		return Memo[Key];
	}

	int8 Counts[KCD::NumDiceFaces];
	FMemory::Memcpy(Counts, InCounts, sizeof(Counts));

	int32 Total = 0;
	for (int32 i = 0; i < KCD::NumDiceFaces; ++i)
	{
		Total += Counts[i];
	}

	int32 Best;
	if (Total == 0)
	{
		Best = 0;
	}
	else
	{
		// 允许丢弃时至少可得 0 分；精确模式下暂记非法，找到合法拆分才更新
		Best = bAllowSkip ? 0 : KCD::InvalidScore;
	}

	auto Combine = [&](int32 GroupScore, int32 SubResult)
	{
		if (SubResult != KCD::InvalidScore)
		{
			Best = FMath::Max(Best, GroupScore + SubResult);
		}
	};

	if (Total > 0)
	{
		// 1) 丢弃一颗不计分骰子（仅最大即时分模式；按面值去重即可覆盖所有子多重集）
		if (bAllowSkip)
		{
			for (int32 f = 0; f < KCD::NumDiceFaces; ++f)
			{
				if (Counts[f] > 0)
				{
					--Counts[f];
					Combine(0, Solve(Counts, true));
					++Counts[f];
				}
			}
		}

		// 2) 单颗 1 = 100
		if (Counts[0] > 0)
		{
			--Counts[0];
			Combine(100, Solve(Counts, bAllowSkip));
			++Counts[0];
		}

		// 3) 单颗 5 = 50
		if (Counts[4] > 0)
		{
			--Counts[4];
			Combine(50, Solve(Counts, bAllowSkip));
			++Counts[4];
		}

		// 4) N 条（N >= 3）
		for (int32 f = 0; f < KCD::NumDiceFaces; ++f)
		{
			for (int32 K = 3; K <= Counts[f]; ++K)
			{
				Counts[f] -= K;
				Combine(GetKindScore(f + 1, K), Solve(Counts, bAllowSkip));
				Counts[f] += K;
			}
		}

		// 5) 顺子：1-5 = 500，2-6 = 700，1-6 = 1500
		auto TryStraight = [&](int32 FirstFace, int32 LastFace, int32 StraightScore)
		{
			for (int32 f = FirstFace; f <= LastFace; ++f)
			{
				if (Counts[f] == 0)
				{
					return;
				}
			}
			for (int32 f = FirstFace; f <= LastFace; ++f)
			{
				--Counts[f];
			}
			Combine(StraightScore, Solve(Counts, bAllowSkip));
			for (int32 f = FirstFace; f <= LastFace; ++f)
			{
				++Counts[f];
			}
		};
		TryStraight(0, 4, 500);
		TryStraight(1, 5, 700);
		TryStraight(0, 5, 1500);
	}

	Memo[Key] = Best;
	return Best;
}

bool FDiceScoringEngine::HasAnyScore(TArrayView<const int32> Faces)
{
	int8 Counts[KCD::NumDiceFaces];
	if (!ToCounts(Faces, Counts))
	{
		return false;
	}
	// 所有计分组合分数均为正，最大即时分 > 0 等价于存在计分组合
	return Solve(Counts, true) > 0;
}

int32 FDiceScoringEngine::EvaluateSelection(TArrayView<const int32> Faces)
{
	int8 Counts[KCD::NumDiceFaces];
	if (!ToCounts(Faces, Counts))
	{
		return KCD::InvalidScore;
	}
	return Solve(Counts, false);
}

int32 FDiceScoringEngine::ComputeBestGain(TArrayView<const int32> Faces)
{
	int8 Counts[KCD::NumDiceFaces];
	if (!ToCounts(Faces, Counts))
	{
		return 0;
	}
	return Solve(Counts, true);
}

TArray<FDiceSelection> FDiceScoringEngine::EnumerateSelections(TArrayView<const int32> Faces)
{
	TArray<FDiceSelection> Selections;
	const int32 NumDice = Faces.Num();
	if (NumDice == 0 || NumDice > KCD::MaxDiceCount)
	{
		return Selections;
	}

	// 最多 6 颗骰子，穷举全部非空子集（63 个），共享记忆化表开销极低
	const int32 MaskCount = 1 << NumDice;
	for (int32 Mask = 1; Mask < MaskCount; ++Mask)
	{
		TArray<int32> Subset;
		Subset.Reserve(NumDice);
		for (int32 i = 0; i < NumDice; ++i)
		{
			if (Mask & (1 << i))
			{
				Subset.Add(Faces[i]);
			}
		}
		const int32 Score = EvaluateSelection(Subset);
		if (Score != KCD::InvalidScore)
		{
			FDiceSelection Selection;
			Selection.Mask = static_cast<uint8>(Mask);
			Selection.Score = Score;
			Selections.Add(Selection);
		}
	}
	return Selections;
}

TArray<int32> FDiceScoringEngine::RollDice(int32 NumDice, FRandomStream& Random)
{
	TArray<int32> Faces;
	if (NumDice < 1 || NumDice > KCD::MaxDiceCount)
	{
		return Faces;
	}
	Faces.Reserve(NumDice);
	for (int32 i = 0; i < NumDice; ++i)
	{
		Faces.Add(Random.RandRange(1, KCD::NumDiceFaces));
	}
	return Faces;
}