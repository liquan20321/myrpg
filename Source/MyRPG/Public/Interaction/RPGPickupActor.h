
#pragma once

#include "MyRPG.h"
#include "GameFramework/Actor.h"
#include "Data/RPGGameData.h"
#include "Interaction/RPGInteractableInterface.h"
#include "RPGPickupActor.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class URPGItem;
class ARPGPickupActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FRPGOnItemPickedUp, ARPGPickupActor*, Pickup, URPGItem*, Item, int32, AddedQuantity, int32, ItemLevel);

UCLASS(Blueprintable)
class MYRPG_API ARPGPickupActor : public AActor, public IRPGInteractableInterface
{
	GENERATED_BODY()

public:
	ARPGPickupActor();

	//拾取物的各类数据
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Pickup")
	FName ItemId;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Pickup", meta = (ClampMin = "1"))
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Pickup", meta = (ClampMin = "1"))
	int32 ItemLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Pickup")
	bool bAutoPickup = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Pickup", meta = (ClampMin = "0"))
	float RespawnSeconds = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "RPG|Pickup", meta = (ClampMin = "1.0"))
	float PickupRadius = 60.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Pickup")
	TObjectPtr<USphereComponent> Sphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "RPG|Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(BlueprintAssignable, Category = "RPG|Pickup")
	FRPGOnItemPickedUp OnItemPickedUp;

	virtual void Interact_Implementation(APlayerController* PC) override;
	virtual FText GetInteractText_Implementation() const override;

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

private:
	UFUNCTION()
	void HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	bool TryGiveTo(APlayerController* PC);

	void HidePickup();
	void ShowPickup();

	FTimerHandle RespawnTimer;
	bool bPickedUp = false;
};
