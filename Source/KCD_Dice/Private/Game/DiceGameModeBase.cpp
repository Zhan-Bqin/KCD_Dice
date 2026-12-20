// KCD 骰子游戏 - 权威回合状态机实现

#include "Game/DiceGameModeBase.h"
#include "Controller/DicePlayerController.h"
#include "Controller/DiceAIController.h"
#include "Dice/DiceTableDirector.h"
#include "UI/DiceMainMenuWidget.h"
#include "UI/DiceGameWidget.h"
#include "UI/DiceResultWidget.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogDice, Log, All);

ADiceGameModeBase::ADiceGameModeBase()
{
	GameStateClass = ADiceGameState::StaticClass();
	PlayerControllerClass = ADicePlayerController::StaticClass();
	AIControllerClass = ADiceAIController::StaticClass();
	TableDirectorClass = ADiceTableDirector::StaticClass();
	MainMenuWidgetClass = UDiceMainMenuWidget::StaticClass();
	GameWidgetClass = UDiceGameWidget::StaticClass();
	ResultWidgetClass = UDiceResultWidget::StaticClass();
	// 桌游无需 Pawn，输入全部走 UI / 键盘意图接口
	DefaultPawnClass = nullptr;
}

void ADiceGameModeBase::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	ProbabilityTable.Build();
	ProbabilityTable.DumpToLog();

	Random.Initialize(RandomSeed != 0 ? RandomSeed : static_cast<int32>(FPlatformTime::Cycles64()));
	UE_LOG(LogDice, Log, TEXT("[Init] 目标分 %d，随机种子 %d"), TargetScore, Random.GetInitialSeed());
}

void ADiceGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	if (ADiceGameState* GS = GetDiceGameState())
	{
		GS->TargetScore = TargetScore;
	}

	// 生成 AI 对手（执掌玩家2），与人类走相同意图接口
	if (bEnableAI && AIControllerClass)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AIController = GetWorld()->SpawnActor<ADiceAIController>(AIControllerClass, SpawnParams);
		if (AIController)
		{
			AIController->InitAI(this, 1, AIDifficulty);
		}
	}

	// 生成牌桌表现导演（桌面/骰子/相机）
	// 牌桌表现导演：优先使用关卡中预放置的实例（资产模式在实例上配置），否则自动生成
	if (TableDirectorClass)
	{
		for (TActorIterator<ADiceTableDirector> It(GetWorld()); It; ++It)
		{
			TableDirector = *It;
			break;
		}
		if (!TableDirector)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			TableDirector = GetWorld()->SpawnActor<ADiceTableDirector>(TableDirectorClass, SpawnParams);
		}
		if (TableDirector)
		{
			TableDirector->InitTable(this);
		}
	}

	// 对局由主菜单"开始游戏"（StartMatch）触发，此处不再自动开始
}

void ADiceGameModeBase::StartMatch()
{
	const ADiceGameState* GS = GetDiceGameState();
	if (GS && GS->Phase == EDiceGamePhase::WaitingToStart)
	{
		StartTurn();
	}
}

ADiceGameState* ADiceGameModeBase::GetDiceGameState() const
{
	return GetGameState<ADiceGameState>();
}

void ADiceGameModeBase::AddMatchLog(EDiceLogType InLogType, const FString& Line)
{
	OnMatchLog.Broadcast(InLogType, Line);
}

FString ADiceGameModeBase::GetPlayerName(int32 PlayerIndex) const
{
	if (PlayerIndex == 0)
	{
		return TEXT("你");
	}
	return bEnableAI ? TEXT("AI") : TEXT("玩家2");
}

void ADiceGameModeBase::SetPhase(EDiceGamePhase NewPhase)
{
	if (ADiceGameState* GS = GetDiceGameState())
	{
		GS->Phase = NewPhase;
	}
	UE_LOG(LogDice, Log, TEXT("[阶段] %s"), *StaticEnum<EDiceGamePhase>()->GetNameStringByValue(static_cast<int64>(NewPhase)));
	OnPhaseChanged.Broadcast(NewPhase);
}

