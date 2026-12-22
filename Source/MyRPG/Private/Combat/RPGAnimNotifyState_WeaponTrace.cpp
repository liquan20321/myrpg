#include "Combat/RPGAnimNotifyState_WeaponTrace.h"

#include "Combat/RPGWeaponTraceComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequenceBase.h"

void URPGAnimNotifyState_WeaponTrace::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp && MeshComp->GetOwner())
	{
		if (URPGWeaponTraceComponent* WeaponTrace = MeshComp->GetOwner()->FindComponentByClass<URPGWeaponTraceComponent>())
		{
			WeaponTrace->StartTrace(ShapeIndex, true);
		}
	}
}

void URPGAnimNotifyState_WeaponTrace::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp && MeshComp->GetOwner())
	{
		if (URPGWeaponTraceComponent* WeaponTrace = MeshComp->GetOwner()->FindComponentByClass<URPGWeaponTraceComponent>())
		{
			WeaponTrace->StopTrace();
		}
	}
}
