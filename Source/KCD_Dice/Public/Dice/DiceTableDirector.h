// KCD 骰子游戏 - 牌桌导演（纯表现层，配置驱动）
// 订阅 GameMode 事件驱动 3D 表现：掷骰动画、选中高亮、光标悬停、保留移除、回合清场。
// 骰子按锚点生成：DiceClass 指定 BP 骰子类，ThrowOrigin 为棋盘中心上方出生点，
// BoardSize 约束定格范围；ViewTargetOverride 指向带相机的棋盘 Actor。
// bAutoBuildEnvironment = true 时额外生成占位桌面/围栏/灯光/相机（无资产调试用）。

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

	/** 由 GameMode 开局时调用：搭建环境、接入骰子、订阅事件 */
	void InitTable(ADiceGameModeBase* InGameMode);

	/** 骰子演员 → 当前骰子下标（鼠标点选用），未在场返回 INDEX_NONE */
	int32 FindDiceIndex(const ADiceActor* Die) const;

protected:
	/** 自动搭建占位环境（桌面/围栏/灯光/相机）；使用自有场景时关闭 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Presentation")
	bool bAutoBuildEnvironment = true;

	/** 相机目标覆盖：指向你的棋盘 Actor（需带 Camera 组件），优先于自动相机 */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Dice|Presentation")
	TObjectPtr<AActor> ViewTargetOverride;

	/** 骰子类（指向你的 BP_Dice，父类须为 ADiceActor），开局按锚点生成 6 颗 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Presentation")
	TSubclassOf<ADiceActor> DiceClass;

	/** 掷骰出生中心点：XY = 棋盘中心，Z = 棋盘面上方（建议面高 + 30~60） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Presentation")
	FVector ThrowOrigin = FVector(0.f, 0.f, 60.f);

	/** 掷骰横向间距（按骰子尺寸调，3.3cm 骰子建议 10~14） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Presentation")
	float DiceSpacing = 12.f;

	/** 棋盘尺寸（X/Y 全宽），定格位置会被钳制在棋盘内；中心取 ThrowOrigin 的 XY */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Presentation")
	FVector2D BoardSize = FVector2D(81.4f, 81.4f);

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

	UFUNCTION()
	void HandleCursorChanged(int32 CursorIndex);

	UPROPERTY()
	TObjectPtr<ADiceGameModeBase> GameMode;

	/** 6 颗骰子演员池（预放置或生成） */
	UPROPERTY()
	TArray<TObjectPtr<ADiceActor>> DicePool;

	/** 当前骰子下标 → 演员池下标（保留移除后保持与 CurrentFaces 对齐） */
	TArray<int32> ActiveSlots;

	int32 LastSelectionMask = 0;
	FRandomStream VisualRandom;
};