void ADiceGameModeBase::StartTurn()
{
	ADiceGameState* GS = GetDiceGameState();
	if (!GS || GS->Phase == EDiceGamePhase::GameOver)
	{
		return;
	}
	GS->TurnScore = 0;
	GS->SelectedMask = 0;
	UE_LOG(LogDice, Log, TEXT("========== 玩家%d 的回合（总分 %d / %d） =========="),
		GS->ActivePlayerIndex + 1, GS->GetTotalScore(GS->ActivePlayerIndex), GS->TargetScore);
	AddMatchLog(EDiceLogType::System, FString::Printf(TEXT("—— %s 的回合（总分 %d / %d）——"),
		*GetPlayerName(GS->ActivePlayerIndex), GS->GetTotalScore(GS->ActivePlayerIndex), GS->TargetScore));
	OnTurnStarted.Broadcast(GS->ActivePlayerIndex);
	RollActiveDice(KCD::MaxDiceCount);
}

void ADiceGameModeBase::RollActiveDice(int32 NumDice)
{
	ADiceGameState* GS = GetDiceGameState();
	if (!GS)
	{
		return;
	}
	SetPhase(EDiceGamePhase::Rolling);

	GS->CurrentFaces = ScoringEngine.RollDice(NumDice, Random);
	GS->SelectedMask = 0;

	FString FacesStr;
	for (const int32 Face : GS->CurrentFaces)
	{
		FacesStr += FString::Printf(TEXT("[%d]"), Face);
	}
	UE_LOG(LogDice, Log, TEXT("[掷骰] 玩家%d 掷 %d 颗：%s（回合分 %d）"),
		GS->ActivePlayerIndex + 1, NumDice, *FacesStr, GS->TurnScore);
	AddMatchLog(EDiceLogType::Roll, FString::Printf(TEXT("%s 掷 %d 颗：%s（回合分 %d）"),
		*GetPlayerName(GS->ActivePlayerIndex), NumDice, *FacesStr, GS->TurnScore));
	OnDiceRolled.Broadcast(GS->ActivePlayerIndex, GS->CurrentFaces);

	if (!ScoringEngine.HasAnyScore(GS->CurrentFaces))
	{
		UE_LOG(LogDice, Log, TEXT("[爆掉] 玩家%d 无任何计分组合，回合分 %d 清零！"),
			GS->ActivePlayerIndex + 1, GS->TurnScore);
		AddMatchLog(EDiceLogType::Bust, FString::Printf(TEXT("%s 爆掉！回合分 %d 清零"),
			*GetPlayerName(GS->ActivePlayerIndex), GS->TurnScore));
		OnBust.Broadcast(GS->ActivePlayerIndex, GS->TurnScore);
		EndTurn(true);
		return;
	}
	SetPhase(EDiceGamePhase::Selecting);
}

TArray<int32> ADiceGameModeBase::GetSelectedFaces() const
{
	const ADiceGameState* GS = GetDiceGameState();
	TArray<int32> Faces;
	if (!GS)
	{
		return Faces;
	}
	for (int32 i = 0; i < GS->CurrentFaces.Num(); ++i)
	{
		if (GS->SelectedMask & (1 << i))
		{
			Faces.Add(GS->CurrentFaces[i]);
		}
	}
	return Faces;
}

bool ADiceGameModeBase::ToggleDiceSelection(int32 DiceIndex)
{
	ADiceGameState* GS = GetDiceGameState();
	if (!GS || GS->Phase != EDiceGamePhase::Selecting || !GS->CurrentFaces.IsValidIndex(DiceIndex))
	{
		return false;
	}
	GS->SelectedMask ^= (1 << DiceIndex);

	const int32 PreviewScore = GS->SelectedMask != 0
		? ScoringEngine.EvaluateSelection(GetSelectedFaces())
		: 0;
	UE_LOG(LogDice, Log, TEXT("[选骰] 掩码 %d，预览分 %d（-1 为非法组合）"), GS->SelectedMask, PreviewScore);
	OnSelectionChanged.Broadcast(GS->SelectedMask, PreviewScore);
	return true;
}

