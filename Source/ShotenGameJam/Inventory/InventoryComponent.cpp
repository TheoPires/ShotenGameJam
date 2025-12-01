// Fill out your copyright notice in the Description page of Project Settings.


#include "InventoryComponent.h"

// Sets default values for this component's properties
UInventoryComponent::UInventoryComponent()
{
	// Set this component to be initialized when the game starts, and to be ticked every frame.  You can turn these features
	// off to improve performance if you don't need them.
	PrimaryComponentTick.bCanEverTick = true;

	// ...
}


// Called when the game starts
void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();

	// ...
	
}


// Called every frame
void UInventoryComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// ...
}

void UInventoryComponent::AddItem(FName Id, int32 Quantity)
{
	Items.FindOrAdd(Id) += Quantity;
	OnInventoryUpdated.Broadcast();
	DebugInventory();
}

void UInventoryComponent::DebugInventory()
{
	UE_LOG(LogTemp, Warning, TEXT("===== Inventaire ====="));

	for (auto& Elem : Items)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s : %d"), *Elem.Key.ToString(), Elem.Value);
	}

	UE_LOG(LogTemp, Warning, TEXT("====================="));
}

TArray<FName> UInventoryComponent::GetItemKeys() const
{
	TArray<FName> Keys;
	Items.GetKeys(Keys);
	return Keys;
}

int32 UInventoryComponent::GetItemQuantity(FName Id) const
{
	const int32* Quantity = Items.Find(Id);
	return Quantity ? *Quantity : 0;
}

FName UInventoryComponent::GetSelectedItem() const
{
	TArray<FName> Keys = GetItemKeys();
	if (Keys.IsValidIndex(SelectedSlot))
	{
		return Keys[SelectedSlot];
	}
	return NAME_None;
}

void UInventoryComponent::SetSelectedSlot(int32 NewSlot)
{
	SelectedSlot = FMath::Clamp(NewSlot, 0, Items.Num() - 1);

	OnInventoryUpdated.Broadcast();

	UE_LOG(LogTemp, Log, TEXT("Selected Slot : %d"), SelectedSlot);
}

void UInventoryComponent::CycleSlot(int32 Direction)
{
	int32 NewSlot = SelectedSlot + Direction;
    
	if (NewSlot >= Items.Num() - 1)
	{
		NewSlot = 0;
	}
	else if (NewSlot < 0)
	{
		NewSlot = Items.Num() - 1;
	}
    
	SetSelectedSlot(NewSlot);
}