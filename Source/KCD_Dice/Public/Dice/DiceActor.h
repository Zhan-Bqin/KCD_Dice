// KCD 骰子游戏 - 表现层物理骰子（可换皮基类）
// 逻辑点数由规则层先行判定，物理滚动只是表演：
// 掷出 → Chaos 物理翻滚 → 停止模拟并把逻辑点数面朝向正上方。
// BP 子类可替换网格、按模型朝向配置六面法线、关闭数字贴面。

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
	virtual void BeginPlay() override;

	/** 在指定位置掷出骰子，物理翻滚后定格到逻辑点数 */
	void ThrowDie(const FVector& Location, int32 LogicalFace, FRandomStream& Random);

	/** 高亮/取消高亮（选中态：放大 + 金字） */
	void SetSelected(bool bInSelected);

	/** WASD 光标悬停（抬升提示，与选中态独立） */
	void SetCursorHover(bool bInHover);

	/** 隐藏并停止物理（保留计分后移出桌面） */
	void HideDie();

	/** 设置定格约束：棋盘中心/半宽（XY 钳制范围）与射线起点高度；HalfExtent 为零则不钳制 */
	void SetSettleBounds(const FVector2D& InCenter, const FVector2D& InHalfExtent, float InTraceStartZ);

	/** 点数 → 面法线（优先读可编辑 FaceNormals，越界回退默认映射） */
	FVector GetFaceNormal(int32 Face) const;

	/** 默认映射：1:+Z 2:+X 3:+Y 4:-Y 5:-X 6:-Z（对立面和为 7） */
	static FVector GetDefaultFaceNormal(int32 Face);

protected:
	/** 是否显示 TextRender 数字（模型自带点数刻面时关闭） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Appearance")
	bool bShowFaceNumbers = true;

	/** 点数 1~6 对应的模型局部法线（按你的骰子模型朝向调整） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Appearance")
	TArray<FVector> FaceNormals;

	/** 物理翻滚时长（秒），到点定格到逻辑点数 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Appearance")
	float SettleTime = 1.2f;

	/** 掷骰水平速度上限（cm/s，小棋盘用小值，防止飞出） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Appearance")
	float ThrowLinearSpeed = 60.f;

	/** 掷骰角速度上限（度/秒） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Appearance")
	float ThrowAngularSpeed = 360.f;

	/** 选中态缩放倍率（相对基础缩放） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Appearance")
	float SelectedScaleMultiplier = 1.15f;

	/** 光标悬停抬升高度（cm，按骰子尺寸调整） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Dice|Appearance")
	float CursorLiftHeight = 2.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dice")
	TObjectPtr<UStaticMeshComponent> Mesh;

private:
	void SettleDie();
	void ApplyHoverOffset();

	UPROPERTY()
	TArray<TObjectPtr<UTextRenderComponent>> FaceTexts;

	FVector BaseScale = FVector(0.18f);

	/** 骰子半高（BeginPlay 按网格包围盒 × 缩放自动计算） */
	float HalfHeight = 9.f;

	/** 定格后的基准高度（光标抬升以此为准） */
	float SettledZ = 0.f;
	bool bSettled = false;

	/** 棋盘约束（由 Director 配置） */
	FVector2D SettleCenter = FVector2D::ZeroVector;
	FVector2D SettleHalfExtent = FVector2D::ZeroVector;
	float SettleTraceStartZ = 0.f;

	int32 PendingFace = 1;
	bool bSelected = false;
	bool bCursorHover = false;
	FTimerHandle SettleTimerHandle;
};