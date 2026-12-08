// Fill out your copyright notice in the Description page of Project Settings.


#include "UE5_Shooter/Player/Shooter_Pawn.h"

#include "Net/UnrealNetwork.h"

// Sets default values
AShooter_Pawn::AShooter_Pawn()
{
 	// Set this pawn to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	bReplicates = true;
}

void AShooter_Pawn::Server_AddGameplayTag_Implementation(FGameplayTag GameplayTag)
{
	OwnedTags.AddTag(GameplayTag);
}

void AShooter_Pawn::AddGameplayTag_Implementation(FGameplayTag Tag)
{
	Server_AddGameplayTag(Tag);
}

// Called when the game starts or when spawned
void AShooter_Pawn::BeginPlay()
{
	Super::BeginPlay();
	
}

void AShooter_Pawn::GetLifetimeReplicatedProps(TArray<class FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AShooter_Pawn, OwnedTags);
}

// Called every frame
void AShooter_Pawn::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}
