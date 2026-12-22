
#include "RPGAssetManager.h"
#include "AbilitySystemGlobals.h"
#include "Engine/Engine.h"

const FPrimaryAssetType	URPGAssetManager::WeaponItemType = TEXT("Weapon");
const FPrimaryAssetType	URPGAssetManager::PotionItemType = TEXT("Potion");
const FPrimaryAssetType	URPGAssetManager::ArmorItemType = TEXT("Armor");
const FPrimaryAssetType	URPGAssetManager::MaterialItemType = TEXT("Material");

URPGAssetManager& URPGAssetManager::Get()
{
	URPGAssetManager* This = Cast<URPGAssetManager>(GEngine->AssetManager);

	if (This)
	{
		return *This;
	}
	else
	{
		UE_LOG(LogMyRPG, Fatal, TEXT("Invalid AssetManager in DefaultEngine.ini, must be RPGAssetManager!"));
		return *NewObject<URPGAssetManager>(); 
	}
}

void URPGAssetManager::StartInitialLoading()
{
	Super::StartInitialLoading();

	UAbilitySystemGlobals::Get().InitGlobalData();
}