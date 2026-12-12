// Copyright (c) 2026 Dylan. Personal Game Project. \nThis code is provided as-is for development and experimentation.\nUnauthorized use, distribution, or modification is not permitted.


#include "AI/StateTree/FStateTreeTask_WAttackRanged.h"
#include "AIController.h"
#include "GameFramework/Character.h"
#include <ActionRougeLike/Public/Attributes/SAttributeComponent.h>
#include "AI/SAICharacter.h"
#include "../../../Public/AI/SAIController.h"


EStateTreeRunStatus FSTT_RangedAttackTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    const FST_WeaponAttackInstanceData& Data = Context.GetInstanceData(*this);

    if (ensure(Data.TargetActor))
    {
        if (ASAIController* AIController = Cast<ASAIController>(Context.GetOwner()))
        {
            // get to SAICharacter and run primary attack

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

				//TODO: animation?
				//TODO: Pass in target actor in here
				//query for target actor
				AIController->TargetActor = TargetActor;
				return AIChar->PrimaryAttack() ? EStateTreeRunStatus::Succeeded : EStateTreeRunStatus::Failed;;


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
