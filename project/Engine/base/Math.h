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

// ============================================================================
// 基本ベクトル・行列・トランスフォーム構造体
// ============================================================================

/**
 * @brief 2次元ベクトルを表す構造体
 */
struct Vector2 {
    float x;
    float y;
};

/**
 * @brief 3次元ベクトルを表す構造体
 */
struct Vector3 {
    float x;
    float y;
    float z;
};

/**
 * @brief 4次元ベクトルおよびクォータニオンを表す構造体
 */
struct Vector4 {
    float x;
    float y;
    float z;
    float w;
};

/**
 * @brief 4x4の行列を表す構造体
 */
struct Matrix4x4 {
    float m[4][4];
};

/**
 * @brief オイラー角ベースの拡縮・回転・平行移動情報を保持する構造体
 */
struct Transform {
    Vector3 scale;
    Vector3 rotate;
    Vector3 translate;
};

/**
 * @brief クォータニオンベースの拡縮・回転・平行移動情報を保持する構造体
 */
struct QuaternionTransform {
    Vector3 scale;
    Vector4 rotate;
    Vector3 translate;
};

// ============================================================================
// 衝突判定・幾何構造体
// ============================================================================

/**
 * @brief 球体を表す構造体
 */
struct Sphere {
    Vector3 center;
    float radius;
};

/**
 * @brief 軸平行境界ボックス（AABB）を表す構造体
 */
struct AABB {
    Vector3 min;
    Vector3 max;
};

/**
 * @brief 全体AABBと分割AABB群を保持する複合境界ボックス構造体
 */
struct AllAABB {
    AABB wholeBox;
    std::vector<AABB> dividBoxes;
};

/**
 * @brief 有向境界ボックス（OBB）を表す構造体
 */
struct OBB {
    Vector3 center;
    Vector3 orientations[3];
    Vector3 size;
};

/**
 * @brief 全体OBBと分割OBB群を保持する複合境界ボックス構造体
 */
struct AllOBB {
    OBB wholeBox;
    std::vector<OBB> dividBoxes;
};

/**
 * @brief 始点と移動量ベクトルで表現される線分構造体
 */
struct Segment {
    Vector3 origin;
    Vector3 diff;
};

// ============================================================================
// 描画・頂点・マテリアル・ライト・カメラ構造体
// ============================================================================

/**
 * @brief ブレンドモードの種類を表す列挙体
 */
enum BlendMode {
    kBlendModeNone,
    kBlendModeNormal,
    kBlendModeAdd,
    kBlendModeSubtract,
    kBlendModeMultily,
    kBlendModeScreen,
    kCount,
};

/**
 * @brief デバッグ用ライン描画の頂点データ構造体
 */
struct LineVertex {
    Vector4 position;
};

/**
 * @brief 通常3Dモデルの頂点データ構造体
 */
struct VertexData {
    Vector4 position;
    Vector2 texcoord;
    Vector3 normal;
};

/**
 * @brief スカイボックス描画用の頂点データ構造体
 */
struct SkyboxVertexData {
    Vector4 position;
    Vector3 texcoord;
};

/**
 * @brief GPU側へ転送する座標変換行列の定数バッファ構造体
 */
struct TransformationMatrix {
    Matrix4x4 WVP;
    Matrix4x4 world;
    Matrix4x4 worldInverseTranspose;
};

/**
 * @brief モデルのマテリアルパラメータ構造体
 */
struct Material {
    Vector4 color;
    int32_t enableEnvironmentMap;
    float shininess;
    float evnironmentCoefficient;
    float time;
    Matrix4x4 uvTransform;
};

/**
 * @brief パーティクル用のマテリアルパラメータ構造体
 */
struct ParticleMaterial {
    Matrix4x4 uvTransform;
    Vector4 color;
    int32_t enableLighting;
    int32_t useClampSampler;
    int32_t useBillboard;
    float padding;
};

/**
 * @brief モデルのテクスチャ参照情報を保持する構造体
 */
struct MaterialData {
    std::string textureFilePath;
    uint32_t textureIndex = 0;
};

/**
 * @brief GPU側へ転送するカメラ情報構造体
 */
struct CameraForGPU {
    Vector3 worldPosition;
};

/**
 * @brief 平行光源（DirectionalLight）のパラメータ構造体
 */
struct DirectionalLight {
    Vector4 color;
    Vector3 direction;
    float intensity;
    int32_t active;
};

/**
 * @brief 点光源（PointLight）のパラメータ構造体
 */
