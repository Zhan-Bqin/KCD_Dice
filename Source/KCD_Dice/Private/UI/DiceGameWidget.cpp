// KCD 骰子游戏 - 对局 HUD 实现

#include "UI/DiceGameWidget.h"
#include "UI/DiceWidgetUtils.h"
#include "Game/DiceGameModeBase.h"
#include "Controller/DicePlayerController.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"

void UDiceGameWidget::InitWidget(ADiceGameModeBase* InGameMode)
{
	GameMode = InGameMode;
	if (GameMode)
	{
		GameMode->OnPhaseChanged.AddDynamic(this, &UDiceGameWidget::HandlePhaseChanged);
		GameMode->OnDiceRolled.AddDynamic(this, &UDiceGameWidget::HandleDiceRolled);
		GameMode->OnSelectionChanged.AddDynamic(this, &UDiceGameWidget::HandleSelectionChanged);
		GameMode->OnSelectionConfirmed.AddDynamic(this, &UDiceGameWidget::HandleSelectionConfirmed);
		GameMode->OnTurnEnded.AddDynamic(this, &UDiceGameWidget::HandleTurnEnded);
		GameMode->OnMatchLog.AddDynamic(this, &UDiceGameWidget::HandleMatchLog);
		GameMode->OnBust.AddDynamic(this, &UDiceGameWidget::HandleBust);
		GameMode->OnTurnStarted.AddDynamic(this, &UDiceGameWidget::HandleTurnStarted);
	}
}

void UDiceGameWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (bAutoBuildDefaultUI && !bTreeBuilt)
	{
		BuildTree();
		bTreeBuilt = true;
	}
	// 订阅玩家光标事件（WASD 选骰）
	if (ADicePlayerController* PC = Cast<ADicePlayerController>(GetOwningPlayer()))
	{
		PC->OnCursorChanged.AddDynamic(this, &UDiceGameWidget::HandleCursorChanged);
	}
	RefreshScores();
	RefreshButtons();
	RefreshTurnScore();
}

void UDiceGameWidget::NativeDestruct()
{
	if (GameMode)
	{
		GameMode->OnPhaseChanged.RemoveAll(this);
		GameMode->OnDiceRolled.RemoveAll(this);
		GameMode->OnSelectionChanged.RemoveAll(this);
		GameMode->OnSelectionConfirmed.RemoveAll(this);
		GameMode->OnTurnEnded.RemoveAll(this);
		GameMode->OnMatchLog.RemoveAll(this);
		GameMode->OnBust.RemoveAll(this);
		GameMode->OnTurnStarted.RemoveAll(this);
	}
	if (ADicePlayerController* PC = Cast<ADicePlayerController>(GetOwningPlayer()))
	{
		PC->OnCursorChanged.RemoveAll(this);
	}
	Super::NativeDestruct();
}

