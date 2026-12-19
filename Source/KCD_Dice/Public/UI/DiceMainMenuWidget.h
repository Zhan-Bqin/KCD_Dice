// KCD 骰子游戏 - 主菜单基类
// 默认由代码构建占位界面；创建 WBP 子类并关闭 bAutoBuildDefaultUI，
// 即可用自有美术资产搭建界面，通过下方蓝图接口驱动逻辑。

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Dice/DiceAIBrain.h"
#include "DiceMainMenuWidget.generated.h"

class UButton;
class UTextBlock;

UCLASS()
class KCD_DICE_API UDiceMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// ---------- WBP 蓝图接口 ----------

	/** 设置难度（WBP 难度按钮调用），触发 BP_OnDifficultyChanged */
	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void SetDifficulty(EDiceAIDifficulty InDifficulty);

	/** 按索引设置难度（0=简单 1=普通 2=困难），适配 ComboBoxString 的 GetSelectedIndex */
	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void SetDifficultyByIndex(int32 Index);

	UFUNCTION(BlueprintPure, Category = "Dice|UI")
	EDiceAIDifficulty GetSelectedDifficulty() const { return SelectedDifficulty; }

	/** 以当前难度开始游戏（WBP 开始按钮调用） */
	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void StartGame();

	/** 退出游戏（WBP 退出按钮调用） */
	UFUNCTION(BlueprintCallable, Category = "Dice|UI")
	void QuitGame();

	/** WBP 重写：难度变化（刷新按钮高亮等表现） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Dice|UI")
	void BP_OnDifficultyChanged(EDiceAIDifficulty NewDifficulty);

protected:
	virtual void NativeConstruct() override;

	/** true = 代码构建默认占位界面；WBP 子类自行设计界面时设为 false */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|UI")
	bool bAutoBuildDefaultUI = true;

private:
	UFUNCTION() void OnEasyClicked();
	UFUNCTION() void OnNormalClicked();
	UFUNCTION() void OnHardClicked();
	UFUNCTION() void OnStartClicked();
	UFUNCTION() void OnQuitClicked();

	/** 代码构建默认占位界面（bAutoBuildDefaultUI = true 时调用） */
	void BuildDefaultTree();

	void RefreshDifficultyButtons();

	EDiceAIDifficulty SelectedDifficulty = EDiceAIDifficulty::Normal;

	UPROPERTY() TObjectPtr<UButton> EasyButton;
	UPROPERTY() TObjectPtr<UButton> NormalButton;
	UPROPERTY() TObjectPtr<UButton> HardButton;
};