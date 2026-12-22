
#include "RPGEquipmentComponent.h"
#include "RPGCharacterBase.h"
#include "RPGAssetManager.h"
#include "Items/RPGItem.h"
#include "Items/RPGWeaponItem.h"
#include "Abilities/RPGGameplayAbility.h"
#include "Abilities/RPGAbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

URPGEquipmentComponent::URPGEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}


ARPGCharacterBase* URPGEquipmentComponent::GetOwnerCharacter() const
{
	return Cast<ARPGCharacterBase>(GetOwner());
}

void URPGEquipmentComponent::SetInventorySource(const TScriptInterface<IRPGInventoryInterface>& InSource)
{
	ClearInventorySource();
	InventorySource = InSource;
	if (InventorySource)
	{
		InventoryUpdateHandle = InventorySource->GetSlottedItemChangedDelegate().AddUObject(this, &URPGEquipmentComponent::OnItemSlotChanged);
		InventoryLoadedHandle = InventorySource->GetInventoryLoadedDelegate().AddUObject(this, &URPGEquipmentComponent::RefreshSlottedGameplayAbilities);
		RefreshSlottedGameplayAbilities();
	}
}//清理旧引用，赋值，订阅委托，刷新。

void URPGEquipmentComponent::ClearInventorySource()
{
	if (InventorySource)
	{
		if (InventoryUpdateHandle.IsValid())
		{
			InventorySource->GetSlottedItemChangedDelegate().Remove(InventoryUpdateHandle);
			InventoryUpdateHandle.Reset();
		}
		if (InventoryLoadedHandle.IsValid())
		{
			InventorySource->GetInventoryLoadedDelegate().Remove(InventoryLoadedHandle);
			InventoryLoadedHandle.Reset();//remove是清空委托方的句柄，reset是清空当前类里面的留存的句柄。
		}
	}
	InventorySource = nullptr;
}

void URPGEquipmentComponent::OnAbilitiesInitialized()
{
	AddSlottedGameplayAbilities();
}

void URPGEquipmentComponent::OnAbilitiesUninitialized(bool bRemoveAll)
{
	RemoveSlottedGameplayAbilities(bRemoveAll);
}

void URPGEquipmentComponent::OnItemSlotChanged(FRPGItemSlot ItemSlot, FRPGItemKey Key)
{
	RefreshSlottedGameplayAbilities();
}

void URPGEquipmentComponent::RefreshSlottedGameplayAbilities()
{
	if (GetOwnerCharacter() && GetOwnerCharacter()->AreAbilitiesInitialized())
	{
		RemoveSlottedGameplayAbilities(false);
		AddSlottedGameplayAbilities();
	}
	RefreshEquippedWeaponVisual();
	RefreshEquippedWeaponEffects();
}

void URPGEquipmentComponent::FillSlottedAbilitySpecs(TMap<FRPGItemSlot, FGameplayAbilitySpec>& SlottedAbilitySpecs)
{
	ARPGCharacterBase* OwnerCharacter = GetOwnerCharacter();
	if (!OwnerCharacter)
	{
		return;
	}
	
	for (const TPair<FRPGItemSlot, TSubclassOf<URPGGameplayAbility>>& DefaultPair : DefaultSlottedAbilities)
	{
		if (DefaultPair.Value.Get())//防止填表有的未填 而引发的bug，
		{
			SlottedAbilitySpecs.Add(DefaultPair.Key, FGameplayAbilitySpec(DefaultPair.Value, OwnerCharacter->GetCharacterLevel(), INDEX_NONE, this));
		}//GiveAbility需要FGameplayAbilityApec，引申出要填的四个参数。
	}
	if (InventorySource)
	{
		const TMap<FRPGItemSlot, FRPGItemKey>& SlottedItemMap = InventorySource->GetSlottedItemMap();

		for (const TPair<FRPGItemSlot, FRPGItemKey>& ItemPair : SlottedItemMap)
		{
			URPGItem* SlottedItem = ItemPair.Value.Item;
			int32 AbilityLevel = OwnerCharacter->GetCharacterLevel();
			if (SlottedItem && SlottedItem->ItemType == URPGAssetManager::WeaponItemType)
			{
				AbilityLevel = ItemPair.Value.Level;
			}
			if (SlottedItem && SlottedItem->GrantedAbility)
			{
				SlottedAbilitySpecs.Add(ItemPair.Key, FGameplayAbilitySpec(SlottedItem->GrantedAbility, AbilityLevel, INDEX_NONE, SlottedItem));
			}
		}
	}
}

void URPGEquipmentComponent::AddSlottedGameplayAbilities()
{
	ARPGCharacterBase* OwnerCharacter = GetOwnerCharacter();
	UAbilitySystemComponent* ASC = OwnerCharacter ? OwnerCharacter->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return;
	}
	TMap<FRPGItemSlot, FGameplayAbilitySpec> SlottedAbilitySpecs;
	FillSlottedAbilitySpecs(SlottedAbilitySpecs);
	for (const TPair<FRPGItemSlot, FGameplayAbilitySpec>& SpecPair : SlottedAbilitySpecs)
	{
		FGameplayAbilitySpecHandle& SpecHandle = SlottedAbilities.FindOrAdd(SpecPair.Key);
		if (!SpecHandle.IsValid())
		{
			SpecHandle = ASC->GiveAbility(SpecPair.Value);
		}
	}
}

