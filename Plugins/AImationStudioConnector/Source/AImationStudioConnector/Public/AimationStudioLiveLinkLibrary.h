#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "LiveLinkSourceFactory.h"
#include "AimationStudioLiveLinkLibrary.generated.h"

/** A snapshot evaluated through the Live Link client. Transforms are parent-local in cm. */
USTRUCT(BlueprintType)
struct AIMATIONSTUDIOCONNECTOR_API FAimationStudioPose
{
    GENERATED_BODY()

    UPROPERTY(BlueprintReadOnly, Category = "AImation")
    int32 Frame = INDEX_NONE;

    UPROPERTY(BlueprintReadOnly, Category = "AImation")
    TArray<FName> Names;

    UPROPERTY(BlueprintReadOnly, Category = "AImation")
    TArray<FTransform> Transforms;
};

UCLASS()
class AIMATIONSTUDIOCONNECTOR_API UAimationStudioLiveLinkLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()

public:
    /** Add a local Studio source. The returned GUID identifies the source, not a successful connection. */
    UFUNCTION(BlueprintCallable, Category = "AImation|Live Link")
    static FGuid Connect(int32 Port = 47615);

    /** Evaluate the active AImation subject. Frame is -1 while no sample is available. */
    UFUNCTION(BlueprintCallable, Category = "AImation|Live Link")
    static FAimationStudioPose GetPose();

    UFUNCTION(BlueprintCallable, Category = "AImation|Live Link")
    static void Disconnect(FGuid SourceGuid);
};

UCLASS()
class AIMATIONSTUDIOCONNECTOR_API UAimationStudioPoseSourceFactory : public ULiveLinkSourceFactory
{
    GENERATED_BODY()

public:
    FText GetSourceDisplayName() const override;
    FText GetSourceTooltip() const override;
    EMenuType GetMenuType() const override { return EMenuType::SubPanel; }
    TSharedPtr<SWidget> BuildCreationPanel(FOnLiveLinkSourceCreated OnCreated) const override;
    TSharedPtr<ILiveLinkSource> CreateSource(const FString& ConnectionString) const override;
};
