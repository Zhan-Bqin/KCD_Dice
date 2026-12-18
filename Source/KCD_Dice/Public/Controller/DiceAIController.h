// KCD 骰子游戏 - AI 玩家控制器
// 订阅 GameMode 阶段事件，轮到自己时延迟"思考"，再逐颗勾选骰子并确认，
// 与人类玩家走完全相同的意图接口，不开后门。

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Controller.h"
#include "Dice/DiceAIBrain.h"
#include "DiceAIController.generated.h"

class ADiceGameModeBase;
enum class EDiceGamePhase : uint8;

UCLASS()
class KCD_DICE_API ADiceAIController : public AController
{
	GENERATED_BODY()

public:
	/** 由 GameMode 在开局时调用：绑定事件、初始化大脑与难度 */
	void InitAI(ADiceGameModeBase* InGameMode, int32 InPlayerIndex, EDiceAIDifficulty Difficulty);

private:
	UFUNCTION()
	void HandlePhaseChanged(EDiceGamePhase NewPhase);

	bool IsMyTurn() const;
	FDiceAIContext BuildContext() const;
	float ThinkDelay() const;

	void ThinkSelection();
	void ToggleNextDie();
	void FinishSelection();
	void ThinkBankOrReroll();
	void CancelPendingActions();

	UPROPERTY()
	TObjectPtr<ADiceGameModeBase> GameMode;

	/** AI 执掌的玩家下标（默认玩家2） */
	int32 PlayerIndex = 1;

	TUniquePtr<FDiceAIBrain> Brain;
	FRandomStream AIRandom;

	FTimerHandle ThinkTimerHandle;
	FTimerHandle ActionTimerHandle;

	/** 待执行的保留掩码与已勾选掩码（逐颗勾选的可视化节奏） */
	uint8 PendingMask = 0;
	uint8 ToggledMask = 0;
};