void URPGEquipmentComponent::RemoveSlottedGameplayAbilities(bool bRemoveAll)
{
	ARPGCharacterBase* OwnerCharacter = GetOwnerCharacter();
	UAbilitySystemComponent* ASC = OwnerCharacter ? OwnerCharacter->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return;
	}
	TMap<FRPGItemSlot, FGameplayAbilitySpec> SlottedAbilitySpecs;

	if (!bRemoveAll)
	{
		FillSlottedAbilitySpecs(SlottedAbilitySpecs);
	}

	for (TPair<FRPGItemSlot, FGameplayAbilitySpecHandle>& ExistingPair : SlottedAbilities)
	{
		FGameplayAbilitySpec* FoundSpec = ASC->FindAbilitySpecFromHandle(ExistingPair.Value);
		bool bShouldRemove = bRemoveAll || !FoundSpec;

		if (!bShouldRemove)
		{
			FGameplayAbilitySpec* DesiredSpec = SlottedAbilitySpecs.Find(ExistingPair.Key);

			if (!DesiredSpec || DesiredSpec->Ability != FoundSpec->Ability || DesiredSpec->SourceObject != FoundSpec->SourceObject
				|| DesiredSpec->Level != FoundSpec->Level)
			{
				bShouldRemove = true;
			}
		}

		if (bShouldRemove)
		{
			if (FoundSpec)
			{
				ASC->ClearAbility(ExistingPair.Value);
			}
			ExistingPair.Value = FGameplayAbilitySpecHandle();
		}
	}
}

void URPGEquipmentComponent::RefreshEquippedWeaponVisual()
{
	ARPGCharacterBase* OwnerCharacter = GetOwnerCharacter();
	if (!OwnerCharacter)
	{
		return;
	}
	URPGWeaponItem* NewWeapon = nullptr;
	FRPGItemKey NewKey;
	FRPGItemSlot BestSlot;
	if (InventorySource)
	{
		for (const TPair<FRPGItemSlot, FRPGItemKey>& Pair : InventorySource->GetSlottedItemMap())
		{
			URPGWeaponItem* Weapon = Cast<URPGWeaponItem>(Pair.Value.Item);
			if (!Weapon)
			{
				continue;
			}
			if (!NewWeapon
				|| Pair.Key.ItemType.ToString() < BestSlot.ItemType.ToString()
				|| (Pair.Key.ItemType == BestSlot.ItemType && Pair.Key.SlotNumber < BestSlot.SlotNumber))
			{
				NewWeapon = Weapon;
				NewKey = Pair.Value;
				BestSlot = Pair.Key;
			}
		}
	}

	if (NewKey == EquippedWeaponKey)
	{
		return;
	}
	if (EquippedWeaponActor)
	{
		EquippedWeaponActor->Destroy();
		EquippedWeaponActor = nullptr;
	}
	EquippedWeaponItem = NewWeapon;
	EquippedWeaponKey = NewKey;

	if (!NewWeapon || !NewWeapon->WeaponActor || !GetWorld())
	{
		return;
	}
//以下为附加的插槽位置。
	FActorSpawnParameters Params;
	Params.Owner = OwnerCharacter;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	EquippedWeaponActor = GetWorld()->SpawnActor<AActor>(NewWeapon->WeaponActor, OwnerCharacter->GetActorTransform(), Params);
	if (EquippedWeaponActor)
	{
		USkeletalMeshComponent* OwnerMesh = OwnerCharacter->GetMesh();
		const FName Socket = NewWeapon->AttachSocket;
		if (OwnerMesh && OwnerMesh->DoesSocketExist(Socket))
		{
			EquippedWeaponActor->AttachToComponent(OwnerMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
		}
		else
		{
			EquippedWeaponActor->AttachToComponent(OwnerMesh, FAttachmentTransformRules::KeepRelativeTransform);
		}
	}
}

void URPGEquipmentComponent::RefreshEquippedWeaponEffects()
{
	ARPGCharacterBase* OwnerCharacter = GetOwnerCharacter();
	UAbilitySystemComponent* ASC = OwnerCharacter ? OwnerCharacter->GetAbilitySystemComponent() : nullptr;
	if (!ASC)
	{
		return;
	}
	for (const FActiveGameplayEffectHandle& Handle : EquippedWeaponEffectHandles)
	{
		if (Handle.IsValid())
		{
			ASC->RemoveActiveGameplayEffect(Handle);
		}
	}
	EquippedWeaponEffectHandles.Empty();
	if ( OwnerCharacter->GetLocalRole() != ROLE_Authority || !EquippedWeaponItem)
	{
		return;
	}
	for (const TSubclassOf<UGameplayEffect>& EffectClass : EquippedWeaponItem->GrantedEffects)
	{
		if (!EffectClass)
		{
			continue;
		}
		FGameplayEffectContextHandle EffectContext = ASC->MakeEffectContext();
		EffectContext.AddSourceObject(EquippedWeaponItem);
		const FGameplayEffectSpecHandle SpecHandle = ASC->MakeOutgoingSpec(EffectClass, EquippedWeaponKey.Level, EffectContext);
		if (SpecHandle.IsValid())
		{
			const FActiveGameplayEffectHandle ActiveHandle = ASC->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
			if (ActiveHandle.IsValid())
			{
				EquippedWeaponEffectHandles.Add(ActiveHandle);
			}
		}
	}
}
