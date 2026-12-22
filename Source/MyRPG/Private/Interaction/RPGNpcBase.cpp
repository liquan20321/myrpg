
#include "Interaction/RPGNpcBase.h"
#include "Inventory/RPGShopComponent.h"
#include "Quests/RPGQuestComponent.h"
#include "Dialogs/RPGDialogSubsystem.h"
#include "RPGSystemLibrary.h"
#include "RPGPlayerControllerBase.h"


ARPGNpcBase::ARPGNpcBase()
{
	PrimaryActorTick.bCanEverTick = false;

	Shop = CreateDefaultSubobject<URPGShopComponent>(TEXT("Shop"));
}

void ARPGNpcBase::Interact_Implementation(APlayerController* PC)
{
	if (URPGQuestComponent* Quest = URPGSystemLibrary::GetQuest(this))
	{
		Quest->HandleNpcInteract(NpcId, DialogGraph != nullptr);
	}
	const bool bCanTalk = DialogGraph != nullptr;
	URPGDialogSubsystem* Dialog = URPGSystemLibrary::GetDialogSubsystem(this);
	if (!bCanTalk || !Dialog)
	{
		if (bIsMerchant && PC)
		{
			if (ARPGPlayerControllerBase* RPGPC = Cast<ARPGPlayerControllerBase>(PC))
			{
				RPGPC->OpenShop(Shop);
			}
		}
		return;
	}
	if (ARPGPlayerControllerBase* RPGPC = Cast<ARPGPlayerControllerBase>(PC))
	{
		RPGPC->SetDialogShop(bIsMerchant ? Shop : nullptr);
	}
	Dialog->StartDialog(DialogGraph, NpcId);
}

FText ARPGNpcBase::GetInteractText_Implementation() const
{
	return bIsMerchant ? FText::FromString(TEXT("交易")) : FText::FromString(TEXT("交谈"));
}

