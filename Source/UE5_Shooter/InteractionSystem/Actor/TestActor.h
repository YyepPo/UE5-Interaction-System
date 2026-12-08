// 

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UE5_Shooter/InteractionSystem/Interfaces/HighlightableInterface.h"
#include "TestActor.generated.h"

class UBoxComponent;

UCLASS()
class UE5_SHOOTER_API ATestActor : public AActor, public IHighlightableInterface
{
	GENERATED_BODY()

public:
	
	// Sets default values for this actor's properties
	ATestActor();

	/* IHighlightableInterface functions **/

	/* Returns whether this object is highlightable **/
	virtual bool IsHighlightable_Implementation() const override;

	/* Called when this actor is on focus.
	 *
	 * For example: make the outline glow, display an ui etc.
	 * **/
	virtual void OnHighlightStarted_Implementation() override;

	/* Called when this actor gets out of focus
	 *
	 * For example: clear the outline glow effect, remove ui etc.
	 * **/
	virtual void OnHighlightEnded_Implementation() override;
	
	/* END IHighlightableInterface functions**/
	
protected:
	
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:

	///
	/// Components
	///

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Component", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> RootSceneComponent;
	
	/* Mesh component responsible for physical collision and for item visualization **/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Component", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	/* Box collider component is responsible for interaction detection **/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Component", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> BoxCollider;

	//-----------------------------------------------------------------------------------------------------------------


	/* Whether this item should be highlited or not **/
	UPROPERTY(EditAnywhere,BlueprintReadWrite,Category = "Interaction", meta = (AllowPrivateAccess = "true"))
	bool bIsHighlightable = true;
};
