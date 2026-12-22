#include "Combat/RPGWeaponTraceComponent.h"

#include "MyRPG.h"
#include "RPGCharacterBase.h"
#include "AbilitySystemComponent.h"
#include "GameplayEffect.h"
#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "DrawDebugHelpers.h"

URPGWeaponTraceComponent::URPGWeaponTraceComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	TraceShapes.Add(FRPGWeaponTraceShape(TEXT("hand_l")));
	TraceShapes.Add(FRPGWeaponTraceShape(TEXT("hand_r")));
	TraceStartEvent = FGameplayTag::RequestGameplayTag(FName(TEXT("Event.Montage.Shared.WeaponHit")), false);
	DamageEffect = TSoftClassPtr<UGameplayEffect>(FSoftObjectPath(TEXT("/Game/Ability/Effects/GE_Damage.GE_Damage_C")));
}

void URPGWeaponTraceComponent::BeginPlay()
{
	Super::BeginPlay();

	OwnerCharacter = Cast<ARPGCharacterBase>(GetOwner());
	if (!OwnerCharacter)
	{
		return;
	}

	if (!TraceStartEvent.IsValid())
	{
		TraceStartEvent = FGameplayTag::RequestGameplayTag(FName(TEXT("Event.Montage.Shared.WeaponHit")), false);
	}

	if (!DamageEffect.IsNull())
	{
		CachedDamageEffect = DamageEffect.LoadSynchronous();
	}

	USkeletalMeshComponent* Mesh = GetTraceMesh();
	for (const FRPGWeaponTraceShape& Shape : TraceShapes)
	{
		if (Shape.StartSocket == NAME_None || (Mesh && !Mesh->DoesSocketExist(Shape.StartSocket)))
		{
			UE_LOG(LogMyRPG, Warning, TEXT("WeaponTrace: %s has no start socket '%s'"), *GetNameSafe(GetOwner()), *Shape.StartSocket.ToString());
		}
	}

	PreviousTips.SetNumZeroed(TraceShapes.Num());

	if (bStartOnGameplayEvent && TraceStartEvent.IsValid())
	{
		if (UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent())
		{
			TraceEventHandle = ASC->GenericGameplayEventCallbacks.FindOrAdd(TraceStartEvent).AddUObject(this, &URPGWeaponTraceComponent::HandleGameplayEvent);
		}
	}
}

void URPGWeaponTraceComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	StopTrace();
	if (TraceEventHandle.IsValid() && OwnerCharacter)
	{
		if (UAbilitySystemComponent* ASC = OwnerCharacter->GetAbilitySystemComponent())
		{
			if (FGameplayEventMulticastDelegate* Delegate = ASC->GenericGameplayEventCallbacks.Find(TraceStartEvent))
			{
				Delegate->Remove(TraceEventHandle);
			}
		}
		TraceEventHandle.Reset();
	}
	Super::EndPlay(EndPlayReason);
}

void URPGWeaponTraceComponent::StartTrace(int32 ShapeIndex, bool bHeld)
{
	if (!OwnerCharacter || TraceShapes.Num() == 0 || ShapeIndex >= TraceShapes.Num())
	{
		return;
	}

	if (bIsTracing)
	{
		if (bHeld && !bNotifyHeld)
		{
			bNotifyHeld = true;
			ActiveShapeIndex = ShapeIndex;
			PreviousTips.SetNumZeroed(TraceShapes.Num());
		}
		return;
	}

	bIsTracing = true;
	bNotifyHeld = bHeld;
	ActiveShapeIndex = ShapeIndex;
	Elapsed = 0.f;
	HitActors.Reset();
	PreviousTips.SetNumZeroed(TraceShapes.Num());
	SetComponentTickEnabled(true);
}

void URPGWeaponTraceComponent::StopTrace()
{
	if (!bIsTracing)
	{
		return;
	}

	bIsTracing = false;
	bNotifyHeld = false;
	ActiveShapeIndex = -1;
	Elapsed = 0.f;
	SetComponentTickEnabled(false);
}

