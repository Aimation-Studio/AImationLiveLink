#include "StudioPose.h"

#include "EngineDefines.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"

namespace Aimation
{
    FStudioSkeleton::FStudioSkeleton()
    {
        auto Add = [this](const FString& Bone, int32 Parent)
        {
            const FName Name(*Bone);
            const int32 Index = Names.Add(Name);
            Parents.Add(Parent);
            Indices.Add(Name, Index);
            return Index;
        };

        const int32 Hips = Add(TEXT("Hips"), INDEX_NONE);
        const int32 Spine = Add(TEXT("Spine"), Hips);
        const int32 Chest = Add(TEXT("Spine2"), Add(TEXT("Spine1"), Spine));
        const int32 Head = Add(TEXT("Head"), Add(TEXT("Neck"), Chest));
        Add(TEXT("HeadTop_End"), Head);

        const FString Sides[] = { TEXT("Left"), TEXT("Right") };
        for (const FString& Side : Sides)
        {
            const int32 Shoulder = Add(Side + TEXT("Shoulder"), Chest);
            const int32 Arm = Add(Side + TEXT("Arm"), Shoulder);
            const int32 Hand = Add(Side + TEXT("Hand"), Add(Side + TEXT("ForeArm"), Arm));
            for (const TCHAR* Finger : { TEXT("Thumb"), TEXT("Index"), TEXT("Middle"), TEXT("Ring"), TEXT("Pinky") })
            {
                int32 Parent = Hand;
                for (int32 Joint = 1; Joint <= 4; ++Joint)
                {
                    Parent = Add(Side + TEXT("Hand") + Finger + FString::FromInt(Joint), Parent);
                }
            }
        }
        for (const FString& Side : Sides)
        {
            int32 Parent = Hips;
            for (const TCHAR* Bone : { TEXT("UpLeg"), TEXT("Leg"), TEXT("Foot"), TEXT("ToeBase"), TEXT("Toe_End") })
            {
                Parent = Add(Side + Bone, Parent);
            }
        }
    }

    template <int32 Size>
    static bool ReadVector(const FJsonObject& Bone, const TCHAR* Key, double (&Out)[Size])
    {
        const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
        if (!Bone.TryGetArrayField(Key, Values) || Values->Num() != Size)
        {
            return false;
        }
        for (int32 I = 0; I < Size; ++I)
        {
            const auto& Value = (*Values)[I];
            if (Value->Type != EJson::Number || !Value->TryGetNumber(Out[I]) || !FMath::IsFinite(Out[I]))
            {
                return false;
            }
        }
        return true;
    }

    bool FStudioSkeleton::Decode(const FString& Response, int32& OutFrame, TArray<FTransform>& OutLocal) const
    {
        TSharedPtr<FJsonObject> Root;
        const TArray<TSharedPtr<FJsonValue>>* Bones = nullptr;
        bool bOk = false;
        int32 Frame = INDEX_NONE;
        if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Response), Root)
            || !Root.IsValid() || !Root->TryGetBoolField(TEXT("ok"), bOk) || !bOk
            || !Root->TryGetNumberField(TEXT("frame"), Frame) || Frame < 0
            || !Root->TryGetArrayField(TEXT("bones"), Bones) || Bones->Num() != Names.Num())
        {
            return false;
        }

        // Match by name. Studio may include an FBX namespace or send bones in a different order.
        TArray<FTransform> Local;
        Local.SetNum(Names.Num());
        TBitArray<> Seen(false, Names.Num());
        for (const auto& Value : *Bones)
        {
            const TSharedPtr<FJsonObject>* Bone = nullptr;
            FString Name;
            double Q[4], P[3];
            if (!Value->TryGetObject(Bone) || !Bone->IsValid() || !(*Bone)->TryGetStringField(TEXT("name"), Name)
                || !ReadVector(**Bone, TEXT("local_rotation_wxyz"), Q)
                || !ReadVector(**Bone, TEXT("world_position_m"), P))
            {
                return false;
            }
            int32 Separator;
            if (Name.FindLastChar(TEXT(':'), Separator))
            {
                Name.RightChopInline(Separator + 1);
            }
            const int32* Index = Name.Len() < NAME_SIZE ? Indices.Find(FName(*Name, FNAME_Find)) : nullptr;
            if (!Index || Seen[*Index])
            {
                return false;
            }
            Seen[*Index] = true;

            // Studio supplies local WXYZ rotations but world positions in Y-up meters.
            FQuat Rotation(-Q[1], Q[2], -Q[3], Q[0]);
            const FVector Position(P[0] * 100., P[2] * 100., P[1] * 100.);
            if (!FMath::IsNearlyEqual(Rotation.SizeSquared(), 1., 0.01) || Position.GetAbsMax() > WORLD_MAX)
            {
                return false;
            }
            Rotation.Normalize();
            Local[*Index] = FTransform(Rotation, Position);
        }

        // The FBX axis conversion applies only at the root. Resolve local offsets from
        // the current parent in component space so seeking never depends on a previous frame.
        TArray<FTransform> World;
        World.Reserve(Local.Num());
        for (int32 I = 0; I < Local.Num(); ++I)
        {
            FTransform& Bone = Local[I];
            const int32 Parent = Parents[I];
            if (Parent == INDEX_NONE)
            {
                Bone.SetRotation(FQuat(FVector::XAxisVector, -UE_DOUBLE_HALF_PI) * Bone.GetRotation());
                World.Add(Bone);
            }
            else
            {
                const FTransform& Base = World[Parent];
                const FVector Position = Bone.GetTranslation();
                Bone.SetTranslation(Base.InverseTransformPosition(Position));
                World.Emplace(Base.GetRotation() * Bone.GetRotation(), Position);
            }
        }
        OutFrame = Frame;
        OutLocal = MoveTemp(Local);
        return true;
    }
}
