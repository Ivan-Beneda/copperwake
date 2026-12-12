#include "Messenger.h"
#include "Dom/JsonObject.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "../../art/hero/CourierPose.h"

namespace Wake
{
namespace
{
// Reader for our own bundled GLB: rigid translation-only nodes, float VEC3
// positions and normals, indexed triangles and a finite palette of finishes.
using Json = TSharedPtr<FJsonObject>;
using Values = TArray<TSharedPtr<FJsonValue>>;

template <class Number>
Number unpack(const uint8* source)
{
    Number value;
    FMemory::Memcpy(&value, source, sizeof(Number));
    return value;
}

int32 optional(const Json& item, const TCHAR* key, int32 fallback)
{
    int32 value = fallback;
    item->TryGetNumberField(key,value);
    return value;
}

FVector axis(double x, double y, double z)
{
    return FVector(-z, x, y);
}

struct Span
{
    const uint8* start = nullptr;
    int32 count = 0, stride = 0, width = 0;

    FVector point(int32 i) const
    {
        const auto* p = start + i*stride;
        return axis(unpack<float>(p),unpack<float>(p+4),unpack<float>(p+8));
    }
    uint32 number(int32 i) const
    {
        const auto* p = start + i*stride;
        if (width == 1) return *p;
        if (width == 2) return unpack<uint16>(p);
        return unpack<uint32>(p);
    }
};

struct Bundle
{
    TArray<uint8> content;
    Json document;
    int32 offset = 0;
    TArray<Paint> palette;

    bool read()
    {
        const FString path=FPaths::ProjectContentDir()/TEXT("Messenger/Courier.glb");
        if (!FFileHelper::LoadFileToArray(content,*path) || content.Num()<44 || content.Num()>3000000)
            return false;
        const uint8* data=content.GetData();
        if (unpack<uint32>(data)!=0x46546C67u || unpack<uint32>(data+4)!=2 ||
            unpack<uint32>(data+8)!=uint32(content.Num())) return false;
        const auto n=unpack<uint32>(data+12);
        if (n>uint32(content.Num()-28) || unpack<uint32>(data+16)!=0x4E4F534Au ||
            unpack<uint32>(data+24+n)!=0x004E4942u) return false;
        offset=28+int32(n);
        FUTF8ToTCHAR text(reinterpret_cast<const ANSICHAR*>(data+20),int32(n));
        FString json(text.Length(),text.Get());
        auto reader = TJsonReaderFactory<>::Create(json);
        if (!FJsonSerializer::Deserialize(reader,document) || !document) return false;
        for (const auto& source : document->GetArrayField(TEXT("materials")))
        {
            const Json mat = source->AsObject();
            const auto& pbr = mat->GetObjectField(TEXT("pbrMetallicRoughness"));
            const auto& color = pbr->GetArrayField(TEXT("baseColorFactor"));
            if (color.Num()<3) return false;
            uint32 packed=0;
            for (int32 c=0; c<3; ++c)
            {
                const double value=std::sqrt(limit(color[c]->AsNumber()));
                packed=(packed<<8)|uint32(value*255+.5);
            }
            double metal=0,rough=.52;
            pbr->TryGetNumberField(TEXT("metallicFactor"),metal);
            pbr->TryGetNumberField(TEXT("roughnessFactor"),rough);
            const double glow=mat->HasField(TEXT("emissiveFactor")) ? 4.8 : .07;
            palette.Emplace(packed,glow,limit(metal*.74),limit(rough,.16,.95),1,.47);
        }
        return !palette.IsEmpty();
    }

    bool span(int32 id, bool vector, Span& result) const
    {
        const auto& accessors = document->GetArrayField(TEXT("accessors"));
        const auto& views = document->GetArrayField(TEXT("bufferViews"));
        if (!accessors.IsValidIndex(id)) return false;
        const Json acc=accessors[id]->AsObject();
        const int32 viewIndex=acc->GetIntegerField(TEXT("bufferView"));
        if (!views.IsValidIndex(viewIndex)) return false;
        const Json view=views[viewIndex]->AsObject();
        const int32 type=acc->GetIntegerField(TEXT("componentType"));
        const int32 bytes=vector ? (type==5126?12:0) :
            (type==5125?4:type==5123?2:type==5121?1:0);
        const int32 n=acc->GetIntegerField(TEXT("count"));
        const int32 stride=optional(view,TEXT("byteStride"),bytes);
        const int64 base=int64(offset)+optional(acc,TEXT("byteOffset"),0)+optional(view,TEXT("byteOffset"),0);
        if (!bytes || stride<bytes || n<1 || n>500000 || base<offset ||
            base+int64(n-1)*stride+bytes>content.Num()) return false;
        result={content.GetData()+base,n,stride,bytes};
        return true;
    }

