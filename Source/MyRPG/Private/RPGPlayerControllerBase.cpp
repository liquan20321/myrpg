
#include "RPGPlayerControllerBase.h"
#include "RPGCharacterBase.h"
#include "RPGGameInstanceBase.h"
#include "RPGSystemLibrary.h"
#include "Inventory/RPGInventoryComponent.h"
#include "Inventory/RPGShopComponent.h"
#include "Quests/RPGQuestComponent.h"
#include "Interaction/RPGInteractableInterface.h"
#include "UI/InventoryPanelBase.h"
#include "UI/ShopPanelBase.h"
#include "UI/QuestPanelBase.h"
#include "UI/PanelFrameBase.h"
#include "UI/RPGDialogWidgetBase.h"
#include "Dialogs/RPGDialogSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Components/SlateWrapperTypes.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"

ARPGPlayerControllerBase::ARPGPlayerControllerBase()
{
	//构造组件。
	RPGInventoryComponent = CreateDefaultSubobject<URPGInventoryComponent>(TEXT("RPGInventoryComponent"));
	RPGQuestComponent = CreateDefaultSubobject<URPGQuestComponent>(TEXT("RPGQuestComponent"));
}

void ARPGPlayerControllerBase::BeginPlay()
{
	Super::BeginPlay();
	InitRPGWidgets();
}