bool ADiceGameModeBase::ConfirmSelection()
{
	ADiceGameState* GS = GetDiceGameState();
	if (!GS || GS->Phase != EDiceGamePhase::Selecting)
	{
		return false;
	}
	if (GS->SelectedMask == 0)
	{
		UE_LOG(LogDice, Warning, TEXT("[选骰] 必须至少选择一颗计分骰"));
		return false;
	}

	const int32 Score = ScoringEngine.EvaluateSelection(GetSelectedFaces());
	if (Score == KCD::InvalidScore)
	{
		UE_LOG(LogDice, Warning, TEXT("[选骰] 所选骰子无法全部计分，请调整选择"));
		return false;
	}

	GS->TurnScore += Score;
	// 从大到小移除已保留骰子，避免下标错位
	for (int32 i = GS->CurrentFaces.Num() - 1; i >= 0; --i)
	{
		if (GS->SelectedMask & (1 << i))
		{
			GS->CurrentFaces.RemoveAt(i);
		}
	}
	GS->SelectedMask = 0;

	const int32 Remaining = GS->CurrentFaces.Num();
	UE_LOG(LogDice, Log, TEXT("[保留] +%d 分，回合分 %d，剩余 %d 颗%s"),
		Score, GS->TurnScore, Remaining, Remaining == 0 ? TEXT("（热骰！续掷可重掷全部 6 颗）") : TEXT(""));
	AddMatchLog(EDiceLogType::Keep, FString::Printf(TEXT("%s 保留 +%d 分，回合分 %d，剩余 %d 颗%s"),
		*GetPlayerName(GS->ActivePlayerIndex), Score, GS->TurnScore, Remaining,
		Remaining == 0 ? TEXT("（热骰！）") : TEXT("")));
	OnSelectionConfirmed.Broadcast(Score, GS->TurnScore, Remaining);

	SetPhase(EDiceGamePhase::BankOrReroll);
	return true;
}

bool ADiceGameModeBase::RequestBank()
{
	ADiceGameState* GS = GetDiceGameState();
	if (!GS || GS->Phase != EDiceGamePhase::BankOrReroll)
	{
		return false;
	}

	const int32 PlayerIndex = GS->ActivePlayerIndex;
	GS->TotalScores[PlayerIndex] += GS->TurnScore;
	UE_LOG(LogDice, Log, TEXT("[落袋] 玩家%d 入账 %d 分，总分 %d / %d"),
		PlayerIndex + 1, GS->TurnScore, GS->TotalScores[PlayerIndex], GS->TargetScore);
	AddMatchLog(EDiceLogType::Bank, FString::Printf(TEXT("%s 落袋 +%d 分，总分 %d / %d"),
		*GetPlayerName(PlayerIndex), GS->TurnScore, GS->TotalScores[PlayerIndex], GS->TargetScore));

	if (GS->TotalScores[PlayerIndex] >= GS->TargetScore)
	{
		GS->WinnerIndex = PlayerIndex;
		SetPhase(EDiceGamePhase::GameOver);
		UE_LOG(LogDice, Log, TEXT("========== 玩家%d 获胜！最终比分 %d : %d =========="),
			PlayerIndex + 1, GS->GetTotalScore(0), GS->GetTotalScore(1));
		AddMatchLog(EDiceLogType::System, FString::Printf(TEXT("%s 获胜！最终比分 %d : %d"),
			*GetPlayerName(PlayerIndex), GS->GetTotalScore(0), GS->GetTotalScore(1)));
		OnGameOver.Broadcast(PlayerIndex, GS->TotalScores[PlayerIndex]);
		return true;
	}

	EndTurn(false);
	return true;
}

bool ADiceGameModeBase::RequestReroll()
{
	ADiceGameState* GS = GetDiceGameState();
	if (!GS || GS->Phase != EDiceGamePhase::BankOrReroll)
	{
		return false;
	}
	const int32 NumToRoll = GS->GetDiceToRollCount();
	UE_LOG(LogDice, Log, TEXT("[续掷] 玩家%d 押上回合分 %d，重掷 %d 颗"),
		GS->ActivePlayerIndex + 1, GS->TurnScore, NumToRoll);
	AddMatchLog(EDiceLogType::System, FString::Printf(TEXT("%s 押上回合分 %d，续掷 %d 颗"),
		*GetPlayerName(GS->ActivePlayerIndex), GS->TurnScore, NumToRoll));
	RollActiveDice(NumToRoll);
	return true;
}

void ADiceGameModeBase::EndTurn(bool bBusted)
{
	ADiceGameState* GS = GetDiceGameState();
	if (!GS)
	{
		return;
	}
	SetPhase(EDiceGamePhase::TurnEnd);

	const int32 PlayerIndex = GS->ActivePlayerIndex;
	const int32 GainedScore = bBusted ? 0 : GS->TurnScore;
	OnTurnEnded.Broadcast(PlayerIndex, GainedScore, bBusted);

	GS->ActivePlayerIndex = 1 - PlayerIndex;
	ScheduleNextTurn();
}

void ADiceGameModeBase::ScheduleNextTurn()
{
	GetWorldTimerManager().SetTimer(TurnTimerHandle, this, &ADiceGameModeBase::StartTurn,
		FMath::Max(TurnTransitionDelay, 0.01f), false);
}