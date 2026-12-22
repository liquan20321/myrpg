
#include "RPGCharacterBase.h"
#include "Abilities/RPGAbilitySet.h"
#include "Abilities/RPGAbilitySystemComponent.h"
#include "Abilities/RPGAttributeSet.h"
#include "RPGEquipmentComponent.h"
#include "RPGCombatFeelComponent.h"
#include "RPGInventoryInterface.h"
#include "RPGPlayerControllerBase.h"
#include "RPGGameInstanceBase.h"
#include "Inventory/RPGInventoryComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemComponent.h"
#include "GameplayAbilitySpec.h"
#include "Abilities/GameplayAbility.h"
#include "GameplayEffectExtension.h"
#include "GameFramework/GameModeBase.h"
#include "Animation/AnimInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

ARPGCharacterBase::ARPGCharacterBase()
{
	AbilitySystemComponent = CreateDefaultSubobject<URPGAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);//启用网络复制。
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);//网络复制模式，有FUll(所有GE都同步),Mixed(部分同步),Minimal(仅自身)
	AttributeSet = CreateDefaultSubobject<URPGAttributeSet>(TEXT("AttributeSet"));
	EquipmentComponent = CreateDefaultSubobject<URPGEquipmentComponent>(TEXT("RPGEquipmentComponent"));
	CombatFeelComponent = CreateDefaultSubobject<URPGCombatFeelComponent>(TEXT("CombatFeelComponent"));
	CharacterLevel = 1;//等级初值。
	bAbilitiesInitialized = false;
	//表示有属性变化时候的回调函数。
	AttributeSet->OnDamageApplied.AddUObject(this, &ARPGCharacterBase::HandleDamage);
	AttributeSet->OnOutOfHealth.AddUObject(this, &ARPGCharacterBase::Die);
}

UAbilitySystemComponent* ARPGCharacterBase::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void ARPGCharacterBase::AddStartupGameplayAbilities()
{
	check(AbilitySystemComponent);

	InitializeAttributeDelegates();

	if ( !bAbilitiesInitialized)
	{
		StartupSetHandles.Reset();
		for (URPGAbilitySet* Set : AbilitySets)
		{
			if (!Set)
			{
				continue;
			}
			FRPGAbilitySetGrantedHandles Handles;//造一个临时变量，打算存后面给的ga。
			Set->GiveToAbilitySystem(AbilitySystemComponent, GetCharacterLevel(), this, Handles);//把赋予的ga存到该handle里
			StartupSetHandles.Add(MoveTemp(Handles));//UE里的std::move。然后触发移动构造。
		}

		if (EquipmentComponent)
		{
			EquipmentComponent->OnAbilitiesInitialized();
		}

		bAbilitiesInitialized = true;
	}
}

void ARPGCharacterBase::RemoveStartupGameplayAbilities()
{
	check(AbilitySystemComponent);
//根据handle清除对应的GA.
	if ( bAbilitiesInitialized)
	{
		if (EquipmentComponent)
		{
			EquipmentComponent->OnAbilitiesUninitialized(/*bRemoveAll*/ true);
		}
		for (const FRPGAbilitySetGrantedHandles& Handles : StartupSetHandles)
		{
			URPGAbilitySet::TakeFromAbilitySystem(AbilitySystemComponent, Handles);
		}
		StartupSetHandles.Reset();
		bAbilitiesInitialized = false;
	}
}

bool ARPGCharacterBase::IsDead() const
{
	static const FGameplayTag DeadTag = FGameplayTag::RequestGameplayTag(TEXT("Status.Dead"));
	return AbilitySystemComponent && AbilitySystemComponent->HasMatchingGameplayTag(DeadTag);
}

void ARPGCharacterBase::MarkDead()
{
	if (AbilitySystemComponent)
	{
		static const FGameplayTag DeadTag = FGameplayTag::RequestGameplayTag(TEXT("Status.Dead"));
		AbilitySystemComponent->AddLooseGameplayTag(DeadTag);
	}
}

void ARPGCharacterBase::Die()
{
	//非空判断以及ability的取消。
	if (IsDead())
	{
		return;
	}
	MarkDead();
	FinishDeath();
}

void ARPGCharacterBase::FinishDeath()
{
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->CancelAllAbilities();//中断正在施放的能力
	}

	if (UAnimInstance* AnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
	{
		AnimInstance->StopAllMontages(0.f);//立即停止当前的蒙太奇。
	}

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
	}//速度归零加不能移动。

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		DisableInput(PlayerController);
	}//不再接收输入

	// 关胶囊体碰撞，复活时恢复
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	UE_LOG(LogMyRPG, Log, TEXT("%s died"), *GetName());
	
	if (URPGGameInstanceBase* GI = GetWorld() ? GetWorld()->GetGameInstance<URPGGameInstanceBase>() : nullptr)
	{
		GI->OnCharacterKilledNative.Broadcast(this, LastDamageInstigator.Get());
	}//广播对应角色被击杀。

	OnDied();//角色死亡，播放对应动效。
}

