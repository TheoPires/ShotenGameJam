// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "InventoryComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnInventoryUpdated);

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class SHOTENGAMEJAM_API UInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:	
	// Sets default values for this component's properties
	UInventoryComponent();

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(VisibleAnywhere)
	TMap<FName,int32> Items;

	UPROPERTY(BlueprintAssignable, Category = "Inventory")
	FOnInventoryUpdated OnInventoryUpdated;
	
	void AddItem(FName Id, int32 Quantity);
	void DebugInventory();

	
	UFUNCTION(BlueprintCallable, Category = "Inventory")
	TArray<FName> GetItemKeys() const;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	int32 GetItemQuantity(FName Id) const;

	UPROPERTY(BlueprintReadWrite, Category = "Inventory")
	int32 SelectedSlot = 0;

	UFUNCTION(BlueprintCallable, Category = "Inventory")
	FName GetSelectedItem() const;
	void SetSelectedSlot(int32 NewSlot);
	void CycleSlot(int32 Direction);
};
