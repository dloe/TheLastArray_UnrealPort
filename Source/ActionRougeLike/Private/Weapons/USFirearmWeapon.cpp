// Copyright (c) 2026 Dylan. Personal Game Project. 
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.


#include "Weapons/USFirearmWeapon.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SCharacter.h"

/// <summary>
/// Can the firearm be reloaded?
/// </summary>
/// <returns>Status of if weapon can be reloaded.</returns>
bool USFirearmWeapon::CanBeReloaded()
{
	// magazine is not full
	const bool bMagazineNotFull = CurrentMagazineSize < StandardMagazineSized;
	// can allow a value of -1 for total ammo (AI does that)
	const bool bHasAmmo = TotalAmmoReserves > 0 || TotalAmmoReserves == -1;

	return bMagazineNotFull && bHasAmmo;
}

void USFirearmWeapon::PerformReloadStats()
{
	if (TotalAmmoReserves > StandardMagazineSized)
	{
		TotalAmmoReserves = TotalAmmoReserves - StandardMagazineSized;
		CurrentMagazineSize = StandardMagazineSized;
	}
	else {
		CurrentMagazineSize = TotalAmmoReserves;
		TotalAmmoReserves = 0;
	}
}

/// <summary>
/// Execute attack behavior to physically attack. Broken down into 4 behaviors: animation, spawning of projectile, 
/// cast effect and fx from weapon muzzle
/// </summary>
/// <param name="Instigator">Instigator Actor</param>
/// <param name="AimPoint">Direction to fire projectile</param>
/// <param name="OwningAttackAction">Owning attack</param>
/// <returns></returns>
bool USFirearmWeapon::PerformAttack(AActor* Instigator, const FVector& AimPoint, USAction_WeaponAttack* OwningAttackAction)
{
	//for now until we separate the AI weapon mesh:
	//TODO: This needs to be removed and stuck with GetItemStaticMesh. AI plans to be reworked to have an actual enemy mesh to use with interchangeable weapons,
	// so this is a temporary solution to get the AI to fire projectiles from the correct location
	if (!DebugMeshSwap)
	{
		//use weapons projectiles name instead of 'muzzle'
		WeaponMesh = GetItemStaticMesh();
	}
	else
	{
		//for now need to grab entire AI mesh where the weapon seems to be
		WeaponMesh = Cast<ASAICharacter>(Instigator)->GetMesh(); //Cast<UStaticMeshComponent>(Instigator->FindComponentByClass<UStaticMeshComponent>());
	}

	if (!IsValid(WeaponMesh))
	{
		UE_LOG(LogTemp, Error, TEXT("GetMuzzleTransform: Invalid weapon mesh. Instigator issue... [Class: %s]"), *GetNameSafe(WeaponMesh));
	}

	const bool bAnimationPlayed = PlayAnimation(Instigator, AttackAnim);
	const bool bProjectileSpawned = SpawnProjectile(Instigator, AimPoint);
	const bool bCasingSpawned = SpawnCasing(Instigator);
	const bool bMuzzleFxPlayed = PlayMuzzleFx(Instigator);

	if (bProjectileSpawned)
	{
		CurrentMagazineSize--;
	}
	

	if (Instigator->HasAuthority()) {
		FTimerHandle TimerHandle_AttackAnimDelay;
		FTimerDelegate DelegateAnimationDelay;
		DelegateAnimationDelay.BindUFunction(OwningAttackAction, "OnWeaponAttackFinished", Instigator);
		GetWorld()->GetTimerManager().SetTimer(TimerHandle_AttackAnimDelay, DelegateAnimationDelay, AttacAnimDelay, false);
	}
	else {
		UE_LOG(LogTemp, Warning, TEXT("PerformAttack: Instigator doesnt have authority. Instigator issue... [Class: %s]"), *GetNameSafe(Instigator));
	}

	// TODO: Success should be all 4 not just bProjectileSpawned
	return bProjectileSpawned;
}

/// <summary>
/// Perform reload behavior
/// run anim, delay and then run
/// </summary>
/// <param name="Instigator"></param>
/// <param name="OwningReloadAction"></param>
void USFirearmWeapon::PerformReload(AActor* Instigator, USAction_WeaponReload* OwningReloadAction)
{
	PlayAnimation(Instigator, ReloadAnim);

	if (Instigator->HasAuthority()) {
		FTimerHandle TimerHandle_AttackDelay;
		FTimerDelegate Delegate;
		//unless there is a 'warm up' animation that has to run before we can fire the weapon or make the attack, this will most likely be near 0
		Delegate.BindUFunction(OwningReloadAction, "ReloadDelay_Elasped", Instigator);

		//when timer finishes, spawn projectile
		GetWorld()->GetTimerManager().SetTimer(TimerHandle_AttackDelay, Delegate, ReloadAnimDelay, false);
	}
	else {
		UE_LOG(LogTemp, Warning, TEXT("PerformReload: Instigator doesnt have authority. Instigator issue... [Class: %s]"), *GetNameSafe(Instigator));
	}
}

