
#include "Abilities/RPGDamageExecution.h"
#include "Abilities/RPGAttributeSet.h"
#include "AbilitySystemComponent.h"

struct RPGDamageStatics
{
	//DECLARE_ATTRIBUTE_CAPTUREDEF：声明一个 FGameplayEffectAttributeCaptureDefinition 类型的成员变量（例如 DefensePowerDef），
	//用于初始化变量名，
	DECLARE_ATTRIBUTE_CAPTUREDEF(DefensePower);
	DECLARE_ATTRIBUTE_CAPTUREDEF(AttackPower);
	DECLARE_ATTRIBUTE_CAPTUREDEF(Damage);
//定义并初始化上面的变量，并将这个变量的属性集来源（URPGAttributeSet）、属性名、捕获来源、是否快照作变量填入。
	RPGDamageStatics()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, DefensePower, Target, false);
		DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, AttackPower, Source, true);
		DEFINE_ATTRIBUTE_CAPTUREDEF(URPGAttributeSet, Damage, Source, true);
	}
};

static const RPGDamageStatics& DamageStatics()
{
	static RPGDamageStatics DmgStatics;
	return DmgStatics;
}/*static的用法，1，变量只初始化一次，一直更新，延续上次的值（修饰局部变量）2，该函数只在本文件中可见（我这里用的是这种）3，类成员变量用static，全部对象共享该值，但定义必须在类外面写。
4，静态成员函数，类级别的，只能调用静态成员变量以及静态成员函数（单例模式的）
*/


URPGDamageExecution::URPGDamageExecution()
{
	RelevantAttributesToCapture.Add(DamageStatics().DefensePowerDef);
	RelevantAttributesToCapture.Add(DamageStatics().AttackPowerDef);
	RelevantAttributesToCapture.Add(DamageStatics().DamageDef);
}//添加需要捕获的属性。

void URPGDamageExecution::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, OUT FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	//获取 AbilitySystemComponent 和 Actor
	UAbilitySystemComponent* TargetAbilitySystemComponent = ExecutionParams.GetTargetAbilitySystemComponent();
	UAbilitySystemComponent* SourceAbilitySystemComponent = ExecutionParams.GetSourceAbilitySystemComponent();
	AActor* SourceActor = SourceAbilitySystemComponent ? SourceAbilitySystemComponent->GetAvatarActor_Direct() : nullptr;
	AActor* TargetActor = TargetAbilitySystemComponent ? TargetAbilitySystemComponent->GetAvatarActor_Direct() : nullptr;
    // 获取 GameplayEffectSpec 和标签
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();
	FAggregatorEvaluateParameters EvaluationParameters;
	EvaluationParameters.SourceTags = SourceTags;
	EvaluationParameters.TargetTags = TargetTags;
	//获取防御力。前面取false,实时
	float DefensePower = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().DefensePowerDef, EvaluationParameters, DefensePower);
	if (DefensePower <= SMALL_NUMBER)
	{
		DefensePower = 1.0f;
	}
     //获取攻击力。前面取true,攻击力在出手时就定了，不会变。
	float AttackPower = 0.f;
	ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().AttackPowerDef, EvaluationParameters, AttackPower);
	//获取基础伤害。优先使用临时的伤害值（使用setbycaller获取）（创建setbycaller的方法，在C++或蓝图中创建effect中填数值）（使用时可以在在 ExecutionCalculation 中读取数值(此处用法)或者
	//在 Modifier 中使用），若无，则用角色自身原本的伤害值。
	float Damage = 0.f;
	static const FGameplayTag DataDamageTag = FGameplayTag::RequestGameplayTag(TEXT("Data.Damage"));
	if (const float* SetByCallerDamage = Spec.SetByCallerTagMagnitudes.Find(DataDamageTag))
	{
		Damage = *SetByCallerDamage;
	}
	else
	{
		ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(DamageStatics().DamageDef, EvaluationParameters, Damage);
	}

	float DamageDone = Damage * AttackPower / DefensePower;
	if (DamageDone > 0.f)
	{
		DamageDone = FMath::Max(DamageDone, 1.0f);
		OutExecutionOutput.AddOutputModifier(FGameplayModifierEvaluatedData(DamageStatics().DamageProperty, EGameplayModOp::Additive, DamageDone));
	}
}
