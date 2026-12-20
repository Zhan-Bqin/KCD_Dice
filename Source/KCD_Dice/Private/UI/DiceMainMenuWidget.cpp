// KCD 骰子游戏 - 主菜单实现

#include "UI/DiceMainMenuWidget.h"
#include "UI/DiceWidgetUtils.h"
#include "Controller/DicePlayerController.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Kismet/KismetSystemLibrary.h"

void UDiceMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (bAutoBuildDefaultUI)
	{
		BuildDefaultTree();
	}
	RefreshDifficultyButtons();
	BP_OnDifficultyChanged(SelectedDifficulty);
}

void UDiceMainMenuWidget::BuildDefaultTree()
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

	AddRow(DiceUI::MakeText(WidgetTree, TEXT("天国拯救 · 骰子对决"), 48), 0);
	AddRow(DiceUI::MakeText(WidgetTree, TEXT("1v1 贪婪骰 · 先到 4000 分获胜"), 18,
		FLinearColor(0.7f, 0.7f, 0.7f)), 12);

	// 难度选择
	UHorizontalBox* DiffRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* EasyLabel = nullptr;
	UTextBlock* NormalLabel = nullptr;
	UTextBlock* HardLabel = nullptr;
	EasyButton = DiceUI::MakeButton(WidgetTree, EasyLabel, TEXT("简单"));
	NormalButton = DiceUI::MakeButton(WidgetTree, NormalLabel, TEXT("普通"));
	HardButton = DiceUI::MakeButton(WidgetTree, HardLabel, TEXT("困难"));
	for (UButton* Btn : { EasyButton.Get(), NormalButton.Get(), HardButton.Get() })
	{
		UHorizontalBoxSlot* ItemSlot = DiffRow->AddChildToHorizontalBox(Btn);
		ItemSlot->SetPadding(FMargin(6, 0, 6, 0));
	}
	AddRow(DiffRow, 36);

	EasyButton->OnClicked.AddDynamic(this, &UDiceMainMenuWidget::OnEasyClicked);
	NormalButton->OnClicked.AddDynamic(this, &UDiceMainMenuWidget::OnNormalClicked);
	HardButton->OnClicked.AddDynamic(this, &UDiceMainMenuWidget::OnHardClicked);

	// 开始 / 退出
	UTextBlock* StartLabel = nullptr;
	UButton* StartButton = DiceUI::MakeButton(WidgetTree, StartLabel, TEXT("开始游戏"), 24);
	StartButton->OnClicked.AddDynamic(this, &UDiceMainMenuWidget::OnStartClicked);
	AddRow(StartButton, 36);

	UTextBlock* QuitLabel = nullptr;
	UButton* QuitButton = DiceUI::MakeButton(WidgetTree, QuitLabel, TEXT("退出"));
	QuitButton->OnClicked.AddDynamic(this, &UDiceMainMenuWidget::OnQuitClicked);
	AddRow(QuitButton, 16);

	AddRow(DiceUI::MakeText(WidgetTree,
		TEXT("操作：WASD移动光标 E选骰 · 鼠标左键点选骰子 · Enter确认 · B落袋 · R续掷"), 14,
		FLinearColor(0.55f, 0.55f, 0.55f)), 40);

}

void UDiceMainMenuWidget::SetDifficulty(EDiceAIDifficulty InDifficulty)
{
	SelectedDifficulty = InDifficulty;
	RefreshDifficultyButtons();
	BP_OnDifficultyChanged(InDifficulty);
}

void UDiceMainMenuWidget::SetDifficultyByIndex(int32 Index)
{
	SetDifficulty(static_cast<EDiceAIDifficulty>(FMath::Clamp(Index, 0, 2)));
}

void UDiceMainMenuWidget::StartGame()
{
	if (ADicePlayerController* PC = Cast<ADicePlayerController>(GetOwningPlayer()))
	{
		PC->StartGame(SelectedDifficulty);
	}
}

void UDiceMainMenuWidget::QuitGame()
{
	UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
}

void UDiceMainMenuWidget::RefreshDifficultyButtons()
{
	DiceUI::SetButtonHighlight(EasyButton, SelectedDifficulty == EDiceAIDifficulty::Easy);
	DiceUI::SetButtonHighlight(NormalButton, SelectedDifficulty == EDiceAIDifficulty::Normal);
	DiceUI::SetButtonHighlight(HardButton, SelectedDifficulty == EDiceAIDifficulty::Hard);
}

void UDiceMainMenuWidget::OnEasyClicked()
{
	SetDifficulty(EDiceAIDifficulty::Easy);
}

void UDiceMainMenuWidget::OnNormalClicked()
{
	SetDifficulty(EDiceAIDifficulty::Normal);
}

void UDiceMainMenuWidget::OnHardClicked()
{
	SetDifficulty(EDiceAIDifficulty::Hard);
}

void UDiceMainMenuWidget::OnStartClicked()
{
	StartGame();
}

void UDiceMainMenuWidget::OnQuitClicked()
{
	QuitGame();
}