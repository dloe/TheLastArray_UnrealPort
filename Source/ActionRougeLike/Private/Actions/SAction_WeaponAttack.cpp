// Copyright (c) 2026 Dylan.
// Personal Game Project.
//
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.

#include "Actions/SAction_WeaponAttack.h"
#include "Runtime/Engine/Classes/Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "Weapons/SBaseWeapon.h"
#include "Animation/AnimMontage.h"
#include "Player/SCharacter.h"
#include "AI/SAICharacter.h"
#include "Engine/World.h"
#include "Animations/SAnimInstance.h"
#include "AI/SAIController.h"

/// <summary>
/// Attack Action Behavior from equipped weapon stored in inventory
/// 
/// A very big key note here is that actions in this system should own the gameplay while the weapons themselves perform 
/// the weapon specific implementation. So player tells action tells weapon to perform attack. 
/// </summary>
/// <param name="Instigator"></param>
void USAction_WeaponAttack::StartAction_Implementation(AActor* Instigator)
{
	Super::StartAction_Implementation(Instigator);

	USBaseInventoryComponent* InventoryComponent = ResolveInventory(Instigator);

	if (!InventoryComponent)
	{
		//cant perform action if no inventory
		StopAction(Instigator);
		return;
	}

	//if weapon, get weapon stats and run weapon action, else run consumable action
	UInventorySlot* EquippedSlot = InventoryComponent->GetEquippedSlot();

	//can we attack?
	if (!EquippedSlot || !EquippedSlot->IsWeapon)
	{
		//cant do anything else here also
		UE_LOG(LogTemp, Error, TEXT("Failed attacking of slot. Instigator issue... [Class: %s]"), *GetNameSafe(InventoryComponent));
		StopAction(Instigator);
		return;
	}

	//get current weapon
	CurrentEquippedWeapon = Cast<USBaseWeapon>(EquippedSlot->ItemData);
	if (!CurrentEquippedWeapon)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to get weapon. Instigator issue... [Class: %s]"), *GetNameSafe(EquippedSlot->ItemData));
		StopAction(Instigator);
		return;
	}

	StartAttackAfterDelay(Instigator);
}

void USAction_WeaponAttack::OnWeaponAttackFinished(AActor* Instigator)
{
	ASCharacter* Character = Cast<ASCharacter>(Instigator);
	if (Character)
	{
		Character->bIsAiming = true;
	}
	
	StopAction(Instigator);
}

/// <summary>
/// Might have to adjust this later, but the delay to the start of the animation was for certain big attacks with weapons, might need to add the logic for running the big gun anim setup
/// For now basic weapons will have no delay so this isnt in use, AttackDelay_Elasped is called instantly
/// </summary>
/// <param name="InstigatorCharacter"></param>
void USAction_WeaponAttack::AttackDelay_Elasped(AActor* Instigator)
{
	if (!CurrentEquippedWeapon)
	{
		UE_LOG(LogTemp, Error, TEXT("Failed to get weapon on attack again. Instigator issue... [Class: %s]"), *GetNameSafe(Instigator));
		return;
	}

	ASCharacter* Character = Cast<ASCharacter>(Instigator);
	FRotator AimRotator = FRotator::ZeroRotator;
	FVector AimPoint = FVector::ZeroVector;

	//player related configuration
	if (Character)
	{
		
		//for trace
		float basicTraceRange = 5000;

		FCollisionShape Shape;
		Shape.SetSphere(20.0f);

		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Instigator);

		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);
		ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldStatic);
		ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);

		APawn* PawnInstigator = Cast<APawn>(Instigator);

		//the crosshair is at the forward vector of camera so might as well just use that
		FVector TraceStart = PawnInstigator->GetPawnViewLocation();//CameraComp->GetComponentLocation();

		//endpoint far into the look at distance (not to far, still somewhat towards crosshair on a miss)
		FVector TraceEnd = TraceStart + (PawnInstigator->GetControlRotation().Vector() * basicTraceRange);

		FHitResult hitCam;
		//if we don't hit anything just use the end of the trace line
		FVector projectileEndLocale = TraceEnd;
		//if(GetWorld()->LineTraceSingleByObjectType(hitCam, TraceStart, TraceEnd, ObjectQueryParams))
		//line up hand with where we are aiming for accuracy on spawning of our magic fireball
		if (GetWorld()->SweepSingleByObjectType(hitCam, TraceStart, TraceEnd, FQuat::Identity, ObjectQueryParams, Shape, Params))
		{
			//if we got a hit, then we now have a start (handlocation), and end point (hitCam.ImpactPoint)
			projectileEndLocale = hitCam.ImpactPoint;
		}

		//more accurate version
		//FRotator ProjRotation = FRotationMatrix::MakeFromX(projectileEndLocale - MuzzleLocation).Rotator();
		AimPoint = projectileEndLocale;
	}

	ASAICharacter* AI = Cast<ASAICharacter>(Instigator);
	if (AI)
	{
		ASAIController* AIController = Cast<ASAIController>(AI->GetController());
		if (AIController && AIController->TargetActor)
		{
			AimPoint = AIController->TargetActor->GetActorLocation();
		}
		else {
			UE_LOG(LogTemp, Error, TEXT("WeaponAttackAction: No TargetActor found... [Class: %s]"), *GetNameSafe(Instigator));
		}
	}
	else {
		UE_LOG(LogTemp, Error, TEXT("WeaponAttackAction: No ASAICharacter found... [Class: %s]"), *GetNameSafe(Instigator));
	}

/*	UE_LOG(LogTemp, Warning,
		TEXT("Weapon Class: %s"),
		*CurrentEquippedWeapon->GetClass()->GetName()
	);

	UE_LOG(LogTemp, Warning,
		TEXT("Is Firearm: %s"),
		CurrentEquippedWeapon->IsA<USFirearmWeapon>()
		? TEXT("TRUE")
		: TEXT("FALSE")
	);*/

	CurrentEquippedWeapon->PerformAttack(Instigator, AimPoint, this);
	

}

/// <summary>
/// Inventory lookup (for player vs AI)
/// </summary>
/// <param name="InstigatingActor"></param>
/// <returns></returns>
USBaseInventoryComponent* USAction_WeaponAttack::ResolveInventory(AActor* InstigatingActor) const
{
	ASCharacter* Character = Cast<ASCharacter>(InstigatingActor);
	if (Character)
	{
			return Character->GetPlayerInventoryComp();
	}

	ASAICharacter* AI = Cast<ASAICharacter>(InstigatingActor);
	if (AI)
	{
		return AI->GetInventoryComp();
	}

	//if we get this far, panic
	UE_LOG(LogTemp, Error, TEXT("WeaponAttackAction: Failed Assignment of InventoryComp. Instigator issue... [Class: %s]"), *GetNameSafe(InstigatingActor));
	return nullptr;
}

/// <summary>
/// Moved delay to be separate
/// </summary>
/// <param name="Instigator"></param>
void USAction_WeaponAttack::StartAttackAfterDelay(AActor* Instigator)
{
	const float AttackDelay = CurrentEquippedWeapon->StartAttacDelay;

	if (AttackDelay <= 0.0f)
	{
		AttackDelay_Elasped(Instigator);
	}
	else {
		FTimerHandle TimerHandle_AttackDelay;
		FTimerDelegate DelegateAttackDelay;
		DelegateAttackDelay.BindUFunction(this, "AttackDelay_Elasped", Instigator);
		GetWorld()->GetTimerManager().SetTimer(TimerHandle_AttackDelay, DelegateAttackDelay, CurrentEquippedWeapon->AttacAnimDelay, false);
	}
}