bool URPGWeaponTraceComponent::OwnsGameplayEvent(const FGameplayTag& EventTag) const
{
	return bStartOnGameplayEvent && bApplyDamageOnHit && EventTag.IsValid() && EventTag == TraceStartEvent;
}

void URPGWeaponTraceComponent::HandleGameplayEvent(const FGameplayEventData* Payload)
{
	StartTrace(-1, false);
}

void URPGWeaponTraceComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	USkeletalMeshComponent* Mesh = GetTraceMesh();
	if (!bIsTracing || !Owner || !Mesh)
	{
		StopTrace();
		return;
	}

	UAnimInstance* Anim = Mesh->GetAnimInstance();
	if (!Anim || !Anim->IsAnyMontagePlaying())
	{
		StopTrace();
		return;
	}

	Elapsed += DeltaTime * Owner->CustomTimeDilation;

	bool bHitAnything = false;
	if (ActiveShapeIndex >= 0)
	{
		if (TraceShapes.IsValidIndex(ActiveShapeIndex))
		{
			TraceShape(ActiveShapeIndex, Mesh, bHitAnything);
		}
	}
	else
	{
		for (int32 Index = 0; Index < TraceShapes.Num(); ++Index)
		{
			TraceShape(Index, Mesh, bHitAnything);
		}
	}

	if (!bNotifyHeld && Elapsed >= TraceDuration)
	{
		StopTrace();
	}
}

USkeletalMeshComponent* URPGWeaponTraceComponent::GetTraceMesh() const
{
	AActor* Owner = GetOwner();
	ACharacter* OwnerAsCharacter = Cast<ACharacter>(Owner);
	return OwnerAsCharacter ? OwnerAsCharacter->GetMesh() : Owner->FindComponentByClass<USkeletalMeshComponent>();
}

void URPGWeaponTraceComponent::GetShapeEndPoints(const FRPGWeaponTraceShape& Shape, USkeletalMeshComponent* Mesh, FVector& OutStart, FVector& OutEnd) const
{
	OutStart = Mesh->GetSocketLocation(Shape.StartSocket);

	if (Shape.EndSocket != NAME_None && Mesh->DoesSocketExist(Shape.EndSocket))
	{
		OutEnd = Mesh->GetSocketLocation(Shape.EndSocket);
		return;
	}

	FVector Direction = FVector::ZeroVector;
	const FName ParentBone = Mesh->GetParentBone(Mesh->GetSocketBoneName(Shape.StartSocket));
	if (ParentBone != NAME_None)
	{
		Direction = OutStart - Mesh->GetSocketLocation(ParentBone);
	}
	if (Direction.IsNearlyZero())
	{
		Direction = Mesh->GetForwardVector();
	}

	OutEnd = OutStart + Direction.GetSafeNormal() * Shape.TraceLength;
}

void URPGWeaponTraceComponent::TraceShape(int32 ShapeIndex, USkeletalMeshComponent* Mesh, bool& bOutHitAnything)
{
	const FRPGWeaponTraceShape& Shape = TraceShapes[ShapeIndex];

	FVector Start = FVector::ZeroVector;
	FVector End = FVector::ZeroVector;
	GetShapeEndPoints(Shape, Mesh, Start, End);
	if (Start.IsNearlyZero() || End.IsNearlyZero())
	{
		return;
	}

	const float Radius = FMath::Max(Shape.TraceRadius, 1.f);
	CheckSegment(Start, End, Radius, bOutHitAnything);

	const FVector PreviousTip = PreviousTips[ShapeIndex];
	if (!PreviousTip.IsNearlyZero() && (End - PreviousTip).SizeSquared() > FMath::Square(Radius))
	{
		CheckSegment(PreviousTip, End, Radius, bOutHitAnything);
	}
	PreviousTips[ShapeIndex] = End;
}