struct PointLight {
    Vector4 color;
    Vector3 position;
    float intensity;
    float radius;
    float decay;
    int32_t active;
    float padding;
};

/**
 * @brief スポットライト（SpotLight）のパラメータ構造体
 */
struct SpotLight {
    Vector4 color;
    Vector3 position;
    float intensity;
    Vector3 direction;
    float distance;
    float decay;
    float cosAngle;
    float cosFalloffStart;
    int32_t active;
};

/**
 * @brief フレームごとの時間情報を保持する構造体
 */
struct PreFrame {
    float time;
    float deltaTime;
};

/**
 * @brief GPUパーティクル描画用のビュー・ビルボード行列構造体
 */
struct PerView {
    Matrix4x4 viewProjection;
    Matrix4x4 billboardMatrix;
};

// ============================================================================
// モデル・スケルトン・スキニング・アニメーション構造体
// ============================================================================

const uint32_t kNumMaxInfluence = 4;

/**
 * @brief スケルトンを構成する単一ジョイント（ボーン）情報構造体
 */
struct Joint {
    QuaternionTransform transform;
    Matrix4x4 localMatrix;
    Matrix4x4 skeletonSpaceMatrix;
    std::string name;
    std::vector<int32_t> childern;
    int32_t index;
    std::optional<int32_t> parent;
};

/**
 * @brief モデルのジョイント階層全体を保持するスケルトン構造体
 */
struct Skeleton {
    int32_t root;
    std::map<std::string, int32_t> jointMap;
    std::vector<Joint> joints;
};

/**
 * @brief モデル内のノード階層を表す構造体
 */
struct Node {
    QuaternionTransform transfrom;
    Matrix4x4 localMatrix;
    std::string name;
    std::vector<Node> childrem;
};

/**
 * @brief 任意の値型のキーフレーム情報を保持するテンプレート構造体
 */
template <typename tValue>
struct Keyframe {
    float time;
    tValue value;
};
using keyframeVector3 = Keyframe<Vector3>;
using keyframeQuaternion = Keyframe<Vector4>;

/**
 * @brief キーフレーム列を保持するアニメーションカーブ構造体
 */
template <typename tValue>
struct AnimationCurve {
    std::vector<Keyframe<tValue>> keyframes;
};

/**
 * @brief 単一ノードに対する移動・回転・拡縮アニメーションデータ構造体
 */
struct NodeAnimation {
    AnimationCurve<Vector3> translate;
    AnimationCurve<Vector4> rotate;
    AnimationCurve<Vector3> scale;
};

/**
 * @brief アニメーション全体の尺と各ノードのアニメーション情報を保持する構造体
 */
struct Animation {
    float duration;
    std::map<std::string, NodeAnimation> nodeAnimations;
};

/**
 * @brief 頂点ごとのボーンウェイト情報を保持する構造体
 */
struct VertexWeightData {
    float weight;
    uint32_t vertexIndex;
};

/**
 * @brief ジョイントごとのInverseBindPoseMatrixと影響頂点リストを保持する構造体
 */
struct JointWeightData {
    Matrix4x4 inverseBindPoseMatrix;
    std::vector<VertexWeightData> vertexWeights;
};

/**
 * @brief 1頂点が受ける最大4ボーン分のウェイトとジョイントインデックス構造体
 */
struct VertexInfluence {
    std::array<float, kNumMaxInfluence> weights;
    std::array<int32_t, kNumMaxInfluence> jointIndices;
};

/**
 * @brief GPU側マトリクスパレット用のジョイント変換行列構造体
 */
struct WellForGPU {
    Matrix4x4 skeletonSpaceMatrix;
    Matrix4x4 skeletonSpaceInverseTransposeMatrix;
};

/**
 * @brief スキニング計算に必要なGPUリソースとビュー情報をまとめた構造体
 */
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

/**
 * @brief 読み込んだ3Dモデルの頂点・インデックス・マテリアル・階層・スキン情報を保持する構造体
 */
struct ModelData {
    std::map<std::string, JointWeightData> skinClusterData;
    std::vector<VertexData> vertices;
    std::vector<uint32_t> indices;
    MaterialData material;
    Node rootNode;
};

// ============================================================================
// パーティクル・エミッター構造体
// ============================================================================

/**
 * @brief パーティクル描画用のメッシュ形状種別を表す列挙体
 */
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

/**
 * @brief 領域内のパーティクルへ加速度を与えるフィールド構造体
 */
