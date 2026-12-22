
#pragma once

#include "MyRPG.h"
#include "Engine/DataAsset.h"
#include "Engine/DeveloperSettings.h"
#include "Data/RPGGameData.h"
#include "RPGDataAssets.generated.h"

class URPGItem;
class FDataValidationContext;
class UGameplayEffect;

UCLASS(BlueprintType)
class MYRPG_API URPGQuestDefinition : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quest)
	FName QuestId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quest)
	FText QuestName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quest, meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quest)
	ERPGQuestCategory Category = ERPGQuestCategory::Main;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quest)
	TArray<FRPGQuestObjective> Objectives;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quest)
	FRPGQuestReward Rewards;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quest)
	FName PrerequisiteQuestId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Quest)
	FName GiverNpcId;
};

UCLASS(BlueprintType)
class MYRPG_API URPGDialogGraph : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Dialog)
	TArray<FRPGDialogNode> Nodes;
};

UCLASS(BlueprintType)
class MYRPG_API URPGGameDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
#endif
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Data)
	TArray<TObjectPtr<URPGItem>> Items;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Data)
	TArray<TObjectPtr<URPGQuestDefinition>> Quests;

	UFUNCTION(BlueprintPure, Category = "RPG|Data")
	URPGItem* FindItem(FName ItemId) const;
};

UCLASS(config = Game, DefaultConfig, meta = (DisplayName = "RPG 背包与任务系统"))
class MYRPG_API URPGSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	static URPGSettings* Get()
	{
		return GetMutableDefault<URPGSettings>();
	}

	UPROPERTY(config, EditAnywhere, Category = "数据", meta = (AllowedClasses = "/Script/Engine.DataAsset"))
	TSoftObjectPtr<URPGGameDataAsset> GameData;

	UPROPERTY(config, EditAnywhere, Category = "数据", meta = (AllowedClasses = "/Script/Engine.GameplayEffect"))
	TSoftClassPtr<UGameplayEffect> DefaultCooldownEffect;

	UPROPERTY(config, EditAnywhere, Category = "数据", meta = (AllowedClasses = "/Script/Engine.GameplayEffect"))
	TSoftClassPtr<UGameplayEffect> DefaultStaggerEffect;
};
