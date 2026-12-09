#include "StasisComponent.h"

#include "Components/PrimitiveComponent.h"
#include "GameFramework/Actor.h"
#include "Engine/World.h"
#include "TimerManager.h"

UStasisComponent::UStasisComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

UPrimitiveComponent* UStasisComponent::GetPrimitive() const
{
    const AActor* Owner = GetOwner();
    return IsValid(Owner) ? Cast<UPrimitiveComponent>(Owner->GetRootComponent()) : nullptr;
}

bool UStasisComponent::StartStasis()
{
    if (bInStasis)
    {
        return false;
    }

    UPrimitiveComponent* Primitive = GetPrimitive();

    if (!IsValid(Primitive))
    {
        return false;
    }
     
    bWasSimulatingPhysics = Primitive->IsSimulatingPhysics();
    Primitive->SetSimulatePhysics(false);

    StoredForce = 0.0f;
    LaunchDirection = FVector::ZeroVector;
    bInStasis = true;

    GetWorld()->GetTimerManager().SetTimer(
        StasisTimer, this, &UStasisComponent::StopStasis, StasisDuration, false);

    OnStasisStarted.Broadcast();
    return true;
}

void UStasisComponent::AddStasisHit(FVector HitDirection, float Force)
{
    if (!bInStasis || Force <= 0.0f)
    {
        return;
    }

    const FVector Direction = HitDirection.GetSafeNormal();

    if (Direction.IsNearlyZero())
    {
        return;
    }
     
    LaunchDirection = Direction;
     
    StoredForce = FMath::Min(StoredForce + Force, MaxStoredForce);

    OnStasisHit.Broadcast(StoredForce);
}

void UStasisComponent::StopStasis()
{
    if (!bInStasis)
    {
        return;
    }

    bInStasis = false;

    GetWorld()->GetTimerManager().ClearTimer(StasisTimer);

    if (UPrimitiveComponent* Primitive = GetPrimitive())
    {
        Primitive->SetSimulatePhysics(bWasSimulatingPhysics);

        if (bWasSimulatingPhysics && StoredForce > 0.0f)
        { 
            Primitive->AddImpulse(LaunchDirection * StoredForce, NAME_None, true);
        }
    }

    OnStasisReleased.Broadcast();
}

float UStasisComponent::GetRemainingTime() const
{
    if (!bInStasis)
    {
        return 0.0f;
    }

    return GetWorld()->GetTimerManager().GetTimerRemaining(StasisTimer);
}

void UStasisComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(StasisTimer);
    }

    Super::EndPlay(EndPlayReason);
}