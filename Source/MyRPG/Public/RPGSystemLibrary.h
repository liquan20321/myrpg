
#pragma once

#include "MyRPG.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Data/RPGGameData.h"
#include "RPGSystemLibrary.generated.h"

class URPGInventoryComponent;
class URPGQuestComponent;
class URPGDialogSubsystem;
class URPGGameDataAsset;
class URPGShopComponent;
class URPGItem;

UCLASS()
class MYRPG_API URPGSystemLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintCallable, Category = "RPG", DisplayName = "Get Inventory (RPG)", meta = (WorldContext = "WorldContext"))
	static URPGInventoryComponent* GetInventory(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "RPG", DisplayName = "Get Quest (RPG)", meta = (WorldContext = "WorldContext"))
	static URPGQuestComponent* GetQuest(const UObject* WorldContext);

	UFUNCTION(BlueprintCallable, Category = "RPG", DisplayName = "Get Dialog Subsystem (RPG)", meta = (WorldContext = "WorldContext"))
	static URPGDialogSubsystem* GetDialogSubsystem(const UObject* WorldContext);

	UFUNCTION(BlueprintPure, Category = "RPG|Data")
	static URPGGameDataAsset* GetGameData();
	
	UFUNCTION(BlueprintPure, Category = "RPG|UI")
	static ERPGItemCategory GetItemCategory(const URPGItem* Item);

	UFUNCTION(BlueprintCallable, Category = "RPG|Quest", meta = (WorldContext = "WorldContext"))
	static bool ReportQuestEvent(const UObject* WorldContext, ERPGObjectiveType EventType, FName TargetId, int32 Count);

	UFUNCTION(BlueprintCallable, Category = "RPG|Shop", meta = (WorldContext = "WorldContext"))
	static void OpenShop(const UObject* WorldContext, URPGShopComponent* Shop);

	UFUNCTION(BlueprintPure, Category = "RPG|UI")
	static FText GetCategoryLabel(ERPGItemCategory Category);
	
	UFUNCTION(BlueprintPure, Category = "RPG|UI")
	static FText GetRarityLabel(ERPGItemRarity Rarity);

	UFUNCTION(BlueprintPure, Category = "RPG|UI")
	static FText GetStatusLabel(ERPGQuestStatus Status);
};
