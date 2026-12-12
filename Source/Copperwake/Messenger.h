#pragma once

#include "Foundry.h"
#include <string>

namespace Wake
{
class Messenger
{
public:
    bool load(Foundry& shop);
    void pose(const Journey& s, double seconds, bool showcase, double exhibitYaw);
    FVector wingTip(int side) const;
    USceneComponent* base = nullptr;

private:
    struct Joint
    {
        std::string label;
        FVector rest = FVector::ZeroVector;
        USceneComponent* mount = nullptr;
    };
    TArray<Joint> joints;
    USceneComponent* tips[2] {};
    FVector ends[2] {};
};
}
