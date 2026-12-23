#include "AimationStudioLiveLinkLibrary.h"

#include "Features/IModularFeatures.h"
#include "HttpModule.h"
#include "ILiveLinkClient.h"
#include "ILiveLinkSource.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Roles/LiveLinkAnimationRole.h"
#include "Roles/LiveLinkAnimationTypes.h"
#include "StudioPose.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "AimationStudioLiveLink"

namespace Aimation
{
    static const FName Subject(TEXT("AImation"));
    static const FName FrameKey(TEXT("StudioFrame"));

    static ILiveLinkClient* FindClient()
    {
        IModularFeatures& Features = IModularFeatures::Get();
        const FName Feature = ILiveLinkClient::ModularFeatureName;
        return Features.IsModularFeatureAvailable(Feature)
            ? &Features.GetModularFeature<ILiveLinkClient>(Feature) : nullptr;
    }

    class FStudioPoseSource final : public ILiveLinkSource, public TSharedFromThis<FStudioPoseSource>
    {
    public:
        explicit FStudioPoseSource(int32 Port)
            : Endpoint(FString::Printf(TEXT("127.0.0.1:%d"), Port))
        {
        }

        void ReceiveClient(ILiveLinkClient* InClient, FGuid InGuid) override
        {
            Client = InClient;
            Key = FLiveLinkSubjectKey(InGuid, Subject);
        }

        void InitializeSettings(ULiveLinkSourceSettings* Settings) override
        {
            // The playhead can pause, loop or jump backwards independently of engine time.
            Settings->Mode = ELiveLinkSourceMode::Latest;
        }

        void Update() override
        {
            // Update and HTTP completions run on the game thread. A bounded pipeline
            // avoids blocking the editor and tolerates a round trip longer than one tick.
            const double Now = FPlatformTime::Seconds();
            if (!Client || Now < NextPoll || Pending.Num() >= 3)
            {
                return;
            }

            NextPoll = Now + 1.0 / 60.0;
            FHttpRequestRef Request = FHttpModule::Get().CreateRequest();
            Request->SetURL(TEXT("http://") + Endpoint + TEXT("/pose/frame"));
            Request->SetVerb(TEXT("GET"));
            Request->SetTimeout(2.f);
            Request->OnProcessRequestComplete().BindSP(AsShared(), &FStudioPoseSource::ReceivePose, ++Issued);
            Pending.Add(Request);
            if (!Request->ProcessRequest())
            {
                Pending.Remove(Request);
                Retry(LOCTEXT("StartError", "Unable to start local request"));
            }
        }

        bool RequestSourceShutdown() override
        {
            Client = nullptr;
            for (const FHttpRequestPtr& Request : Pending)
            {
                Request->OnProcessRequestComplete().Unbind();
                Request->CancelRequest();
            }
            Pending.Reset();
            return true;
        }

        bool IsSourceStillValid() const override { return Client && bPublished; }
        FText GetSourceMachineName() const override { return FText::FromString(Endpoint); }
        FText GetSourceStatus() const override { return Status; }
        FText GetSourceType() const override { return LOCTEXT("Studio", "AImation Studio"); }

    private:
        void Retry(const FText& Reason)
        {
            Status = Reason;
            NextPoll = FPlatformTime::Seconds() + 1.;
            if (bPublished)
            {
                Client->RemoveSubject_AnyThread(Key);
                bPublished = false;
            }
        }

        void ReceivePose(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bSuccess, uint64 Serial)
        {
            Pending.Remove(Request);
            // Compare request order, never the Studio frame number (scrubbing is reversible).
            if (!Client || Serial <= Completed)
            {
                return;
            }
            Completed = Serial;
            if (!bSuccess || !Response.IsValid())
            {
                Retry(LOCTEXT("Offline", "Check Studio and MCP port"));
                return;
            }
            if (Response->GetResponseCode() != 200)
            {
                Retry(LOCTEXT("Waiting", "Open a take in Studio"));
                return;
            }

            int32 Frame = INDEX_NONE;
            FLiveLinkFrameDataStruct Data(FLiveLinkAnimationFrameData::StaticStruct());
            auto* Sample = Data.Cast<FLiveLinkAnimationFrameData>();
            if (Response->GetContent().Num() > 1024 * 1024
                || !Skeleton.Decode(Response->GetContentAsString(), Frame, Sample->Transforms))
            {
                Retry(LOCTEXT("Invalid", "Check take and Studio mannequin"));
                return;
            }

            if (!bPublished)
            {
                FLiveLinkStaticDataStruct Static(FLiveLinkSkeletonStaticData::StaticStruct());
                auto* Rig = Static.Cast<FLiveLinkSkeletonStaticData>();
                Rig->SetBoneNames(Skeleton.GetNames());
                Rig->SetBoneParents(Skeleton.GetParents());
                Client->PushSubjectStaticData_AnyThread(Key, ULiveLinkAnimationRole::StaticClass(), MoveTemp(Static));
                bPublished = true;
                Status = LOCTEXT("Active", "Active");
            }

            Sample->MetaData.StringMetaData.Add(FrameKey, FString::FromInt(Frame));
            Client->PushSubjectFrameData_AnyThread(Key, MoveTemp(Data));
        }

