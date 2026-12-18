// KCD 骰子游戏 - 牌桌导演（纯表现层）
// 订阅 GameMode 事件驱动 3D 表现：掷骰动画、选中高亮、保留移除、回合清场。
// 同时负责搭建牌桌环境（桌面、围栏、灯光、俯视相机），零美术资产依赖。

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DiceTableDirector.generated.h"

class ADiceGameModeBase;
class ADiceActor;
enum class EDiceGamePhase : uint8;

UCLASS()
class KCD_DICE_API ADiceTableDirector : public AActor
{
	GENERATED_BODY()

public:
	ADiceTableDirector();

	/** 由 GameMode 开局时调用：搭建环境、生成骰子、订阅事件 */
	void InitTable(ADiceGameModeBase* InGameMode);

private:
	void BuildEnvironment();

	UFUNCTION()
	void HandleDiceRolled(int32 PlayerIndex, const TArray<int32>& Faces);

	UFUNCTION()
	void HandleSelectionChanged(int32 SelectedMask, int32 PreviewScore);

	UFUNCTION()
	void HandleSelectionConfirmed(int32 Score, int32 TurnScore, int32 RemainingDice);

	UFUNCTION()
	void HandleTurnEnded(int32 PlayerIndex, int32 GainedScore, bool bBusted);

	UPROPERTY()
	TObjectPtr<ADiceGameModeBase> GameMode;

	/** 6 颗骰子演员池 */
	UPROPERTY()
	TArray<TObjectPtr<ADiceActor>> DicePool;

	/** 当前骰子下标 → 演员池下标（保留移除后保持与 CurrentFaces 对齐） */
	TArray<int32> ActiveSlots;

	int32 LastSelectionMask = 0;
	FRandomStream VisualRandom;
};