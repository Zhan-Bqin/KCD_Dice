// KCD 骰子游戏 - 对局 HUD 基类
// 默认由代码构建占位界面；创建 WBP 子类并关闭 bAutoBuildDefaultUI，
// 用 BP_OnXXX 事件刷新表现，用 GetGameState 读数据，用意图接口驱动操作。

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Game/DiceGameState.h"
#include "DiceGameWidget.generated.h"

class ADiceGameModeBase;
class UButton;
class UTextBlock;

UCLASS()
class KCD_DICE_API UDiceGameWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 创建后、AddToViewport 前调用：绑定 GameMode 事件 */
	void InitWidget(ADiceGameModeBase* InGameMode);

	// ---------- WBP 数据访问 ----------

	/** 全部对局数据（总分/回合分/阶段/骰面/勾选掩码等）由此读取 */
	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	ADiceGameState* GetGameState() const;

	/** 当前是否轮到人类玩家（下标0）行动 */
	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	bool IsPlayerTurn() const;

	/** 玩家显示名：0=你，1=AI（热座模式为玩家2），用于分数栏/播报文本 */
	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	FString GetPlayerDisplayName(int32 PlayerIndex) const;

	// ---------- WBP 意图接口（按钮 OnClicked 直接绑定） ----------

	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void ToggleDice(int32 DiceIndex);

	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void ConfirmSelection();

	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void Bank();

	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void Reroll();

	// ---------- WBP 重写事件（表现刷新时机） ----------

	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnPhaseChanged(EDiceGamePhase NewPhase);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnDiceRolled(int32 PlayerIndex, const TArray<int32>& Faces);

	/** PreviewScore = -1 表示非法组合 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnSelectionChanged(int32 SelectedMask, int32 PreviewScore);

	/** RemainingDice = 0 表示热骰 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnSelectionConfirmed(int32 Score, int32 TurnScore, int32 RemainingDice);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnTurnEnded(int32 PlayerIndex, int32 GainedScore, bool bBusted);

	/** WASD 光标移动（NewCursorIndex 为当前骰子下标），WBP 据此做光标高亮 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnCursorChanged(int32 NewCursorIndex);

	/** 对局信息流：WBP 滚动框按 InLogType 着色追加一行并 ScrollToEnd */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnMatchLog(EDiceLogType InLogType, const FString& Line);

	/** 爆掉强提示：LostScore 为被清零的回合分（红色横幅/震屏） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnBust(int32 PlayerIndex, int32 LostScore);

	/** 新回合开始：NewPlayerIndex 0=你 1=AI（回合横幅） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnTurnStarted(int32 NewPlayerIndex);

	/** 创建一条日志行文本（每条日志调用一次，返回新实例供 AddChild 到滚动框） */
	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	UTextBlock* CreateLogLine(const FString& Line, FLinearColor Color, int32 FontSize = 16);

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** true = 代码构建默认占位界面；WBP 子类自行设计界面时设为 false */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|UI")
	bool bAutoBuildDefaultUI = true;

private:
	void BuildTree();
	void RefreshScores();
	void RefreshButtons();
	void RefreshDiceButtons();
	void RefreshTurnScore();
	FString GetPlayerName(int32 PlayerIndex) const;

	UFUNCTION() void HandlePhaseChanged(EDiceGamePhase NewPhase);
	UFUNCTION() void HandleDiceRolled(int32 PlayerIndex, const TArray<int32>& Faces);
	UFUNCTION() void HandleSelectionChanged(int32 SelectedMask, int32 PreviewScore);
	UFUNCTION() void HandleSelectionConfirmed(int32 Score, int32 TurnScore, int32 RemainingDice);
	UFUNCTION() void HandleTurnEnded(int32 PlayerIndex, int32 GainedScore, bool bBusted);
	UFUNCTION() void HandleCursorChanged(int32 InCursorIndex);
	UFUNCTION() void HandleMatchLog(EDiceLogType InLogType, const FString& Line);
	UFUNCTION() void HandleBust(int32 PlayerIndex, int32 LostScore);
	UFUNCTION() void HandleTurnStarted(int32 NewPlayerIndex);

	UFUNCTION() void OnConfirmClicked();
	UFUNCTION() void OnBankClicked();
	UFUNCTION() void OnRerollClicked();
	UFUNCTION() void OnDiceClicked0();
	UFUNCTION() void OnDiceClicked1();
	UFUNCTION() void OnDiceClicked2();
	UFUNCTION() void OnDiceClicked3();
	UFUNCTION() void OnDiceClicked4();
	UFUNCTION() void OnDiceClicked5();
	void HandleDiceClick(int32 DiceIndex);

	UPROPERTY() TObjectPtr<ADiceGameModeBase> GameMode;

	UPROPERTY() TObjectPtr<UTextBlock> PlayerScoreText;
	UPROPERTY() TObjectPtr<UTextBlock> TargetText;
	UPROPERTY() TObjectPtr<UTextBlock> OpponentScoreText;
	UPROPERTY() TObjectPtr<UTextBlock> MessageText;
	UPROPERTY() TObjectPtr<UTextBlock> HintText;
	UPROPERTY() TObjectPtr<UTextBlock> TurnScoreText;
	UPROPERTY() TObjectPtr<UTextBlock> PreviewText;

	UPROPERTY() TObjectPtr<UButton> ConfirmButton;
	UPROPERTY() TObjectPtr<UButton> BankButton;
	UPROPERTY() TObjectPtr<UButton> RerollButton;

	UPROPERTY() TArray<TObjectPtr<UButton>> DiceButtons;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> DiceLabels;

	int32 CurrentMask = 0;
	int32 CursorIndex = 0;
	bool bTreeBuilt = false;
};