        const FString Endpoint;
        const FStudioSkeleton Skeleton;
        ILiveLinkClient* Client = nullptr;
        FLiveLinkSubjectKey Key;
        FText Status = LOCTEXT("Connecting", "Connecting");
        TArray<FHttpRequestPtr> Pending;
        uint64 Issued = 0;
        uint64 Completed = 0;
        double NextPoll = 0;
        bool bPublished = false;
    };

    static TSharedPtr<ILiveLinkSource> MakeSource(int32 Port)
    {
        if (Port < 1024 || Port > 65535)
        {
            return nullptr;
        }
        return MakeShared<FStudioPoseSource>(Port);
    }
}

FGuid UAimationStudioLiveLinkLibrary::Connect(int32 Port)
{
    ILiveLinkClient* Client = Aimation::FindClient();
    auto Source = Aimation::MakeSource(Port);
    return Client && Source ? Client->AddSource(Source) : FGuid();
}

FAimationStudioPose UAimationStudioLiveLinkLibrary::GetPose()
{
    FAimationStudioPose Result;
    ILiveLinkClient* Client = Aimation::FindClient();
    FLiveLinkSubjectFrameData Data;
    if (Client && Client->EvaluateFrame_AnyThread(Aimation::Subject, ULiveLinkAnimationRole::StaticClass(), Data))
    {
        const auto* Rig = Data.StaticData.Cast<FLiveLinkSkeletonStaticData>();
        const auto* Sample = Data.FrameData.Cast<FLiveLinkAnimationFrameData>();
        const FString* Frame = Sample ? Sample->MetaData.StringMetaData.Find(Aimation::FrameKey) : nullptr;
        if (Rig && Frame && LexTryParseString(Result.Frame, **Frame))
        {
            Result.Names = Rig->GetBoneNames();
            Result.Transforms = Sample->Transforms;
        }
    }
    return Result;
}

void UAimationStudioLiveLinkLibrary::Disconnect(FGuid SourceGuid)
{
    if (ILiveLinkClient* Client = Aimation::FindClient())
    {
        Client->RemoveSource(SourceGuid);
    }
}

FText UAimationStudioPoseSourceFactory::GetSourceDisplayName() const
{
    return LOCTEXT("Studio", "AImation Studio");
}

FText UAimationStudioPoseSourceFactory::GetSourceTooltip() const
{
    return LOCTEXT("ConnectTooltip", "Read the current mannequin pose from AImation Studio on this computer.");
}

TSharedPtr<SWidget> UAimationStudioPoseSourceFactory::BuildCreationPanel(FOnLiveLinkSourceCreated OnCreated) const
{
    const auto Port = MakeShared<int32>(47615);
    return SNew(SVerticalBox)
        + SVerticalBox::Slot().AutoHeight().Padding(8.f)
        [
            SNew(STextBlock).Text(LOCTEXT("Port", "Studio MCP port (127.0.0.1)"))
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(8.f, 0.f)
        [
            SNew(SNumericEntryBox<int32>)
            .MinValue(1024).MaxValue(65535)
            .Value_Lambda([Port]() { return TOptional<int32>(*Port); })
            .OnValueChanged_Lambda([Port](int32 Value) { *Port = Value; })
        ]
        + SVerticalBox::Slot().AutoHeight().Padding(8.f)
        [
            SNew(SButton).Text(LOCTEXT("Connect", "Connect"))
            .OnClicked_Lambda([OnCreated, Port]()
            {
                if (auto Source = Aimation::MakeSource(*Port))
                {
                    OnCreated.ExecuteIfBound(Source, FString::FromInt(*Port));
                }
                return FReply::Handled();
            })
        ];
}

TSharedPtr<ILiveLinkSource> UAimationStudioPoseSourceFactory::CreateSource(const FString& ConnectionString) const
{
    int32 Port;
    if (!LexTryParseString(Port, *ConnectionString) || FString::FromInt(Port) != ConnectionString)
    {
        return nullptr;
    }
    return Aimation::MakeSource(Port);
}

#undef LOCTEXT_NAMESPACE
