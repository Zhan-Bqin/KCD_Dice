// KCD 骰子游戏 - 牌桌导演实现

#include "Dice/DiceTableDirector.h"
#include "Dice/DiceActor.h"
#include "Game/DiceGameModeBase.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"

ADiceTableDirector::ADiceTableDirector()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

void ADiceTableDirector::InitTable(ADiceGameModeBase* InGameMode)
{
	GameMode = InGameMode;
	if (!GameMode)
	{
		return;
	}

	BuildEnvironment();
	VisualRandom.GenerateNewSeed();

	// 骰子演员池
	for (int32 i = 0; i < 6; ++i)
	{
		ADiceActor* Die = GetWorld()->SpawnActor<ADiceActor>(FVector(0, 0, -1000), FRotator::ZeroRotator);
		if (Die)
		{
			Die->HideDie();
			DicePool.Add(Die);
		}
	}

	GameMode->OnDiceRolled.AddDynamic(this, &ADiceTableDirector::HandleDiceRolled);
	GameMode->OnSelectionChanged.AddDynamic(this, &ADiceTableDirector::HandleSelectionChanged);
	GameMode->OnSelectionConfirmed.AddDynamic(this, &ADiceTableDirector::HandleSelectionConfirmed);
	GameMode->OnTurnEnded.AddDynamic(this, &ADiceTableDirector::HandleTurnEnded);
}

void ADiceTableDirector::BuildEnvironment()
{
	UStaticMesh* CubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (!CubeMesh)
	{
		return;
	}

	auto MakeBox = [&](const FVector& Location, const FVector& Scale) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Box = NewObject<UStaticMeshComponent>(this);
		Box->SetStaticMesh(CubeMesh);
		Box->SetupAttachment(RootComponent);
		Box->SetRelativeLocation(Location);
		Box->SetRelativeScale3D(Scale);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->RegisterComponent();
		return Box;
	};

	// 桌面：3000x3000，顶面 z=0
	MakeBox(FVector(0, 0, -50), FVector(30, 30, 1));

	// 围栏：1240x1240 骰盘，高 300，防止骰子飞出
	MakeBox(FVector(620, 0, 150), FVector(0.4f, 12.8f, 3));
	MakeBox(FVector(-620, 0, 150), FVector(0.4f, 12.8f, 3));
	MakeBox(FVector(0, 620, 150), FVector(12.8f, 0.4f, 3));
	MakeBox(FVector(0, -620, 150), FVector(12.8f, 0.4f, 3));

	// 灯光（保证空关卡也有基本照明）
	UDirectionalLightComponent* Sun = NewObject<UDirectionalLightComponent>(this);
	Sun->SetupAttachment(RootComponent);
	Sun->SetMobility(EComponentMobility::Movable);
	Sun->SetRelativeRotation(FRotator(-50.f, 30.f, 0.f));
	Sun->SetIntensity(8.f);
	Sun->RegisterComponent();

	USkyLightComponent* Sky = NewObject<USkyLightComponent>(this);
	Sky->SetupAttachment(RootComponent);
	Sky->SetMobility(EComponentMobility::Movable);
	Sky->SourceType = ESkyLightSourceType::SLS_CapturedScene;
	Sky->bRealTimeCapture = true;
	Sky->Intensity = 1.f;
	Sky->RegisterComponent();

	// 俯视相机：从玩家侧看向骰盘
	if (APlayerController* PC = GetWorld()->GetFirstPlayerController())
	{
		ACameraActor* Camera = GetWorld()->SpawnActor<ACameraActor>(
			FVector(0, -850, 950), FRotator(-48.f, 90.f, 0.f));
		if (Camera)
		{
			PC->SetViewTarget(Camera);
		}
	}
}

void ADiceTableDirector::HandleDiceRolled(int32 PlayerIndex, const TArray<int32>& Faces)
{
	LastSelectionMask = 0;
	ActiveSlots.Reset();
	for (ADiceActor* Die : DicePool)
	{
		if (Die)
		{
			Die->HideDie();
		}
	}

	const int32 NumDice = FMath::Min(Faces.Num(), DicePool.Num());
	for (int32 i = 0; i < NumDice; ++i)
	{
		ActiveSlots.Add(i);
		const FVector Location(
			-250.f + i * 100.f + VisualRandom.FRandRange(-20.f, 20.f),
			VisualRandom.FRandRange(-150.f, 150.f),
			300.f);
		DicePool[i]->ThrowDie(Location, Faces[i], VisualRandom);
	}
}

void ADiceTableDirector::HandleSelectionChanged(int32 SelectedMask, int32 PreviewScore)
{
	LastSelectionMask = SelectedMask;
	for (int32 i = 0; i < ActiveSlots.Num(); ++i)
	{
		if (DicePool.IsValidIndex(ActiveSlots[i]) && DicePool[ActiveSlots[i]])
		{
			DicePool[ActiveSlots[i]]->SetSelected((SelectedMask & (1 << i)) != 0);
		}
	}
}

void ADiceTableDirector::HandleSelectionConfirmed(int32 Score, int32 TurnScore, int32 RemainingDice)
{
	// 移除已保留骰子，剩余骰子顺序与 GameMode 的 CurrentFaces 保持一致
	TArray<int32> NewSlots;
	for (int32 i = 0; i < ActiveSlots.Num(); ++i)
	{
		ADiceActor* Die = DicePool.IsValidIndex(ActiveSlots[i]) ? DicePool[ActiveSlots[i]].Get() : nullptr;
		if (!Die)
		{
			continue;
		}
		if (LastSelectionMask & (1 << i))
		{
			Die->HideDie();
		}
		else
		{
			Die->SetSelected(false);
			NewSlots.Add(ActiveSlots[i]);
		}
	}
	ActiveSlots = MoveTemp(NewSlots);
	LastSelectionMask = 0;
}

void ADiceTableDirector::HandleTurnEnded(int32 PlayerIndex, int32 GainedScore, bool bBusted)
{
	for (ADiceActor* Die : DicePool)
	{
		if (Die)
		{
			Die->HideDie();
		}
	}
	ActiveSlots.Reset();
	LastSelectionMask = 0;
}