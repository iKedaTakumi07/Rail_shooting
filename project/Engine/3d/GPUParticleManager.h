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
    // --- グループ識別・描画設定 ---
    std::string name;
    std::string textureFilePath;
    uint32_t textureIndex = 0;
    BlendMode blendMode = kBlendModeAdd;
    ParticleMeshType meshType = ParticleMeshType::kPlane;
    Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };
    int32_t useClampSampler = 0;
    bool useBillboard = true;

    // --- マテリアルリソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
    ParticleMaterial* mappedMaterialData = nullptr;

    // --- パーティクル・フリーリストリソース ---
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

    // --- コンストラクタ / シングルトン管理 ---
    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit GPUParticleManager(ConstructorKey) { }

    GPUParticleManager(GPUParticleManager&) = delete;
    GPUParticleManager& operator=(GPUParticleManager&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>GPUParticleManagerのインスタンス</returns>
    static GPUParticleManager* GetInstance();

    // --- ライフサイクル ---
    /// <summary>
    /// 各種グラフィックス/コンピュートパイプラインおよび共通リソースを初期化する
    /// </summary>
    /// <param name="DirectXCollision">DirectXCommonへのポインタ</param>
    /// <param name="srvManager">SrvManagerへのポインタ</param>
    void Initialize(DirectXCommon* DirectXCollision, SrvManager* srvManager);

    /// <summary>
    /// エミッターの射出制御、ビュー情報転送、および射出・更新Compute Shaderを実行する
    /// </summary>
    void Update();

    /// <summary>
    /// 全パーティクルグループをインスタンシング描画する
    /// </summary>
    void Draw();

    // --- グループ管理 ---
    /// <summary>
    /// 新しいGPUパーティクルグループを作成する
    /// </summary>
    /// <param name="groupName">グループ名</param>
    /// <param name="textureFilePath">テクスチャのファイルパス</param>
    /// <param name="meshType">使用するメッシュ形状</param>
    /// <param name="blendMode">描画時のブレンドモード</param>
    /// <param name="color">基本カラー</param>
    void CreateParticleGroup(
        const std::string& groupName,
        const std::string& textureFilePath,
        ParticleMeshType meshType = ParticleMeshType::kPlane,
        BlendMode blendMode = kBlendModeAdd,
        const Vector4& color = { 1.0f, 1.0f, 1.0f, 1.0f },
        bool useBillboard = true);

    /// <summary>
    /// 全パーティクルグループおよびエミッターを解放予約へ移してクリアする
    /// </summary>
    void ParticleGroupClrea();

    // --- エミッター生成・トリガー制御 ---
    /// <summary>
    /// 指定したグループへ紐づくエミッターを追加する
    /// </summary>
    /// <param name="groupName">対象のパーティクルグループ名</param>
    /// <param name="position">エミッターの初期位置</param>
    /// <param name="radius">射出半径</param>
    /// <param name="count">1回あたりの射出数</param>
    /// <param name="frequency">射出間隔（秒）</param>
    /// <param name="particleLifeTime">パーティクルの寿命（秒）</param>
    /// <param name="gravity">重力ベクトル</param>
    /// <param name="acceleration">加速度ベクトル</param>
    /// <param name="airResistance">空気抵抗</param>
    /// <returns>追加されたエミッターのインデックス</returns>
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

    /// <summary>
    /// 1回限りの即時単発射出を実行する（duration = 0.0f のショートカット）
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="count">射出個数（0の場合は既存設定値を維持）</param>
    void TriggerOneShot(size_t emitterIndex, uint32_t count = 0);

    /// <summary>
    /// 指定した時間だけ継続してパーティクルを射出する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="duration">持続時間（秒）</param>
    /// <param name="count">1回あたりの射出個数（0の場合は既存設定値を維持）</param>
    void TriggerEmitForDuration(size_t emitterIndex, float duration, uint32_t count = 0);

    // --- Getter ---
    /// <summary>
    /// 指定インデックスのエミッターデータポインタを取得する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <returns>エミッターデータへのポインタ（範囲外時は nullptr）</returns>
    EmitterSphereData* GetEmitterData(size_t emitterIndex)
    {
        if (emitterIndex < emitters_.size()) {
            return emitters_[emitterIndex].mappedData;
        }
        return nullptr;
    }

    // --- Setter ---
    /// <summary>
    /// 描画に使用するデフォルトカメラを設定する
    /// </summary>
    /// <param name="camera">カメラへのポインタ</param>
    void SetDefaultCamera(Camera* camera) { this->camera_ = camera; }

    /// <summary>
    /// エミッターの自動射出フラグを設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="autoEmit">自動射出を有効にする場合は true</param>
    void SetEmitterAutoEmit(size_t emitterIndex, bool autoEmit);

    /// <summary>
    /// エミッターの位置を設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="position">新しい座標</param>
    void SetEmitterPosition(size_t emitterIndex, const Vector3& position);

    /// <summary>
    /// エミッターの物理パラメータを設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="gravity">重力ベクトル</param>
    /// <param name="accel">加速度ベクトル</param>
    /// <param name="drag">空気抵抗</param>
    void SetEmitterPhysics(size_t emitterIndex, const Vector3& gravity, const Vector3& accel, float drag);

    /// <summary>
    /// エミッターから発生するパーティクルの寿命を設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="lifeTime">寿命（秒）</param>
    void SetEmitterParticleLifeTime(size_t emitterIndex, float lifeTime);

    /// <summary>
    /// エミッターの1回あたりの射出個数を設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="count">射出個数</param>
    void SetEmitterCount(size_t emitterIndex, uint32_t count);

    /// <summary>
    /// エミッターの射出間隔を設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="frequency">射出間隔（秒）</param>
    void SetEmitterFrequency(size_t emitterIndex, float frequency);

    /// <summary>
    /// エミッターから射出されるパーティクルの速度範囲を設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="minSpeed">最小スピード</param>
    /// <param name="maxSpeed">最大スピード</param>
    /// <param name="minVel">最小方向ベクトル</param>
    /// <param name="maxVel">最大方向ベクトル</param>
    void SetEmitterSpeedRange(size_t emitterIndex, float minSpeed, float maxSpeed, const Vector3& minVel, const Vector3& maxVel);

    /// <summary>
    /// エミッターから射出されるパーティクルのスケール範囲を設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="minStartScale">最小開始スケール</param>
    /// <param name="maxStartScale">最大開始スケール</param>
    /// <param name="minEndScale">最小終了スケール</param>
    /// <param name="maxEndScale">最大終了スケール</param>
    void SetEmitterScaleRange(size_t emitterIndex, const Vector3& minStartScale, const Vector3& maxStartScale, const Vector3& minEndScale, const Vector3& maxEndScale);

    /// <summary>
    /// エミッターの射出範囲ボックスおよび射出形状タイプを設定する
    /// </summary>
    /// <param name="emitterIndex">エミッターのインデックス</param>
    /// <param name="minOffset">最小オフセット</param>
    /// <param name="maxOffset">最大オフセット</param>
    /// <param name="emitType">射出形状タイプ</param>
    void SetEmitterEmitBox(size_t emitterIndex, const Vector3& minOffset, const Vector3& maxOffset, int32_t emitType = 1);

    // --- Compute Shader 実行 ---
    /// <summary>
    /// パーティクル初期化用Compute Shaderのパイプラインを設定する
    /// </summary>
    void PrepareCSInitialize();

    /// <summary>
    /// 指定グループのパーティクルバッファをCompute Shaderで初期化する
    /// </summary>
    /// <param name="group">初期化対象のパーティクルグループ</param>
    void CSInitialize(GPUParticleGroup& group);

    /// <summary>
    /// パーティクル射出用Compute Shaderのパイプラインを設定する
    /// </summary>
    void PrepareCSEmit();

    /// <summary>
    /// アクティブなエミッターに対して射出用Compute Shaderを実行する
    /// </summary>
    void CSEmit();

    /// <summary>
    /// パーティクル更新用Compute Shaderのパイプラインを設定する
    /// </summary>
    void PrepareCSUpdate();

    /// <summary>
    /// 全グループに対して更新用Compute Shaderを実行する
    /// </summary>
    void CSUpdate();

private:
    friend struct std::default_delete<GPUParticleManager>;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~GPUParticleManager() = default;

    // --- 内部パイプライン・リソース初期化 ---
    /// <summary>
    /// グラフィックス描画用のルートシグネチャを初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void RootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 各ブレンドモード用のグラフィックスパイプラインを初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 初期化用Compute Shaderのルートシグネチャを初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void CSRootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 初期化用Compute Shaderのパイプラインステートを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void CSPipelineInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 射出用Compute Shaderのルートシグネチャを初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void CSEmitRootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 射出用Compute Shaderのパイプラインステートを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void CSEmitPipelineInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 更新用Compute Shaderのルートシグネチャを初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void CSUpdateRootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 更新用Compute Shaderのパイプラインステートを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void CSUpdatePipelineInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 各形状メッシュおよび共通定数バッファリソースを初期化する
    /// </summary>
    void ResourceInitialize();

private:
    // --- シングルトン ---
    static std::unique_ptr<GPUParticleManager> instance_;

    // --- 外部システム参照 ---
    SrvManager* srvManager_ = nullptr;
    DirectXCommon* dxCommon_ = nullptr;
    WinApp* winApp_ = nullptr;
    Camera* camera_ = nullptr;

    // --- グラフィックスパイプラインリソース ---
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    std::array<Microsoft::WRL::ComPtr<ID3D12PipelineState>, static_cast<size_t>(BlendMode::kCount)> graphicsPipelineStates_;

    // --- Compute Shader パイプラインリソース ---
    Microsoft::WRL::ComPtr<ID3D12RootSignature> csInitRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> csInitPipelineState_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> csEmitRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> csEmitPipelineState_;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> csUpdateRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> csUpdatePipelineState_;

    // --- 共通バッファ・頂点リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> perViewResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> randomResource_;
    PreFrame* PreFrameData_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    VertexData* vertexData_ = nullptr;
    uint32_t instancingSrvIndex_ = 0;
    uint32_t textureSrvIndex_ = 0;

    // --- 管理コンテナ ---
    std::unordered_map<std::string, GPUParticleGroup> groups_;
    std::vector<GPUEmitterInstance> emitters_;
    std::unordered_map<ParticleMeshType, std::unique_ptr<IParticleMesh>> meshes_;
    std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> deferredReleaseResources_;
};
}