#pragma once
#include "../base/Math.h"
#include "IParticleMesh.h"
#include <d3d12.h>
#include <list>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <wrl.h>

namespace MyEngine {
class DirectXCommon;
class SrvManager;
class Camera;
class WinApp;

/**
 * @brief GPUパーティクルの描画グループ情報を保持する構造体
 *
 * テクスチャ・ブレンドモード・メッシュ種別・カラー設定のほか、
 * マテリアル/パーティクル/フリーリストの各GPUリソースとSRVインデックスを管理する。
 */
struct GPUParticleGroup {
    std::string name;
    std::string textureFilePath;
    uint32_t textureIndex = 0;
    BlendMode blendMode = kBlendModeAdd;
    ParticleMeshType meshType = ParticleMeshType::kPlane;
    Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
    int32_t useClampSampler = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
    ParticleMaterial* mappedMaterialData = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> particleResource;
    Microsoft::WRL::ComPtr<ID3D12Resource> freeCounterResource;
    Microsoft::WRL::ComPtr<ID3D12Resource> freeListResource;
    uint32_t instancingSrvIndex = 0;
    uint32_t maxParticles = 1024;
};

/**
 * @brief Compute Shaderを用いてGPUパーティクルの初期化・射出・更新・描画を行うシングルトンクラス
 *
 * パーティクルグループとエミッターを管理し、各Compute/Graphicsパイプラインを通じて
 * 大量パーティクルの並列処理とインスタンシング描画を行う。
 */
class GPUParticleManager {
public:
    /**
     * @brief GPUParticleManagerのコンストラクタ呼び出しをクラス内部に制限するための鍵クラス
     */
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class GPUParticleManager;
    };

    // passkeyを受け取るコンストラクタ
    explicit GPUParticleManager(ConstructorKey) { }

    static GPUParticleManager* GetInstance();

    // 初期化
    void Initialize(DirectXCommon* DirectXCollision, SrvManager* srvManager);

    void Update();

    void Draw();

    // set
    void SetDefaultCamera(Camera* camera) { this->camera_ = camera; }
    void ParticleGroupClrea(); // 全削除

    // パーティクルグループの作成
    void CreateParticleGroup(
        const std::string& groupName,
        const std::string& textureFilePath,
        ParticleMeshType meshType = ParticleMeshType::kPlane,
        BlendMode blendMode = kBlendModeAdd,
        const Vector4& color = { 1.0f, 1.0f, 1.0f, 1.0f });

    // 指定したグループからエミッターを追加。
    size_t AddEmitter(
        const std::string& groupName,
        const Vector3& position,
        float radius,
        uint32_t count,
        float frequency,
        float particleLifeTime = 2.0f,
        const Vector3& gravity = { 0.0f, -9.8f, 0.0f },
        const Vector3& acceleration = { 0.0f, 0.0f, 0.0f },
        float airResistance = 0.1f);

    void SetEmitterAutoEmit(size_t emitterIndex, bool autoEmit); // autoにするかどうか

    /// <summary>
    /// 1回限りの即時単発射出 (duration = 0.0f のショートカット)
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="count">射出個数 (0の場合は既存設定値を維持)</param>
    void TriggerOneShot(size_t emitterIndex, uint32_t count = 0);

    /// <summary>
    /// 1回限りの即時射出
    /// </summary>
    /// <param name="emitterIndex">Textureの番号</param>
    /// <param name="duration">持続時間</param>
    /// <param name="count">個数</param>
    void TriggerEmitForDuration(size_t emitterIndex, float duration, uint32_t count = 0);

    EmitterSphereData* GetEmitterData(size_t emitterIndex)
    {
        if (emitterIndex < emitters_.size()) {
            return emitters_[emitterIndex].mappedData;
        }
        return nullptr;
    }

    void SetEmitterPosition(size_t emitterIndex, const Vector3& position);
    void SetEmitterPhysics(size_t emitterIndex, const Vector3& gravity, const Vector3& accel, float drag);
    void SetEmitterParticleLifeTime(size_t emitterIndex, float lifeTime);
    void SetEmitterCount(size_t emitterIndex, uint32_t count);

    // ブレーキ・ブースト等の変速表現用動的パラメータ更新
    void SetEmitterFrequency(size_t emitterIndex, float frequency);
    void SetEmitterSpeedRange(size_t emitterIndex, float minSpeed, float maxSpeed, const Vector3& minVel, const Vector3& maxVel);
    void SetEmitterScaleRange(size_t emitterIndex, const Vector3& minStartScale, const Vector3& maxStartScale, const Vector3& minEndScale, const Vector3& maxEndScale);
    void SetEmitterEmitBox(size_t emitterIndex, const Vector3& minOffset, const Vector3& maxOffset, int32_t emitType = 1);

    // CSInitialize
    void PrepareCSInitialize();
    void CSInitialize(GPUParticleGroup& group);

    // CSEmit
    void PrepareCSEmit();
    void CSEmit();

    // CSUpdate
    void PrepareCSUpdate();
    void CSUpdate();

    GPUParticleManager(GPUParticleManager&) = delete;
    GPUParticleManager& operator=(GPUParticleManager&) = delete;

private:
    friend struct std::default_delete<GPUParticleManager>;
    ~GPUParticleManager() = default;

private:
    void RootSignatureInitialize(DirectXCommon* dxcommon);
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

    // CS初期化用パイプライン
    void CSRootSignatureInitialize(DirectXCommon* dxcommon);
    void CSPipelineInitialize(DirectXCommon* dxcommon);

    // CS射出用パイプライン
    void CSEmitRootSignatureInitialize(DirectXCommon* dxcommon);
    void CSEmitPipelineInitialize(DirectXCommon* dxcommon);

    // CS更新用パイプライン
    void CSUpdateRootSignatureInitialize(DirectXCommon* dxcommon);
    void CSUpdatePipelineInitialize(DirectXCommon* dxcommon);

    void ResourceInitialize();

private:
    SrvManager* srvManager_ = nullptr;
    DirectXCommon* dxCommon_ = nullptr;
    WinApp* winApp_ = nullptr;
    Camera* camera_ = nullptr;

    // 各リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> perViewResource_;

    uint32_t instancingSrvIndex_ = 0;
    uint32_t textureSrvIndex_ = 0;

    // IA
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    VertexData* vertexData_ = nullptr;

    // コンテナ
    std::unordered_map<std::string, GPUParticleGroup> groups_;
    std::vector<GPUEmitterInstance> emitters_;

    std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> deferredReleaseResources_;
    std::unordered_map<ParticleMeshType, std::unique_ptr<IParticleMesh>> meshes_; // メッシュコンテナ (Plane, Ring, Cylinder)

    // ブレンドモード
    std::array<Microsoft::WRL::ComPtr<ID3D12PipelineState>, static_cast<size_t>(BlendMode::kCount)> graphicsPipelineStates_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;

    // 初期化用CS
    Microsoft::WRL::ComPtr<ID3D12RootSignature> csInitRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> csInitPipelineState_;

    // 射出用CS
    Microsoft::WRL::ComPtr<ID3D12RootSignature> csEmitRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> csEmitPipelineState_;

    // 更新用CS
    Microsoft::WRL::ComPtr<ID3D12RootSignature> csUpdateRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> csUpdatePipelineState_;

    // random
    Microsoft::WRL::ComPtr<ID3D12Resource> randomResource_;
    PreFrame* PreFrameData_ = nullptr;

    static std::unique_ptr<GPUParticleManager> instance_;
};
}