void UDiceGameWidget::BuildTree()
{
	UOverlay* Root = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	WidgetTree->RootWidget = Root;

	// ---- 顶部计分板 ----
	UHorizontalBox* TopBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	PlayerScoreText = DiceUI::MakeText(WidgetTree, TEXT("你 0"), 26);
	TargetText = DiceUI::MakeText(WidgetTree, TEXT("  目标 4000  "), 20, FLinearColor(0.7f, 0.7f, 0.7f));
	OpponentScoreText = DiceUI::MakeText(WidgetTree, TEXT("AI 0"), 26);
	for (UWidget* W : { (UWidget*)PlayerScoreText.Get(), (UWidget*)TargetText.Get(), (UWidget*)OpponentScoreText.Get() })
	{
		UHorizontalBoxSlot* ItemSlot = TopBar->AddChildToHorizontalBox(W);
		ItemSlot->SetPadding(FMargin(10, 0, 10, 0));
		ItemSlot->SetVerticalAlignment(VAlign_Center);
	}
	UOverlaySlot* TopSlot = Cast<UOverlaySlot>(Root->AddChild(TopBar));
	TopSlot->SetHorizontalAlignment(HAlign_Center);
	TopSlot->SetVerticalAlignment(VAlign_Top);
	TopSlot->SetPadding(FMargin(0, 20, 0, 0));

	// ---- 中央事件播报 ----
	MessageText = DiceUI::MakeText(WidgetTree, TEXT(""), 30, FLinearColor(1.f, 0.85f, 0.3f));
	UOverlaySlot* MsgSlot = Cast<UOverlaySlot>(Root->AddChild(MessageText));
	MsgSlot->SetHorizontalAlignment(HAlign_Center);
	MsgSlot->SetVerticalAlignment(VAlign_Center);

	// ---- 底部操作面板 ----
	UVerticalBox* Bottom = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	auto AddRow = [&](UWidget* Widget, float TopPadding)
	{
		UVerticalBoxSlot* RowSlot = Bottom->AddChildToVerticalBox(Widget);
		RowSlot->SetHorizontalAlignment(HAlign_Center);
		RowSlot->SetPadding(FMargin(0, TopPadding, 0, 0));
	};

	HintText = DiceUI::MakeText(WidgetTree, TEXT(""), 18, FLinearColor(0.75f, 0.75f, 0.75f));
	AddRow(HintText, 0);
	TurnScoreText = DiceUI::MakeText(WidgetTree, TEXT("回合分 0"), 26, FLinearColor(1.f, 0.85f, 0.3f));
	AddRow(TurnScoreText, 6);

	// 骰子按钮行
	UHorizontalBox* DiceRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	for (int32 i = 0; i < 6; ++i)
	{
		UTextBlock* Label = nullptr;
		UButton* Btn = DiceUI::MakeButton(WidgetTree, Label, TEXT("-"), 26);
		UHorizontalBoxSlot* ItemSlot = DiceRow->AddChildToHorizontalBox(Btn);
		ItemSlot->SetPadding(FMargin(5, 0, 5, 0));
		DiceButtons.Add(Btn);
		DiceLabels.Add(Label);
	}
	AddRow(DiceRow, 10);
	DiceButtons[0]->OnClicked.AddDynamic(this, &UDiceGameWidget::OnDiceClicked0);
	DiceButtons[1]->OnClicked.AddDynamic(this, &UDiceGameWidget::OnDiceClicked1);
	DiceButtons[2]->OnClicked.AddDynamic(this, &UDiceGameWidget::OnDiceClicked2);
	DiceButtons[3]->OnClicked.AddDynamic(this, &UDiceGameWidget::OnDiceClicked3);
	DiceButtons[4]->OnClicked.AddDynamic(this, &UDiceGameWidget::OnDiceClicked4);
	DiceButtons[5]->OnClicked.AddDynamic(this, &UDiceGameWidget::OnDiceClicked5);

	PreviewText = DiceUI::MakeText(WidgetTree, TEXT(""), 16);
	AddRow(PreviewText, 8);

	// 操作按钮行
	UHorizontalBox* ActionRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	UTextBlock* ConfirmLabel = nullptr;
	UTextBlock* BankLabel = nullptr;
	UTextBlock* RerollLabel = nullptr;
	ConfirmButton = DiceUI::MakeButton(WidgetTree, ConfirmLabel, TEXT("确认保留 (Enter)"), 20);
	BankButton = DiceUI::MakeButton(WidgetTree, BankLabel, TEXT("落袋 (B)"), 20);
	RerollButton = DiceUI::MakeButton(WidgetTree, RerollLabel, TEXT("续掷 (R)"), 20);
	for (UButton* Btn : { ConfirmButton.Get(), BankButton.Get(), RerollButton.Get() })
	{
		UHorizontalBoxSlot* ItemSlot = ActionRow->AddChildToHorizontalBox(Btn);
		ItemSlot->SetPadding(FMargin(8, 0, 8, 0));
	}
	AddRow(ActionRow, 10);
	ConfirmButton->OnClicked.AddDynamic(this, &UDiceGameWidget::OnConfirmClicked);
	BankButton->OnClicked.AddDynamic(this, &UDiceGameWidget::OnBankClicked);
	RerollButton->OnClicked.AddDynamic(this, &UDiceGameWidget::OnRerollClicked);

	UOverlaySlot* BottomSlot = Cast<UOverlaySlot>(Root->AddChild(Bottom));
	BottomSlot->SetHorizontalAlignment(HAlign_Center);
	BottomSlot->SetVerticalAlignment(VAlign_Bottom);
	BottomSlot->SetPadding(FMargin(0, 0, 0, 30));
}

FString UDiceGameWidget::GetPlayerName(int32 PlayerIndex) const
{
	if (PlayerIndex == 0)
	{
		return TEXT("你");
	}
	return (GameMode && GameMode->bEnableAI) ? TEXT("AI") : TEXT("玩家2");
}

ADiceGameState* UDiceGameWidget::GetGameState() const
{
	return GameMode ? GameMode->GetDiceGameState() : nullptr;
}

bool UDiceGameWidget::IsPlayerTurn() const
{
	const ADiceGameState* GS = GetGameState();
	return GS && GS->ActivePlayerIndex == 0;
}

FString UDiceGameWidget::GetPlayerDisplayName(int32 PlayerIndex) const
{
	return GetPlayerName(PlayerIndex);
}

void UDiceGameWidget::RefreshScores()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS || !PlayerScoreText)
	{
		return;
	}
	PlayerScoreText->SetText(FText::FromString(FString::Printf(TEXT("你 %d"), GS->GetTotalScore(0))));
	TargetText->SetText(FText::FromString(FString::Printf(TEXT("  目标 %d  "), GS->TargetScore)));
	OpponentScoreText->SetText(FText::FromString(
		FString::Printf(TEXT("%s %d"), *GetPlayerName(1), GS->GetTotalScore(1))));
}

