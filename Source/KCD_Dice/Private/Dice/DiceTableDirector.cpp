// KCD 骰子游戏 - 牌桌导演实现

#include "Dice/DiceTableDirector.h"
#include "Dice/DiceActor.h"
#include "Game/DiceGameModeBase.h"
#include "Controller/DicePlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Camera/CameraActor.h"
#include "GameFramework/PlayerController.h"

DEFINE_LOG_CATEGORY_STATIC(LogDiceTable, Log, All);

ADiceTableDirector::ADiceTableDirector()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	DiceClass = ADiceActor::StaticClass();
}

void ADiceTableDirector::InitTable(ADiceGameModeBase* InGameMode)
{
	GameMode = InGameMode;
	if (!GameMode)
	{
		return;
	}

	if (bAutoBuildEnvironment)
	{
		BuildEnvironment();
	}

	// 相机：优先指向场景中的棋盘 Actor，否则占位模式自造俯视相机
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (PC)
	{
		if (ViewTargetOverride)
		{
			PC->SetViewTarget(ViewTargetOverride);
		}
		else if (bAutoBuildEnvironment)
		{
			ACameraActor* Camera = GetWorld()->SpawnActor<ACameraActor>(
				FVector(0, -850, 950), FRotator(-48.f, 90.f, 0.f));
			if (Camera)
			{
				PC->SetViewTarget(Camera);
			}
		}
	}

	VisualRandom.GenerateNewSeed();

	// 骰子按锚点生成（DiceClass 指向自定义 BP 骰子）
	{
		TSubclassOf<ADiceActor> SpawnClass = ADiceActor::StaticClass();
		if (DiceClass)
		{
			SpawnClass = DiceClass;
		}
		for (int32 i = 0; i < 6; ++i)
		{
			ADiceActor* Die = GetWorld()->SpawnActor<ADiceActor>(SpawnClass, ThrowOrigin, FRotator::ZeroRotator);
			if (Die)
			{
				Die->HideDie();
				DicePool.Add(Die);
			}
		}
		UE_LOG(LogDiceTable, Log, TEXT("[Director] 已按类 %s 在锚点 %s 生成 %d 颗骰子，棋盘范围 %s"),
			*GetNameSafe(SpawnClass), *ThrowOrigin.ToString(), DicePool.Num(), *BoardSize.ToString());
	}

	GameMode->OnDiceRolled.AddDynamic(this, &ADiceTableDirector::HandleDiceRolled);
	GameMode->OnSelectionChanged.AddDynamic(this, &ADiceTableDirector::HandleSelectionChanged);
	GameMode->OnSelectionConfirmed.AddDynamic(this, &ADiceTableDirector::HandleSelectionConfirmed);
	GameMode->OnTurnEnded.AddDynamic(this, &ADiceTableDirector::HandleTurnEnded);

	// 光标悬停表现（WASD 选骰）
	if (ADicePlayerController* DicePC = Cast<ADicePlayerController>(PC))
	{
		DicePC->OnCursorChanged.AddDynamic(this, &ADiceTableDirector::HandleCursorChanged);
	}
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
	const FVector2D BoardCenter(ThrowOrigin.X, ThrowOrigin.Y);
	for (int32 i = 0; i < NumDice; ++i)
	{
		ActiveSlots.Add(i);
		const float RowOffset = (i - (NumDice - 1) * 0.5f) * DiceSpacing;
		const FVector Location = ThrowOrigin + FVector(
			RowOffset + VisualRandom.FRandRange(-0.2f, 0.2f) * DiceSpacing,
			VisualRandom.FRandRange(-1.5f, 1.5f) * DiceSpacing,
			0.f);
		// 定格约束：XY 钳制进棋盘，Z 吸附棋盘表面
		DicePool[i]->SetSettleBounds(BoardCenter, BoardSize * 0.5f, ThrowOrigin.Z);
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

void ADiceTableDirector::HandleCursorChanged(int32 CursorIndex)
{
	for (int32 i = 0; i < ActiveSlots.Num(); ++i)
	{
		if (DicePool.IsValidIndex(ActiveSlots[i]) && DicePool[ActiveSlots[i]])
		{
			DicePool[ActiveSlots[i]]->SetCursorHover(i == CursorIndex);
		}
	}
}

int32 ADiceTableDirector::FindDiceIndex(const ADiceActor* Die) const
{
	if (!Die)
	{
		return INDEX_NONE;
	}
	for (int32 i = 0; i < ActiveSlots.Num(); ++i)
	{
		if (DicePool.IsValidIndex(ActiveSlots[i]) && DicePool[ActiveSlots[i]] == Die)
		{
			return i;
		}
	}
	return INDEX_NONE;
}
