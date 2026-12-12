// Copyright (c) 2026 Dylan. Personal Game Project. 
// This code is provided as-is for development and experimentation.
// Unauthorized use, distribution, or modification is not permitted.


#include "AI/StateTree/FStateTreeTask_ClearFocus.h"


EStateTreeRunStatus FSTT_SetFocusTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
    const FST_SetFocusInstanceData& Data = Context.GetInstanceData(*this);
    if (ensure(Data.FocusActor))
    {
        if (AAIController* AI = Cast<AAIController>(Context.GetOwner()))
        {
            if (Data.bSetFocusOnActor)
            {
                AI->SetFocus(Data.FocusActor);
            }
            else {
                AI->ClearFocus(EAIFocusPriority::Gameplay);
            }
            
        }
    }
    else {
        UE_LOG(LogTemp, Warning,
            TEXT("SetFocusTask: FocusActor is NULL for AI %s"),
            *GetNameSafe(Context.GetOwner()));
    }

    // Keep the task alive so that TickState will be invoked. Don't end it prematurely
    return EStateTreeRunStatus::Running;
}

/// <summary>
/// Is this needed? Possible to just have it set succeeded in enter state instead of waiting a tick
/// </summary>
/// <param name="Context"></param>
/// <param name="DeltaTime"></param>
/// <returns></returns>
EStateTreeRunStatus FSTT_SetFocusTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
    return EStateTreeRunStatus::Succeeded;
}

#if WITH_EDITOR
/// <summary>
/// StateTree Editor Specific
/// Description info
/// </summary>
/// <param name="ID"></param>
/// <param name="InstanceDataView"></param>
/// <param name="BindingLookup"></param>
/// <param name="Formatting"></param>
/// <returns></returns>
FText FSTT_SetFocusTask::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting /*= EStateTreeNodeFormatting::Text*/) const
{
    const FST_SetFocusInstanceData* Data = InstanceDataView.GetPtr<FST_SetFocusInstanceData>();
    if (!Data)
    {
        return NSLOCTEXT("EnemyAI", "SetFocusTask_NoData", "Set Focus Task");
    }

    // Build the binding path for FocusActor
    const FPropertyBindingPath InstancePath(ID, GET_MEMBER_NAME_CHECKED(FST_SetFocusInstanceData, FocusActor));
    const FPropertyBindingPath* SourcePath = BindingLookup.GetPropertyBindingSource(InstancePath);

    FString BoundName;
    if (SourcePath && SourcePath->NumSegments() > 0)
    {
        for (int32 SegmentIndex = 0; SegmentIndex < SourcePath->NumSegments(); ++SegmentIndex)
        {
            if (SegmentIndex > 0)
            {
                BoundName.AppendChar(TEXT('.'));
            }
            const FPropertyBindingPathSegment& Segment = SourcePath->GetSegment(SegmentIndex);
            BoundName += Segment.GetName().ToString();
        }
    }
    else
    {
        BoundName = TEXT("[Bound Parameter]");
    }

    if (Data->bSetFocusOnActor)
    {
        return FText::Format(
            NSLOCTEXT("EnemyAI", "SetFocusTaskDesc", "Set Focus to Actor {0}"),
            FText::FromString(BoundName)
        );
    }

    //localization macro to create Ftext to be translated into other languages for UEs localization system
    return NSLOCTEXT(
        "EnemyAI",
        "ClearFocusTaskDesc",
        "Clear Focus"
    );
}
#endif
