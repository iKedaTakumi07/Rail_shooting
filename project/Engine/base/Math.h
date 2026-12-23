#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <d3d12.h>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include <wrl/client.h>

namespace MyEngine {
class Camera;

struct Vector2 {
    float x;
    float y;
};
struct Vector3 {
    float x;
    float y;
    float z;
};
struct Vector4 {
    float x;
    float y;
    float z;
    float w;
};
struct Matrix4x4 {
    float m[4][4];
};
struct LineVertex {
    Vector4 position;
};

struct Transform {
    Vector3 scale;
    Vector3 rotate;
    Vector3 translate;
};

struct Sphere {
    Vector3 center;
    float radius;
};

struct AABB {
    Vector3 min;
    Vector3 max;
};

struct Segment {
    MyEngine::Vector3 origin; // 開始点 (前フレームの座標)
    MyEngine::Vector3 diff; // 移動量ベクトル (現在座標 - 前フレーム座標)
};

struct AllAABB {
    AABB wholeBox; // 分割しないオブジェクト自体の大きさ
    std::vector<AABB> dividBoxes; // 分割した判定
};

struct OBB {
    Vector3 center; // OBBの中心座標 (ワールド座標)
    Vector3 orientations[3]; // ローカルのX, Y, Z軸の方向ベクトル (正規化済み)
    Vector3 size; // 各ローカル軸方向の半径 (幅/2, 高さ/2, 奥行き/2)
};

struct AllOBB {
    OBB wholeBox; // 分割しないオブジェクト自体の大きさ
    std::vector<OBB> dividBoxes; // 分割した詳細判定用OBB
};

struct QuaternionTransform {
    Vector3 scale;
    Vector4 rotate;
    Vector3 translate;
};
struct VertexData {
    Vector4 position;
    Vector2 texcoord;
    Vector3 normal;
};
struct SkyboxVertexData {
    Vector4 position;
    Vector3 texcoord;
};
struct ParticleForGPU {
    Matrix4x4 WVP;
    Matrix4x4 world;
    Vector4 color;
};
struct Material {
    Vector4 color;
    int32_t enableEnvironmentMap;
    float shininess;
    float evnironmentCoefficient;
    float time;
    Matrix4x4 uvTransform;
};
struct ParticleMaterial {
    Matrix4x4 uvTransform;
    Vector4 color;
    int32_t enableLighting;
    int32_t useClampSampler;
    float padding[2];
};
struct TransformationMatrix {
    Matrix4x4 WVP;
    Matrix4x4 world;
    Matrix4x4 worldInverseTranspose;
};
struct DirectionalLight {
    Vector4 color;
    Vector3 direction;
    float intensity;
    int32_t active;
};
struct MaterialData {
    std::string textureFilePath;
    uint32_t textureIndex = 0;
};

struct Joint {
    QuaternionTransform transform; // transform情報
    Matrix4x4 localMatrix; // localMatrix
    Matrix4x4 skeletonSpaceMatrix; // skeletonSpaceでの変換行列
    std::string name; // 名前
    std::vector<int32_t> childern; // 子jointのindexのリスト。いなければ空
    int32_t index; // 自身のindex
    std::optional<int32_t> parent; // 親jointのindex.いないならnull
};

struct Skeleton {
    int32_t root; // rootjointのindex
    std::map<std::string, int32_t> jointMap; // joint名とindexとの辞書
    std::vector<Joint> joints; // 所属しているジョイント
};
struct Node {
    QuaternionTransform transfrom;
    Matrix4x4 localMatrix;
    std::string name;
    std::vector<Node> childrem;
};

template <typename tValue>
struct Keyframe {
    float time;
    tValue value;
};
using keyframeVector3 = Keyframe<Vector3>;
using keyframeQuaternion = Keyframe<Vector4>;

template <typename tValue>
struct AnimationCurve {
    std::vector<Keyframe<tValue>> keyframes;
};

struct NodeAnimation {
    AnimationCurve<Vector3> translate;
    AnimationCurve<Vector4> rotate;
    AnimationCurve<Vector3> scale;
};

struct Animation {
    float duration; // アニメーション全体の尺
    std::map<std::string, NodeAnimation> nodeAnimations;
};

struct VertexWeightData {
    float weight;
    uint32_t vertexIndex;
};
struct JointWeightData {
    Matrix4x4 inverseBindPoseMatrix;
    std::vector<VertexWeightData> vertexWeights;
};
const uint32_t kNumMaxInfluence = 4;
struct VertexInfluence {
    std::array<float, kNumMaxInfluence> weights;
    std::array<int32_t, kNumMaxInfluence> jointIndices;
};
struct WellForGPU {
    Matrix4x4 skeletonSpaceMatrix;
    Matrix4x4 skeletonSpaceInverseTransposeMatrix;
};
struct SkinCluster {
    std::vector<Matrix4x4> inverseBindPoseMatrices;
    Microsoft::WRL::ComPtr<ID3D12Resource> influenceResource;
    D3D12_VERTEX_BUFFER_VIEW influenceResourceView;
    std::span<VertexInfluence> mappedInfluence;
    Microsoft::WRL::ComPtr<ID3D12Resource> paletteResource;
    std::span<WellForGPU> mappedPalette;
    std::pair<D3D12_CPU_DESCRIPTOR_HANDLE, D3D12_GPU_DESCRIPTOR_HANDLE> paletteSrvHandel;
    Microsoft::WRL::ComPtr<ID3D12Resource> outputVerticesResource;
    D3D12_VERTEX_BUFFER_VIEW outputVerticesBufferView { };
    std::vector<Matrix4x4> lastPaletteMatrices;
};

struct ModelData {
    std::map<std::string, JointWeightData> skinClusterData;
    std::vector<VertexData> vertices;
    std::vector<uint32_t> indices;
    MaterialData material;
    Node rootNode;
};
struct PointLight {
    Vector4 color; // 色
    Vector3 position; // 位置
    float intensity; // 輝度
    float radius; // ライトの届く最大距離
    float decay; // 減衰率
    int32_t active;
    float padding;
};

struct AccelerationField {
    Vector3 acceleration;
    AABB area;
};
struct CPUParticle {
    Transform transform;
    Vector3 endScale;
    Vector3 startScale;
    Vector3 velocity;
    Vector4 startColor;
    Vector4 endColor;
    Vector4 color;
    float lifeTime;
    float currentTime;
    bool isInfinite;
};

struct Particle {
    Vector3 translate;
    float currentTime;
    Vector3 velocity;
    float lifeTime;
    Vector3 acceleration;
    float airResistance;

