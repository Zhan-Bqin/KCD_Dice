// KCD 骰子游戏 - 物理骰子实现

#include "Dice/DiceActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float SettleTime = 1.2f;
}

ADiceActor::ADiceActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DiceMesh"));
	RootComponent = Mesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		Mesh->SetStaticMesh(CubeMesh.Object);
	}
	Mesh->SetSimulatePhysics(false);
	Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));

	// 初始化运行时变量
	HalfHeight = 0.f;
	SettledZ = 0.f;
	bSettled = false;
	CursorLiftHeight = 2.0f;
	ThrowLinearSpeed = 300.f;
	ThrowAngularSpeed = 720.f;

	// 默认六面法线（BP 子类可按模型朝向覆盖 FaceNormals）
	for (int32 Face = 1; Face <= 6; ++Face)
	{
		FaceNormals.Add(GetDefaultFaceNormal(Face));
	}

	// 六个面的点数文字（局部空间：立方体半边长 50）
	for (int32 Face = 1; Face <= 6; ++Face)
	{
		UTextRenderComponent* Text = CreateDefaultSubobject<UTextRenderComponent>(
			*FString::Printf(TEXT("FaceText%d"), Face));
		Text->SetupAttachment(Mesh);
		Text->SetText(FText::AsNumber(Face));
		Text->SetWorldSize(60.f);
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetTextRenderColor(FColor::Black);
		const FVector Normal = GetDefaultFaceNormal(Face);
		Text->SetRelativeLocation(Normal * 51.f);
		Text->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::XAxisVector, Normal).Rotator());
		FaceTexts.Add(Text);
	}
}

void ADiceActor::BeginPlay()
{
	Super::BeginPlay();

	// 记录 BP 子类配置的基础缩放，选中态按倍率放大
	BaseScale = Mesh->GetRelativeScale3D();

	// 半高按网格包围盒 × 缩放自动计算（3.3cm 骰子 → 1.65）
	if (const UStaticMesh* StaticMesh = Mesh->GetStaticMesh())
	{
		HalfHeight = StaticMesh->GetBounds().BoxExtent.Z * BaseScale.Z;
	}

	for (UTextRenderComponent* Text : FaceTexts)
	{
		if (Text)
		{
			Text->SetVisibility(bShowFaceNumbers);
		}
	}
}

FVector ADiceActor::GetDefaultFaceNormal(int32 Face)
{
	switch (Face)
	{
	case 1: return FVector::UpVector;
	case 2: return FVector::ForwardVector;
	case 3: return FVector::RightVector;
	case 4: return FVector::RightVector * -1.f;
	case 5: return FVector::ForwardVector * -1.f;
	case 6: return FVector::DownVector;
	default: return FVector::UpVector;
	}
}

FVector ADiceActor::GetFaceNormal(int32 Face) const
{
	const int32 Index = Face - 1;
	if (FaceNormals.IsValidIndex(Index) && !FaceNormals[Index].IsNearlyZero())
	{
		return FaceNormals[Index].GetSafeNormal();
	}
	return GetDefaultFaceNormal(Face);
}

void ADiceActor::SetSettleBounds(const FVector2D& InCenter, const FVector2D& InHalfExtent, float InTraceStartZ)
{
	SettleCenter = InCenter;
	SettleHalfExtent = InHalfExtent;
	SettleTraceStartZ = InTraceStartZ;
}

void ADiceActor::ThrowDie(const FVector& Location, int32 LogicalFace, FRandomStream& Random)
{
	PendingFace = FMath::Clamp(LogicalFace, 1, 6);
	bCursorHover = false;
	bSettled = false;
	SetSelected(false);
	SetActorHiddenInGame(false);

	Mesh->SetSimulatePhysics(false);
	SetActorLocation(Location);
	SetActorRotation(FRotator(
		Random.FRandRange(0.f, 360.f),
		Random.FRandRange(0.f, 360.f),
		Random.FRandRange(0.f, 360.f)));

	Mesh->SetSimulatePhysics(true);
	Mesh->SetPhysicsLinearVelocity(FVector(
		Random.FRandRange(-ThrowLinearSpeed, ThrowLinearSpeed),
		Random.FRandRange(-ThrowLinearSpeed, ThrowLinearSpeed),
		Random.FRandRange(0.3f, 0.8f) * ThrowLinearSpeed));
	Mesh->SetPhysicsAngularVelocityInDegrees(FVector(
		Random.FRandRange(-ThrowAngularSpeed, ThrowAngularSpeed),
		Random.FRandRange(-ThrowAngularSpeed, ThrowAngularSpeed),
		Random.FRandRange(-ThrowAngularSpeed, ThrowAngularSpeed)));

	GetWorldTimerManager().SetTimer(SettleTimerHandle, this, &ADiceActor::SettleDie, FMath::Max(SettleTime, 0.1f), false);
}

void ADiceActor::SettleDie()
{
	Mesh->SetSimulatePhysics(false);
	FVector Location = GetActorLocation();

	// 1) XY 先钳制进棋盘范围（留出一个骰子半宽的边距）
	if (!SettleHalfExtent.IsNearlyZero())
	{
		const float Margin = HalfHeight + 0.2f;
		Location.X = FMath::Clamp(Location.X,
			SettleCenter.X - SettleHalfExtent.X + Margin, SettleCenter.X + SettleHalfExtent.X - Margin);
		Location.Y = FMath::Clamp(Location.Y,
			SettleCenter.Y - SettleHalfExtent.Y + Margin, SettleCenter.Y + SettleHalfExtent.Y - Margin);
	}

	// 2) 从棋盘上方向下找承托面，吸附到其表面（不再使用绝对世界高度）
	const FVector TraceStart(Location.X, Location.Y, FMath::Max(Location.Z, SettleTraceStartZ));
	FHitResult Hit;
	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceStart - FVector(0, 0, 1000),
		ECC_WorldStatic, QueryParams))
	{
		Location.Z = Hit.ImpactPoint.Z + HalfHeight;
	}

	SettledZ = Location.Z;
	bSettled = true;
	Location.Z += bCursorHover ? CursorLiftHeight : 0.f;
	SetActorLocation(Location);
	SetActorRotation(FQuat::FindBetweenNormals(GetFaceNormal(PendingFace), FVector::UpVector));
}

void ADiceActor::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	Mesh->SetRelativeScale3D(BaseScale * (bSelected ? SelectedScaleMultiplier : 1.f));
	const FColor TextColor = bSelected ? FColor(255, 200, 0) : FColor::Black;
	for (UTextRenderComponent* Text : FaceTexts)
	{
		if (Text)
		{
			Text->SetTextRenderColor(TextColor);
		}
	}
}

void ADiceActor::SetCursorHover(bool bInHover)
{
	bCursorHover = bInHover;
	ApplyHoverOffset();
}

void ADiceActor::ApplyHoverOffset()
{
	// 物理翻滚中不干预位置；定格后以基准高度做抬升
	if (!Mesh->IsSimulatingPhysics() && !IsHidden() && bSettled)
	{
		FVector Location = GetActorLocation();
		Location.Z = SettledZ + (bCursorHover ? CursorLiftHeight : 0.f);
		SetActorLocation(Location);
	}
}

void ADiceActor::HideDie()
{
	GetWorldTimerManager().ClearTimer(SettleTimerHandle);
	Mesh->SetSimulatePhysics(false);
	bCursorHover = false;
	bSettled = false;
	SetActorHiddenInGame(true);
}