void UDiceGameWidget::RefreshTurnScore()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (GS && TurnScoreText)
	{
		TurnScoreText->SetText(FText::FromString(FString::Printf(TEXT("回合分 %d"), GS->TurnScore)));
	}
}

void UDiceGameWidget::RefreshButtons()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS || !ConfirmButton)
	{
		return;
	}
	const bool bSelecting = GS->Phase == EDiceGamePhase::Selecting;
	const bool bDeciding = GS->Phase == EDiceGamePhase::BankOrReroll;
	ConfirmButton->SetIsEnabled(bSelecting);
	BankButton->SetIsEnabled(bDeciding);
	RerollButton->SetIsEnabled(bDeciding);
	for (int32 i = 0; i < DiceButtons.Num(); ++i)
	{
		DiceButtons[i]->SetIsEnabled(bSelecting && i < GS->CurrentFaces.Num());
	}
}

void UDiceGameWidget::RefreshDiceButtons()
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS || DiceButtons.Num() == 0)
	{
		return;
	}
	for (int32 i = 0; i < DiceButtons.Num(); ++i)
	{
		const bool bVisible = i < GS->CurrentFaces.Num();
		DiceButtons[i]->SetVisibility(bVisible ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bVisible)
		{
			DiceLabels[i]->SetText(FText::AsNumber(GS->CurrentFaces[i]));
			const bool bSelected = (CurrentMask & (1 << i)) != 0;
			DiceUI::SetButtonHighlight(DiceButtons[i], bSelected);
			if (!bSelected)
			{
				// 光标所在骰子用稍亮底色区分（默认占位 UI 的 WASD 反馈）
				DiceButtons[i]->SetBackgroundColor(i == CursorIndex
					? FLinearColor(0.3f, 0.3f, 0.36f)
					: FLinearColor(0.15f, 0.15f, 0.18f));
			}
		}
	}
}

void UDiceGameWidget::HandlePhaseChanged(EDiceGamePhase NewPhase)
{
	const ADiceGameState* GS = GameMode ? GameMode->GetDiceGameState() : nullptr;
	if (!GS)
	{
		return;
	}
	const FString ActiveName = GetPlayerName(GS->ActivePlayerIndex);
	FString Hint;
	switch (NewPhase)
	{
	case EDiceGamePhase::Selecting:
		Hint = FString::Printf(TEXT("%s：选择计分骰（至少一颗）"), *ActiveName);
		break;
	case EDiceGamePhase::BankOrReroll:
		Hint = FString::Printf(TEXT("%s：落袋稳妥，还是续掷搏一把？"), *ActiveName);
		break;
	case EDiceGamePhase::Rolling:
		Hint = TEXT("掷骰中…");
		break;
	case EDiceGamePhase::TurnEnd:
		Hint = TEXT("回合结束，换边…");
		break;
	case EDiceGamePhase::GameOver:
		Hint = TEXT("对局结束");
		break;
	default:
		break;
	}
	if (HintText)
	{
		HintText->SetText(FText::FromString(Hint));
	}
	RefreshButtons();
	RefreshScores();
	BP_OnPhaseChanged(NewPhase);
}

void UDiceGameWidget::HandleDiceRolled(int32 PlayerIndex, const TArray<int32>& Faces)
{
	CurrentMask = 0;
	CursorIndex = 0;
	if (MessageText)
	{
		MessageText->SetText(FText::FromString(
			FString::Printf(TEXT("%s 掷出 %d 颗骰子"), *GetPlayerName(PlayerIndex), Faces.Num())));
	}
	if (PreviewText)
	{
		PreviewText->SetText(FText::GetEmpty());
	}
	RefreshDiceButtons();
	RefreshTurnScore();
	RefreshButtons();
	BP_OnDiceRolled(PlayerIndex, Faces);
}

void UDiceGameWidget::HandleSelectionChanged(int32 SelectedMask, int32 PreviewScore)
{
	CurrentMask = SelectedMask;
	RefreshDiceButtons();
	if (PreviewText)
	{
		if (SelectedMask == 0)
		{
			PreviewText->SetText(FText::FromString(TEXT("请至少选择一颗计分骰")));
			PreviewText->SetColorAndOpacity(FSlateColor(FLinearColor(0.7f, 0.7f, 0.7f)));
		}
		else if (PreviewScore >= 0)
		{
			PreviewText->SetText(FText::FromString(FString::Printf(TEXT("已选得分 %d"), PreviewScore)));
			PreviewText->SetColorAndOpacity(FSlateColor(FLinearColor(0.3f, 0.9f, 0.3f)));
		}
		else
		{
			PreviewText->SetText(FText::FromString(TEXT("非法组合：所选骰子无法全部计分")));
			PreviewText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.3f, 0.3f)));
		}
	}
	BP_OnSelectionChanged(SelectedMask, PreviewScore);
}

