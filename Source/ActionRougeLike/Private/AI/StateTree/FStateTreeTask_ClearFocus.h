// Copyright (c) 2026 Dylan. Personal Game Project. 
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeExecutionContext.h"
#include "StateTreePropertyBindings.h"
#include "StateTreeTaskBase.h"
#include "AIController.h"
#include "FStateTreeTask_ClearFocus.generated.h"

/// <summary>
/// This is ideally our per instance data 
/// Will define our context variables here as well.
/// 
/// meta = (Context) tells state tree to auto populate this from execution context.
/// </summary>
USTRUCT(BlueprintType)
struct FST_SetFocusInstanceData
{
    GENERATED_BODY()

    // Automatically binds to the Context Actor (e.g., AI Pawn or Owner). Enemy actor this task is associated with.
    UPROPERTY(EditAnywhere, Category = "Context", meta = (Context))
    TObjectPtr<AActor> ContextActor;

    //redundant? might keep for readability purposes since all BP and cpp classes have this
    UPROPERTY(EditAnywhere, Category = "Context", meta = (Context))
    TObjectPtr<AAIController> AIController;

    // Actor enemy will change focus to
    UPROPERTY(EditAnywhere, Category = "Context", meta = (Context))
    TObjectPtr<AActor> FocusActor = nullptr;

    UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Task", meta = (DisplayName = "Set Focus", ToolTip = "If true, the AI will set focus on the specified actor. If false, it will clear focus."))
    bool bSetFocusOnActor = true;
};

USTRUCT(DisplayName = "Set Focus", meta = (
    DisplayName = "Set Focus",
    ToolTip = "A task that sets the focus on a specified actor.",
    Keywords = "Focus, AI, Task"))
struct FSTT_SetFocusTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

    //tell runtime what instance data type we are using
    using FInstanceDataType = FST_SetFocusInstanceData;

    // get instance data type of this type. Helpful in accompanying functions for getting the proper InstasnceData type
    virtual const UStruct* GetInstanceDataType() const override { return FST_SetFocusInstanceData::StaticStruct(); }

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