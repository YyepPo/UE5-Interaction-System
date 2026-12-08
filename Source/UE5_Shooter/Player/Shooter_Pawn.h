// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameplayTagAssetInterface.h"
#include "UE5_Shooter/InteractionSystem/Interfaces/GameplayTagReceiverInterface.h"
#include "Shooter_Pawn.generated.h"

UCLASS()
class UE5_SHOOTER_API AShooter_Pawn : public APawn, public IGameplayTagAssetInterface,	public IGameplayTagReceiverInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this pawn's properties
	AShooter_Pawn();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tags",Replicated)
	FGameplayTagContainer OwnedTags;

	UFUNCTION(Server, Reliable,BlueprintCallable)
	void Server_AddGameplayTag(FGameplayTag GameplayTag);

	// IGameplayTagAssetInterface
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const override
	{
		TagContainer.AppendTags(OwnedTags);
	}
	// IGameplayTagAssetInterface end

	virtual void AddGameplayTag_Implementation(FGameplayTag Tag) override;

	
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const override;	
	
public:	
	// Called every frame
	virtual void Tick(float DeltaTime) override;
};