bool USFirearmWeapon::CanAttackWithWeapon()
{
	bool CanFireWeapon = false;

	//USBaseWeapon* EquipedWeaponFromInventory = Cast<USBaseWeapon>(EquippedItem);
	//reload if mag is less than max capacity
	if (CurrentMagazineSize > 0 &&
		CurrentMagazineSize <= StandardMagazineSized)
	{
		//hasWeaponEquipped = true;
		CanFireWeapon = true;
	}

	return CanFireWeapon;
}

/// <summary>
/// This is Player compatible spawn projectile
/// </summary>
/// <param name="Instigator"></param>
/// <param name="AimPoint"></param>
bool USFirearmWeapon::SpawnProjectile(AActor* Instigator, const FVector& AimPoint)
{
	bool status = false;

	
	
	FTransform MuzzleTransform;
	
	if (!WeaponMesh || !WeaponProjectile || !GetMuzzleTransform(MuzzleTransform))
	{
		return status;
	}

	const FVector MuzzleLocation = MuzzleTransform.GetLocation(); //WeaponMesh->GetSocketLocation(WeaponMuzzleSocketName);

	//EPSCPoolMethod PoolingMethod; //defaults to none
	//attach location can be KeepWorldPosition or KeepRelativeOffset
	// scale shouldn't be needed if we use keepworldposition

	//have particle effect in players hand when shooting projectile
	//should be where our hand socket is, where the projectile spawns in
	// cast root component as a scene component?
	//UParticleSystem* EmitterTemplate, USceneComponent* AttachToComponent, FName AttachPointName, FVector Location, FRotator Rotation, FVector Scale, EAttachLocation::Type LocationType, bool bAutoDestroy, EPSCPoolMethod PoolingMethod, bool bAutoActivateSystem
	// instructor used CastSpellVFX, GetMesh,HandSocketName, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget
	//UGameplayStatics::SpawnEmitterAttached(CastSpellVFX, GetMesh(), HandSocketName, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget);
	//UGameplayStatics::SpawnEmitterAttached(CastSpellVFX, GetMesh(), HandSocketName, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true, EPSCPoolMethod::None, true);
	//UGameplayStatics::SpawnEmitterAttached(CastSpellVFX, GetMesh(), HandSocketName, FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::SnapToTarget);
	//spawn particle effect from hand socket on mesh

	/*UGameplayStatics::SpawnEmitterAttached(
		CastingEffects,
		EquipedWeaponStaticMesh,
		WeaponMuzzleSocketName,
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		EAttachLocation::SnapToTarget
	);*/

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SpawnParams.Owner = Instigator;
	APawn* PawnInstigator = Cast<APawn>(Instigator);
	SpawnParams.Instigator = PawnInstigator;

	FRotator ProjRotation;
	//if player ran
	if (ASCharacter* Character = Cast<ASCharacter>(Instigator))
	{
		ProjRotation = FRotationMatrix::MakeFromX(AimPoint - MuzzleLocation).Rotator();
	}
	else {
		//this is AI ran not player

		FVector Direction = AimPoint - MuzzleLocation;
		//turn it into a rotation
		//we should have a little bit or random offset (aka weapon spread), less accurate
		ProjRotation = Direction.Rotation();
	}

	// See FSTateTreeTask_WAttackRanged.cpp for reference on how to implement bullet spread for AI
	ProjRotation.Pitch += FMath::RandRange(0.0f, MaxBulletSpread);
	ProjRotation.Yaw += FMath::RandRange(0.0f, MaxBulletSpread);

	const FTransform SpawnTM = FTransform(ProjRotation, MuzzleLocation);
	//replaced GetControlRotation with our new target rotation
	AActor* T = GetWorld()->SpawnActor<AActor>(WeaponProjectile, SpawnTM, SpawnParams);



	if (PawnInstigator) {
		PawnInstigator->MakeNoise(
			Loudness,
			PawnInstigator,
			PawnInstigator->GetActorLocation(),
			MaxRange,
			TEXT("Weapon Attack Sound")
		);
	}
	
	return true;
}

