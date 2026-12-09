#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "StasisComponent.generated.h"

class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStasisEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnStasisHit, float, StoredForce);

UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CHRONOSHIFT_API UStasisComponent : public UActorComponent
{
    GENERATED_BODY()

public:

    UStasisComponent();
     
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stasis|Settings", meta = (ClampMin = "0.1"))
    float StasisDuration = 5.0f;
     
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stasis|Settings", meta = (ClampMin = "0.0"))
    float MaxStoredForce = 5000.0f;
     
    UFUNCTION(BlueprintCallable, Category = "Stasis")
    bool StartStasis();

    UFUNCTION(BlueprintCallable, Category = "Stasis")
    void StopStasis();
     
    UFUNCTION(BlueprintCallable, Category = "Stasis")
    void AddStasisHit(FVector HitDirection, float Force);

    UFUNCTION(BlueprintPure, Category = "Stasis")
    bool IsInStasis() const { return bInStasis; }

    UFUNCTION(BlueprintPure, Category = "Stasis")
    float GetStoredForce() const { return StoredForce; }

    UFUNCTION(BlueprintPure, Category = "Stasis")
    FVector GetLaunchDirection() const { return LaunchDirection; }

    UFUNCTION(BlueprintPure, Category = "Stasis")
    float GetRemainingTime() const;
     
    UPROPERTY(BlueprintAssignable, Category = "Stasis")
    FOnStasisEvent OnStasisStarted;

    UPROPERTY(BlueprintAssignable, Category = "Stasis")
    FOnStasisHit OnStasisHit;

    UPROPERTY(BlueprintAssignable, Category = "Stasis")
    FOnStasisEvent OnStasisReleased;

protected:

    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

    UPrimitiveComponent* GetPrimitive() const;

    FTimerHandle StasisTimer;

    bool bInStasis = false;

    bool bWasSimulatingPhysics = false;

    float StoredForce = 0.0f;

    FVector LaunchDirection = FVector::ZeroVector;
};