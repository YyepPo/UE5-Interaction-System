#include "InteractionOption.h"

#include "Engine/Engine.h"
#include "GameFramework/Actor.h"
#include "UE5_Shooter/InteractionSystem/Conditions/InteractionCondition.h"
#include "UE5_Shooter/InteractionSystem/Triggers/InteractionTrigger.h"

DEFINE_LOG_CATEGORY_STATIC(LogInteractionOption, Log, All);

FInteractionResult FInteractionOption::CanInteract(AActor* Interactor, AActor* InteractableActor) const
{
	if (IsValid(Interactor) == false || IsValid(InteractableActor) == false)
	{
		return FInteractionResult::Fail(
			NSLOCTEXT("InteractionSystem", "InvalidActors", "Invalid actors"),
			EInteractionFailureType::Generic
		);
	}

	const FInteractionQuery Query = MakeQuery(Interactor, InteractableActor);
	for (const TObjectPtr<UInteractionCondition>& Condition : Conditions)
	{
		if (Condition != nullptr)
		{
			FInteractionResult Result = Condition->CheckInteraction(Query);
			if (Result.bCanInteract == false)
			{
				return Result;
			}
		}
	}

	return FInteractionResult::Success();
}

FInteractionQuery FInteractionOption::MakeQuery(AActor* Interactor, AActor* InteractableActor) const
{
	FInteractionQuery Query;
	Query.Interactor = Interactor;
	Query.InteractableActor = InteractableActor;
	Query.InteractionTag = InteractionTag;
	return Query;
}

namespace
{
	FString GetObjectDebugName(const UObject* Object)
	{
		if (Object == nullptr)
		{
			return TEXT("None");
		}

		const UClass* ObjectClass = Object->GetClass();
		return FString::Printf(
			TEXT("%s (%s)"),
			*Object->GetName(),
			ObjectClass != nullptr ? *ObjectClass->GetName() : TEXT("UnknownClass"));
	}
}

FString FInteractionOption::ToDebugString() const
{
	FString Str = FString::Printf(TEXT("FInteractionOption [Priority %d]"), Priority);
	Str += FString::Printf(TEXT("\n  InteractionTag: %s"), *InteractionTag.ToString());
	Str += FString::Printf(TEXT("\n  Trigger: %s"), *GetObjectDebugName(Trigger));

	Str += FString::Printf(TEXT("\n  Conditions (%d):"), Conditions.Num());
	if (Conditions.IsEmpty())
	{
		Str += TEXT(" None");
	}
	else
	{
		for (int32 i = 0; i < Conditions.Num(); ++i)
		{
			Str += FString::Printf(TEXT("\n    [%d] %s"), i, *GetObjectDebugName(Conditions[i]));
		}
	}

	Str += FString::Printf(TEXT("\n  Icon: %s"), *GetObjectDebugName(UIProperties.Icon));
	Str += FString::Printf(TEXT("\n  UI Display: %s"), *UIProperties.DisplayName.ToString());
	Str += FString::Printf(TEXT("\n  UI Description: %s"), *UIProperties.DisplayDescription.ToString());

	return Str;
}

void FInteractionOption::PrintToLog() const
{
	UE_LOG(LogInteractionOption, Log, TEXT("%s"), *ToDebugString());
}

void FInteractionOption::PrintToScreen(float DisplayTime, FColor TextColor) const
{
	if (GEngine == nullptr)
	{
		return;
	}

	GEngine->AddOnScreenDebugMessage(
		-1,
		DisplayTime,
		TextColor,
		ToDebugString());
}

void FInteractionOption::PrintDebug(float DisplayTime, FColor TextColor) const
{
	PrintToLog();
	PrintToScreen(DisplayTime, TextColor);
}
