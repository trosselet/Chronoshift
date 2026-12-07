#pragma once

#include "CoreMinimal.h"
#include "RecallFrame.generated.h"

USTRUCT(BlueprintType)
struct FRecallFrame
{
    GENERATED_BODY()

public:
     
    UPROPERTY(BlueprintReadOnly, Category = "Recall")
    double Timestamp = 0.0;
     
    UPROPERTY(BlueprintReadOnly, Category = "Recall")
    FTransform Transform = FTransform::Identity;
     
    UPROPERTY(BlueprintReadOnly, Category = "Recall")
    FVector LinearVelocity = FVector::ZeroVector;
     
    UPROPERTY(BlueprintReadOnly, Category = "Recall")
    FVector AngularVelocity = FVector::ZeroVector;
};