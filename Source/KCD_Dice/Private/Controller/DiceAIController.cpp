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
	// 随机"思考"，让 AI 像个玩家（节奏可在 BP 子类配置）
	return AIRandom.FRandRange(ThinkDelayMin, ThinkDelayMax);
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
	// 防重入：勾选/确认链仍在执行时不再重新决策（避免重复勾选导致反选）
	if (GetWorldTimerManager().IsTimerActive(ActionTimerHandle)
		|| GetWorldTimerManager().IsTimerActive(ConfirmTimerHandle))
	{
		return;
	}

	FString Reason;
	PendingMask = Brain->DecideSelection(BuildContext(), AIRandom, Reason);
	UE_LOG(LogDiceAI, Log, TEXT("[AI决策-选骰] %s"), *Reason);
	GameMode->AddMatchLog(EDiceLogType::AI, FString::Printf(TEXT("AI 选骰：%s"), *Reason));
	if (PendingMask == 0)
	{
		return;
	}

	// 先宣布意图（信息流），再用一次性定时器链逐颗勾选
	ToggledMask = 0;
	GetWorldTimerManager().SetTimer(ActionTimerHandle, this, &ADiceAIController::ToggleNextDie,
		FMath::Max(DiceToggleInterval, 0.05f), false);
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
			// 一次性链：下一颗继续用同一句柄重新武装（非循环定时器，避免回调内清/设同句柄的迭代问题）
			GetWorldTimerManager().SetTimer(ActionTimerHandle, this, &ADiceAIController::ToggleNextDie,
				FMath::Max(DiceToggleInterval, 0.05f), false);
			return;
		}
	}

	// 全部勾选完毕，用独立句柄停顿后确认
	GetWorldTimerManager().SetTimer(ConfirmTimerHandle, this, &ADiceAIController::FinishSelection,
		FMath::Max(ConfirmDelay, 0.05f), false);
}

void ADiceAIController::FinishSelection()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS || !IsMyTurn() || GS->Phase != EDiceGamePhase::Selecting)
	{
		return;
	}
	if (!GameMode->ConfirmSelection())
	{
		// 确认失败（掩码异常等）：自愈，重新思考，避免永久卡在 Selecting
		UE_LOG(LogDiceAI, Warning, TEXT("[AI] 确认保留失败，重新思考"));
		ToggledMask = 0;
		PendingMask = 0;
		GetWorldTimerManager().SetTimer(ThinkTimerHandle, this, &ADiceAIController::ThinkSelection,
			ThinkDelay(), false);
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
	GameMode->AddMatchLog(EDiceLogType::AI, FString::Printf(TEXT("AI 决策：%s"), *Reason));

	// 两段式：先宣布（上方信息流），停顿后再执行，让玩家看清局势
	bPendingBank = bBank;
	GetWorldTimerManager().SetTimer(DecisionTimerHandle, this, &ADiceAIController::ExecuteBankOrReroll,
		FMath::Max(DecisionActionDelay, 0.05f), false);
}

void ADiceAIController::ExecuteBankOrReroll()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS || !IsMyTurn() || GS->Phase != EDiceGamePhase::BankOrReroll)
	{
		return;
	}
	if (bPendingBank)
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
	GetWorldTimerManager().ClearTimer(ConfirmTimerHandle);
	GetWorldTimerManager().ClearTimer(DecisionTimerHandle);
	PendingMask = 0;
	ToggledMask = 0;
}