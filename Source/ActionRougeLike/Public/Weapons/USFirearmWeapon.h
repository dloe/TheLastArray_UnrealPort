// Copyright (c) 2026 Dylan. Personal Game Project. 
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.

#pragma once

#include "CoreMinimal.h"
#include "Weapons/SBaseWeapon.h"
#include "USFirearmWeapon.generated.h"

/**
 * 
 * 
 * 
 * 
 */
UCLASS()
class ACTIONROUGELIKE_API USFirearmWeapon : public USBaseWeapon
{
	GENERATED_BODY()
	
public:

	// ---------------------------------
	// ------- Public Functions --------
	// ---------------------------------

	virtual bool CanBeReloaded();

	virtual void PerformReloadStats();

	virtual bool PerformAttack(AActor* Instigator, const FVector& AimPoint, USAction_WeaponAttack* OwningAttackAction) override;

	virtual void PerformReload(AActor* Instigator, USAction_WeaponReload* OwningReloadAction);

	virtual bool CanAttackWithWeapon();

	// ---------------------------------
	// -------- Public Variables -------
	// ---------------------------------

	UPROPERTY(EditAnywhere, Category = "Weapon Stats")
	int CurrentMagazineSize;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Stats")
	int StandardMagazineSized;

	//audio
	UPROPERTY(EditAnywhere, Category = "Weapon Audio")
	USoundBase* ReloadSound;

	UPROPERTY(EditAnywhere, Category = "Weapon Properties")
	TSubclassOf<AActor> WeaponProjectile;

	UPROPERTY(EditAnywhere, Category = "Attack")
	TSubclassOf<AActor> ProjectileClass;

	UPROPERTY(EditAnywhere, Category = "Reload")
	TSubclassOf<AActor> MagazineActor;

	UPROPERTY(EditAnywhere, Category = "Firing")
	TSubclassOf<AAEjectedBulletCasing> EjectedCasingActor;

	//UPROPERTY(EditAnywhere, Category = "Reload")
	//UAnimMontage* ReloadAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	FName WeaponMuzzleSocketName;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon Properties")
	float MaxBulletSpread;

	UPROPERTY(EditDefaultsOnly, Category = "DEBUG")
	bool DebugMeshSwap;

	

protected:

	// ---------------------------------
	// -------- Helper Functions -------
	// ---------------------------------
	UFUNCTION(BlueprintCallable, Category = "Attack Behavior")
	bool SpawnProjectile(AActor* Instigator, const FVector& AimPoint);

	//UFUNCTION(BlueprintCallable, Category = "Attack Behavior")
	//void PlayAttackAnimation(AActor* Instigator);

	UFUNCTION(BlueprintCallable, Category = "Attack Behavior")
	bool SpawnCasing(AActor* Instigator);

	UFUNCTION(BlueprintCallable, Category = "Attack Behavior")
	bool PlayMuzzleFx(AActor* Instigator);

	UFUNCTION(BlueprintCallable, Category = "Weapon")
	bool GetMuzzleTransform(FTransform& OutTransform) const;

	// ---------------------------------
	// -- Internal state / variables --
	// ---------------------------------
	
	// The component containing the muzzle socket.
	UPROPERTY(EditAnywhere, Transient, Category = "Weapon Attack Properties")
	TObjectPtr<UMeshComponent> WeaponMesh = nullptr;

};
