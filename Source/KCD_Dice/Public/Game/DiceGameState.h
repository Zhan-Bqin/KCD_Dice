// KCD 骰子游戏 - 对局状态（回合阶段枚举 + 双方比分等公开状态）
// GameMode 负责写入，UI / AI 只读。属性已挂 Replicated，为后续联机扩展留余地。

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "DiceGameState.generated.h"

/** 对局回合阶段（权威状态机由 ADiceGameModeBase 驱动） */
UENUM(BlueprintType)
enum class EDiceGamePhase : uint8
{
	WaitingToStart	UMETA(DisplayName = "等待开始"),
	Rolling			UMETA(DisplayName = "掷骰中"),
	Selecting		UMETA(DisplayName = "选择计分骰"),
	BankOrReroll	UMETA(DisplayName = "落袋或续掷"),
	TurnEnd			UMETA(DisplayName = "回合结束"),
	GameOver		UMETA(DisplayName = "对局结束")
};

/** 对局信息流类型（WBP 滚动框按类型着色） */
UENUM(BlueprintType)
enum class EDiceLogType : uint8
{
	Roll	UMETA(DisplayName = "掷骰"),
	Keep	UMETA(DisplayName = "保留"),
	Bank	UMETA(DisplayName = "落袋"),
	Bust	UMETA(DisplayName = "爆掉"),
	AI		UMETA(DisplayName = "AI决策"),
	System	UMETA(DisplayName = "系统")
};

UCLASS()
class KCD_DICE_API ADiceGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	ADiceGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 玩家总数（1v1） */
	static constexpr int32 NumPlayers = 2;

	UFUNCTION(BlueprintPure, Category = "Dice")
	int32 GetTotalScore(int32 PlayerIndex) const;

	/** 当前回合累计分 */
	UFUNCTION(BlueprintPure, Category = "Dice")
	int32 GetTurnScore() const { return TurnScore; }

	/** 下一次续掷的骰子数：热骰（剩余 0）时重掷全部 6 颗 */
	UFUNCTION(BlueprintPure, Category = "Dice")
	int32 GetDiceToRollCount() const;

	/** 双方总分（下标 0 = 玩家1，1 = 玩家2/AI） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Dice")
	TArray<int32> TotalScores;

	/** 当前行动方下标 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Dice")
	int32 ActivePlayerIndex = 0;

	/** 本回合累计分（爆掉清零，落袋计入总分） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Dice")
	int32 TurnScore = 0;

	/** 当前回合阶段 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Dice")
	EDiceGamePhase Phase = EDiceGamePhase::WaitingToStart;

	/** 当前掷出的骰面（1~6），已保留计分的骰子会从中移除 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Dice")
	TArray<int32> CurrentFaces;

	/** 玩家当前勾选的骰子位掩码（bit i = 勾选 CurrentFaces[i]） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Dice")
	int32 SelectedMask = 0;

	/** 目标分数 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Dice")
	int32 TargetScore = 4000;

	/** 获胜方下标，-1 表示未分胜负 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Replicated, Category = "Dice")
	int32 WinnerIndex = -1;
};