struct AccelerationField {
    Vector3 acceleration;
    AABB area;
};

/**
 * @brief CPUパーティクルの個別状態データ構造体
 */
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

/**
 * @brief GPUパーティクル描画用のインスタンス定数データ構造体
 */
struct ParticleForGPU {
    Matrix4x4 WVP;
    Matrix4x4 world;
    Vector4 color;
};

/**
 * @brief GPUパーティクルの個別状態データ構造体
 */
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

/**
 * @brief CPUパーティクル用エミッターの基本情報構造体
 */
struct Emitter {
    Transform transform;
    uint32_t count;
    float frequency;
    float ferquencyTime;
};

/**
 * @brief 球状パーティクルエミッターの基本パラメータ構造体
 */
struct EmitterSphere {
    Vector3 translate;
    float radius;
    uint32_t count;
    float frequency;
    float frequencyTime;
    uint32_t emit;
};

/**
 * @brief GPUパーティクルエミッターの詳細射出パラメータ構造体
 */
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

/**
 * @brief GPUパーティクルエミッターの実行時インスタンス情報構造体
 */
struct GPUEmitterInstance {
    std::string groupName;
    Microsoft::WRL::ComPtr<ID3D12Resource> bufferResource;
    EmitterSphereData* mappedData = nullptr;
    bool active = true;
    bool autoEmit = true;
    float emitDurationTimer = 0.0f;
};

// ============================================================================
// ベクトル演算・補間・イージング関数
// ============================================================================

/// <summary>
/// 2つの3次元ベクトルの内積を計算する
/// </summary>
float Dot(const Vector3& v1, const Vector3& v2);

/// <summary>
/// 2つの3次元ベクトルの外積を計算する
/// </summary>
Vector3 Cross(const Vector3& v1, const Vector3& v2);

/// <summary>
/// 3次元ベクトルを正規化する
/// </summary>
Vector3 Normalize(const Vector3& v);

/// <summary>
/// 3次元ベクトルをスカラー倍する
/// </summary>
Vector3 Multiply(const Vector3& m1, float m2);

/// <summary>
/// オイラー角（XYZ）から進行方向（ローカルZ軸）の単位ベクトルを取得する
/// </summary>
Vector3 GetForwardDirection(const Vector3& rotate);

/// <summary>
/// ZXY順のオイラー角をXYZ順のオイラー角へ変換する
/// </summary>
Vector3 ConvertZXYToXYZ(float rollZ, float pitchX, float yawY);

/// <summary>
/// 2つのfloat値を線形補間する
/// </summary>
float Lerp(float start, float end, float t);

/// <summary>
/// 2つのVector3を線形補間する
/// </summary>
Vector3 Lerp(const Vector3& start, const Vector3& end, float t);

/// <summary>
/// 2つのVector4を線形補間する
/// </summary>
Vector4 Lerp(const Vector4& start, const Vector4& end, float t);

/// <summary>
/// 2つのVector3を球面線形補間する
/// </summary>
Vector3 Slerp(const Vector3& start, const Vector3& end, float t);

/// <summary>
/// 2つのクォータニオン（Vector4）を球面線形補間する
/// </summary>
Vector4 Slerp(const Vector4& start, const Vector4& end, float t);

/// <summary>
/// Vector3キーフレーム列から指定時刻の補間値を算出する
/// </summary>
Vector3 CalculateValue(const std::vector<keyframeVector3>& keyframes, float time);

/// <summary>
/// クォータニオンキーフレーム列から指定時刻の補間値を算出する
/// </summary>
Vector4 CalculateValue(const std::vector<keyframeQuaternion>& keyframes, float time);

/// <summary>
/// 3次イージング（EaseOutCubic）を適用する
/// </summary>
float EaseOutCubic(float t);

/// <summary>
/// 2次イージング（EaseInQuad）を適用する
/// </summary>
float EaseInQuad(float t);

/// <summary>
/// Catmull-Romスプライン曲線上の座標を算出する
/// </summary>
Vector3 CatmullRom(const Vector3& p0, const Vector3& p1, const Vector3& p2, const Vector3& p3, float t);

/// <summary>
/// 2つのVector3の差分方向を向くオイラー角（XYZ）を算出する
/// </summary>
/// <param name="from">自身のワールド座標</param>
/// <param name="to">ターゲットのワールド座標</param>
/// <param name="frontIsNegativeZ">モデルの正面がローカル-Z軸の場合 true</param>
Vector3 CalcLookAtRotate(const Vector3& from, const Vector3& to, bool frontIsNegativeZ = false);

