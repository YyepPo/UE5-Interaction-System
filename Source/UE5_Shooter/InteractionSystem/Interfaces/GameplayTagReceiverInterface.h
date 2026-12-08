// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "GameplayTags.h"
#include "GameplayTagReceiverInterface.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UGameplayTagReceiverInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class UE5_SHOOTER_API IGameplayTagReceiverInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "Gameplay Tags")
	void AddGameplayTag(FGameplayTag Tag);

};
