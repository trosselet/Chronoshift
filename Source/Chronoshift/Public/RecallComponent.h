#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RecallFrame.h"
#include "RecallComponent.generated.h"

class UPrimitiveComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRecallEvent);

UCLASS(Blueprintable, ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class CHRONOSHIFT_API URecallComponent : public UActorComponent
{
    GENERATED_BODY()

public:

    URecallComponent();

protected:

    virtual void BeginPlay() override;

public:

    virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
     
    // SETTINGS  
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recall|Settings", meta = (ClampMin = "0.1"))
    float HistoryDuration = 10.0f;
     
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recall|Settings", meta = (ClampMin = "0.01"))
    float SampleInterval = 0.05f;
     
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recall|Settings", meta = (ClampMin = "0.1"))
    float RecallSpeed = 1.0f;
     
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Recall|Settings")
    bool bDisableCollisionDuringRecall = true;
     
    // BLUEPRINT API  
    UFUNCTION(BlueprintCallable, Category = "Recall")
    bool StartRecall();
     
    UFUNCTION(BlueprintCallable, Category = "Recall")
    void StopRecall();

    UFUNCTION(BlueprintImplementableEvent, Category = "Recall")
    void OnRecallStarted();

    UFUNCTION(BlueprintImplementableEvent, Category = "Recall")
    void OnRecallStopped();
     
    UFUNCTION(BlueprintPure, Category = "Recall")
    bool IsRecalling() const;
     
    UFUNCTION(BlueprintPure, Category = "Recall")
    bool HasHistory() const;
     
    UFUNCTION(BlueprintPure, Category = "Recall")
    float GetHistoryDuration() const; 

    UFUNCTION(BlueprintCallable, Category = "Recall")
    void ClearHistory();

private:
     
    // RECORDING  
    void RecordFrame();

    void TrimHistory();
     
    // RECALL  
    void UpdateRecall(float DeltaTime);

    bool GetInterpolatedFrame(double Timestamp, FRecallFrame& OutFrame) const;

    void ApplyFrame(const FRecallFrame& Frame);

    void FinishRecall();

    void RestorePhysicsState();

    bool StartRecallInternal();
    void StopRecallInternal();
     
    // HISTORY  
    UPROPERTY()
    TArray<FRecallFrame> History;
     
    double RecordingClock = 0.0;
     
    float RecordingAccumulator = 0.0f;
     
    double RecallTimestamp = 0.0;
     
    // STATE  
    bool bIsRecalling = false;

    bool bHasSavedPhysicsState = false;
     
    // PHYSICS STATE  
    bool bWasSimulatingPhysics = false;

    TEnumAsByte<ECollisionEnabled::Type> SavedCollisionEnabled = ECollisionEnabled::QueryAndPhysics;

    FVector SavedLinearVelocity = FVector::ZeroVector;

    FVector SavedAngularVelocity = FVector::ZeroVector;
};