/// <summary>
/// 角度（ラジアン）を最短経路で線形補間する
/// </summary>
float LerpAngle(float start, float end, float t);

/// <summary>
/// オイラー角（XYZ）を各軸最短経路で線形補間する
/// </summary>
Vector3 LerpAngle(const Vector3& start, const Vector3& end, float t);

// ============================================================================
// 行列演算・座標変換関数
// ============================================================================

/// <summary>
/// 2つの4x4行列が許容誤差内で等しいか判定する
/// </summary>
bool AreMatricesEqual(const Matrix4x4& a, const Matrix4x4& b, float epsilon = 1e-5f);

/// <summary>
/// 4x4の単位行列を生成する
/// </summary>
Matrix4x4 MakeIdentity4x4();

/// <summary>
/// 2つの4x4行列を乗算する
/// </summary>
Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2);

/// <summary>
/// 4x4行列の転置行列を計算する
/// </summary>
Matrix4x4 Transpose(const Matrix4x4& m);

/// <summary>
/// 4x4行列の逆行列を計算する
/// </summary>
Matrix4x4 Inverse(const Matrix4x4& m);

/// <summary>
/// スケール行列を生成する
/// </summary>
Matrix4x4 MakeScaleMatrix(const Vector3& scale);

/// <summary>
/// 平行移動行列を生成する
/// </summary>
Matrix4x4 MakeTranslateMatrix(const Vector3& translate);

/// <summary>
/// クォータニオンから回転行列を生成する
/// </summary>
Matrix4x4 MakeRotateMatrix(const Vector4& quaternion);

/// <summary>
/// X軸回転行列を生成する
/// </summary>
Matrix4x4 MakeRotateXMatrix(float radian);

/// <summary>
/// Y軸回転行列を生成する
/// </summary>
Matrix4x4 MakeRotateYMatrix(float radian);

/// <summary>
/// Z軸回転行列を生成する
/// </summary>
Matrix4x4 MakeRotateZMatrix(float radian);

/// <summary>
/// オイラー角からアフィン変換行列（S * R * T）を生成する
/// </summary>
Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector3& rotate, const Vector3& translate);

/// <summary>
/// クォータニオンからアフィン変換行列（S * R * T）を生成する
/// </summary>
Matrix4x4 MakeAffineMatrix(const Vector3& scale, const Vector4& rotate, const Vector3& translate);

/// <summary>
/// 透視投影行列を生成する
/// </summary>
Matrix4x4 MakePrespectiveFovMatrix(float fovY, float aspectRatio, float nearClip, float farClip);

/// <summary>
/// 正射影行列を生成する
/// </summary>
Matrix4x4 MakeOrthographicMatrix(float left, float top, float right, float bottom, float nearClip, float farClip);

/// <summary>
/// ワールド座標をスクリーン座標へ変換する
/// </summary>
Vector2 WorldToScreen(const Vector3& worldPos, Camera* camera);

OBB makeOBB(const Transform& tr, float size);

// ============================================================================
// 衝突判定関数
// ============================================================================

/// <summary>
/// AABBと点の衝突判定を行う
/// </summary>
bool IsCollision(const AABB& aabb, const Vector3& point);

// ============================================================================
// 演算子オーバーロード
// ============================================================================

/// <summary>
/// 4x4行列同士の乗算演算子
/// </summary>
Matrix4x4 operator*(const Matrix4x4& m1, const Matrix4x4& m2);

/// <summary>
/// Vector3とスカラーの乗算演算子
/// </summary>
Vector3 operator*(const Vector3& m1, float m2);

/// <summary>
/// Vector3の複合加算代入演算子
/// </summary>
Vector3& operator+=(Vector3& lhv, const Vector3& rhv);

/// <summary>
/// Vector3の複合減算代入演算子
/// </summary>
Vector3& operator-=(Vector3& lhv, const Vector3& rhv);

/// <summary>
/// Vector3同士の加算演算子
/// </summary>
inline Vector3 operator+(const Vector3& lhv, const Vector3& rhv)
{
    return Vector3 { lhv.x + rhv.x, lhv.y + rhv.y, lhv.z + rhv.z };
}

/// <summary>
/// Vector3同士の減算演算子
/// </summary>
inline Vector3 operator-(const Vector3& lhv, const Vector3& rhv)
{
    return Vector3 { lhv.x - rhv.x, lhv.y - rhv.y, lhv.z - rhv.z };
}

}