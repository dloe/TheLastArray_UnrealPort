// Copyright (c) 2026 Dylan.
// Personal Game Project.
//
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.

#include "AI/SAIController.h"
#include "BehaviorTree/BlackboardComponent.h"
#include <Runtime/Engine/Classes/Kismet/GameplayStatics.h>
#include "Delegates/Delegate.h"
#include "Widgets/SWorldUserWidget.h"
#include "../ActionRougeLike.h"
#include "Perception/AISense_Damage.h"
#include "AI/SAICharacter.h"
#include "Perception/AISense_Hearing.h"
#include "TimerManager.h"
#include "GameFramework/Pawn.h"
#include "Chaos/Vector.h"

ASAIController::ASAIController()
{
	AIPerceptionComp = CreateDefaultSubobject<UAIPerceptionComponent>("AIPerceptionComp");
}

void ASAIController::BeginPlay()
{
    Super::BeginPlay();

	/* if (ensureMsgf(BehaviorTree, TEXT("Behavior Tree is Null PTR - Please Assign BehaviorTree in your AI Controller...")))
	 {
		 RunBehaviorTree(BehaviorTree);
	 }*/

    
    //APawn* MyPawn = UGameplayStatics::GetPlayerPawn(this, 0);
    //if (MyPawn)
    //{
        //blackboard wrapper
        //need the include for this
    //	GetBlackboardComponent()->SetValueAsVector("MoveToLocation",MyPawn->GetActorLocation());

    //	GetBlackboardComponent()->SetValueAsObject("TargetActor", MyPawn);
    //}
}

void ASAIController::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	//AIPerceptionComp->OnTargetPerceptionUpdated.AddDynamic(this, &ASAIController::OLD_OnPerceptionUpdated);
}

/*void ASAIController::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
    Super::OnMoveCompleted(RequestID, Result);

    //if this came from the repositioning flag
    //if (GetBlackboardComponent()->GetValueAsBool("IsRepositioningEngagement"))
    //{
    //    //now we can set the timer
    //    //GetBlackboardComponent()->SetValueAsBool("IsRepositioningEngagement", true);
    //}

    AActor* Target = GetTargetActor();

    //place to throw results
    FActorPerceptionBlueprintInfo Info;
    GetAIPerceptionComponent()->GetActorsPerception(Target, Info);

    //TODO; this is so inefficient
    for (FAIStimulus& Stimuli : Info.LastSensedStimuli)
    {
        if (Stimuli.Type == UAISense_Sight::GetSenseID<UAISense_Sight>() && Stimuli.WasSuccessfullySensed())
        {
            if (!CanSeePlayer() && Target)
            {
                StartForgetTimer(Stimuli);
            }
        }
    }

    
}*/

FGenericTeamId ASAIController::GetGenericTeamId() const
{
    return FGenericTeamId(static_cast<uint8>(AffiliateTeamAIC)); //enemy team 2
}



/// <summary>
/// grab our current target
/// </summary>
/// <returns></returns>
AActor* ASAIController::GetTargetActor() const
{
    return Cast<AActor>(GetBlackboardComponent()->GetValueAsObject("TargetActor"));
}

/// <summary>
/// We should know who attacks AI, they investigate if outside attack range
/// </summary>
/// <param name="InstigatorActor"></param>
/// <param name="Delta"></param>
/// <param name="HitLocation"></param>
void ASAIController::ReportDamage(AActor* InstigatorActor, float Delta, FVector HitLocation)
{
    APawn* PawnThatHurtUS = Cast<APawn>(InstigatorActor);
    if(!PawnThatHurtUS)
        return;

    UAISense_Damage::ReportDamageEvent(
        this,
        PawnThatHurtUS,
        InstigatorActor,
        Delta,
        PawnThatHurtUS->GetActorLocation(),
        HitLocation
    );

    if (!IsValidHostileTarget(InstigatorActor))
        return;

    //cancel this timer if we see them
    //GetWorld()->GetTimerManager().ClearTimer(ForgetTimerHandle);

    AActor* PotentialTarget = GetTargetActor();
    // Ignore if target already set
    if (PotentialTarget != PawnThatHurtUS)
    {
        //if within line of sight
        if(CanSeePlayer())
            SetTargetActor(PawnThatHurtUS);
        else {
            GetBlackboardComponent()->SetValueAsVector("LastKnownLocation", PawnThatHurtUS->GetActorLocation());
            DrawDebugSphere(GetWorld(), GetBlackboardComponent()->GetValueAsVector("LastKnownLocation"), 200.f, 20, FColor::White, false, 100);;
            DrawDebugString(GetWorld(), GetBlackboardComponent()->GetValueAsVector("LastKnownLocation"), "PlayerSpotted", nullptr, FColor::White, 6.0f, true);
        }
            
        //Debug code
        //
        //add a draw debug string at the location of the actor so that we have something that shows where the player was spotted

        //make this call from AICharacter
        ASAICharacter* AIChar = Cast<ASAICharacter>(GetPawn());
        if (AIChar)
        {
            AIChar->MulticastPawnSeenFeedback();
        }
    }
}