void UDiceGameWidget::HandleSelectionConfirmed(int32 Score, int32 TurnScore, int32 RemainingDice)
{
	CurrentMask = 0;
	if (MessageText)
	{
		MessageText->SetText(FText::FromString(FString::Printf(TEXT("+%d 分%s"),
			Score, RemainingDice == 0 ? TEXT("  热骰！续掷可重掷全部 6 颗") : TEXT(""))));
	}
	if (PreviewText)
	{
		PreviewText->SetText(FText::GetEmpty());
	}
	RefreshDiceButtons();
	RefreshTurnScore();
	RefreshButtons();
	BP_OnSelectionConfirmed(Score, TurnScore, RemainingDice);
}

void UDiceGameWidget::HandleTurnEnded(int32 PlayerIndex, int32 GainedScore, bool bBusted)
{
	if (MessageText)
	{
		MessageText->SetText(FText::FromString(bBusted
			? FString::Printf(TEXT("%s 爆掉！回合分清零"), *GetPlayerName(PlayerIndex))
			: FString::Printf(TEXT("%s 落袋 +%d"), *GetPlayerName(PlayerIndex), GainedScore)));
	}
	RefreshScores();
	RefreshTurnScore();
	RefreshDiceButtons();
	BP_OnTurnEnded(PlayerIndex, GainedScore, bBusted);
}

void UDiceGameWidget::HandleCursorChanged(int32 InCursorIndex)
{
	CursorIndex = InCursorIndex;
	RefreshDiceButtons();
	BP_OnCursorChanged(InCursorIndex);
}

void UDiceGameWidget::HandleMatchLog(EDiceLogType InLogType, const FString& Line)
{
	BP_OnMatchLog(InLogType, Line);
}

void UDiceGameWidget::HandleBust(int32 PlayerIndex, int32 LostScore)
{
	BP_OnBust(PlayerIndex, LostScore);
}

void UDiceGameWidget::HandleTurnStarted(int32 NewPlayerIndex)
{
	BP_OnTurnStarted(NewPlayerIndex);
}

UTextBlock* UDiceGameWidget::CreateLogLine(const FString& Line, FLinearColor Color, int32 FontSize)
{
	UTextBlock* TextBlock = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	if (TextBlock)
	{
		TextBlock->SetText(FText::FromString(Line));
		TextBlock->SetColorAndOpacity(FSlateColor(Color));
		FSlateFontInfo Font = TextBlock->GetFont();
		Font.Size = FontSize;
		TextBlock->SetFont(Font);
		TextBlock->SetAutoWrapText(true);
	}
	return TextBlock;
}

void UDiceGameWidget::HandleDiceClick(int32 DiceIndex)
{
	if (ADicePlayerController* PC = Cast<ADicePlayerController>(GetOwningPlayer()))
	{
		PC->ToggleDice(DiceIndex);
	}
}

void UDiceGameWidget::OnDiceClicked0() { HandleDiceClick(0); }
void UDiceGameWidget::OnDiceClicked1() { HandleDiceClick(1); }
void UDiceGameWidget::OnDiceClicked2() { HandleDiceClick(2); }
void UDiceGameWidget::OnDiceClicked3() { HandleDiceClick(3); }
void UDiceGameWidget::OnDiceClicked4() { HandleDiceClick(4); }
void UDiceGameWidget::OnDiceClicked5() { HandleDiceClick(5); }

void UDiceGameWidget::OnConfirmClicked()
{
	ConfirmSelection();
}

void UDiceGameWidget::OnBankClicked()
{
	Bank();
}

void UDiceGameWidget::OnRerollClicked()
{
	Reroll();
}

void UDiceGameWidget::ToggleDice(int32 DiceIndex)
{
	if (ADicePlayerController* PC = Cast<ADicePlayerController>(GetOwningPlayer()))
	{
		PC->ToggleDice(DiceIndex);
	}
}

void UDiceGameWidget::ConfirmSelection()
{
	if (ADicePlayerController* PC = Cast<ADicePlayerController>(GetOwningPlayer()))
	{
		PC->ConfirmSelection();
	}
}

void UDiceGameWidget::Bank()
{
	if (ADicePlayerController* PC = Cast<ADicePlayerController>(GetOwningPlayer()))
	{
		PC->Bank();
	}
}

void UDiceGameWidget::Reroll()
{
	if (ADicePlayerController* PC = Cast<ADicePlayerController>(GetOwningPlayer()))
	{
		PC->Reroll();
	}
}