void ARPGPlayerControllerBase::InitRPGWidgets()
{
	ULocalPlayer* LocalPlayer = GetLocalPlayer();//检测是否为本地玩家。（其实单机可以忽略不计，但是算了吧）
	if (!LocalPlayer)
	{
		return;
	}
	
	if (InventoryWidgetClass && !RPGInventoryWidget)//检查UI是否有配置以及UI是否已被实例化。
	{
		RPGInventoryWidget = CreateWidget<UInventoryPanelBase>(this, InventoryWidgetClass);
		if (RPGInventoryWidget)
		{
			RPGInventoryWidget->Init(GetInventoryComponent());
			RPGInventoryWidget->AddToViewport(InventoryZOrder);
			RPGInventoryWidget->SetVisibility(ESlateVisibility::Collapsed);//初始化，添加到视口，设置可见性一条龙。
		}
	}
	if (ShopWidgetClass && !RPGShopWidget)
	{
		RPGShopWidget = CreateWidget<UShopPanelBase>(this, ShopWidgetClass);
		if (RPGShopWidget)
		{
			RPGShopWidget->AddToViewport(ShopZOrder);
			RPGShopWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (QuestWidgetClass && !RPGQuestWidget)
	{
		RPGQuestWidget = CreateWidget<UQuestPanelBase>(this, QuestWidgetClass);
		if (RPGQuestWidget)
		{
			RPGQuestWidget->Init(GetQuestComponent(), GetInventoryComponent());
			RPGQuestWidget->AddToViewport(QuestZOrder);
			RPGQuestWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (DialogWidgetClass && !RPGDialogWidget)
	{
		RPGDialogWidget = CreateWidget<URPGDialogWidgetBase>(this, DialogWidgetClass);
		if (RPGDialogWidget)
		{
			RPGDialogWidget->Init();
			RPGDialogWidget->AddToViewport(DialogZOrder);
			RPGDialogWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (URPGDialogSubsystem* Dialog = URPGSystemLibrary::GetDialogSubsystem(this))
	{
		Dialog->OnChoiceSelected.AddUniqueDynamic(this, &ARPGPlayerControllerBase::HandleDialogChoiceSelected);
	}//对话结果分支.
}

void ARPGPlayerControllerBase::Interact()
{
	if (IsAnyUIOpen())
	{
		return;
	}
	if (AActor* Best = FindBestInteractable())
	{
		IRPGInteractableInterface::Execute_Interact(Best, this);//调交互回调函数的，用接口把交互的意图交给对应的对象。
	}
}

AActor* ARPGPlayerControllerBase::FindBestInteractable() const  
{
	//例行检查及变量声明。
	const APawn* PlayerPawn = GetPawn();
	UWorld* World = GetWorld();
	if (!PlayerPawn || !World)
	{
		return nullptr;
	}
	
	TArray<FOverlapResult> Overlaps;//命中查询数组。
	FCollisionQueryParams Params(SCENE_QUERY_STAT(RPGInteract));//怎么查，查谁。
	Params.AddIgnoredActor(PlayerPawn);//忽略自身。
	FCollisionObjectQueryParams ObjectParams;//
	ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectParams.AddObjectTypesToQuery(ECC_WorldDynamic);//只检测为pawn和worldDynamic类的。先构造空集合，再加需要检测的。
	const FVector Center = PlayerPawn->GetActorLocation();
	if (!World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, ObjectParams,
		FCollisionShape::MakeSphere(InteractRadius), Params))
	{
		return nullptr;
	}

	AActor* Best = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();//TNumericLimits<float>::Max()是UE语境下的FLT_MAX。
	for (const FOverlapResult& Overlap : Overlaps)//取命中结果比距离
	{
		AActor* Candidate = Overlap.GetActor();
		if (Candidate && Candidate->Implements<URPGInteractableInterface>())
		{
			const float DistSq = FVector::DistSquared(Center, Candidate->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				Best = Candidate;
			}
		}
	}
	return Best;
}

void ARPGPlayerControllerBase::OpenPanel(UUserWidget* Widget)
{
	if (!Widget)
	{
		return;
	}

	if (Widget->GetVisibility() != ESlateVisibility::Visible)
	{
		Widget->SetVisibility(ESlateVisibility::Visible);
		NotifyUIStateChanged();
	}
	
	if (UPanelFrameBase* Panel = Cast<UPanelFrameBase>(Widget))
	{
		Panel->NotifyShown();//刷新数据
	}
}

void ARPGPlayerControllerBase::ClosePanel(UUserWidget* Widget)
{
	if (Widget && Widget->GetVisibility() == ESlateVisibility::Visible)
	{
		Widget->SetVisibility(ESlateVisibility::Collapsed);
		NotifyUIStateChanged();
	}
}

void ARPGPlayerControllerBase::ToggleInventoryUI()
{
	if (!RPGInventoryWidget)
	{
		UE_LOG(LogMyRPG, Log, TEXT("[RPG] ToggleInventoryUI：未配置 InventoryWidgetClass 或面板创建失败。"));
		return;
	}
	if (RPGInventoryWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ClosePanel(RPGInventoryWidget);
		return;
	}//开着的时候按同样的键为关
	if (IsAnyUIOpen())
	{
		return;
	}//UI互斥功能，不能再打开任意其他UI的情况下还能打开别的。
	OpenPanel(RPGInventoryWidget);
}
//设计同上.
void ARPGPlayerControllerBase::ToggleQuestUI()
{
	if (!RPGQuestWidget)
	{
		UE_LOG(LogMyRPG, Log, TEXT("[RPG] ToggleQuestUI：未配置 QuestWidgetClass 或面板创建失败。"));
		return;
	}
	if (RPGQuestWidget->GetVisibility() == ESlateVisibility::Visible)
	{
		ClosePanel(RPGQuestWidget);
		return;
	}
	if (IsAnyUIOpen())
	{
		return;
	}
	OpenPanel(RPGQuestWidget);
}

void ARPGPlayerControllerBase::OpenShop(URPGShopComponent* Shop)
{
	if (!RPGShopWidget || !Shop)
	{
		UE_LOG(LogMyRPG, Log, TEXT("[RPG] OpenShop：未配置 ShopWidgetClass 或商店组件无效。"));
		return;
	}
	RPGShopWidget->Init(GetInventoryComponent(), Shop);//由于数据来源不同，所以必须开一次初始化一次。
	OpenPanel(RPGShopWidget);
}

void ARPGPlayerControllerBase::CloseShop()
{
	ClosePanel(RPGShopWidget);
}

void ARPGPlayerControllerBase::SetDialogShop(URPGShopComponent* InShop)
{
	DialogShop = InShop;
}

void ARPGPlayerControllerBase::HandleDialogChoiceSelected(ERPGDialogChoiceAction Action)
{
	if (Action == ERPGDialogChoiceAction::OpenShop)
	{
		if (!DialogShop)
		{
			UE_LOG(LogMyRPG, Warning,
				TEXT("[RPG校验] 对话选项要求打开商店，但当前对话没有绑定商店（NPC 未配置或未走 SetDialogShop）。"));
			return;
		}
		OpenShop(DialogShop);
	}
}

int32 ARPGPlayerControllerBase::CountVisibleUIPanels() const
{
	int32 Count = 0;
	const UUserWidget* Panels[] = { RPGInventoryWidget, RPGShopWidget, RPGQuestWidget, RPGDialogWidget };//现在面板比较少，所以直接硬编码了，后续扩展性此处确实留有问题。
	for (const UUserWidget* Panel : Panels)
	{
		if (Panel && Panel->GetVisibility() == ESlateVisibility::Visible)
		{
			++Count;
		}
	}
	return Count;
}

bool ARPGPlayerControllerBase::IsAnyUIOpen() const
{
	return CountVisibleUIPanels() > 0;
}

void ARPGPlayerControllerBase::NotifyUIStateChanged()//此处有设计缺陷，只用UIonly则需要设计一个退出按钮，而不能用Toggle同一个键的形式。目前想到的可能解法是使用在lyra中学到的commonUI,但是我还不会。或者设计两个imc，打开时移除游戏里管输入的imc。
{
	const bool bAnyOpen = CountVisibleUIPanels() > 0;
	bShowMouseCursor = bAnyOpen;//设置鼠标显示与UI是否开关绑定。达成开着UI就显示光标的效果.
	if (bAnyOpen)
	{
		FInputModeUIOnly Mode;
		SetInputMode(Mode);
		if (APawn* MyPawn = GetPawn())
		{
			MyPawn->DisableInput(this);//禁用pawn输入
		}
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
		if (APawn* MyPawn = GetPawn())
		{
			MyPawn->EnableInput(this);
		}
	}
}

void ARPGPlayerControllerBase::ForceCloseAllUI()
{
	UUserWidget* Panels[] = { RPGInventoryWidget, RPGShopWidget, RPGQuestWidget, RPGDialogWidget };
	for (UUserWidget* Panel : Panels)
	{
		if (Panel)
		{
			Panel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	NotifyUIStateChanged();
}

