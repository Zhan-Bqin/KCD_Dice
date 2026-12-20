// KCD 骰子游戏 - 玩家控制器实现

#include "Controller/DicePlayerController.h"
#include "Game/DiceGameModeBase.h"
#include "Dice/DiceActor.h"
#include "Dice/DiceTableDirector.h"
#include "Engine/EngineTypes.h"
#include "UI/DiceMainMenuWidget.h"
#include "UI/DiceGameWidget.h"
#include "UI/DiceResultWidget.h"
#include "Engine/World.h"

DEFINE_LOG_CATEGORY_STATIC(LogDiceInput, Log, All);

ADicePlayerController::ADicePlayerController()
{
	// 桌游使用鼠标点击 UI，D4 会用到
	bShowMouseCursor = true;
}

void ADicePlayerController::BeginPlay()
{
	Super::BeginPlay();
	UE_LOG(LogDiceInput, Log, TEXT("[操作说明] WASD：移动光标 | E：选骰/取消 | 鼠标左键：点选骰子 | Enter：确认 | B：落袋 | R：续掷"));

	// 鼠标 + 键盘并存：UI 可点击，键盘快捷键仍生效
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	if (ADiceGameModeBase* GM = GetDiceGameMode())
	{
		GM->OnGameOver.AddDynamic(this, &ADicePlayerController::HandleGameOver);
		GM->OnDiceRolled.AddDynamic(this, &ADicePlayerController::HandleDiceRolledResetCursor);
		GM->OnSelectionConfirmed.AddDynamic(this, &ADicePlayerController::HandleSelectionConfirmedClampCursor);

		// 优先使用 GameMode 配置的控件类（可为自定义 WBP），未配置则用代码默认界面
		TSubclassOf<UDiceMainMenuWidget> MenuClass = UDiceMainMenuWidget::StaticClass();
		if (GM->MainMenuWidgetClass)
		{
			MenuClass = GM->MainMenuWidgetClass;
		}
		MainMenuWidget = CreateWidget<UDiceMainMenuWidget>(this, MenuClass);
	}
	else
	{
		MainMenuWidget = CreateWidget<UDiceMainMenuWidget>(this, UDiceMainMenuWidget::StaticClass());
	}
	if (MainMenuWidget)
	{
		MainMenuWidget->AddToViewport();
	}
}

void ADicePlayerController::StartGame(EDiceAIDifficulty Difficulty)
{
	ADiceGameModeBase* GM = GetDiceGameMode();
	if (!GM)
	{
		return;
	}
	GM->AIDifficulty = Difficulty;

	if (MainMenuWidget)
	{
		MainMenuWidget->RemoveFromParent();
		MainMenuWidget = nullptr;
	}

	TSubclassOf<UDiceGameWidget> HUDClass = UDiceGameWidget::StaticClass();
	if (GM->GameWidgetClass)
	{
		HUDClass = GM->GameWidgetClass;
	}
	GameWidget = CreateWidget<UDiceGameWidget>(this, HUDClass);
	if (GameWidget)
	{
		GameWidget->InitWidget(GM);
		GameWidget->AddToViewport();
	}

	GM->StartMatch();
}

void ADicePlayerController::HandleGameOver(int32 WinnerIndex, int32 FinalScore)
{
	const ADiceGameModeBase* GM = GetDiceGameMode();
	TSubclassOf<UDiceResultWidget> ResultClass = UDiceResultWidget::StaticClass();
	if (GM && GM->ResultWidgetClass)
	{
		ResultClass = GM->ResultWidgetClass;
	}
	ResultWidget = CreateWidget<UDiceResultWidget>(this, ResultClass);
	if (ResultWidget)
	{
		ResultWidget->InitResult(GetDiceGameMode(), WinnerIndex, FinalScore);
		ResultWidget->AddToViewport(10);
	}
}

void ADicePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// D2 键盘占位方案；D4 接入 UMG 后按钮走同一组意图接口
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ADicePlayerController::KeyConfirm);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ADicePlayerController::KeyBank);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ADicePlayerController::KeyReroll);

	// WASD 光标选骰：A/W 左移，D/S 右移，E 切换保留；鼠标左键直接点选
	InputComponent->BindKey(EKeys::A, IE_Pressed, this, &ADicePlayerController::KeyCursorLeft);
	InputComponent->BindKey(EKeys::W, IE_Pressed, this, &ADicePlayerController::KeyCursorLeft);
	InputComponent->BindKey(EKeys::D, IE_Pressed, this, &ADicePlayerController::KeyCursorRight);
	InputComponent->BindKey(EKeys::S, IE_Pressed, this, &ADicePlayerController::KeyCursorRight);
	InputComponent->BindKey(EKeys::E, IE_Pressed, this, &ADicePlayerController::KeyToggleCursor);
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ADicePlayerController::HandleMouseSelect);
}

ADiceGameModeBase* ADicePlayerController::GetDiceGameMode() const
{
	return GetWorld() ? GetWorld()->GetAuthGameMode<ADiceGameModeBase>() : nullptr;
}

