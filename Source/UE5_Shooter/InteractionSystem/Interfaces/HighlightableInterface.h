// 

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "HighlightableInterface.generated.h"

// This class does not need to be modified.
UINTERFACE()
class UHighlightableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class UE5_SHOOTER_API IHighlightableInterface
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Highlightable Interface")
	bool IsHighlightable() const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Highlightable Interface")
	void OnHighlightStarted();

	UFUNCTION(BlueprintNativeEvent,BlueprintCallable, Category = "Highlightable Interface")
	void OnHighlightEnded();
};
