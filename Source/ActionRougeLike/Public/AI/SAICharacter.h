// Copyright (c) 2026 Dylan.
// Personal Game Project.
//
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.

#pragma once

#include "CoreMinimal.h"
#include "Attributes/SAttributeComponent.h"
#include "GameFramework/Character.h"
#include <Actions/SActionComponent.h>
#include "GenericTeamAgentInterface.h"
#include "Blueprint/UserWidget.h"
#include "Widgets/SWorldUserWidget.h"
#include "Weapons/USFirearmWeapon.h"
#include "EFactionTypes.h"
#include "Weapons/SBaseWeapon.h"
#include "SFEnemyDataDefinition.h"
#include "SAICharacter.generated.h"

class UUserWidget;
class USWorldUserWidget;
class USActionComponent;




// AICharacter does not have an inventory for now, just has a currentweapon
// task only needs to call attack 
//ai character will be middleman
// very similar behavior to SBTask_RangedATtack
//weapon data is stored not on the character but on the weapon class itself (Firearm weapon)
// call attack super class, which calls the actual specific attack behavior

// TODO:
// 1. Clean up weapon storage
// 2. Weapon setup on spawn
// 3. basic inventory default weapon for AI
// 4. reload?
// 5. use action system like player does

/// <summary>
/// Seperation between AICharacter and AIController
/// Controller: handles perception, decision logic, team, BB and BT
/// Character: mesh, movement, animation, health, hit reactions?
/// </summary>
UCLASS()
class ACTIONROUGELIKE_API ASAICharacter : public ACharacter, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	ASAICharacter();

	// ---------------------------------
	// -------- Public Variables -------
	// ---------------------------------

	UPROPERTY(EditAnywhere, Category = "Loot")
	//TSubclassOf<AActor> CoinPickupClass;
	int32 CreditsOnKill;

	UPROPERTY(EditAnywhere, Category = "AI")
	float RotationSpeed = 10.0f;

	UPROPERTY(EditAnywhere, Category = "AI Behavior Stats")
	FEnemyInfo EnemyStatInfo;
	
	UPROPERTY(EditAnywhere, Category = "Affiliation")
	EFactionTeam AffiliateTeam = EFactionTeam::EEnemyFaction;

	//TODO: Deprecated
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Patrol")
	AActor* PatrolPath_BP;

	// ---------------------------------
	// ------- Public Functions --------
	// ---------------------------------
	UFUNCTION(BlueprintCallable)
	const FEnemyInfo& GetBehaviorData() const {
		return EnemyStatInfo;
	}

	UFUNCTION()
	USBaseInventoryComponent* GetInventoryComp() {return InventoryComponent; };

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPawnSeenFeedback();

	virtual FGenericTeamId GetGenericTeamId() const override;

	UFUNCTION()
	bool PrimaryAttack(AActor* TargetActor);

	UFUNCTION()
	void AttackProjectileCleanup(AActor* Projectile);


protected:
	
	// ---------------------------------
	// -------- Protected Variables -------
	// ---------------------------------

	USWorldUserWidget* EnemySpottedWidget;
	USWorldUserWidget* ActiveHealthBar;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> HealthBarWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UUserWidget> EnemySpottedWidgetClass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USAttributeComponent> AttributeComponent;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<USBaseInventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, Category = "Effects")
	FName TimeToHitParameterName;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USActionComponent> ActionComp;

	UPROPERTY(EditDefaultsOnly, Category = "Components")
	float DeathReward;

	//TODO; Move this to weapon
	UPROPERTY(EditDefaultsOnly, Category = "Attack Stats")
	float MaxBulletSpread = 6;

	//TODO: is this weapon or AI difficulty related?
	UPROPERTY(EditAnywhere, Category = "Weapon Stats")
	float ShootDelay = 2;

	UPROPERTY(EditAnywhere, Category = "Weapon Stats")
	float AttackRange = 2000.f;

	//could also depend on weapon they use too
	UPROPERTY(EditAnywhere, Category = "AI Stats")
	float DistanceToPlayerEngagement = 500.f;

	// ---------------------------------
	// -------- Helper Functions -------
	// ---------------------------------

	virtual void BeginPlay() override;

	virtual void PostInitializeComponents() override;

	/*UFUNCTION(BlueprintCallable, Category = "AI")
	void SetTargetActor(AActor* NewTarget);*/

#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif

	UFUNCTION()
	void OnHealthChanged(AActor* InstigatorActor, USAttributeComponent* OwningComp, float NewHealth, float Delta);

	//test code
	UFUNCTION()
	void DebugProjectileOverlap(
		AActor* OverlappedActor,
		AActor* OtherActor
	);
};