bool URPGWeaponTraceComponent::CanHit(const ARPGCharacterBase* Target) const
{
	if (!Target || Target == OwnerCharacter || Target->GetHealth() <= 0.f)
	{
		return false;
	}
	if (HitActors.Contains(Target))
	{
		return false;
	}
	return ARPGCharacterBase::AreHostile(OwnerCharacter, Target);
}

void URPGWeaponTraceComponent::CheckSegment(const FVector& Start, const FVector& End, float Radius, bool& bOutHitAnything)
{
	UWorld* World = GetWorld();
	const FVector Axis = End - Start;
	if (!World || !OwnerCharacter || Axis.SizeSquared() < KINDA_SMALL_NUMBER)
	{
		return;
	}

	const FVector Center = (Start + End) * 0.5;
	const FQuat Rotation = FRotationMatrix::MakeFromZ(Axis).Rotator().Quaternion();
	const FCollisionShape Shape = FCollisionShape::MakeCapsule(FMath::Max(Axis.Size() * 0.5f, Radius), Radius);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RPGWeaponTrace), false, OwnerCharacter);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, Center, Rotation, FCollisionObjectQueryParams(ECC_Pawn), Shape, Params);

	const int32 HitsBefore = HitActors.Num();
	for (const FOverlapResult& Overlap : Overlaps)
	{
		ARPGCharacterBase* Target = Cast<ARPGCharacterBase>(Overlap.GetActor());
		if (!CanHit(Target))
		{
			continue;
		}

		HitActors.Add(Target);
		const FVector ImpactPoint = FMath::ClosestPointOnSegment(Target->GetActorLocation(), Start, End);
		FHitResult Hit(Target, Overlap.GetComponent(), ImpactPoint, Axis.GetSafeNormal());
		Hit.ImpactPoint = ImpactPoint;
		if (bApplyDamageOnHit)
		{
			ApplyDamage(Target, Hit);
		}
		OnWeaponHit.Broadcast(Hit);
	}

	const bool bHit = HitActors.Num() > HitsBefore;
	bOutHitAnything = bOutHitAnything || bHit;

	if (bDebugMode)
	{
		DrawDebugCapsule(World, Center, Shape.GetCapsuleHalfHeight(), Radius, Rotation, bHit ? FColor::Red : FColor::Green, false, 0.f, 0, 1.5f);
	}
}

void URPGWeaponTraceComponent::ApplyDamage(ARPGCharacterBase* Target, const FHitResult& Hit)
{
	if (!CachedDamageEffect && !DamageEffect.IsNull())
	{
		CachedDamageEffect = DamageEffect.LoadSynchronous();
	}
	TSubclassOf<UGameplayEffect> EffectClass = CachedDamageEffect;
	if (!EffectClass || !OwnerCharacter || Damage <= 0.f)
	{
		return;
	}

	UAbilitySystemComponent* SourceASC = OwnerCharacter->GetAbilitySystemComponent();
	UAbilitySystemComponent* TargetASC = Target->GetAbilitySystemComponent();
	if (!SourceASC || !TargetASC)
	{
		return;
	}

	FGameplayEffectContextHandle Context = SourceASC->MakeEffectContext();
	Context.AddSourceObject(OwnerCharacter);
	Context.AddHitResult(Hit, true);
	FGameplayEffectSpecHandle SpecHandle = SourceASC->MakeOutgoingSpec(EffectClass, OwnerCharacter->GetCharacterLevel(), Context);
	if (!SpecHandle.IsValid())
	{
		return;
	}
	SpecHandle.Data->SetSetByCallerMagnitude(FGameplayTag::RequestGameplayTag(FName(TEXT("Data.Damage"))), Damage);
	SourceASC->ApplyGameplayEffectSpecToTarget(*SpecHandle.Data.Get(), TargetASC);
}
