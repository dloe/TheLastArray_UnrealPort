// Copyright (c) 2026 Dylan. Personal Game Project. 
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.


#include "AI/StateTree/FStateTreeTask_WAttackRanged.h"
#include "AIController.h"
#include "GameFramework/Character.h"
#include <ActionRougeLike/Public/Attributes/SAttributeComponent.h>
#include "../../../Public/AI/SAIController.h"


EStateTreeRunStatus FSTT_RangedAttackTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    const FST_WeaponAttackInstanceData& Data = Context.GetInstanceData(*this);

    if (ensure(Data.TargetActor) && ensure(Data.AIController))
    {
		// get to SAICharacter and run primary attack
        if (ASAIController* AIController = Cast<ASAIController>(Data.AIController))
        {
            // is this to run concurrently?
			if (ensure(AIController))
			{
  				ACharacter* MyPawn = Cast<ACharacter>(AIController->GetPawn());
				if (MyPawn == nullptr)
				{
					return EStateTreeRunStatus::Failed;
				}

				FVector MuzzleLocation = MyPawn->GetMesh()->GetSocketLocation("Muzzle_01");

				AActor* TargetActor = Cast<AActor>(Data.TargetActor);

				//if we cant see our player just null out for now
				if (TargetActor == nullptr)
				{
					return EStateTreeRunStatus::Failed;
				}

				//is this still a valid target? still alive?
				if (!USAttributeComponent::IsActorAlive(TargetActor))
				{
					return EStateTreeRunStatus::Failed;
				}

				// TODO: maybe pass into a function and have the weapon perform the behavior itself and return a status?
				ASAICharacter* AIChar = Cast<ASAICharacter>(MyPawn);
				USBaseWeapon* AIWeaponInfo;
				if (AIChar)
				{
					AIWeaponInfo = AIChar->GetInventoryComp()->GetCurrentWeaponInfo();
				}
				else {
					return EStateTreeRunStatus::Failed;
				}

				return AIChar->PrimaryAttack(TargetActor) ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;;


				//Move this to FirearmWeapon attack
				//we will then need to get a direction if we have a target (aka our player)
/*				FVector Direction = TargetActor->GetActorLocation() - MuzzleLocation;
				//turn it into a rotation
				//we should have a little bit or random offset (aka weapon spread), less accurate
				FRotator MuzzleRotation = Direction.Rotation();

				

				FActorSpawnParameters Params;
				//this might be causing a warning, make sure its always
				Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				Params.Instigator = MyPawn;

				


				//TODO: get projectileclass from weapon data
				AActor* NewProj = GetWorld()->SpawnActor<AActor>(ProjectileClass, MuzzleLocation, MuzzleRotation, Params); */

				
			}

        }
		else {
			UE_LOG(LogTemp, Warning,
				TEXT("AttackRangedTask: Controller is NULL for AI %s"),
				*GetNameSafe(Context.GetOwner()));
		}
    }
    else {
        UE_LOG(LogTemp, Warning,
            TEXT("AttackRangedTask: TargetActor is NULL for AI %s"),
            *GetNameSafe(Context.GetOwner()));
    }

	return EStateTreeRunStatus::Running;
}

/// is this needed? 
EStateTreeRunStatus FSTT_RangedAttackTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    //check when the action tag for attacking is no longer there
    

	return EStateTreeRunStatus::Succeeded;
}

#if WITH_EDITOR
FText FSTT_RangedAttackTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting /*= EStateTreeNodeFormatting::Text*/) const
{
    return NSLOCTEXT(
        "EnemyAI",
        "RangedAttackTask",
        "Use Enemy Weapon"
    );
}
#endif