void ARPGCharacterBase::Revive(bool bRespawnAtPlayerStart)
{
	if (!IsDead())
	{
		return;
	}

	if (!AbilitySystemComponent || !AttributeSet || !ReviveEffect)
	{
		UE_LOG(LogMyRPG, Warning, TEXT("[RPG] Revive: ASC、AttributeSet 或 ReviveEffect 为空，无法回血！"));
		return;
	}

	FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	EffectContext.AddSourceObject(this);
	const FGameplayEffectSpecHandle SpecHandle = AbilitySystemComponent->MakeOutgoingSpec(ReviveEffect, GetCharacterLevel(), EffectContext);
	if (SpecHandle.IsValid())
	{
		AbilitySystemComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());
	}
	if (AttributeSet->GetHealth() <= 0.f)
	{
		UE_LOG(LogMyRPG, Warning, TEXT("[RPG] Revive: 回血失败，保持死亡状态！"));
		return;
	}

	if (bRespawnAtPlayerStart)
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
		{
			if (AGameModeBase* GameMode = GetWorld() ? GetWorld()->GetAuthGameMode() : nullptr)
			{
				if (AActor* PlayerStart = GameMode->FindPlayerStart(PlayerController))
				{
					SetActorLocationAndRotation(PlayerStart->GetActorLocation(), PlayerStart->GetActorRotation());
					if (GetCharacterMovement())
					{
						GetCharacterMovement()->Velocity = FVector::ZeroVector;
					}
				}
			}
		}
	}
	static const FGameplayTag DeadTag = FGameplayTag::RequestGameplayTag(TEXT("Status.Dead"));
	AbilitySystemComponent->RemoveLooseGameplayTag(DeadTag);

	if (GetCharacterMovement())
	{
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}//相反的，停止移动加移动模式改为walk。恢复移动
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);//胶囊体碰撞恢复。
//接收玩家输入。
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		PlayerController->SetIgnoreMoveInput(false);
		PlayerController->SetIgnoreLookInput(false);
		EnableInput(PlayerController);
		if (ARPGPlayerControllerBase* RPGPC = Cast<ARPGPlayerControllerBase>(PlayerController))
		{
			RPGPC->ForceCloseAllUI();
		}
	}
	OnRevived();//复活动效。
}

void ARPGCharacterBase::PossessedBy(AController* NewController)
{
	//controller拿背包加入武器GA.再初始化技能。
	Super::PossessedBy(NewController);
	if (ARPGPlayerControllerBase* RPGController = Cast<ARPGPlayerControllerBase>(NewController))
	{
		if (URPGInventoryComponent* InventoryComp = RPGController->GetInventoryComponent())
		{
			TScriptInterface<IRPGInventoryInterface> Source;
			Source.SetObject(InventoryComp);
			Source.SetInterface(InventoryComp);
			if (EquipmentComponent)
			{
				EquipmentComponent->SetInventorySource(Source);
			}
		}
	}
	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(this, this);
		AddStartupGameplayAbilities();
	}
}

void ARPGCharacterBase::UnPossessed()
{
	Super::UnPossessed();
	if (EquipmentComponent)
	{
		EquipmentComponent->ClearInventorySource();
	}
}

float ARPGCharacterBase::GetHealth() const
{
	if (!AttributeSet)
	return 1.f;

	return AttributeSet->GetHealth();
}

float ARPGCharacterBase::GetMaxHealth() const
{
	if (!AttributeSet)
	{
		return 1.f;
	}
	return AttributeSet->GetMaxHealth();
}

float ARPGCharacterBase::GetMana() const
{
	if (!AttributeSet)
	{
		return 0.f;
	}
	return AttributeSet->GetMana();
}

float ARPGCharacterBase::GetMaxMana() const
{
	if (!AttributeSet)
	{
		return 1.f;
	}
	return AttributeSet->GetMaxMana();
}

float ARPGCharacterBase::GetMoveSpeed() const
{
	if (!AttributeSet)
	{
		return 0.f;
	}
	return AttributeSet->GetMoveSpeed();
}

int32 ARPGCharacterBase::GetCharacterLevel() const
{
	return CharacterLevel;
}

bool ARPGCharacterBase::SetCharacterLevel(int32 NewLevel)
{
	if (!HasAuthority()) return false;
	if (CharacterLevel != NewLevel && NewLevel > 0)
	{
		RemoveStartupGameplayAbilities();
		CharacterLevel = NewLevel;
		AddStartupGameplayAbilities();
		return true;
	}
	return false;
}
//按tag激活GA
bool ARPGCharacterBase::ActivateAbilitiesWithTags( const FGameplayTagContainer& AbilityTags, bool bAllowRemoteActivation)
{
	if (AbilitySystemComponent)
	{
		return AbilitySystemComponent->TryActivateAbilitiesByTag(AbilityTags, bAllowRemoteActivation);
	}
	return false;
}

