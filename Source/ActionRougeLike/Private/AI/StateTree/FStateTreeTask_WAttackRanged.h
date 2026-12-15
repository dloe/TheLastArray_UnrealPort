// Copyright (c) 2026 Dylan. Personal Game Project. \nThis code is provided as-is for development and experimentation.\nUnauthorized use, distribution, or modification is not permitted.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeExecutionContext.h"
#include "StateTreePropertyBindings.h"
#include "StateTreeTaskBase.h"
#include "Weapons/SBaseWeapon.h"
#include "AI/SAIController.h"
#include "FStateTreeTask_WAttackRanged.generated.h"

USTRUCT(BlueprintType)
struct FST_WeaponAttackInstanceData
{
    GENERATED_BODY()

    // Automatically binds to the Context Actor (e.g., AI Pawn or Owner). Enemy actor this task is associated with.
    UPROPERTY(EditAnywhere, Category = "Context", meta = (Context))
    TObjectPtr<AActor> ContextActor;

    //redundant? might keep for readability purposes since all BP and cpp classes have this
    UPROPERTY(EditAnywhere, Category = "Context", meta = (Context))
    TObjectPtr<ASAIController> AIController;

    // who are we targetting with our attack?
    UPROPERTY(EditAnywhere, Category = "Context", meta = (Context))
    TObjectPtr<AActor> TargetActor;

};

USTRUCT(DisplayName = "Ranged Weapon Attack", meta = (
    DisplayName = "Ranged Weapon Attack",
    ToolTip = "A task that has the enemy use their weapon.",
    Keywords = "Attack, AI, Task"))
struct FSTT_RangedAttackTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

    //tell runtime what instance data type we are using
    using FInstanceDataType = FST_WeaponAttackInstanceData;

    // get instance data type of this type. Helpful in accompanying functions for getting the proper InstasnceData type
    virtual const UStruct* GetInstanceDataType() const override { return FST_WeaponAttackInstanceData::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

    virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;

#if WITH_EDITOR
    // These are for the editor in the StateTree view windows
    virtual FName GetIconName() const override { return FName("GenericPlay"); }
    virtual FColor GetIconColor() const override { return FColor::Silver; }
    virtual FText GetDescription(const FGuid& ID,
        FStateTreeDataView InstanceDataView,
        const IStateTreeBindingLookup& BindingLookup,
        EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif
};