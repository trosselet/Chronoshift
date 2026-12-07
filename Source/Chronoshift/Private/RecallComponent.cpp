#include "RecallComponent.h"

#include "GameFramework/Actor.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h" 

URecallComponent::URecallComponent()
{
    PrimaryComponentTick.bCanEverTick = true;
     
    PrimaryComponentTick.TickGroup = TG_PostPhysics;
} 

void URecallComponent::BeginPlay()
{
    Super::BeginPlay();

    History.Empty();

    RecordingClock = 0.0;
    RecordingAccumulator = 0.0f;

    bIsRecalling = false;
     
    RecordFrame();
}

void URecallComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (bIsRecalling)
    {
        UpdateRecall(DeltaTime);
        return;
    }

    if (DeltaTime <= 0.0f)
    {
        return;
    }

    RecordingClock += DeltaTime;
    RecordingAccumulator += DeltaTime;

    if (RecordingAccumulator >= SampleInterval)
    { 
        RecordFrame();

        RecordingAccumulator = FMath::Fmod(
            RecordingAccumulator,
            SampleInterval
        );
    }
} 

void URecallComponent::RecordFrame()
{
    AActor* Owner = GetOwner();

    if (!IsValid(Owner))
    {
        return;
    }

    FRecallFrame NewFrame;

    NewFrame.Timestamp = RecordingClock;
    NewFrame.Transform = Owner->GetActorTransform();
     
    if (UPrimitiveComponent* Primitive =
        Cast<UPrimitiveComponent>(Owner->GetRootComponent()))
    {
        if (Primitive->IsSimulatingPhysics())
        {
            NewFrame.LinearVelocity =
                Primitive->GetPhysicsLinearVelocity();

            NewFrame.AngularVelocity =
                Primitive->GetPhysicsAngularVelocityInRadians();
        }
    }

    History.Add(NewFrame);

    TrimHistory();
}
 
void URecallComponent::TrimHistory()
{
    if (History.Num() <= 2)
    {
        return;
    }

    const double OldestAllowedTimestamp =
        History.Last().Timestamp - HistoryDuration;
     
    while (History.Num() > 2 &&
        History[1].Timestamp < OldestAllowedTimestamp)
    {
        History.RemoveAt(0, 1, EAllowShrinking::No);
    }
}
 
bool URecallComponent::StartRecall()
{
    const bool bStarted = StartRecallInternal();
    if (bStarted)
    {
        OnRecallStarted();
    }
    return bStarted;
} 

void URecallComponent::StopRecall()
{
    StopRecallInternal();
} 

void URecallComponent::UpdateRecall(float DeltaTime)
{
    if (History.Num() == 0)
    {
        FinishRecall();
        return;
    }

    if (DeltaTime <= 0.0f)
    {
        return;
    }

    const double RewindAmount = static_cast<double>(DeltaTime * RecallSpeed);

    RecallTimestamp -= RewindAmount;

    const double OldestTimestamp = History[0].Timestamp;
     
    if (RecallTimestamp <= OldestTimestamp)
    {
        RecallTimestamp = OldestTimestamp;

        FRecallFrame OldestFrame;

        if (GetInterpolatedFrame(RecallTimestamp, OldestFrame))
        {
            ApplyFrame(OldestFrame);
        }

        FinishRecall();
        return;
    }

    FRecallFrame CurrentFrame;

    if (GetInterpolatedFrame(RecallTimestamp, CurrentFrame))
    {
        ApplyFrame(CurrentFrame);
    }
}

bool URecallComponent::GetInterpolatedFrame(double Timestamp, FRecallFrame& OutFrame) const
{
    if (History.Num() == 0)
    {
        return false;
    }

    if (History.Num() == 1)
    {
        OutFrame = History[0];
        return true;
    }
     
    Timestamp = FMath::Clamp(
        Timestamp,
        History[0].Timestamp,
        History.Last().Timestamp
    );
     
    for (int32 Index = 0; Index < History.Num() - 1; ++Index)
    {
        const FRecallFrame& OlderFrame = History[Index];
        const FRecallFrame& NewerFrame = History[Index + 1];

        if (Timestamp < OlderFrame.Timestamp || Timestamp > NewerFrame.Timestamp)
        {
            continue;
        }

        const double TimeDifference =
            NewerFrame.Timestamp - OlderFrame.Timestamp;

        if (TimeDifference <= UE_DOUBLE_SMALL_NUMBER)
        {
            OutFrame = OlderFrame;
            return true;
        }

        const float Alpha = static_cast<float>((Timestamp - OlderFrame.Timestamp) / TimeDifference);

        OutFrame.Timestamp = Timestamp;
         
        OutFrame.Transform = FTransform::Identity;

        OutFrame.Transform.Blend(
            OlderFrame.Transform,
            NewerFrame.Transform,
            Alpha
        );
         
        OutFrame.LinearVelocity = FMath::Lerp(
            OlderFrame.LinearVelocity,
            NewerFrame.LinearVelocity,
            Alpha
        );

        OutFrame.AngularVelocity = FMath::Lerp(
            OlderFrame.AngularVelocity,
            NewerFrame.AngularVelocity,
            Alpha
        );

        return true;
    }
     
    OutFrame = History.Last();

    return true;
} 

