// Copyright (c) 2026 Dylan. Personal Game Project. 
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.


#include "Weapons/USFirearmWeapon.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SCharacter.h"
#include "AI/SAICharacter.h"

// <summary>
/// Determines if the firearm can be reloaded.
/// 
/// Checks two conditions: the magazine is not at full capacity AND there is available ammunition.
/// Supports AI weapons that use -1 for infinite ammo reserves.
/// </summary>
/// <returns>True if magazine is not full and ammo reserves are available; false otherwise</returns>
bool USFirearmWeapon::CanBeReloaded()
{
	// magazine is not full
	const bool bMagazineNotFull = CurrentMagazineSize < StandardMagazineSized;
	// can allow a value of -1 for total ammo (AI does that)
	const bool bHasAmmo = TotalAmmoReserves > 0 || TotalAmmoReserves == -1;

	return bMagazineNotFull && bHasAmmo;
}

/// <summary>
/// Updates magazine and total ammo reserves based on a reload action.
/// 
/// If total ammo reserves exceed the standard magazine size, transfers a full magazine
/// worth of ammo to the magazine and reduces reserves accordingly. Otherwise, loads
/// all remaining ammo into the magazine and sets reserves to zero.
/// </summary>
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
/// Executes the complete attack sequence for firearm discharge.
/// 
/// Orchestrates four major attack behaviors in order:
/// 1. Plays the attack animation on the instigator
/// 2. Spawns the projectile from the muzzle point with aim adjustment
/// 3. Spawns and ejects a bullet casing
/// 4. Plays the muzzle flash/fire particle effect
/// 
/// Decrements CurrentMagazineSize only if projectile spawned successfully.
/// Sets up a timer callback to notify the owning action when animation completes.
/// Applies weapon spread for AI accuracy simulation.
/// 
/// Note: Requires instigator to have network authority. Currently returns success
/// based only on projectile spawn
/// 
/// TODO TEMPORARY: WeaponMesh selection differs between player and AI due to weapon
/// mesh separation. AI rework planned to use dedicated enemy mesh.
/// </summary>
/// <param name="Instigator">The actor firing the weapon (player or AI character)</param>
/// <param name="AimPoint">World position to aim the projectile toward</param>
/// <param name="OwningAttackAction">The attack action to notify when animation completes</param>
/// <returns>True if projectile spawn succeeded; false otherwise</returns>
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

// <summary>
/// Initiates the reload animation and schedules the reload completion callback.
/// 
/// Plays the reload animation on the instigator and sets up a timer to trigger
/// the reload delay callback when the animation duration elapses. Automatically
/// calls PerformReloadStats() through the ReloadDelay_Elasped callback.
/// 
/// Note: Requires the instigator to have network authority; will log a warning otherwise.
/// </summary>
/// <param name="Instigator">The actor performing the reload (player or AI)</param>
/// <param name="OwningReloadAction">The reload action that will be notified when animation completes</param>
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

// <summary>
/// Determines if the weapon can fire based on magazine capacity.
/// 
/// Checks if the current magazine has available ammunition and is at or below
/// the standard magazine size. Returns false if the magazine is empty or exceeds capacity.
/// </summary>
/// <returns>True if the weapon has ammunition in the magazine and can fire, false otherwise</returns>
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
/// Spawns a projectile from the weapon's muzzle toward the target aim point.
/// 
/// Handles both player-controlled and AI firing:
/// - Players: Projectile aims precisely at the target direction
/// - AI: Projectile aims at target with random spread for less accuracy
/// 
/// Retrieves spawn position/rotation from the weapon muzzle socket and applies
/// appropriate rotation based on instigator type. Triggers weapon sound notifications
/// for AI sensing systems. AI projectiles are registered for cleanup through
/// AttackProjectileCleanup().
/// 
/// Note to self: Does not validate WeaponMesh or WeaponProjectile; callers must verify.
/// </summary>
/// <param name="Instigator">The actor firing the weapon (player or AI)</param>
/// <param name="AimPoint">World position target for projectile aim direction</param>
/// <returns>True if projectile spawn succeeded; false if mesh or projectile class invalid</returns>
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
	AActor* Projectile = GetWorld()->SpawnActor<AActor>(WeaponProjectile, SpawnTM, SpawnParams);

	//assign ignore for projectile
	if (ASAICharacter* AIChar = Cast<ASAICharacter>(Instigator))
	{
		AIChar->AttackProjectileCleanup(Projectile);
	}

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
