#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RPGDamageNumberWidgetBase.generated.h"

UCLASS(Abstract, Blueprintable)
class MYRPG_API URPGDamageNumberWidgetBase : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Damage", meta = (ExposeOnSpawn))
	float DamageAmount = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Damage", meta = (ExposeOnSpawn))
	FVector WorldAnchor = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Damage", meta = (ExposeOnSpawn))
	bool bHeavyHit = false;
};