void URecallComponent::ApplyFrame(const FRecallFrame& Frame)
{
    AActor* Owner = GetOwner();

    if (!IsValid(Owner))
    {
        return;
    }

    Owner->SetActorTransform(
        Frame.Transform,
        false,
        nullptr,
        ETeleportType::TeleportPhysics
    );
}
 
void URecallComponent::FinishRecall()
{
    if (!bIsRecalling)
    {
        return;
    }

    FRecallFrame FinalFrame;
     
    if (GetInterpolatedFrame(RecallTimestamp, FinalFrame))
    {
        ApplyFrame(FinalFrame);
    }
     
    for (int32 Index = History.Num() - 1; Index >= 0; --Index)
    {
        if (History[Index].Timestamp > RecallTimestamp)
        {
            History.RemoveAt(Index, 1, EAllowShrinking::No);
        }
    }
     
    if (GetInterpolatedFrame(RecallTimestamp, FinalFrame))
    {
        if (History.Num() == 0 ||
            History.Last().Timestamp < RecallTimestamp)
        {
            History.Add(FinalFrame);
        }
    }

    bIsRecalling = false;

    RestorePhysicsState();
     
    RecordingAccumulator = 0.0f;

    OnRecallStopped();
} 

void URecallComponent::RestorePhysicsState()
{
    if (!bHasSavedPhysicsState)
    {
        return;
    }

    AActor* Owner = GetOwner();

    if (!IsValid(Owner))
    {
        bHasSavedPhysicsState = false;
        return;
    }

    UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Owner->GetRootComponent());

    if (!IsValid(Primitive))
    {
        bHasSavedPhysicsState = false;
        return;
    }
     
    Primitive->SetSimulatePhysics(bWasSimulatingPhysics);
     
    Primitive->SetCollisionEnabled(SavedCollisionEnabled);
     
    if (bWasSimulatingPhysics)
    {
        Primitive->SetPhysicsLinearVelocity(SavedLinearVelocity);

        Primitive->SetPhysicsAngularVelocityInRadians(SavedAngularVelocity);
    }

    bHasSavedPhysicsState = false;
}

bool URecallComponent::StartRecallInternal()
{
    if (bIsRecalling)
    {
        return false;
    }

    if (!HasHistory())
    {
        return false;
    }

    AActor* Owner = GetOwner();

    if (!IsValid(Owner))
    {
        return false;
    }

    UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Owner->GetRootComponent());

    bWasSimulatingPhysics = false;
    SavedCollisionEnabled = ECollisionEnabled::QueryAndPhysics;

    SavedLinearVelocity = FVector::ZeroVector;
    SavedAngularVelocity = FVector::ZeroVector;

    if (IsValid(Primitive))
    {
        bWasSimulatingPhysics = Primitive->IsSimulatingPhysics();

        SavedCollisionEnabled = Primitive->GetCollisionEnabled();

        if (bWasSimulatingPhysics)
        {
            SavedLinearVelocity =
                Primitive->GetPhysicsLinearVelocity();

            SavedAngularVelocity =
                Primitive->GetPhysicsAngularVelocityInRadians();
        }
    }

    bHasSavedPhysicsState = true;

    RecallTimestamp = History.Last().Timestamp;

    bIsRecalling = true;

    if (IsValid(Primitive))
    {
        if (Primitive->IsSimulatingPhysics())
        {
            Primitive->SetSimulatePhysics(false);
        }

        if (bDisableCollisionDuringRecall)
        {
            Primitive->SetCollisionEnabled(
                ECollisionEnabled::NoCollision
            );
        }
    }

    return true;
}

void URecallComponent::StopRecallInternal()
{
    if (!bIsRecalling)
    {
        return;
    }

    FinishRecall();
}
 
bool URecallComponent::IsRecalling() const
{
    return bIsRecalling;
}

bool URecallComponent::HasHistory() const
{
    return History.Num() >= 2;
}

float URecallComponent::GetHistoryDuration() const
{
    if (History.Num() < 2)
    {
        return 0.0f;
    }

    return static_cast<float>(History.Last().Timestamp - History[0].Timestamp);
}