// KCD 骰子游戏 - 玩家控制器实现

#include "Controller/DicePlayerController.h"
#include "Game/DiceGameModeBase.h"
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
	UE_LOG(LogDiceInput, Log, TEXT("[操作说明] 数字键 1~6：勾选/取消骰子 | Enter：确认保留 | B：落袋 | R：续掷"));

	// 鼠标 + 键盘并存：UI 可点击，键盘快捷键仍生效
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	SetInputMode(InputMode);

	if (ADiceGameModeBase* GM = GetDiceGameMode())
	{
		GM->OnGameOver.AddDynamic(this, &ADicePlayerController::HandleGameOver);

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
	InputComponent->BindKey(EKeys::One, IE_Pressed, this, &ADicePlayerController::KeyToggleDice0);
	InputComponent->BindKey(EKeys::Two, IE_Pressed, this, &ADicePlayerController::KeyToggleDice1);
	InputComponent->BindKey(EKeys::Three, IE_Pressed, this, &ADicePlayerController::KeyToggleDice2);
	InputComponent->BindKey(EKeys::Four, IE_Pressed, this, &ADicePlayerController::KeyToggleDice3);
	InputComponent->BindKey(EKeys::Five, IE_Pressed, this, &ADicePlayerController::KeyToggleDice4);
	InputComponent->BindKey(EKeys::Six, IE_Pressed, this, &ADicePlayerController::KeyToggleDice5);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ADicePlayerController::KeyConfirm);
	InputComponent->BindKey(EKeys::B, IE_Pressed, this, &ADicePlayerController::KeyBank);
	InputComponent->BindKey(EKeys::R, IE_Pressed, this, &ADicePlayerController::KeyReroll);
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

void ADicePlayerController::KeyToggleDice(int32 DiceIndex)
{
	ToggleDice(DiceIndex);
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