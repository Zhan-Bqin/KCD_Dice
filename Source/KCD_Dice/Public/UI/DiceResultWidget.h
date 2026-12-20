// KCD 骰子游戏 - 结算界面基类
// 默认由代码构建占位界面；创建 WBP 子类并关闭 bAutoBuildDefaultUI，
// 用 BP_OnResultShown 与数据接口搭建自己的结算表现。

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "DiceResultWidget.generated.h"

class ADiceGameModeBase;
class ADiceGameState;
class UTextBlock;

UCLASS()
class KCD_DICE_API UDiceResultWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** 创建后、AddToViewport 前调用 */
	void InitResult(ADiceGameModeBase* InGameMode, int32 InWinnerIndex, int32 InFinalScore);

	// ---------- WBP 数据访问 ----------

	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	int32 GetWinnerIndex() const { return WinnerIndex; }

	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	int32 GetFinalScore() const { return FinalScore; }

	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	bool IsPlayerWon() const { return WinnerIndex == 0; }

	/** 获胜方显示名（你 / AI / 玩家2） */
	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	FString GetWinnerName() const;

	/** 玩家（下标0）最终总分 */
	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	int32 GetPlayerScore() const;

	/** 对手（下标1，AI 或热座玩家2）最终总分 */
	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	int32 GetOpponentScore() const;

	/** 玩家显示名：0=你，1=AI（热座模式为玩家2），用于双方比分栏 */
	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	FString GetPlayerDisplayName(int32 PlayerIndex) const;

	/** 读取最终比分等完整对局数据 */
	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	ADiceGameState* GetGameState() const;

	// ---------- WBP 意图接口 ----------

	/** 再来一局（重开当前关卡，回到主菜单） */
	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void RestartGame();

	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void QuitGame();

	/** WBP 重写：结算数据就绪（NativeConstruct 时触发一次） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnResultShown(int32 InWinnerIndex, int32 InFinalScore);

protected:
	virtual void NativeConstruct() override;

	/** true = 代码构建默认占位界面；WBP 子类自行设计界面时设为 false */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|UI")
	bool bAutoBuildDefaultUI = true;

private:
	UFUNCTION() void OnRestartClicked();
	UFUNCTION() void OnQuitClicked();
	void BuildDefaultTree();

	UPROPERTY() TObjectPtr<ADiceGameModeBase> GameMode;
	int32 WinnerIndex = -1;
	int32 FinalScore = 0;
};