    bool mesh(int32 id, Model& shape) const
    {
        const auto& meshes=document->GetArrayField(TEXT("meshes"));
        if (!meshes.IsValidIndex(id)) return false;
        for (const auto& entry : meshes[id]->AsObject()->GetArrayField(TEXT("primitives")))
        {
            const Json item=entry->AsObject();
            const Json attr=item->GetObjectField(TEXT("attributes"));
            Span points,normals,indices;
            const int32 mat=item->GetIntegerField(TEXT("material"));
            if (!palette.IsValidIndex(mat) || optional(item,TEXT("mode"),4)!=4 ||
                !span(attr->GetIntegerField(TEXT("POSITION")),true,points) ||
                !span(attr->GetIntegerField(TEXT("NORMAL")),true,normals) ||
                !span(item->GetIntegerField(TEXT("indices")),false,indices) ||
                points.count!=normals.count || indices.count%3) return false;
            const int32 first=shape.section.ProcVertexBuffer.Num();
            for (int32 i=0; i<points.count; ++i)
                shape.vertex(points.point(i),normals.point(i).GetSafeNormal(),palette[mat]);
            for (int32 i=0;i<indices.count;i+=3)
            {
                const uint32 a=indices.number(i), b=indices.number(i+1), c=indices.number(i+2);
                if (a>=uint32(points.count)||b>=uint32(points.count)||c>=uint32(points.count))
                    return false;
                const auto& vertices=shape.section.ProcVertexBuffer;
                shape.index(first+a,first+b,first+c,
                    vertices[first+a].Normal+vertices[first+b].Normal+vertices[first+c].Normal);
            }
        }
        return !shape.section.ProcIndexBuffer.IsEmpty();
    }
};
}

bool Messenger::load(Foundry& shop)
{
    Bundle bundle;
    if (!bundle.read()) return false;
    const auto& nodes=bundle.document->GetArrayField(TEXT("nodes"));
    if (nodes.Num()<1 || nodes.Num()>80) return false;
    base=shop.pivot();
    joints.SetNum(nodes.Num());
    // Blender exports children first. Building from the named root ensures
    // local pivots survive reordering of the mesh and node arrays.
    auto visit=[&](auto&& recurse, int32 id, USceneComponent* parent) -> bool
    {
        if (!nodes.IsValidIndex(id) || joints[id].mount) return false;
        const Json item=nodes[id]->AsObject();
        if (item->HasField(TEXT("matrix")) || item->HasField(TEXT("rotation")) ||
            item->HasField(TEXT("scale"))) return false;
        auto& joint=joints[id];
        const FString name=item->GetStringField(TEXT("name"));
        joint.label=TCHAR_TO_UTF8(*name);
        const Values* translation = nullptr;
        if (item->TryGetArrayField(TEXT("translation"),translation))
        {
            if (translation->Num()!=3) return false;
            const auto& xyz=*translation;
            joint.rest=axis(xyz[0]->AsNumber(),xyz[1]->AsNumber(),xyz[2]->AsNumber())*100;
        }
        Model shape;
        if (!bundle.mesh(item->GetIntegerField(TEXT("mesh")),shape)) return false;
        joint.mount=shop.cast(shape,Ink::Enamel,parent);
        if (!joint.mount) return false;
        joint.mount->SetRelativeLocation(joint.rest);
        if (joint.label.starts_with("WingTip_"))
        {
            const int hand=joint.label.ends_with("_R")?1:0;
            const double sign=hand?1:-1;
            tips[hand]=joint.mount;
            ends[hand]=FVector::ZeroVector;
            for (const auto& v:shape.section.ProcVertexBuffer)
                if (sign*v.Position.Y > sign*ends[hand].Y) ends[hand]=v.Position;
        }
        const Values* children = nullptr;
        if (item->TryGetArrayField(TEXT("children"),children))
            for (const auto& child:*children)
                if (!recurse(recurse,int32(child->AsNumber()),joint.mount)) return false;
        return true;
    };
    const auto& scenes=bundle.document->GetArrayField(TEXT("scenes"));
    if (scenes.Num()!=1) return false;
    const auto& roots=scenes[0]->AsObject()->GetArrayField(TEXT("nodes"));
    for (const auto& root:roots)
        if (!visit(visit,int32(root->AsNumber()),base)) return false;
    for (const auto& j:joints) if (!j.mount) return false;
    return tips[0] && tips[1];
}

FVector Messenger::wingTip(int side) const
{
    return tips[side]->GetComponentTransform().TransformPosition(ends[side]);
}

void Messenger::pose(const Journey& s, double seconds, bool showcase, double exhibitYaw)
{
    const double greeting=s.completed()?24*smooth(s.finishTime/4.83):0;
    const double heading=showcase ? exhibitYaw : s.yaw*360/Circle+greeting;
    const double air=limit(s.air*9);
    const double lift=limit(s.velocity.z/10,-1,1);
    const double joy=s.completed()?smooth(s.finishTime*1.41):0;
    const double reach=std::sin(limit(s.reach/.58)*Circle*.5);
    CourierArt::Motion frame {seconds,s.stride,s.motion,air,lift,s.wing,s.sway,s.squash,reach,joy};
    if (showcase)
    {
        frame.speed=frame.airborne=frame.bank=frame.land=0;
        frame.lift=frame.glide=frame.reach=frame.joy=0;
    }
    base->SetRelativeLocationAndRotation(cm(s.feet),FRotator(0,heading,0));
    for (auto& j:joints)
    {
        const auto sample=CourierArt::sample(j.label,frame);
        const FVector pos=j.rest+FVector(sample.forward,sample.right,sample.up);
        const FRotator angles(sample.pitch,sample.yaw,sample.roll);
        j.mount->SetRelativeLocationAndRotation(pos,angles);
        if (sample.stretch!=1 || j.label.starts_with("Eye"))
            j.mount->SetRelativeScale3D(FVector(1,1,sample.stretch));
    }
}
}
