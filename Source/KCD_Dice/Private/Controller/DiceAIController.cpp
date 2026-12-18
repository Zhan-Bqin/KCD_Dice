// KCD 骰子游戏 - AI 玩家控制器实现

#include "Controller/DiceAIController.h"
#include "Game/DiceGameModeBase.h"
#include "Game/DiceGameState.h"
#include "TimerManager.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogDiceAI, Log, All);

void ADiceAIController::InitAI(ADiceGameModeBase* InGameMode, int32 InPlayerIndex, EDiceAIDifficulty Difficulty)
{
	GameMode = InGameMode;
	PlayerIndex = InPlayerIndex;

	if (GameMode)
	{
		Brain = MakeUnique<FDiceAIBrain>(GameMode->GetProbabilityTable());
		Brain->SetDifficulty(Difficulty);
		AIRandom.GenerateNewSeed();

		GameMode->OnPhaseChanged.AddDynamic(this, &ADiceAIController::HandlePhaseChanged);
		UE_LOG(LogDiceAI, Log, TEXT("[AI] 玩家%d 就位，难度 %s"),
			PlayerIndex + 1, *StaticEnum<EDiceAIDifficulty>()->GetNameStringByValue(static_cast<int64>(Difficulty)));
	}
}

bool ADiceAIController::IsMyTurn() const
{
	if (!GameMode)
	{
		return false;
	}
	const ADiceGameState* GS = GameMode->GetDiceGameState();
	return GS && GS->ActivePlayerIndex == PlayerIndex && GS->Phase != EDiceGamePhase::GameOver;
}

FDiceAIContext ADiceAIController::BuildContext() const
{
	FDiceAIContext Context;
	if (const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr)
	{
		Context.CurrentFaces = GS->CurrentFaces;
		Context.TurnScore = GS->TurnScore;
		Context.MyTotal = GS->GetTotalScore(PlayerIndex);
		Context.OpponentTotal = GS->GetTotalScore(1 - PlayerIndex);
		Context.TargetScore = GS->TargetScore;
	}
	return Context;
}

float ADiceAIController::ThinkDelay() const
{
	// 0.8~1.5 秒随机"思考"，让 AI 像个玩家
	return AIRandom.FRandRange(0.8f, 1.5f);
}

void ADiceAIController::HandlePhaseChanged(EDiceGamePhase NewPhase)
{
	if (!GameMode)
	{
		return;
	}
	if (!IsMyTurn())
	{
		CancelPendingActions();
		return;
	}

	switch (NewPhase)
	{
	case EDiceGamePhase::Selecting:
		GetWorldTimerManager().SetTimer(ThinkTimerHandle, this, &ADiceAIController::ThinkSelection, ThinkDelay(), false);
		break;
	case EDiceGamePhase::BankOrReroll:
		GetWorldTimerManager().SetTimer(ThinkTimerHandle, this, &ADiceAIController::ThinkBankOrReroll, ThinkDelay(), false);
		break;
	case EDiceGamePhase::TurnEnd:
	case EDiceGamePhase::GameOver:
		CancelPendingActions();
		break;
	default:
		break;
	}
}

void ADiceAIController::ThinkSelection()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS || !IsMyTurn() || GS->Phase != EDiceGamePhase::Selecting || !Brain)
	{
		return;
	}

	FString Reason;
	PendingMask = Brain->DecideSelection(BuildContext(), AIRandom, Reason);
	UE_LOG(LogDiceAI, Log, TEXT("[AI决策-选骰] %s"), *Reason);
	if (PendingMask == 0)
	{
		return;
	}

	// 每 0.25 秒勾选一颗，模拟人类操作节奏
	ToggledMask = 0;
	GetWorldTimerManager().SetTimer(ActionTimerHandle, this, &ADiceAIController::ToggleNextDie, 0.25f, true, 0.0f);
}

void ADiceAIController::ToggleNextDie()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS || !IsMyTurn() || GS->Phase != EDiceGamePhase::Selecting)
	{
		CancelPendingActions();
		return;
	}

	for (int32 i = 0; i < GS->CurrentFaces.Num(); ++i)
	{
		const uint8 Bit = static_cast<uint8>(1 << i);
		if ((PendingMask & Bit) && !(ToggledMask & Bit))
		{
			ToggledMask |= Bit;
			GameMode->ToggleDiceSelection(i);
			return;
		}
	}

	// 全部勾选完毕，稍作停顿后确认
	GetWorldTimerManager().ClearTimer(ActionTimerHandle);
	GetWorldTimerManager().SetTimer(ActionTimerHandle, this, &ADiceAIController::FinishSelection, 0.4f, false);
}

void ADiceAIController::FinishSelection()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (GS && IsMyTurn() && GS->Phase == EDiceGamePhase::Selecting)
	{
		GameMode->ConfirmSelection();
	}
}

void ADiceAIController::ThinkBankOrReroll()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS || !IsMyTurn() || GS->Phase != EDiceGamePhase::BankOrReroll || !Brain)
	{
		return;
	}

	FString Reason;
	const bool bBank = Brain->DecideBankOrReroll(BuildContext(), GS->GetDiceToRollCount(), AIRandom, Reason);
	UE_LOG(LogDiceAI, Log, TEXT("[AI决策-落袋/续掷] %s"), *Reason);

	if (bBank)
	{
		GameMode->RequestBank();
	}
	else
	{
		GameMode->RequestReroll();
	}
}

void ADiceAIController::CancelPendingActions()
{
	GetWorldTimerManager().ClearTimer(ThinkTimerHandle);
	GetWorldTimerManager().ClearTimer(ActionTimerHandle);
	PendingMask = 0;
	ToggledMask = 0;
}