    Vector3 scale;
    uint32_t textureIndex;
    Vector4 color;
    Vector3 rotation;
    float padding;

    Vector3 startScale;
    Vector3 endScale;
    Vector3 startRotation;
    Vector3 endRotation;
    Vector4 startColor;
    Vector4 endColor;
};

enum class ParticleMeshType {
    kPlane,
    kRing,
    kCylinder,
    kSphere,
    kTorus,
    kCone,
    kHalfCone,
    kLine,
    kBox
};

struct EmitterSphereData {
    Vector3 translate;
    float radius;
    uint32_t count;
    float frequency;
    float frequencyTime;
    uint32_t emit;
    Vector3 gravity;
    float airResistance;
    Vector3 acceleration;
    float particleLifeTime;
    Vector3 minEmitOffset;
    uint32_t textureIndex;
    Vector3 maxEmitOffset;
    uint32_t emitType;

    Vector3 minVelocity;
    float minSpeed;
    Vector3 maxVelocity;
    float maxSpeed;

    Vector3 minStartScale;
    float pad1;
    Vector3 maxStartScale;
    float pad2;
    Vector3 minEndScale;
    float pad3;
    Vector3 maxEndScale;
    float pad4;

    Vector3 minStartRotation;
    float pad5;
    Vector3 maxStartRotation;
    float pad6;
    Vector3 minEndRotation;
    float pad7;
    Vector3 maxEndRotation;
    float pad8;