bool ADicePlayerController::IsHumanTurn() const
{
	const ADiceGameModeBase* GM = GetDiceGameMode();
	if (!GM)
	{
		return false;
	}
	// 热座模式（无 AI）：双方共用键盘，不限制
	if (!GM->bEnableAI)
	{
		return true;
	}
	const ADiceGameState* GS = GM->GetDiceGameState();
	return GS && GS->ActivePlayerIndex == 0 && GS->Phase != EDiceGamePhase::GameOver;
}

bool ADicePlayerController::ToggleDice(int32 DiceIndex)
{
	if (!IsHumanTurn())
	{
		return false;
	}
	if (ADiceGameModeBase* GM = GetDiceGameMode())
	{
		return GM->ToggleDiceSelection(DiceIndex);
	}
	return false;
}

bool ADicePlayerController::ConfirmSelection()
{
	if (!IsHumanTurn())
	{
		return false;
	}
	if (ADiceGameModeBase* GM = GetDiceGameMode())
	{
		return GM->ConfirmSelection();
	}
	return false;
}

bool ADicePlayerController::Bank()
{
	if (!IsHumanTurn())
	{
		return false;
	}
	if (ADiceGameModeBase* GM = GetDiceGameMode())
	{
		return GM->RequestBank();
	}
	return false;
}

bool ADicePlayerController::Reroll()
{
	if (!IsHumanTurn())
	{
		return false;
	}
	if (ADiceGameModeBase* GM = GetDiceGameMode())
	{
		return GM->RequestReroll();
	}
	return false;
}

void ADicePlayerController::KeyConfirm()
{
	ConfirmSelection();
}

void ADicePlayerController::KeyBank()
{
	Bank();
}

void ADicePlayerController::KeyReroll()
{
	Reroll();
}

void ADicePlayerController::MoveCursor(int32 Direction)
{
	const ADiceGameModeBase* GM = GetDiceGameMode();
	const ADiceGameState* GS = GM ? GM->GetDiceGameState() : nullptr;
	if (!GS || !IsHumanTurn() || GS->Phase != EDiceGamePhase::Selecting || GS->CurrentFaces.Num() == 0)
	{
		return;
	}
	const int32 NumDice = GS->CurrentFaces.Num();
	const int32 Step = Direction < 0 ? -1 : 1;
	CursorIndex = (CursorIndex + Step + NumDice) % NumDice;
	BroadcastCursor();
}

void ADicePlayerController::ToggleCursorDice()
{
	ToggleDice(CursorIndex);
}

void ADicePlayerController::BroadcastCursor()
{
	OnCursorChanged.Broadcast(CursorIndex);
}

void ADicePlayerController::KeyCursorLeft()
{
	MoveCursor(-1);
}

void ADicePlayerController::KeyCursorRight()
{
	MoveCursor(1);
}

void ADicePlayerController::KeyToggleCursor()
{
	ToggleCursorDice();
}

void ADicePlayerController::HandleMouseSelect()
{
	ADiceGameModeBase* GM = GetDiceGameMode();
	const ADiceGameState* GS = GM ? GM->GetDiceGameState() : nullptr;
	if (!GS || !IsHumanTurn() || GS->Phase != EDiceGamePhase::Selecting)
	{
		return;
	}

	// 按对象类型查询（骰子为 PhysicsBody），不依赖 Visibility 响应
	FHitResult Hit;
	TArray<TEnumAsByte<EObjectTypeQuery>> ObjectTypes;
	ObjectTypes.Add(UEngineTypes::ConvertToObjectType(ECC_PhysicsBody));
	if (!GetHitResultUnderCursorForObjects(ObjectTypes, false, Hit))
	{
		return;
	}

	ADiceActor* Die = Cast<ADiceActor>(Hit.GetActor());
	ADiceTableDirector* Director = GM->GetTableDirector();
	if (!Die || !Director)
	{
		return;
	}
	const int32 DiceIndex = Director->FindDiceIndex(Die);
	if (DiceIndex != INDEX_NONE)
	{
		// 光标同步到被点击的骰子，WASD 与鼠标操作无缝衔接
		CursorIndex = DiceIndex;
		BroadcastCursor();
		ToggleDice(DiceIndex);
	}
}

void ADicePlayerController::HandleDiceRolledResetCursor(int32 PlayerIndex, const TArray<int32>& Faces)
{
	CursorIndex = 0;
	BroadcastCursor();
}

void ADicePlayerController::HandleSelectionConfirmedClampCursor(int32 Score, int32 TurnScore, int32 RemainingDice)
{
	const ADiceGameModeBase* GM = GetDiceGameMode();
	const ADiceGameState* GS = GM ? GM->GetDiceGameState() : nullptr;
	const int32 NumDice = GS ? GS->CurrentFaces.Num() : 0;
	CursorIndex = NumDice > 0 ? FMath::Min(CursorIndex, NumDice - 1) : 0;
	BroadcastCursor();
}