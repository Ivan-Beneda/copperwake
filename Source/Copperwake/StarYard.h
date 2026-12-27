#pragma once

#include "Foundry.h"

namespace Wake
{
// Vela has a kinematic chain. The flukes inherit both the flex of the
// peduncle and the pitch of the body. The pectoral fins can bank separately.
struct SkyWhale
{
    USceneComponent *body=nullptr, *spine=nullptr, *flukes=nullptr;
    USceneComponent *flipper[2]{}, *crown=nullptr, *spout=nullptr;
    void cast(Foundry& shop, USceneComponent* parent, bool young);
    void swim(FVector origin, double bearing, double clock, double bend, bool quiet);
};

// The yard is built on demand. A change of flight refits a bounded set
// of deck and scenery components. Returning to a flight keeps no old deck.
class StarYard
{
public:
    void show(Foundry& shop, const Journey& run, double dt, bool steady);
    FVector vela() const { return adultPosition; }
    USceneComponent* root = nullptr;
private:
    int current = -1;
    SkyWhale adult, calf;
    USceneComponent* anchors[PadCount]{};
    UProceduralMeshComponent *hulls[PadCount]{}, *wheels[PadCount]{};
    USceneComponent *pearls[LightCount]{}, *guidance=nullptr, *pulse=nullptr;
    UProceduralMeshComponent *landscape=nullptr, *curtains=nullptr, *stars=nullptr;
    UProceduralMeshComponent *sails[8]{};
    FVector origin = FVector::ZeroVector, adultPosition = FVector::ZeroVector;
    double clock = 0, path = 0, yaw = 0;
    void setup(Foundry& shop);
    void fit(Foundry& shop, const Journey& run);
    void deck(Foundry& shop, const Journey& run, int id);
    void coast(Foundry& shop, const Journey& run);
    void swim(const Journey& run, double dt, bool steady);
};
}
