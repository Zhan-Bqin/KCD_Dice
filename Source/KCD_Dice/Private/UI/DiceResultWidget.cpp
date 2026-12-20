// KCD 骰子游戏 - 结算界面实现

#include "UI/DiceResultWidget.h"
#include "UI/DiceWidgetUtils.h"
#include "Game/DiceGameModeBase.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

void UDiceResultWidget::InitResult(ADiceGameModeBase* InGameMode, int32 InWinnerIndex, int32 InFinalScore)
{
	GameMode = InGameMode;
	WinnerIndex = InWinnerIndex;
	FinalScore = InFinalScore;
}

void UDiceResultWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (bAutoBuildDefaultUI)
	{
		BuildDefaultTree();
	}
	BP_OnResultShown(WinnerIndex, FinalScore);
}

FString UDiceResultWidget::GetWinnerName() const
{
	if (WinnerIndex == 0)
	{
		return TEXT("你");
	}
	return (GameMode && GameMode->bEnableAI) ? TEXT("AI") : TEXT("玩家2");
}

ADiceGameState* UDiceResultWidget::GetGameState() const
{
	return GameMode ? GameMode->GetDiceGameState() : nullptr;
}

int32 UDiceResultWidget::GetPlayerScore() const
{
	const ADiceGameState* GS = GetGameState();
	return GS ? GS->GetTotalScore(0) : 0;
}

int32 UDiceResultWidget::GetOpponentScore() const
{
	const ADiceGameState* GS = GetGameState();
	return GS ? GS->GetTotalScore(1) : 0;
}

FString UDiceResultWidget::GetPlayerDisplayName(int32 PlayerIndex) const
{
	if (PlayerIndex == 0)
	{
		return TEXT("你");
	}
	return (GameMode && GameMode->bEnableAI) ? TEXT("AI") : TEXT("玩家2");
}

void UDiceResultWidget::BuildDefaultTree()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	UOverlaySlot* RootSlot = Cast<UOverlaySlot>(Root->AddChild(Box));
	RootSlot->SetHorizontalAlignment(HAlign_Center);
	RootSlot->SetVerticalAlignment(VAlign_Center);

	auto AddRow = [&](UWidget* Widget, float TopPadding)
	{
		UVerticalBoxSlot* RowSlot = Box->AddChildToVerticalBox(Widget);
		RowSlot->SetHorizontalAlignment(HAlign_Center);
		RowSlot->SetPadding(FMargin(0, TopPadding, 0, 0));
	};

	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	const bool bPlayerWon = WinnerIndex == 0;
	FString WinnerName = TEXT("玩家2");
	if (bPlayerWon)
	{
		WinnerName = TEXT("你");
	}
	else if (GameMode && GameMode->bEnableAI)
	{
		WinnerName = TEXT("AI");
	}

	AddRow(DiceUI::MakeText(WidgetTree,
		bPlayerWon ? TEXT("胜利！") : TEXT("惜败…"), 48,
		bPlayerWon ? FLinearColor(1.f, 0.85f, 0.3f) : FLinearColor(0.7f, 0.7f, 0.75f)), 0);

	AddRow(DiceUI::MakeText(WidgetTree,
		FString::Printf(TEXT("%s 率先达到 %d 分"), *WinnerName, FinalScore), 22), 16);

	if (GS)
	{
		AddRow(DiceUI::MakeText(WidgetTree,
			FString::Printf(TEXT("最终比分  你 %d : %d %s"),
				GS->GetTotalScore(0), GS->GetTotalScore(1),
				GameMode && GameMode->bEnableAI ? TEXT("AI") : TEXT("玩家2")), 20,
			FLinearColor(0.75f, 0.75f, 0.75f)), 10);
	}

	UTextBlock* RestartLabel = nullptr;
	UButton* RestartButton = DiceUI::MakeButton(WidgetTree, RestartLabel, TEXT("再来一局"), 24);
	RestartButton->OnClicked.AddDynamic(this, &UDiceResultWidget::OnRestartClicked);
	AddRow(RestartButton, 36);

	UTextBlock* QuitLabel = nullptr;
	UButton* QuitButton = DiceUI::MakeButton(WidgetTree, QuitLabel, TEXT("退出游戏"));
	QuitButton->OnClicked.AddDynamic(this, &UDiceResultWidget::OnQuitClicked);
	AddRow(QuitButton, 16);
}

void UDiceResultWidget::RestartGame()
{
	// 重开当前关卡：GameMode / 控制器 / UI 全部重建，回到主菜单
	UGameplayStatics::OpenLevel(this,
		FName(*UGameplayStatics::GetCurrentLevelName(this, true)));
}

void UDiceResultWidget::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void UDiceResultWidget::OnRestartClicked()
{
	RestartGame();
}

void UDiceResultWidget::OnQuitClicked()
{
	QuitGame();
}