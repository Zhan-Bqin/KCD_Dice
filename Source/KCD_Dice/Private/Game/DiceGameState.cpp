// KCD 骰子游戏 - 对局状态实现

#include "Game/DiceGameState.h"
#include "Net/UnrealNetwork.h"

ADiceGameState::ADiceGameState()
{
	TotalScores.Init(0, NumPlayers);
}

void ADiceGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ADiceGameState, TotalScores);
	DOREPLIFETIME(ADiceGameState, ActivePlayerIndex);
	DOREPLIFETIME(ADiceGameState, TurnScore);
	DOREPLIFETIME(ADiceGameState, Phase);
	DOREPLIFETIME(ADiceGameState, CurrentFaces);
	DOREPLIFETIME(ADiceGameState, SelectedMask);
	DOREPLIFETIME(ADiceGameState, TargetScore);
	DOREPLIFETIME(ADiceGameState, WinnerIndex);
}

int32 ADiceGameState::GetTotalScore(int32 PlayerIndex) const
{
	return TotalScores.IsValidIndex(PlayerIndex) ? TotalScores[PlayerIndex] : 0;
}

int32 ADiceGameState::GetDiceToRollCount() const
{
	// 全部骰子都已计分（热骰）→ 重掷全部 6 颗
	return CurrentFaces.Num() > 0 ? CurrentFaces.Num() : 6;
}