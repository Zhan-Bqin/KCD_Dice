// KCD 骰子游戏 - 权威回合状态机
//
// 阶段流转：
//   StartTurn → Rolling → Selecting → BankOrReroll
//                  │         ↑            │
//                  │         └─ Reroll ───┤
//                  └─ Bust ──→ TurnEnd ←── Bank
//                                │
//                                └→ 下一回合 / GameOver（达标）
//
// 玩家与 AI 走完全相同的四个意图接口，AI 不开后门。

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Dice/DiceScoringEngine.h"
#include "Dice/DiceProbabilityTable.h"
#include "Dice/DiceAIBrain.h"
#include "Game/DiceGameState.h"
#include "DiceGameModeBase.generated.h"

class ADiceAIController;
class ADiceTableDirector;
class UDiceMainMenuWidget;
class UDiceGameWidget;
class UDiceResultWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDicePhaseChanged, EDiceGamePhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDiceRolled, int32, PlayerIndex, const TArray<int32>&, Faces);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDiceSelectionChanged, int32, SelectedMask, int32, PreviewScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDiceSelectionConfirmed, int32, Score, int32, TurnScore, int32, RemainingDice);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnDiceTurnEnded, int32, PlayerIndex, int32, GainedScore, bool, bBusted);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDiceGameOver, int32, WinnerIndex, int32, FinalScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDiceMatchLog, EDiceLogType, InLogType, const FString&, Line);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnDiceBust, int32, PlayerIndex, int32, LostScore);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDiceTurnStarted, int32, NewPlayerIndex);

UCLASS()
class KCD_DICE_API ADiceGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ADiceGameModeBase();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void BeginPlay() override;

	// ---------- 玩家意图接口（人类与 AI 共用） ----------

	/** 主菜单"开始游戏"调用：开启第一回合 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void StartMatch();

	/** Selecting 阶段：勾选/取消勾选一颗骰子 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	bool ToggleDiceSelection(int32 DiceIndex);

	/** Selecting 阶段：确认保留所选骰子（必须非空且全部可计分） */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	bool ConfirmSelection();

	/** BankOrReroll 阶段：落袋，回合分计入总分并换边 */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	bool RequestBank();

	/** BankOrReroll 阶段：续掷剩余骰子（热骰则重掷全部 6 颗） */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	bool RequestReroll();

	UFUNCTION(BlueprintPure, Category = "Dice")
	ADiceGameState* GetDiceGameState() const;

	/** 牌桌导演（鼠标点选骰子时反查下标用） */
	UFUNCTION(BlueprintPure, Category = "Dice")
	ADiceTableDirector* GetTableDirector() const { return TableDirector; }

	/** 写入一条对局信息流（GM 各节点与 AI 决策调用，WBP 滚动框显示） */
	UFUNCTION(BlueprintCallable, Category = "Dice")
	void AddMatchLog(EDiceLogType InLogType, const FString& Line);

	const FDiceProbabilityTable& GetProbabilityTable() const { return ProbabilityTable; }

	// ---------- 事件广播（供 UI / AI / 日志订阅） ----------

	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDicePhaseChanged OnPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceRolled OnDiceRolled;

	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceSelectionChanged OnSelectionChanged;

	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceSelectionConfirmed OnSelectionConfirmed;

	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceTurnEnded OnTurnEnded;

	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceGameOver OnGameOver;

	/** 对局信息流（掷骰/保留/落袋/爆掉/AI决策/系统） */
	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceMatchLog OnMatchLog;

	/** 爆掉（清零前广播，LostScore 为被清零的回合分，供横幅提示） */
	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceBust OnBust;

	/** 新回合开始（NewPlayerIndex：0=玩家 1=AI，供横幅提示） */
	UPROPERTY(BlueprintAssignable, Category = "Dice|Events")
	FOnDiceTurnStarted OnTurnStarted;

	// ---------- 规则配置 ----------

	/** 目标分数，先达到者获胜 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "Dice|Rules")
	int32 TargetScore = KCD::DefaultTargetScore;

	/** 回合切换延迟（秒），便于观察结算 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "Dice|Rules")
	float TurnTransitionDelay = 2.0f;

	/** 随机种子，0 = 每局随机；非 0 可用于复现调试 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "Dice|Rules")
	int32 RandomSeed = 0;

	// ---------- AI 配置 ----------

	/** 是否启用 AI 对手（关闭则同键盘双人热座） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "Dice|AI")
	bool bEnableAI = true;

	/** AI 难度（风险偏好 + 犯错率） */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Config, Category = "Dice|AI")
	EDiceAIDifficulty AIDifficulty = EDiceAIDifficulty::Normal;

	UPROPERTY(EditDefaultsOnly, Category = "Dice|AI")
	TSubclassOf<ADiceAIController> AIControllerClass;

	/** 牌桌表现导演（桌面/骰子/相机），开局自动生成 */
	UPROPERTY(EditDefaultsOnly, Category = "Dice|Presentation")
	TSubclassOf<ADiceTableDirector> TableDirectorClass;

	// ---------- UI 配置（可替换为自定义 WBP 子类） ----------

	/** 主菜单控件类：可指向继承 UDiceMainMenuWidget 的 WBP */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dice|UI")
	TSubclassOf<UDiceMainMenuWidget> MainMenuWidgetClass;

	/** 对局 HUD 控件类：可指向继承 UDiceGameWidget 的 WBP */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dice|UI")
	TSubclassOf<UDiceGameWidget> GameWidgetClass;

	/** 结算控件类：可指向继承 UDiceResultWidget 的 WBP */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dice|UI")
	TSubclassOf<UDiceResultWidget> ResultWidgetClass;

private:
	void StartTurn();
	void RollActiveDice(int32 NumDice);
	void EndTurn(bool bBusted);
	void SetPhase(EDiceGamePhase NewPhase);
	void ScheduleNextTurn();
	TArray<int32> GetSelectedFaces() const;
	FString GetPlayerName(int32 PlayerIndex) const;

	FDiceScoringEngine ScoringEngine;
	FDiceProbabilityTable ProbabilityTable;
	FRandomStream Random;
	FTimerHandle TurnTimerHandle;

	UPROPERTY()
	TObjectPtr<ADiceAIController> AIController;

	UPROPERTY()
	TObjectPtr<ADiceTableDirector> TableDirector;
};