/// <summary>
/// Spawns and ejects a bullet casing from the weapon.
/// 
/// Retrieves the casing spawn location and rotation from the "BulletEject" socket,
/// spawns the casing actor, and applies impulse force to simulate realistic ejection.
/// </summary>
/// <param name="Instigator">The actor that fired the weapon</param>
bool USFirearmWeapon::SpawnCasing(AActor* Instigator)
{
	//same delema as before with weapon static mesh
	//UStaticMeshComponent* EquipedWeaponStaticMesh = GetItemStaticMesh();

	if (!IsValid(WeaponMesh) || !WeaponMesh->DoesSocketExist(TEXT("BulletEject")))
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnCasing: Missing weapon mesh or BulletEject socket."));
		return false;
	}

	if (!EjectedCasingActor || !GetWorld())
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnCasing: Missing casing class or world."));
		return false;
	}


	const FVector CastingLocation = WeaponMesh->GetSocketLocation("BulletEject");
	const FRotator CastingRotation = WeaponMesh->GetSocketRotation("BulletEject");
	const FTransform SpawnTM = FTransform(CastingRotation, CastingLocation);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	APawn* PawnInstigator = Cast<APawn>(Instigator);
	SpawnParams.Instigator = PawnInstigator;

	AAEjectedBulletCasing* casing = GetWorld()->SpawnActor<AAEjectedBulletCasing>(EjectedCasingActor, SpawnTM, SpawnParams);
	if (!IsValid(casing) || !IsValid(casing->CasingStaticMesh))
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnCasing: Failed to spawn casing or find its mesh."));
		return false;
	}

	//eject it in a motion with impulse
	UStaticMeshComponent* casingSM = casing->CasingStaticMesh;
	FVector EjectDir = CastingRotation.Vector();
	casingSM->AddImpulse(EjectDir * casing->EjectionStrength, 
		NAME_None, 
		true);

	return true;
}

/// <summary>
/// Plays the muzzle flash/fire effect particle system.
/// 
/// Spawns a particle effect at the weapon's muzzle socket. The effect is attached
/// to the weapon mesh and updates with its transform in real-time.
/// </summary>
/// <param name="Instigator">The actor firing the weapon (unused, kept for consistency)</param>
bool USFirearmWeapon::PlayMuzzleFx(AActor* Instigator)
{
	//UStaticMeshComponent* EquipedWeaponStaticMesh = GetItemStaticMesh();
	if (!IsValid(WeaponMesh) ||
		!WeaponMesh->DoesSocketExist(WeaponMuzzleSocketName) ||
		!IsValid(CastingEffects))
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayMuzzleFx: Missing weapon mesh, muzzle socket, or effect."));
		return false;
	}
	UParticleSystemComponent* MuzzleEffect = UGameplayStatics::SpawnEmitterAttached(
		CastingEffects,
		WeaponMesh,
		WeaponMuzzleSocketName,
		FVector::ZeroVector,
		FRotator::ZeroRotator,
		EAttachLocation::SnapToTarget
	);

	//this is clever
	return IsValid(MuzzleEffect);
}

/// <summary>
/// Retrieves the transform (position and rotation) of the weapon's muzzle.
/// 
/// Validates the muzzle mesh component and confirms the muzzle socket exists before
/// retrieving its world space transform. Essential for accurate projectile spawning.
/// </summary>
/// <param name="OutTransform">Output parameter receiving the muzzle world transform</param>
/// <returns>True if muzzle transform was successfully retrieved, false if mesh or socket is invalid</returns>
bool USFirearmWeapon::GetMuzzleTransform(FTransform& OutTransform) const
{
	// IsValid or simple !MuzzleMesh?
	if (!IsValid(WeaponMesh))
	{
		UE_LOG(LogTemp, Error, TEXT("GetMuzzleTransform: Invalid weapon mesh. Instigator issue... [Class: %s]"), *GetNameSafe(WeaponMesh));
		return false;
	}

	//could be useful
	if (!WeaponMesh->DoesSocketExist(WeaponMuzzleSocketName))
	{
		UE_LOG(LogTemp, Warning, TEXT("SpawnProjectile: Weapon mesh does not have socket named %s. Instigator issue... [Class: %s]"), *WeaponMuzzleSocketName.ToString(), *GetNameSafe(WeaponMesh));
		return false;
	}

	OutTransform = WeaponMesh->GetSocketTransform(
		WeaponMuzzleSocketName,
		RTS_World
	);

	return true;
}
