#pragma once

#include "CoreMinimal.h"

namespace Aimation
{
    /** Parent-first hierarchy of the Studio mannequin as imported by Unreal. */
    class FStudioSkeleton
    {
    public:
        FStudioSkeleton();

        const TArray<FName>& GetNames() const { return Names; }
        const TArray<int32>& GetParents() const { return Parents; }

        /** Decode a complete /pose/frame response. Never publish a partial pose. */
        bool Decode(const FString& Response, int32& OutFrame, TArray<FTransform>& OutLocal) const;

    private:
        TArray<FName> Names;
        TArray<int32> Parents;
        TMap<FName, int32> Indices;
    };
}
