// Copyright (c) 2026 Dylan.
// Personal Game Project.
//
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.

#include "AI/SAICharacter.h"
#include "Attributes/SAttributeComponent.h"
#include "AI/SAIController.h"
#include "BrainComponent.h"
#include "Widgets/SWorldUserWidget.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Player/SPlayerState.h"
#include <Gamemodes/SGameModeBase.h>
#include <Actions/SActionComponent.h>
#include <ActionRougeLike/ActionRougeLike.h>
#include "Gamemodes/SMainGameMode.h"
#include "AIController.h"


// Sets default values
ASAICharacter::ASAICharacter()
{
    AttributeComponent = CreateDefaultSubobject<USAttributeComponent>("AttributeComp");
    ActionComp = CreateDefaultSubobject<USActionComponent>("ActionComp");
    InventoryComponent = CreateDefaultSubobject<USBaseInventoryComponent>("AI_BaseInventoryComp");
    AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

    //fix an issue with collision on our capsule colliders
    //GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
    //added our own projectile channel

    GetMesh()->SetGenerateOverlapEvents(true);

	//TODO: make this data driven and have properties for different types of enemies saved in datatables via editor
    CreditsOnKill = 20;
    TimeToHitParameterName = "TimeToHit";
    DeathReward = 10;

}

void ASAICharacter::BeginPlay()
{
    Super::BeginPlay();

    // Immediately check for any mis-assignments when beginplay (would be harder to check in the state tree)
    TArray<FString> Errors;
    if (!EnemyStatInfo.Validate(Errors))
    {
        for (const FString& Error : Errors)
        {
            UE_LOG(LogTemp, Warning, TEXT("[%s] %s"), *GetName(), *Error); //*GetNameSafe(this)
        }
    }

    //load inventory and current weapon
    //check inventory
    if (!InventoryComponent)
    {
        UE_LOG(LogTemp, Error, TEXT("[%s] AI character is missing its inventory component."), *GetName());
    }
    else if (!InventoryComponent->GetCurrentWeaponInfo())
    {
        UE_LOG(LogTemp, Error, TEXT("[%s] AI character has no equipped weapon. Configure its inventory."), *GetName());
    }

    //debug code - will remove
    OnActorBeginOverlap.AddDynamic(
        this,
        &ASAICharacter::DebugProjectileOverlap
    );
}

/// <summary>
/// Could have the ID be set, what if 2 AIs hate each other?
/// </summary>
/// <returns></returns>
FGenericTeamId ASAICharacter::GetGenericTeamId() const
{
    return FGenericTeamId(static_cast<uint8>(AffiliateTeam));
}

/// /// <summary>
/// Initiates the AI's primary attack behavior.
/// 
/// Attempts to attack using the equipped weapon. If a target is provided, sets it as
/// the current target for the AI controller. First tries to execute "WeaponAttack" action.
/// If weapon needs reload, starts "WeaponReload" action instead.
/// </summary>
/// <param name="TargetActor">Optional target to attack; if provided, updates AI controller's target</param>
/// <returns>True if attack or reload action was successfully started, false otherwise</returns>
bool ASAICharacter::PrimaryAttack(AActor* TargetActor = nullptr)
{
	if (TargetActor)
	{
		ASAIController* AIController = Cast<ASAIController>(GetController());
		if (AIController)
		{
			AIController->SetTargetActor(TargetActor);
		}
	}

    bool result = true;
	USBaseWeapon* CurrentWeapon = InventoryComponent->GetCurrentWeaponInfo();
	if (!CurrentWeapon)
	{
		UE_LOG(LogTemp, Warning, TEXT("PrimaryAttack: CurrentWeapon is NULL for AI %s"), *GetNameSafe(this));
		return false;
	}

    if (CurrentWeapon->CanAttackWithWeapon())
    {
        return ActionComp->StartActionByName(this, "WeaponAttack");
    }

    if (CurrentWeapon->CanBeReloaded())
    {
        return ActionComp->StartActionByName(this, "WeaponReload");
    }

    // give feedback to player that weapon cant be used
    UE_LOG(LogTemp, Log, TEXT("[%s] Cannot attack: weapon is out of ammo."), *GetName());
    return false;
}

