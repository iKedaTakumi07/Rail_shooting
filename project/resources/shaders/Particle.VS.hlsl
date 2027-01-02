#include "Particle.hlsli"

struct ParticleMaterial
{
    float32_t4x4 uvTransform;
    float32_t4 color;
    int32_t enableLighting;
    int32_t useClampSampler;
    int32_t useBillboard;
    int32_t padding;
};

struct PerView
{
    float32_t4x4 viewProjection;
    float32_t4x4 billboardMatrix;
};

struct Particle
{
    float32_t3 translate;
    float32_t currentTime;
    float32_t3 velocity;
    float32_t lifeTime;
    float32_t3 acceleration;
    float airResistance;
    
    float32_t3 scale;
    uint32_t textureIndex;
    float32_t4 color;
    float32_t3 rotation;
    float32_t padding0;

    float32_t3 startScale;
    float32_t3 endScale;
    float32_t3 startRotation;
    float32_t3 endRotation;
    float32_t4 startColor;
    float32_t4 endColor;
};

struct VertexShaderInput
{
    float32_t4 position : POSITION0;
    float32_t2 texcoord : TEXCOORD0;
    float32_t4 color : COLOR0;
};

float3 Rotate3D(float3 pos, float3 rot)
{
    float sx = sin(rot.x), cx = cos(rot.x);
    float sy = sin(rot.y), cy = cos(rot.y);
    float sz = sin(rot.z), cz = cos(rot.z);

    float3 p = float3(
        pos.x * cz - pos.y * sz,
        pos.x * sz + pos.y * cz,
        pos.z
    );
    p = float3(
        p.x,
        p.y * cx - p.z * sx,
        p.y * sx + p.z * cx
    );
    p = float3(
        p.x * cy + p.z * sy,
        p.y,
        -p.x * sy + p.z * cy
    );
    return p;
}

StructuredBuffer<Particle> gParticles : register(t0);
ConstantBuffer<ParticleMaterial> gMaterial : register(b0);
ConstantBuffer<PerView> gPerView : register(b1);

VertexShaderOutput main(VertexShaderInput input, uint32_t instanceId : SV_InstanceID)
{
    VertexShaderOutput output;
    Particle particle = gParticles[instanceId];
    
    // スケール適用
    float3 localPos = input.position.xyz * particle.scale;
    float3 worldPos;
    
    if (gMaterial.useBillboard != 0)
    {
        // --- ビルボード有効グループ（従来の2D板ポリ・リング等） ---
        float cosZ = cos(particle.rotation.z);
        float sinZ = sin(particle.rotation.z);
        float2 rotatedXY = float2(
            localPos.x * cosZ - localPos.y * sinZ,
            localPos.x * sinZ + localPos.y * cosZ
        );
        localPos.xy = rotatedXY;

        worldPos = mul(float4(localPos, 1.0f), gPerView.billboardMatrix).xyz + particle.translate;
    }
    else
    {
        // --- ビルボード無効グループ（円柱レーザー等の3Dメッシュ） ---
        localPos = Rotate3D(localPos, particle.rotation);
        worldPos = localPos + particle.translate;
    }
    
    output.position = mul(float4(worldPos, 1.0f), gPerView.viewProjection);
    output.texcoord = input.texcoord;
    output.color = particle.color;
    output.textureIndex = particle.textureIndex;
    
    return output;
}