/// <summary>
/// 
/// </summary>
/// <param name="NewTarget"></param>
void ASAIController::SetTargetActor(AActor* NewTarget)
{
    //cancel this timer if we see them
   /* GetWorld()->GetTimerManager().ClearTimer(ForgetTimerHandle);

	GetBlackboardComponent()->SetValueAsObject("TargetActor", NewTarget);

	FVector locationToUpdate = FVector::Zero();
	if(NewTarget)
		locationToUpdate = NewTarget->GetActorLocation();

	GetBlackboardComponent()->SetValueAsVector("LastKnownLocation", locationToUpdate);*/
    if(ensure(NewTarget))
	    TargetActor = NewTarget;

    //SeenPawn = nullptr;
}

/// <summary>
/// TODO: Expand out who the AI can target
/// Could have AI attack each other
/// </summary>
/// <param name="Actor"></param>
/// <returns></returns>
bool ASAIController::IsValidHostileTarget(AActor* Actor)
{
    APawn* PotentialPawn = Cast<APawn>(Actor);
    if (!PotentialPawn)
        return false;

    //if(GetTargetActor() == PotentialPawn)
    //    return false;

    //team interface?
    //are they on our team?
    IGenericTeamAgentInterface* TeamAgent = Cast<IGenericTeamAgentInterface>(Actor);
    if (!TeamAgent)
        return false; //assuming neutral

    ETeamAttitude::Type Attitude = GetTeamAttitudeTowards(*Actor);
    if (Attitude == ETeamAttitude::Hostile)
        return true;
    else {
        return false;
    }
}

/// <summary>
/// Be the therapist and tell them how to feel about others. Internal monologue
/// 
/// </summary>
/// <param name="OtherActor"></param>
/// <returns></returns>
ETeamAttitude::Type ASAIController::GetTeamAttitudeTowards(const AActor& OtherActor) const
{
    //grab their interface if we can
    const IGenericTeamAgentInterface* OtherTeamAgent = Cast<IGenericTeamAgentInterface>(&OtherActor);
    if (!OtherTeamAgent)
        return ETeamAttitude::Neutral;

    /*APawn* Pawn = GetPawn();
    ASAICharacter* Char = Cast< ASAICharacter>(Pawn);
    Char->GetGenericTeamId();*/

    FGenericTeamId OtherTeamID = OtherTeamAgent->GetGenericTeamId();
    FGenericTeamId OurID = GetGenericTeamId();

    // Same team, they pretty chill
    if (OtherTeamID == OurID)
        return ETeamAttitude::Friendly;

    FGenericTeamId PlayerID = FGenericTeamId(static_cast<uint8>(EFactionTeam::EPlayer));
    FGenericTeamId EnemyID = FGenericTeamId(static_cast<uint8>(EFactionTeam::EEnemyFaction));

    // Player team, we hate those guys
    if ((OurID == PlayerID && OtherTeamID == EnemyID) ||
        (OurID == EnemyID && OtherTeamID == PlayerID))
        return ETeamAttitude::Hostile;

    //otherwise... eh
    return ETeamAttitude::Neutral;
}

/// <summary>
/// check if player is in los
/// </summary>
/// <returns></returns>
bool ASAIController::CanSeePlayer()
{
    AActor* Target = GetTargetActor();
    if (!Target)
    {
        return false;
    }

    //place to throw results
    FActorPerceptionBlueprintInfo Info;
    GetAIPerceptionComponent()->GetActorsPerception(Target, Info);

    //did we see em?
    for (FAIStimulus& Stimuli : Info.LastSensedStimuli)
    {
        if (Stimuli.Type == UAISense_Sight::GetSenseID<UAISense_Sight>() && Stimuli.WasSuccessfullySensed())
        {
            return true;
        }
    }
    return false;
}   

/// <summary>
/// When we loose sight of player and not moving to new engagement loc, start this timer
/// </summary>
/// <returns></returns>
void ASAIController::StartForgetTimer(FAIStimulus Stimulus)
{
    //make delegate to pass in param for ForgetTargetActor
    FTimerDelegate ForgetDelegate;
    ForgetDelegate.BindUFunction(this, "ForgetTargetActor", Stimulus);

	/* GetWorld()->GetTimerManager().SetTimer(
		 ForgetTimerHandle,
		 ForgetDelegate,
		 ForgetSightTargetTime,
		 false
	 );*/
}

/// <summary>
/// if timer goes off, that means we actualy lost sight of player
/// </summary>
/// <param name="Stimulus"></param>
void ASAIController::ForgetTargetActor(FAIStimulus Stimulus)
{
    //we lost the player :( big sad
    SetTargetActor(nullptr);

    //can investigate players last location
    //GetBlackboardComponent()->SetValueAsBool("InvestigatedForPlayer", false);
    //GetBlackboardComponent()->SetValueAsVector("LastKnownLocation", Stimulus.StimulusLocation);

}