bool ARPGCharacterBase::HasActiveAbilityWithTag(const FGameplayTag& AbilityTag) const
{
	if (!AbilitySystemComponent || !AbilityTag.IsValid())
	{
		return false;
	}

	for (const FGameplayAbilitySpec& Spec : AbilitySystemComponent->GetActivatableAbilities())
	{
		if (Spec.IsActive() && Spec.Ability && Spec.Ability->GetAssetTags().HasTag(AbilityTag))
		{
			return true;
		}
	}
	return false;
}

void ARPGCharacterBase::HandleDamage(float DamageAmount, const FHitResult& HitInfo, const struct FGameplayTagContainer& DamageTags, ARPGCharacterBase* InstigatorPawn, AActor* DamageCauser)
{
	LastDamageInstigator = InstigatorPawn;//记录。
	OnDamaged(DamageAmount, HitInfo, DamageTags, InstigatorPawn, DamageCauser);//转发击杀数据。
}
//
void ARPGCharacterBase::HandleHealthChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags)
{
	if (bAbilitiesInitialized)
	{
		OnHealthChanged(DeltaValue, EventTags);
	}
}

void ARPGCharacterBase::HandleManaChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags)
{
	if (bAbilitiesInitialized)
	{
		OnManaChanged(DeltaValue, EventTags);
	}
}

void ARPGCharacterBase::HandleMoveSpeedChanged(float DeltaValue, const struct FGameplayTagContainer& EventTags)
{
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = GetMoveSpeed();
	}

	if (bAbilitiesInitialized)
	{
		OnMoveSpeedChanged(DeltaValue, EventTags);
	}
}

void ARPGCharacterBase::InitializeAttributeDelegates()
{
	if (bAttributeDelegatesBound || !AbilitySystemComponent || !AttributeSet)
	{
		return;
	}
	bAttributeDelegatesBound = true;

	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AttributeSet->GetHealthAttribute())
		.AddUObject(this, &ARPGCharacterBase::OnHealthAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AttributeSet->GetManaAttribute())
		.AddUObject(this, &ARPGCharacterBase::OnManaAttributeChanged);
	AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(AttributeSet->GetMoveSpeedAttribute())
		.AddUObject(this, &ARPGCharacterBase::OnMoveSpeedAttributeChanged);
}

namespace
{
	FGameplayTagContainer GetSourceTagsFromChange(const FOnAttributeChangeData& Data)
	{
		FGameplayTagContainer Tags;
		if (Data.GEModData)
		{
			if (const FGameplayTagContainer* Aggregated =
				Data.GEModData->EffectSpec.CapturedSourceTags.GetAggregatedTags())
			{
				Tags = *Aggregated;
			}
		}
		return Tags;
	}
}

void ARPGCharacterBase::OnHealthAttributeChanged(const FOnAttributeChangeData& Data)
{
	const float Delta = Data.NewValue - Data.OldValue;
	if (FMath::IsNearlyZero(Delta))
	{
		return;
	}
	HandleHealthChanged(Delta, GetSourceTagsFromChange(Data));
}

void ARPGCharacterBase::OnManaAttributeChanged(const FOnAttributeChangeData& Data)
{
	const float Delta = Data.NewValue - Data.OldValue;
	if (FMath::IsNearlyZero(Delta))
	{
		return;
	}
	HandleManaChanged(Delta, GetSourceTagsFromChange(Data));
}

void ARPGCharacterBase::OnMoveSpeedAttributeChanged(const FOnAttributeChangeData& Data)
{
	const float Delta = Data.NewValue - Data.OldValue;
	if (FMath::IsNearlyZero(Delta))
	{
		return;
	}
	HandleMoveSpeedChanged(Delta, GetSourceTagsFromChange(Data));
}

FGenericTeamId ARPGCharacterBase::GetGenericTeamId() const
{
	static const FGenericTeamId PlayerTeam(0);
	static const FGenericTeamId AITeam(1);
	return Cast<APlayerController>(GetController()) ? PlayerTeam : AITeam;
}//目前仅有两个分类，play和ai。

bool ARPGCharacterBase::AreHostile(const ARPGCharacterBase* A, const ARPGCharacterBase* B)
{
	if (!A || !B || A == B)
	{
		return false;
	}
	const IGenericTeamAgentInterface* TeamA = Cast<IGenericTeamAgentInterface>(A);
	const IGenericTeamAgentInterface* TeamB = Cast<IGenericTeamAgentInterface>(B);
	if (TeamA && TeamB)
	{
		return TeamA->GetGenericTeamId().GetId() != TeamB->GetGenericTeamId().GetId();
	}
	return true;
}
