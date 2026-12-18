// KCD 骰子游戏 - 玩家控制器
// D2 阶段使用键盘占位交互（数字键选骰 / Enter 确认 / B 落袋 / R 续掷），
// 同时暴露 BlueprintCallable 意图接口，D4 的 UMG 按钮直接复用。

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "DicePlayerController.generated.h"

class ADiceGameModeBase;
class UDiceMainMenuWidget;
class UDiceGameWidget;
class UDiceResultWidget;
enum class EDiceAIDifficulty : uint8;

UCLASS()
class KCD_DICE_API ADicePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ADicePlayerController();

	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	/** 主菜单"开始游戏"：设置难度、切换 HUD、开启对局 */
	void StartGame(EDiceAIDifficulty Difficulty);

	// ---------- 意图接口（键盘与 UMG 共用） ----------

	UFUNCTION(BlueprintCallable, Category = "Dice")
	bool ToggleDice(int32 DiceIndex);

	UFUNCTION(BlueprintCallable, Category = "Dice")
	bool ConfirmSelection();

	UFUNCTION(BlueprintCallable, Category = "Dice")
	bool Bank();

	UFUNCTION(BlueprintCallable, Category = "Dice")
	bool Reroll();

private:
	ADiceGameModeBase* GetDiceGameMode() const;

	UFUNCTION()
	void HandleGameOver(int32 WinnerIndex, int32 FinalScore);

	UPROPERTY()
	TObjectPtr<UDiceMainMenuWidget> MainMenuWidget;

	UPROPERTY()
	TObjectPtr<UDiceGameWidget> GameWidget;

	UPROPERTY()
	TObjectPtr<UDiceResultWidget> ResultWidget;

	/** 启用 AI 时仅玩家1（下标0）行动回合可操作；热座模式不限制 */
	bool IsHumanTurn() const;

	// BindKey 只接受 void() 签名（不支持载荷参数），为每个数字键提供无参包装
	void KeyToggleDice(int32 DiceIndex);
	void KeyToggleDice0() { KeyToggleDice(0); }
	void KeyToggleDice1() { KeyToggleDice(1); }
	void KeyToggleDice2() { KeyToggleDice(2); }
	void KeyToggleDice3() { KeyToggleDice(3); }
	void KeyToggleDice4() { KeyToggleDice(4); }
	void KeyToggleDice5() { KeyToggleDice(5); }
	void KeyConfirm();
	void KeyBank();
	void KeyReroll();
};