/// <summary>
/// Configures projectile collision ignoring after weapon fire.
/// 
/// Adds the fired projectile to the AI's capsule component ignore list to prevent
/// the projectile from colliding with the shooter immediately after firing.
/// </summary>
/// <param name="Projectile">The projectile actor to ignore collision with</param>
void ASAICharacter::AttackProjectileCleanup(AActor* Projectile)
{
	UCapsuleComponent* SphereComp = GetCapsuleComponent();

    UE_LOG(LogTemp, Warning,
        TEXT("AI Char: %s | Instigator: %s | Owner: %s"),
        *GetName(),
        *GetNameSafe(Projectile),
        *GetNameSafe(GetOwner())
    );

	if (IsValid(Projectile))
	{
		// add projectile to be ignored from Actor who shot
		SphereComp->IgnoreActorWhenMoving(
            Projectile,
			true
		);

		UE_LOG(LogTemp, Warning,
			TEXT("Projectile configured to ignore: %s"),
			*GetNameSafe(Projectile)
		);
	}
}

void ASAICharacter::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    //Add dynamic bind is known for not being found through unreal magic (AKA INTELLISENSE), its ok that it doesnt see it here
    AttributeComponent->OnHealthChanged.AddDynamic(this, &ASAICharacter::OnHealthChanged);
    //AttributeComponent->OnRageChanged.AddDynamic(this, &ASAICharacter::OnRageChanged);

    
}

#if WITH_EDITOR
/// <summary>
/// 
/// </summary>
void ASAICharacter::CheckForErrors()
{
    Super::CheckForErrors();

    TArray<FString> Errors;

    if (!EnemyStatInfo.Validate(Errors))
    {
        for (const FString& Error : Errors)
        {
            //Using warnings like this to try.
            //advantage is that you could see them sooner? Will need to check. Might change
            FMessageLog("MapCheck").Warning()->AddToken(
                FTextToken::Create(
                    FText::FromString(
                        FString::Printf(TEXT("[%s] %s"),
                        *GetName(),//*GetNameSafe(this),
                        *Error))));
        }
    }

    //ensure inventory is properly setup
    if (!InventoryComponent)
    {
        const FString Message = FString::Printf(
            TEXT("[%s] AI character is missing its inventory component."),
            *GetName());

        FMessageLog("MapCheck").Warning()->AddToken(
            FTextToken::Create(FText::FromString(Message)));
    }
    else if (!InventoryComponent->GetCurrentWeaponInfo()) //need to make sure enemy has a weapon to use TODO: maybe this isnt required in the future?
    {
        const FString Message = FString::Printf(
            TEXT("[%s] AI character has no equipped weapon. Configure its inventory."),
            *GetName());

        FMessageLog("MapCheck").Warning()->AddToken(
            FTextToken::Create(FText::FromString(Message)));
    }
}
#endif

