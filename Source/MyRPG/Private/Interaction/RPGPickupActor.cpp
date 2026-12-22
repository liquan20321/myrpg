
#include "Interaction/RPGPickupActor.h"
#include "RPGSystemLibrary.h"
#include "Data/RPGDataAssets.h"
#include "Inventory/RPGInventoryComponent.h"
#include "Quests/RPGQuestComponent.h"
#include "Items/RPGItem.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "TimerManager.h"


ARPGPickupActor::ARPGPickupActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Sphere = CreateDefaultSubobject<USphereComponent>(TEXT("Sphere"));
	Sphere->InitSphereRadius(PickupRadius);
	Sphere->SetCollisionProfileName(TEXT("Trigger"));
	RootComponent = Sphere;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ARPGPickupActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);


	if (Sphere)
	{
		Sphere->SetSphereRadius(PickupRadius, /*bUpdateOverlaps*/ true);
	}
}

void ARPGPickupActor::BeginPlay()
{
	Super::BeginPlay();

	if (bAutoPickup)
	{
		Sphere->OnComponentBeginOverlap.AddUniqueDynamic(this, &ARPGPickupActor::HandleOverlap);
	}
}

void ARPGPickupActor::HandleOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (bPickedUp || !OtherActor)
	{
		return;
	}
	UWorld* World = GetWorld();
	APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
	if (PC && OtherActor->IsA<APawn>() && OtherActor == PC->GetPawn())
	{
		TryGiveTo(PC);
	}
}

void ARPGPickupActor::Interact_Implementation(APlayerController* PC)
{
	TryGiveTo(PC);
}

FText ARPGPickupActor::GetInteractText_Implementation() const
{
	return FText::FromString(TEXT("拾取"));
}

bool ARPGPickupActor::TryGiveTo(APlayerController* PC)
{
	if (bPickedUp || ItemId.IsNone())
	{
		return false;
	}
	URPGGameDataAsset* GameData = URPGSystemLibrary::GetGameData();
	URPGItem* Item = GameData ? GameData->FindItem(ItemId) : nullptr;
	if (!Item)
	{
		UE_LOG(LogMyRPG, Warning, TEXT("[RPG] Pickup %s: ItemId=%s 未注册，无法拾取。"), *GetName(), *ItemId.ToString());
		return false;
	}

	bool bOK = false;
	int32 OutAdded = 0;
	if (URPGInventoryComponent* Inventory = URPGSystemLibrary::GetInventory(this))
	{
		FText Feedback;
		bOK = Inventory->TryAddItem(Item, ItemLevel, Quantity, OutAdded, Feedback);
	}
	if (bOK)
	{
		OnItemPickedUp.Broadcast(this, Item, OutAdded, ItemLevel);
		if (URPGQuestComponent* Quest = URPGSystemLibrary::GetQuest(this))
		{
			FText QuestFeedback;
			Quest->ReportEvent(ERPGObjectiveType::Collect, ItemId, Quantity, QuestFeedback);
		}
		if (RespawnSeconds > 0.0f)
		{
			HidePickup();
			GetWorldTimerManager().SetTimer(RespawnTimer, this, &ARPGPickupActor::ShowPickup, RespawnSeconds, false);
		}
		else
		{
			Destroy();
		}
	}
	return bOK;
}

void ARPGPickupActor::HidePickup()
{
	bPickedUp = true;
	SetActorHiddenInGame(true);
	SetActorEnableCollision(false);
}

void ARPGPickupActor::ShowPickup()
{
	bPickedUp = false;
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}