    Vector4 minStartColor;
    Vector4 maxStartColor;
    Vector4 minEndColor;
    Vector4 maxEndColor;
};
struct GPUEmitterInstance {
    std::string groupName;
    Microsoft::WRL::ComPtr<ID3D12Resource> bufferResource;
    EmitterSphereData* mappedData = nullptr;
    bool active = true;
    bool autoEmit = true;
    float emitDurationTimer = 0.0f;
};

struct PerView {
    Matrix4x4 viewProjection;
    Matrix4x4 billboardMatrix;
};
enum BlendMode {
    kBlendModeNone, // ブレンドなし
    kBlendModeNormal, // 通常αブレンド
    kBlendModeAdd, // 加算
    kBlendModeSubtract, // 減算
    kBlendModeMultily, // 乗算
    kBlendModeScreen, // スクリーン

    kCount,
};
struct Emitter {
    Transform transform;
    uint32_t count;
    float frequency;
    float ferquencyTime;
};
struct CameraForGPU {
    Vector3 worldPosition;
};
struct SpotLight {
    Vector4 color;
    Vector3 position;
    float intensity;
    Vector3 direction;
    float distance;
    float decay;
    float cosAngle;
    float cosFalloffStart; // スポットライトの内側の角度（減衰開始の余弦）
    int32_t active;
};
struct EmitterSphere {
    Vector3 translate; // 位置
    float radius; // 射出半径
    uint32_t count; // 数
    float frequency; // 射出時間
    float frequencyTime; // 射出間隔調整用時間
    uint32_t emit; // 射出許可
};
struct PreFrame {
    float time;
    float deltaTime;
};

bool AreMatricesEqual(const Matrix4x4& a, const Matrix4x4& b, float epsilon = 1e-5f);

Vector3 CalculateValue(const std::vector<keyframeVector3>& keyframes, float time);

Vector4 CalculateValue(const std::vector<keyframeQuaternion>& keyframes, float time);

Vector3 Lerp(const Vector3& start, const Vector3& end, float t);

Vector4 Lerp(const Vector4& start, const Vector4& end, float t);

float Lerp(float start, float end, float t);

Vector3 Slerp(const Vector3& start, const Vector3& end, float t);

Vector4 Slerp(const Vector4& start, const Vector4& end, float t);

Matrix4x4 MakeIdentity4x4();

Matrix4x4 MakeRotateMatrix(const Vector4& quaternion);

Matrix4x4 MakeRotateXMatrix(float radian);

Matrix4x4 MakeRotateYMatrix(float radian);

Matrix4x4 MakeRotateZMatrix(float radian);

Matrix4x4 MakeScaleMatrix(const Vector3& scale);

Vector3 ConvertZXYToXYZ(float rollZ, float pitchX, float yawY);

Vector3 GetForwardDirection(const Vector3& rotate);

Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2);

Vector3 Multiply(const Vector3& m1, float m2);

Matrix4x4 Transpose(const Matrix4x4& m);

Matrix4x4 Inverse(const Matrix4x4& m);

Vector3 Normalize(const Vector3& v);

Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate);

Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector4& rotate, const Vector3& translate);

Matrix4x4 MakePrespectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip);

Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip);

bool IsCollision(const AABB& aabb, const Vector3& point);
float Dot(const Vector3& v1, const Vector3& v2);
Vector3 Cross(const Vector3& v1, const Vector3& v2);

// --- Matrix4x4 ---
// 行列の掛け算
Matrix4x4 operator*(const Matrix4x4& m1, const Matrix4x4& m2);

Vector3 operator*(const Vector3& m1, float m2);
Vector3& operator+=(Vector3& lhv, const Vector3& rhv);
Vector3& operator-=(Vector3& lhv, const Vector3& rhv);

inline Vector3 operator+(const Vector3& lhv, const Vector3& rhv)
{
    return Vector3 { lhv.x + rhv.x, lhv.y + rhv.y, lhv.z + rhv.z };
}

inline Vector3 operator-(const Vector3& lhv, const Vector3& rhv)
{
    return Vector3 { lhv.x - rhv.x, lhv.y - rhv.y, lhv.z - rhv.z };
}

Matrix4x4 MakeTranslateMatrix(const Vector3& translate);

float EaseOutCubic(float t);

float EaseInQuad(float t);

Vector3 CatmullRom(const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3, float t);

Vector2 WorldToScreen(const Vector3& worldPos, Camera* camera);
}
