// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "UInteractableOptionInterface.generated.h"

// This class does not need to be modified.
UINTERFACE()
class UUInteractableOptionInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class UE5_SHOOTER_API IUInteractableOptionInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Interaction")
	bool FindBestInteractionOption(AActor* Interactor, FInteractionOption& OutOption, int32& OutOptionIndex);
};
