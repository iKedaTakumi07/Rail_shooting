#pragma once
#include "../../base/Math.h"
#include <d3d12.h>
#include <list>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <wrl.h>

#include "../IParticleMesh.h"
#include <numbers>

namespace MyEngine {
class DirectXCommon;
class SrvManager;
class Camera;
class WinApp;

// パーティクルのタイプ
/**
 * @brief パーティクル発生時の各種パラメータを保持する構造体
 *
 * スケール・回転・速度・開始色/終了色・寿命の最小値および最大値や、
 * 無限寿命フラグを管理する。固定値設定用のセッターも備える。
 */
struct EmitterParam {
    // スケールの最小・最大
    Vector3 minScale = { 1.0f, 1.0f, 1.0f };
    Vector3 maxScale = { 1.0f, 1.0f, 1.0f };
    Vector3 minEndScale = { 1.0f, 1.0f, 1.0f };
    Vector3 maxEndScale = { 1.0f, 1.0f, 1.0f };

    // 回転の最小・最大 (ラジアン)
    Vector3 minRotate = { 0.0f, 0.0f, 0.0f };
    Vector3 maxRotate = { 0.0f, 0.0f, 0.0f };

    // 速度の最小・最大
    Vector3 minVelocity = { -1.0f, -1.0f, -1.0f };
    Vector3 maxVelocity = { 1.0f, 1.0f, 1.0f };

    // 色の最小・最大(グラデーション)
    Vector4 minStartColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vector4 maxStartColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vector4 minEndColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vector4 maxEndColor = { 1.0f, 1.0f, 1.0f, 1.0f };

    // 寿命の最小・最大
    float minLifeTime = 1.0f;
    float maxLifeTime = 2.0f;

    bool isInfinite = false; // パーティクル自体を消滅させないかどうか?

    // 固定値で運用可能にするため
    void SetScale(const Vector3& scale) { minScale = maxScale = scale; }
    void SetEndScale(const Vector3& scale) { minEndScale = maxEndScale = scale; }
    void SetRotate(const Vector3& rotate) { minRotate = maxRotate = rotate; }
    void SetVelocity(const Vector3& velocity) { minVelocity = maxVelocity = velocity; }
    void SetStartColor(const Vector4& color) { minStartColor = maxStartColor = color; }
    void SetEndColor(const Vector4& color) { minEndColor = maxEndColor = color; }
    void SetLifeTime(float lifeTime) { minLifeTime = maxLifeTime = lifeTime; }
};

/**
 * @brief CPUベースでパーティクルを管理・更新・インスタンシング描画するシングルトンクラス
 *
 * グループ単位でメッシュ・マテリアル・テクスチャ・ブレンドモード・UVスクロールを管理し、
 * パーティクルの発生、寿命・補間更新、および各ブレンドモードのパイプラインによる描画を行う。
 */
class CPUParticleManager {
public:
    /**
     * @brief CPUParticleManagerのコンストラクタ呼び出しをクラス内部に制限するための鍵クラス
     */
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class CPUParticleManager;
    };

    // passkeyを受け取るコンストラクタ
    explicit CPUParticleManager(ConstructorKey) { }

    /**
     * @brief 同一設定（メッシュ・テクスチャ・ブレンドモード）で描画するパーティクルグループ構造体
     *
     * パーティクルのリスト、マテリアル、インスタンシング用バッファ/SRV、
     * メッシュデータ、およびUVスクロール状態を保持する。
     */
    struct ParticleGroup {
        // 1. マテリアルデータ
        MaterialData material;
        // 2. パーティクルリスト
        std::list<CPUParticle> particles;
        // 3. テクスチャ用 SRV インデックス
        uint32_t textureSrvIndex = 0;
        // 4. インスタンシング用リソース
        Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource;
        // 5. インスタンス数
        uint32_t instanceCount = 0;
        // 6. インスタンシング用 SRV インデックス
        uint32_t instancingSrvIndex = 0;
        // マテリアルリソース
        Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
        // グループごとのメッシュ
        std::unique_ptr<IParticleMesh> mesh;

        Vector2 uvScrollSpeed = { 0.0f, 0.0f }; // 1秒間にどれだけ進むか (xが横方向)
        Vector2 uvOffset = { 0.0f, 0.0f }; // 現在の累積スクロール量
        ParticleMeshType meshType = ParticleMeshType::kPlane; // 判別用に保存しておくと便利
        BlendMode blendMode = BlendMode::kBlendModeNormal; // 通常
    };

    static CPUParticleManager* GetInstance();

    void Finalize();

    // 初期化
    void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);

    void Update();

    void Draw();

    void CreateParticleGroup(const std::string& name, const std::string& textureFilePath, const ParticleMeshType& meshType, const BlendMode& blendMode = BlendMode::kBlendModeNormal);

    void Emit(const std::string& name, const Transform& transform, uint32_t count, const EmitterParam& param);

    // set
    void SetDefaultCamera(Camera* camera) { this->camera_ = camera; }
    void SetGroupScrollSpeed(const std::string& name, const Vector2& speed);

    CPUParticleManager(CPUParticleManager&) = delete;
    CPUParticleManager& operator=(CPUParticleManager&) = delete;

private:
    friend struct std::default_delete<CPUParticleManager>;
    ~CPUParticleManager() = default;

private:
    SrvManager* srvManager_ = nullptr;
    DirectXCommon* dxCommon_ = nullptr;
    WinApp* winApp_ = nullptr;

    Camera* camera_ = nullptr;

    ModelData model_;

    static std::unique_ptr<CPUParticleManager> instance_;
    const uint32_t kMaxInstanceCount = 10000;

    bool useBillboard_ = false;

    void RootSignatureInitialize(DirectXCommon* dxcommon);
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    VertexData* vertexData_ = nullptr;

    std::unordered_map<std::string, ParticleGroup> particleGroups_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    std::array<Microsoft::WRL::ComPtr<ID3D12PipelineState>, static_cast<size_t>(BlendMode::kCount)> graphicsPipelineStates_;

    std::mt19937 randomEngine_;
};
}