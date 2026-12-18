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
	constexpr float DiceScale = 0.18f;        // 引擎立方体 100cm → 18cm 骰子
	constexpr float DiceScaleSelected = 0.21f;
	constexpr float RestHeight = 9.2f;        // 桌面 z=0 上的静置高度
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
	Mesh->SetWorldScale3D(FVector(DiceScale));
	Mesh->SetSimulatePhysics(false);
	Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));

	// 六个面的点数文字（局部空间：立方体半边长 50）
	for (int32 Face = 1; Face <= 6; ++Face)
	{
		UTextRenderComponent* Text = CreateDefaultSubobject<UTextRenderComponent>(
			*FString::Printf(TEXT("FaceText%d"), Face));
		Text->SetupAttachment(Mesh);
		Text->SetText(FText::AsNumber(Face));
		Text->SetWorldSize(60.f); // 受父级 0.18 缩放 → 约 11cm
		Text->SetHorizontalAlignment(EHTA_Center);
		Text->SetVerticalAlignment(EVRTA_TextCenter);
		Text->SetTextRenderColor(FColor::Black);
		const FVector Normal = GetFaceNormal(Face);
		Text->SetRelativeLocation(Normal * 51.f);
		// TextRender 法线为局部 +X，旋转到面向外
		Text->SetRelativeRotation(FQuat::FindBetweenNormals(FVector::XAxisVector, Normal).Rotator());
		FaceTexts.Add(Text);
	}
}

FVector ADiceActor::GetFaceNormal(int32 Face)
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

void ADiceActor::ThrowDie(const FVector& Location, int32 LogicalFace, FRandomStream& Random)
{
	PendingFace = FMath::Clamp(LogicalFace, 1, 6);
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
		Random.FRandRange(-250.f, 250.f),
		Random.FRandRange(-250.f, 250.f),
		Random.FRandRange(50.f, 150.f)));
	Mesh->SetPhysicsAngularVelocityInDegrees(FVector(
		Random.FRandRange(-720.f, 720.f),
		Random.FRandRange(-720.f, 720.f),
		Random.FRandRange(-720.f, 720.f)));

	GetWorldTimerManager().SetTimer(SettleTimerHandle, this, &ADiceActor::SettleDie, SettleTime, false);
}

void ADiceActor::SettleDie()
{
	Mesh->SetSimulatePhysics(false);

	// 停在桌面静置高度，逻辑点数面朝上（表演服从逻辑）
	FVector Location = GetActorLocation();
	Location.Z = RestHeight;
	SetActorLocation(Location);
	SetActorRotation(FQuat::FindBetweenNormals(GetFaceNormal(PendingFace), FVector::UpVector));
}

void ADiceActor::SetSelected(bool bInSelected)
{
	bSelected = bInSelected;
	Mesh->SetWorldScale3D(FVector(bSelected ? DiceScaleSelected : DiceScale));
	const FColor TextColor = bSelected ? FColor(255, 200, 0) : FColor::Black;
	for (UTextRenderComponent* Text : FaceTexts)
	{
		if (Text)
		{
			Text->SetTextRenderColor(TextColor);
		}
	}
}

void ADiceActor::HideDie()
{
	GetWorldTimerManager().ClearTimer(SettleTimerHandle);
	Mesh->SetSimulatePhysics(false);
	SetActorHiddenInGame(true);
}