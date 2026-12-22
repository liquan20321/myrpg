// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "MyRPG.h"
#include "GameFramework/GameModeBase.h"
#include "RPGGameModeBase.generated.h"


UCLASS()
class MYRPG_API ARPGGameModeBase : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARPGGameModeBase();
	virtual void ResetLevel() override;
	virtual bool HasMatchEnded() const override;
	UFUNCTION(BlueprintCallable, Category=Game)
	virtual void GameOver();

protected:
	UFUNCTION(BlueprintImplementableEvent, Category=Game, meta=(DisplayName="DoRestart", ScriptName="DoRestart"))
	void K2_DoRestart();

	UFUNCTION(BlueprintImplementableEvent, Category=Game, meta=(DisplayName="OnGameOver", ScriptName="OnGameOver"))
	void K2_OnGameOver();

	UPROPERTY(BlueprintReadOnly, Category=Game)
	uint32 bGameOver : 1;
};
