// Copyright Epic Games, Inc. All Rights Reserved.

#include "ShotenGameJamCharacter.h"
#include "ShotenGameJamProjectile.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Engine/LocalPlayer.h"
#include "Harvest/Harvestable.h"
#include "Inventory/InventoryComponent.h"
#include "Survival/HungerStatsComponent.h"
#include "Survival/Thirsty/ThirstyStatsComponent.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

//////////////////////////////////////////////////////////////////////////
// AShotenGameJamCharacter

AShotenGameJamCharacter::AShotenGameJamCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
		
	// Create a CameraComponent	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("FirstPersonCamera"));
	FirstPersonCameraComponent->SetupAttachment(GetCapsuleComponent());
	FirstPersonCameraComponent->SetRelativeLocation(FVector(-10.f, 0.f, 60.f)); // Position the camera
	FirstPersonCameraComponent->bUsePawnControlRotation = true;

	// Create a mesh component that will be used when being viewed from a '1st person' view (when controlling this pawn)
	Mesh1P = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("CharacterMesh1P"));
	Mesh1P->SetOnlyOwnerSee(true);
	Mesh1P->SetupAttachment(FirstPersonCameraComponent);
	Mesh1P->bCastDynamicShadow = false;
	Mesh1P->CastShadow = false;
	//Mesh1P->SetRelativeRotation(FRotator(0.9f, -19.19f, 5.2f));
	Mesh1P->SetRelativeLocation(FVector(-30.f, 0.f, -150.f));

	Inventory = CreateDefaultSubobject<UInventoryComponent>(TEXT("Inventory"));

	HungerStats = CreateDefaultSubobject<UHungerStatsComponent>(TEXT("HungerStats"));
	
	ThirstyStats = CreateDefaultSubobject<UThirstyStatsComponent>(TEXT("ThirstyStats"));
}

void AShotenGameJamCharacter::BeginPlay()
{
	// Call the base class  
	Super::BeginPlay();
}

//////////////////////////////////////////////////////////////////////////// Input

void AShotenGameJamCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AShotenGameJamCharacter::Move);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AShotenGameJamCharacter::Look);

		// Interact
		EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Completed, this, &AShotenGameJamCharacter::Interact);

		// Change Inventory selected item
		UE_LOG(LogTemp, Warning, TEXT("CycleSlotAction pointer: %p"), CycleSlotAction);
		if (CycleSlotAction)
		{
			EnhancedInputComponent->BindAction(CycleSlotAction, ETriggerEvent::Triggered, this, &AShotenGameJamCharacter::OnCycleSlot);
			UE_LOG(LogTemp, Warning, TEXT("CycleSlotAction bindé"));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("CycleSlotAction problem au bind !!!"));
		}

		if (SelectSlotAction)
		{
			EnhancedInputComponent->BindAction(SelectSlotAction, ETriggerEvent::Triggered, this, &AShotenGameJamCharacter::OnSelectSlot);
			UE_LOG(LogTemp, Warning, TEXT("SelectSlotAction bindé"));
		}
		else
		{
			UE_LOG(LogTemp, Warning, TEXT("SelectSlotAction problem au bind !!!"));
		}
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AShotenGameJamCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add movement 
		AddMovementInput(GetActorForwardVector(), MovementVector.Y);
		AddMovementInput(GetActorRightVector(), MovementVector.X);
	}
}

void AShotenGameJamCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(LookAxisVector.X);
		AddControllerPitchInput(LookAxisVector.Y);
	}
}

void AShotenGameJamCharacter::Interact(const FInputActionValue& Value)
{
	if (Controller == nullptr)
	{
		return;
	}

	UCameraComponent* Camera = FindComponentByClass<UCameraComponent>();
	if (!Camera)
		return;

	FVector CameraLocation = Camera->GetComponentLocation();
	FVector CameraForward = Camera->GetForwardVector();
    
	float TraceDistance = 10000.0f;
	FVector TraceEnd = CameraLocation + (CameraForward * TraceDistance);

	FHitResult HitResult;
	FCollisionQueryParams CollisionParams;
	CollisionParams.AddIgnoredActor(this);

	DrawDebugLine(GetWorld(), CameraLocation, TraceEnd, FColor::Red, false, 5.0f, 0, 2);
	
	bool bHit = GetWorld()->LineTraceSingleByChannel(
		HitResult,
		CameraLocation,
		TraceEnd,
		ECollisionChannel::ECC_Visibility,
		CollisionParams
	);

	if (bHit && HitResult.GetActor())
	{
	    if (HitResult.GetActor()->Implements<UHarvestable>())
	    {
	        IHarvestable::Execute_Interact(HitResult.GetActor(), this);
	    }
	}
}

void AShotenGameJamCharacter::OnCycleSlot(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("OnCycleSlot appelé ! Value: %f"), Value.Get<float>());

	if (!Inventory) return;

	// Value.Get<float>() return 1.0 (scroll up) or -1.0 (scroll down)
	float ScrollValue = Value.Get<float>();
    
	if (ScrollValue > 0.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("Scroll UP"));
		Inventory->CycleSlot(1); // Slot suivant
	}
	else if (ScrollValue < 0.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("Scroll DOWN"));
		Inventory->CycleSlot(-1); // Slot précédent
	}
}

void AShotenGameJamCharacter::OnSelectSlot(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("OnSelectSlot appelé ! Value: %f"), Value.Get<float>());
}