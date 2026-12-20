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

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDiceCursorChanged, int32, CursorIndex);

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

	// ---------- WASD 光标选骰 ----------

	/** 移动光标（-1 左 / +1 右，循环），A/D 与 W/S 调用 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void MoveCursor(int32 Direction);

	/** 切换光标所指骰子的保留状态（Space 调用） */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void ToggleCursorDice();

	UFUNCTION(BlueprintPure, Category = "Dice")
	int32 GetCursorIndex() const { return CursorIndex; }

	/** 光标变化广播（WBP 高亮 / 3D 骰子抬升订阅） */
	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceCursorChanged OnCursorChanged;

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

	UFUNCTION()
	void HandleDiceRolledResetCursor(int32 PlayerIndex, const TArray<int32>& Faces);

	UFUNCTION()
	void HandleSelectionConfirmedClampCursor(int32 Score, int32 TurnScore, int32 RemainingDice);

	void BroadcastCursor();
	void KeyCursorLeft();
	void KeyCursorRight();
	void KeyToggleCursor();

	/** 鼠标左键点击 3D 骰子选骰（射线 → Director 反查下标） */
	void HandleMouseSelect();

	void KeyConfirm();
	void KeyBank();
	void KeyReroll();

	/** 当前光标所指骰子下标（仅 Selecting 阶段有意义） */
	int32 CursorIndex = 0;

	UPROPERTY()
	TObjectPtr<UDiceMainMenuWidget> MainMenuWidget;

	UPROPERTY()
	TObjectPtr<UDiceGameWidget> GameWidget;

	UPROPERTY()
	TObjectPtr<UDiceResultWidget> ResultWidget;

	/** 启用 AI 时仅玩家1（下标0）行动回合可操作；热座模式不限制 */
	bool IsHumanTurn() const;

};