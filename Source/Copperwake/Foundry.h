#pragma once

#include "CoreMinimal.h"
#include "ProceduralMeshComponent.h"
#include "Journey.h"

class UMaterialInterface;
class UMaterialInstanceDynamic;

namespace Wake
{
inline FVector metres(Point p) { return {p.x, p.y, p.z}; }
inline FVector cm(Point p) { return metres(p)*100; }
inline FVector radial(double a) { return {std::cos(a),std::sin(a),0}; }
inline FColor rgb(uint32 c, uint8 a=255)
{
    return FColor(uint8(c >> 16), uint8(c >> 8), uint8(c), a);
}

struct Paint
{
    FColor color;
    double light, metal, rough, bounce;
    Paint(uint32 tint, double shine=0, double metallic=.04, double finish=.71,
          double alpha=1, double warm=0)
        : color(rgb(tint, uint8(255*limit(alpha)))), light(shine),
          metal(metallic), rough(finish), bounce(warm) {}
};

enum class Ink : uint8 { Enamel, Pigment, Mist, Firefly, Sky, Count };

// One triangle buffer can carry hundreds of different surface finishes. UV0
// is emissive gain + metal fraction. UV1 is roughness + a warm bounce light.
struct Model
{
    FProcMeshSection section;
    uint32 vertex(FVector p, FVector normal, const Paint& coat);
    void index(uint32 a, uint32 b, uint32 c, FVector outward);
    void face(Paint coat, FVector a, FVector b, FVector c, FVector outward);
    void quad(Paint coat, FVector a, FVector b, FVector c, FVector d, FVector outward);
    void box(Paint coat, FVector p, FVector size, FRotator angles=FRotator::ZeroRotator);
    void beam(Paint coat, FVector a, FVector b, double width, double depth=0);
    void tube(Paint coat, FVector a, FVector b, double r0, double r1, int sides=10, bool ends=true);
    void drum(Paint coat, FVector centre, double radius, double height, int sides=24);
    void band(Paint coat, FVector centre, FVector axis, double radius, double width,
              double depth, int sides=36, double start=0, double span=Circle);
    void ball(Paint coat, FVector centre, FVector radii, int sides=9, int levels=5);
    void spire(Paint coat, FVector point, double size);
    void tile(Paint coat, FVector p, double start, double end,
              double inner, double outer, double thickness, int slices=6);
    void glow(FVector point, FVector axis, double radius, uint32 tint, double gain, double alpha);
};

class Foundry
{
public:
    bool open(UWorld* world);
    void close();
    USceneComponent* pivot(USceneComponent* parent=nullptr, FVector translation=FVector::ZeroVector);
    UProceduralMeshComponent* cast(Model& m, Ink ink=Ink::Enamel, USceneComponent* parent=nullptr,
                                   bool shadow=true, UMaterialInterface* overridePaint=nullptr);
    void refit(UProceduralMeshComponent*& part, Model& model, Ink ink,
               USceneComponent* parent, bool shadow=false);
    UMaterialInstanceDynamic* dynamic(Ink ink);
    AActor* actor = nullptr;
    USceneComponent* base = nullptr;
    int32 triangles = 0;
    int32 batches = 0;
private:
    UMaterialInterface* materials[uint8(Ink::Count)] {};
};
}