/// <summary>
/// Handles health changes for the AI character.
/// 
/// Manages damage feedback, UI updates, death sequences, and game mode notifications.
/// When damage is taken (Delta < 0):
/// - Reports damage to the AI controller for aggro/targeting purposes
/// - Spawns/updates a health bar widget
/// - Applies a hit flash material effect
/// - On death: triggers ragdoll physics, disables collision/movement, spawns currency rewards,
///   and notifies the game mode of the enemy kill
/// </summary>
/// <param name="InstigatorActor">The actor that caused the damage (attacker)</param>
/// <param name="OwningComp">The attribute component that triggered the change</param>
/// <param name="NewHealth">Current health value after the change</param>
/// <param name="Delta">Change in health (negative for damage, positive for healing)</param>
void ASAICharacter::OnHealthChanged(AActor* InstigatorActor, USAttributeComponent* OwningComp, float NewHealth, float Delta)
{
    if (Delta < 0.0f)
    {
        //if we shoot at the AI the AI needs to know that someone shot at them and whoever shot our AI needs to become the designated target
        //theres a chance that an AI might shoot a friendly AI and they might agro on each other, will keep for now but might remove later
        if (InstigatorActor)
        {
            //Cast<ASAIController>(GetController())->SetTargetActor(InstigatorActor);
            Cast<ASAIController>(GetController())->ReportDamage(InstigatorActor, Delta, GetActorLocation());
            /*UAISense_Damage::ReportDamageEvent(
                this,
                PawnThatHurtUS,
                InstigatorActor,
                Delta,
                PawnThatHurtUS->GetActorLocation(),
                GetActorLocation()
            );*/
        }

        if (ActiveHealthBar == nullptr) {
            //spawn ui, only spawn when there isnt already a widget
            ActiveHealthBar = CreateWidget<USWorldUserWidget>(GetWorld(), HealthBarWidgetClass);
            //add it to viewport
            if (ActiveHealthBar)
            {
                //set attached actor (run event constructor)
                ActiveHealthBar->AttachedActor = this;
                ActiveHealthBar->AddToViewport();
            }
        }

        //hit flash
        GetMesh()->SetScalarParameterValueOnMaterials(TimeToHitParameterName, GetWorld()->TimeSeconds);

        if (NewHealth <= 0.0f)
        {
            //stop BT 
            AAIController* AIC = Cast<AAIController>(GetController());
            if (AIC)
            {
                AIC->GetBrainComponent()->StopLogic("Killed");
            }

            //rag doll
            GetMesh()->SetAllBodiesSimulatePhysics(true);
            //need to set physics and collision to prevent unwanted issues with things falling through floor, etc
            GetMesh()->SetCollisionProfileName("Ragdoll");


            //remove the stuff our ai leaves behind (like capsules, etc)
            GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            //disable this char movement completely (gravity)
            GetCharacterMovement()->DisableMovement();

            //set lifespan
            SetLifeSpan(10.0f);

            //drop currency on death (spawn coin pickup)
            FActorSpawnParameters SpawnParams;
            SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            SpawnParams.Instigator = this;

            const FTransform SpawnTM = FTransform(this->GetActorRotation(), this->GetActorLocation());
            
            //old prototype
            //on minion death event via SGameModeBase
            ASGameModeBase* GM = GetWorld()->GetAuthGameMode<ASGameModeBase>();
            if (GM)
            {
                //GM->KillMinionEvent(InstigatorActor, CreditsOnKill);
            }

            //tell instigator if player that they got the kill and update a stat somewhere
            

            //first reduce count for enemy alive


            ASMainGameMode* LevelGameMode = Cast<ASMainGameMode>(GetWorld()->GetAuthGameMode());
            if (LevelGameMode)
            {
                //check enemy type, if normal enemy and part of objective. Update killcount
                //run objective enemy killed event
                //(we run a check objective function in this call btw)
                LevelGameMode->KillNormalEnemyEvent(InstigatorActor, CreditsOnKill, this);

            }
        }
    }
}

/// <summary>
/// TEST CODE - May remove in future
/// </summary>
/// <param name="OverlappedActor"></param>
/// <param name="OtherActor"></param>
void ASAICharacter::DebugProjectileOverlap(AActor* OverlappedActor, AActor* OtherActor)
{
    UE_LOG(LogTemp, Warning,
        TEXT("AICharacter OVERLAP | Other: %s | Instigator: %s"),
        *GetNameSafe(OtherActor),
        *GetNameSafe(GetInstigator())
    );
}

/// <summary>
/// Enemy spotted widget UI
/// add a draw debug string at the location of the actor so that we have something that shows where the player was spotted
/// </summary>
void ASAICharacter::MulticastPawnSeenFeedback_Implementation()
{
    //down spawn if we already have one
    //if(!EnemySpottedWidget) {
     EnemySpottedWidget = CreateWidget<USWorldUserWidget>(GetWorld(), EnemySpottedWidgetClass);
     if (EnemySpottedWidget)
     {
            LogOnScreen(this, FString::Printf(TEXT("EnemySpotted Widget")), FColor::Blue);

            EnemySpottedWidget->AttachedActor = this;
            // Index of 10 (or anything higher than default of 0) places this on top of any other widget.
            // May end up behind the minion health bar otherwise.
            EnemySpottedWidget->AddToViewport(10);
     }
    //}
}


