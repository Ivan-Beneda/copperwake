#include "Foundry.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace Wake
{
namespace
{
FVector perpendicular(FVector unit)
{
    if (std::abs(unit.Z) > .999) return FVector::ForwardVector;
    return FVector::CrossProduct(unit, FVector::UpVector).GetSafeNormal();
}
}

uint32 Model::vertex(FVector p, FVector normal, const Paint& coat)
{
    const int32 id = section.ProcVertexBuffer.AddDefaulted();
    FProcMeshVertex& item = section.ProcVertexBuffer[id];
    item.Position = p*100;
    item.Normal = normal;
    item.Tangent = FProcMeshTangent(perpendicular(normal),false);
    item.Color = coat.color;
    item.UV0 = {coat.light, coat.metal};
    item.UV1 = {coat.rough, coat.bounce};
    section.SectionLocalBox += item.Position;
    return uint32(id);
}

void Model::index(uint32 a, uint32 b, uint32 c, FVector outward)
{
    const auto& v = section.ProcVertexBuffer;
    const FVector cross = FVector::CrossProduct(v[b].Position-v[a].Position,v[c].Position-v[a].Position);
    if (cross.IsNearlyZero()) return;
    if (FVector::DotProduct(cross,outward)>0) Swap(b,c);
    section.ProcIndexBuffer.Append({a,b,c});
}

void Model::face(Paint coat, FVector a, FVector b, FVector c, FVector outward)
{
    FVector n = FVector::CrossProduct(b-a,c-a).GetSafeNormal();
    if (FVector::DotProduct(n,outward)<0) n = -n;
    if (n.IsNearlyZero()) return;
    const uint32 root = vertex(a,n,coat);
    vertex(b,n,coat);
    vertex(c,n,coat);
    index(root,root+1,root+2,n);
}

void Model::quad(Paint coat, FVector a, FVector b, FVector c, FVector d, FVector outward)
{
    FVector n = FVector::CrossProduct(b-a,c-a).GetSafeNormal();
    if (FVector::DotProduct(n,outward)<0) n = -n;
    if (n.IsNearlyZero()) return;
    const uint32 root = vertex(a,n,coat);
    vertex(b,n,coat);
    vertex(c,n,coat);
    vertex(d,n,coat);
    index(root,root+1,root+2,n);
    index(root,root+2,root+3,n);
}

void Model::box(Paint coat, FVector p, FVector size, FRotator angles)
{
    const FQuat q = angles.Quaternion();
    const FVector axes[] {q.GetAxisX()*(size.X*.5),q.GetAxisY()*(size.Y*.5),q.GetAxisZ()*(size.Z*.5)};
    for (int i=0; i<3; ++i)
    {
        const FVector u = axes[(i+1)%3], v = axes[(i+2)%3];
        for (const int s : {-1,1})
        {
            const FVector n = axes[i]*s;
            const FVector f = p+n;
            quad(coat,f-u-v,f+u-v,f+u+v,f-u+v,n);
        }
    }
}

void Model::beam(Paint coat, FVector a, FVector b, double width, double depth)
{
    box(coat,(a+b)*.5,{(b-a).Size(),width,depth>0 ? depth : width},(b-a).Rotation());
}

void Model::tube(Paint coat, FVector a, FVector b, double r0, double r1, int sides, bool ends)
{
    const FVector axis=(b-a).GetSafeNormal();
    const FVector u=perpendicular(axis);
    const FVector v=FVector::CrossProduct(axis,u);
    FVector last=u;
    for (int i=1;i<=sides;++i)
    {
        const double t=Circle*i/sides;
        const FVector next=u*std::cos(t)+v*std::sin(t);
        const FVector aa=a+last*r0, ab=a+next*r0, ba=b+last*r1, bb=b+next*r1;
        if (r1 < .00001) face(coat,aa,ab,b,next+last);
        else if (r0 < .00001) face(coat,a,bb,ba,next+last);
        else quad(coat,aa,ab,bb,ba,next+last);
        if (ends)
        {
            if (r0>.00001) face(coat,a,aa,ab,-axis);
            if (r1>.00001) face(coat,b,ba,bb,axis);
        }
        last=next;
    }
}

void Model::drum(Paint coat, FVector centre, double radius, double height, int sides)
{
    const FVector v(0,0,height*.5);
    tube(coat,centre-v,centre+v,radius,radius,sides);
}

void Model::band(Paint coat, FVector centre, FVector axis, double radius,
                 double width, double depth, int sides, double start, double span)
{
    axis.Normalize();
    const FVector u = perpendicular(axis);
    const FVector v = FVector::CrossProduct(axis,u);
    const FVector dz = axis*(depth*.5);
    FVector last=u*std::cos(start)+v*std::sin(start);
    for (int i=1; i<=sides; ++i)
    {
        const double theta = start+span*i/sides;
        const FVector next=u*std::cos(theta)+v*std::sin(theta);
        const FVector ia=centre+last*(radius-width*.5), ib=centre+next*(radius-width*.5);
        const FVector oa=centre+last*(radius+width*.5), ob=centre+next*(radius+width*.5);
        quad(coat,ia+dz,oa+dz,ob+dz,ib+dz,axis);
        quad(coat,ia-dz,oa-dz,ob-dz,ib-dz,-axis);
        if (depth > .001)
        {
            quad(coat,oa-dz,ob-dz,ob+dz,oa+dz,next+last);
            quad(coat,ia-dz,ib-dz,ib+dz,ia+dz,-next-last);
            if (span < Circle-.001)
            {
                if (i==1) quad(coat,ia-dz,oa-dz,oa+dz,ia+dz,last-next);
                if (i==sides) quad(coat,ib-dz,ob-dz,ob+dz,ib+dz,next-last);
            }
        }
        last=next;
    }
}

void Model::ball(Paint coat, FVector centre, FVector radii, int sides, int levels)
{
    auto point = [=](int i, int j)
    {
        const double angle = Circle*(double(j)/levels-.5)*.5;
        auto d = radial(Circle*i/sides)*std::cos(angle);
        d.Z = std::sin(angle);
        return centre+d*radii;
    };
    for (int j=0; j<levels; ++j)
        for (int i=0; i<sides; ++i)
        {
            const FVector a=point(i,j), b=point(i+1,j), c=point(i+1,j+1), d=point(i,j+1);
            const FVector n=(a+b+c+d)*.25-centre;
            if (j==0) face(coat,a,c,d,n);
            else if (j==levels-1) face(coat,a,b,c,n);
            else quad(coat,a,b,c,d,n);
        }
}

void Model::spire(Paint coat, FVector point, double size)
{
    const FVector high(0,0,size);
    tube(coat,point-high,point,0,size*.51,6,false);
    tube(coat,point,point+high,size*.51,0,6,false);
}

void Model::tile(Paint coat, FVector p, double start, double end,
                 double inner, double outer, double thickness, int slices)
{
    band(coat,p,FVector::UpVector,(inner+outer)*.5,outer-inner,thickness,slices,start,end-start);
}

void Model::glow(FVector p, FVector axis, double radius, uint32 tint, double gain, double alpha)
{
    axis.Normalize();
    const FVector u = perpendicular(axis), v = FVector::CrossProduct(axis,u);
    const Paint heart(tint,gain,0,1,alpha);
    const Paint dark(tint,gain,0,1,0);
    const uint32 root = vertex(p,axis,heart);
    for (int i=0;i<=12;++i)
    {
        const double t=Circle*i/12;
        const uint32 tip=vertex(p+(u*std::cos(t)+v*std::sin(t))*radius,axis,dark);
        if (i>0) index(root,tip-1,tip,axis);
    }
}

bool Foundry::open(UWorld* world)
{
    actor=world->SpawnActor<AActor>();
    if (!actor) return false;
    base=NewObject<USceneComponent>(actor);
    actor->SetRootComponent(base);
    base->SetMobility(EComponentMobility::Movable);
    base->RegisterComponent();
    const TCHAR* labels[] = { TEXT("Enamel"), TEXT("Pigment"), TEXT("Mist"),
                              TEXT("Firefly"), TEXT("OrbitalSky") };
    for (int i=0; i<int(Ink::Count); ++i)
    {
        const FString route = FString::Printf(TEXT("/Game/Finishes/M_%s.M_%s"),labels[i],labels[i]);
        materials[i]=LoadObject<UMaterialInterface>(nullptr,*route);
        if (!materials[i]) return false;
    }
    return true;
}

void Foundry::close()
{
    if (IsValid(actor)) actor->Destroy();
    actor=nullptr;
    base=nullptr;
}

USceneComponent* Foundry::pivot(USceneComponent* parent,FVector translation)
{
    auto* node=NewObject<USceneComponent>(actor);
    node->SetMobility(EComponentMobility::Movable);
    node->SetupAttachment(parent ? parent : base);
    node->SetRelativeLocation(translation*100);
    node->RegisterComponent();
    return node;
}

UProceduralMeshComponent* Foundry::cast(Model& m, Ink ink, USceneComponent* parent,
                                       bool shadow, UMaterialInterface* overridePaint)
{
    if (m.section.ProcIndexBuffer.IsEmpty()) return nullptr;
    auto* obj=NewObject<UProceduralMeshComponent>(actor);
    obj->SetMobility(EComponentMobility::Movable);
    obj->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    obj->SetGenerateOverlapEvents(false);
    obj->SetCanEverAffectNavigation(false);
    obj->SetCastShadow(shadow && ink==Ink::Enamel);
    obj->SetReceivesDecals(false);
    obj->SetupAttachment(parent ? parent : base);
    obj->SetMaterial(0, overridePaint ? overridePaint : materials[uint8(ink)]);
    m.section.bEnableCollision=false;
    triangles+=m.section.ProcIndexBuffer.Num()/3;
    ++batches;
    obj->SetProcMeshSection(0,m.section);
    obj->RegisterComponent();
    return obj;
}

void Foundry::refit(UProceduralMeshComponent*& part,Model& model,Ink ink,
                    USceneComponent* parent,bool shadow)
{
    if (!part)
    {
        part=cast(model,ink,parent,shadow);
        return;
    }
    const auto* old=part->GetProcMeshSection(0);
    triangles+=(model.section.ProcIndexBuffer.Num()-(old?old->ProcIndexBuffer.Num():0))/3;
    model.section.bEnableCollision=false;
    part->SetProcMeshSection(0,model.section);
}

UMaterialInstanceDynamic* Foundry::dynamic(Ink ink)
{
    return UMaterialInstanceDynamic::Create(materials[uint8(ink)],actor);
}
}
