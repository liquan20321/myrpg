
#pragma once

#include "MyRPG.h"
#include "Engine/AssetManager.h"
#include "RPGAssetManager.generated.h"

UCLASS()
class MYRPG_API URPGAssetManager : public UAssetManager
{
	GENERATED_BODY()

public:
	URPGAssetManager() {}
	virtual void StartInitialLoading() override;
	//四种分类,游戏初始化启动GAS
	static const FPrimaryAssetType	WeaponItemType;
	static const FPrimaryAssetType	PotionItemType;
	static const FPrimaryAssetType	ArmorItemType;
	static const FPrimaryAssetType	MaterialItemType;
	static URPGAssetManager& Get();
};

