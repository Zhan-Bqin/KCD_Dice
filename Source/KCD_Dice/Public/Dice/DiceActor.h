// KCD 骰子游戏 - 表现层物理骰子
// 逻辑点数由规则层先行判定，物理滚动只是表演：
// 掷出 → Chaos 物理翻滚 1.2 秒 → 停止模拟并把逻辑点数面朝向正上方。
// 六个面用 TextRender 显示点数（对立面之和为 7，与真实骰子一致）。

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DiceActor.generated.h"

class UStaticMeshComponent;
class UTextRenderComponent;

UCLASS()
class KCD_DICE_API ADiceActor : public AActor
{
	GENERATED_BODY()

public:
	ADiceActor();

	/** 在指定位置掷出骰子，物理翻滚后定格到逻辑点数 */
	void ThrowDie(const FVector& Location, int32 LogicalFace, FRandomStream& Random);

	/** 高亮/取消高亮（选中态：放大 + 金字） */
	void SetSelected(bool bInSelected);

	/** 隐藏并停止物理（保留计分后移出桌面） */
	void HideDie();

	/** 点数 → 骰子局部空间的面法线（1:+Z 6:-Z 2:+X 5:-X 3:+Y 4:-Y） */
	static FVector GetFaceNormal(int32 Face);

private:
	void SettleDie();

	UPROPERTY(VisibleAnywhere, Category = "Dice")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> FaceTexts;

	int32 PendingFace = 1;
	bool bSelected = false;
	FTimerHandle SettleTimerHandle;
};