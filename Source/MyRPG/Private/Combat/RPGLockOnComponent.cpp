#include "Combat/RPGLockOnComponent.h"

#include "RPGCharacterBase.h"
#include "EngineUtils.h"

URPGLockOnComponent::URPGLockOnComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void URPGLockOnComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!LockedTarget)
	{
		return;
	}

	const ARPGCharacterBase* Owner = GetOwnerCharacter();
	if (!Owner || !IsValidTarget(LockedTarget))
	{
		Unlock();
		return;
	}

	const float DistSq = FVector::DistSquared(Owner->GetActorLocation(), LockedTarget->GetActorLocation());
	if (DistSq > FMath::Square(BreakRange))
	{
		Unlock();
	}
}

void URPGLockOnComponent::ToggleLockOn()
{
	if (IsLockedOn())
	{
		Unlock();
		return;
	}

	if (AActor* Nearest = FindNearestTarget())
	{
		LockOnTarget(Nearest);
	}
}

bool URPGLockOnComponent::LockOnTarget(AActor* Target)
{
	ARPGCharacterBase* Candidate = Cast<ARPGCharacterBase>(Target);
	const ARPGCharacterBase* Owner = GetOwnerCharacter();
	if (!Owner || !IsValidTarget(Candidate))
	{
		return false;
	}

	const float DistSq = FVector::DistSquared(Owner->GetActorLocation(), Candidate->GetActorLocation());
	if (DistSq > FMath::Square(LockRange))
	{
		return false;
	}

	SetLockedTarget(Candidate);
	return true;
}

void URPGLockOnComponent::Unlock()
{
	SetLockedTarget(nullptr);
}

bool URPGLockOnComponent::IsLockedOn() const
{
	return LockedTarget != nullptr;
}

AActor* URPGLockOnComponent::GetLockedTarget() const
{
	return LockedTarget;
}

AActor* URPGLockOnComponent::FindNearestTarget() const
{
	const ARPGCharacterBase* Owner = GetOwnerCharacter();
	const UWorld* World = GetWorld();
	if (!Owner || !World)
	{
		return nullptr;
	}

	const FVector OwnerLocation = Owner->GetActorLocation();
	float BestDistSq = FMath::Square(LockRange);
	ARPGCharacterBase* Best = nullptr;

	for (TActorIterator<ARPGCharacterBase> It(World); It; ++It)
	{
		ARPGCharacterBase* Candidate = *It;
		if (!IsValidTarget(Candidate))
		{
			continue;
		}

		const float DistSq = FVector::DistSquared(OwnerLocation, Candidate->GetActorLocation());
		if (DistSq <= BestDistSq)
		{
			BestDistSq = DistSq;
			Best = Candidate;
		}
	}

	return Best;
}

FRotator URPGLockOnComponent::GetLockOnAimRotation() const
{
	const ARPGCharacterBase* Owner = GetOwnerCharacter();
	if (!Owner)
	{
		return FRotator::ZeroRotator;
	}

	if (!LockedTarget)
	{
		return Owner->GetActorRotation();
	}

	return (LockedTarget->GetActorLocation() - Owner->GetActorLocation()).Rotation();
}

ARPGCharacterBase* URPGLockOnComponent::GetOwnerCharacter() const
{
	return Cast<ARPGCharacterBase>(GetOwner());
}

bool URPGLockOnComponent::IsValidTarget(const ARPGCharacterBase* Candidate) const
{
	const ARPGCharacterBase* Owner = GetOwnerCharacter();
	if (!Owner || !Candidate || Candidate == Owner)
	{
		return false;
	}

	if (Candidate->IsDead())
	{
		return false;
	}

	return ARPGCharacterBase::AreHostile(Owner, Candidate);
}

void URPGLockOnComponent::SetLockedTarget(ARPGCharacterBase* NewTarget)
{
	if (LockedTarget == NewTarget)
	{
		return;
	}

	LockedTarget = NewTarget;
	SetComponentTickEnabled(NewTarget != nullptr);

	if (NewTarget)
	{
		OnLockedOn.Broadcast(NewTarget);
	}
	else
	{
		OnUnlocked.Broadcast();
	}
}
