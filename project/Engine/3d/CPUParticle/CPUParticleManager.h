#pragma once
#include "../../base/Math.h"
#include "../IParticleMesh.h"
#include <d3d12.h>
#include <list>
#include <memory>
#include <numbers>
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
 * @brief パーティクル発生時の各種パラメータを保持する構造体
 *
 * スケール・回転・速度・開始色/終了色・寿命の最小値および最大値や、
 * 無限寿命フラグを管理する。固定値設定用のセッターも備える。
 */
struct EmitterParam {
    // --- Setter（固定値設定用） ---
    /// <summary>
    /// 開始スケールを固定値で設定する
    /// </summary>
    /// <param name="scale">スケール</param>
    void SetScale(const Vector3& scale) { minScale = maxScale = scale; }

    /// <summary>
    /// 終了スケールを固定値で設定する
    /// </summary>
    /// <param name="scale">終了スケール</param>
    void SetEndScale(const Vector3& scale) { minEndScale = maxEndScale = scale; }

    /// <summary>
    /// 回転角を固定値で設定する
    /// </summary>
    /// <param name="rotate">回転角（ラジアン）</param>
    void SetRotate(const Vector3& rotate) { minRotate = maxRotate = rotate; }

    /// <summary>
    /// 速度を固定値で設定する
    /// </summary>
    /// <param name="velocity">速度ベクトル</param>
    void SetVelocity(const Vector3& velocity) { minVelocity = maxVelocity = velocity; }

    /// <summary>
    /// 開始色を固定値で設定する
    /// </summary>
    /// <param name="color">RGBAカラー</param>
    void SetStartColor(const Vector4& color) { minStartColor = maxStartColor = color; }

    /// <summary>
    /// 終了色を固定値で設定する
    /// </summary>
    /// <param name="color">RGBAカラー</param>
    void SetEndColor(const Vector4& color) { minEndColor = maxEndColor = color; }

    /// <summary>
    /// 寿命を固定値で設定する
    /// </summary>
    /// <param name="lifeTime">寿命（秒）</param>
    void SetLifeTime(float lifeTime) { minLifeTime = maxLifeTime = lifeTime; }

    // --- メンバ変数（スケール） ---
    Vector3 minScale = { 1.0f, 1.0f, 1.0f };
    Vector3 maxScale = { 1.0f, 1.0f, 1.0f };
    Vector3 minEndScale = { 1.0f, 1.0f, 1.0f };
    Vector3 maxEndScale = { 1.0f, 1.0f, 1.0f };

    // --- メンバ変数（回転・速度） ---
    Vector3 minRotate = { 0.0f, 0.0f, 0.0f };
    Vector3 maxRotate = { 0.0f, 0.0f, 0.0f };
    Vector3 minVelocity = { -1.0f, -1.0f, -1.0f };
    Vector3 maxVelocity = { 1.0f, 1.0f, 1.0f };

    // --- メンバ変数（色グラデーション） ---
    Vector4 minStartColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vector4 maxStartColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vector4 minEndColor = { 1.0f, 1.0f, 1.0f, 1.0f };
    Vector4 maxEndColor = { 1.0f, 1.0f, 1.0f, 1.0f };

    // --- メンバ変数（寿命） ---
    float minLifeTime = 1.0f;
    float maxLifeTime = 2.0f;
    bool isInfinite = false; // パーティクルを消滅させないかどうか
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

    /**
     * @brief 同一設定（メッシュ・テクスチャ・ブレンドモード）で描画するパーティクルグループ構造体
     *
     * パーティクルのリスト、マテリアル、インスタンシング用バッファ/SRV、
     * メッシュデータ、およびUVスクロール状態を保持する。
     */
    struct ParticleGroup {
        // マテリアル・メッシュ設定
        MaterialData material;
        std::unique_ptr<IParticleMesh> mesh;
        ParticleMeshType meshType = ParticleMeshType::kPlane;
        BlendMode blendMode = BlendMode::kBlendModeNormal;

        // パーティクル実体・インスタンス情報
        std::list<CPUParticle> particles;
        uint32_t instanceCount = 0;

        // GPUリソース・SRVインデックス
        Microsoft::WRL::ComPtr<ID3D12Resource> instancingResource;
        Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;
        uint32_t textureSrvIndex = 0;
        uint32_t instancingSrvIndex = 0;

        // UVスクロール制御
        Vector2 uvScrollSpeed = { 0.0f, 0.0f }; // 1秒あたりの移動量
        Vector2 uvOffset = { 0.0f, 0.0f }; // 現在の累積スクロール量
    };

    // --- コンストラクタ / シングルトン管理 ---
    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit CPUParticleManager(ConstructorKey) { }

    CPUParticleManager(CPUParticleManager&) = delete;
    CPUParticleManager& operator=(CPUParticleManager&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>CPUParticleManagerのインスタンス</returns>
    static CPUParticleManager* GetInstance();

    // --- ライフサイクル ---
    /// <summary>
    /// ランダムエンジンおよびグラフィックスパイプラインを初期化する
    /// </summary>
    /// <param name="dxCommon">DirectXCommonへのポインタ</param>
    /// <param name="srvManager">SrvManagerへのポインタ</param>
    void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);

    /// <summary>
    /// 終了処理を行う
    /// </summary>
    void Finalize();

    /// <summary>
    /// 全パーティクルグループの移動・寿命・補間およびGPUバッファを更新する
    /// </summary>
    void Update();

    /// <summary>
    /// 全パーティクルグループをインスタンシング描画する
    /// </summary>
    void Draw();

    // --- パーティクル操作 ---
    /// <summary>
    /// 新しいパーティクルグループを作成する
    /// </summary>
    /// <param name="name">グループ名（重複時は無視）</param>
    /// <param name="textureFilePath">使用するテクスチャのファイルパス</param>
    /// <param name="meshType">使用するメッシュ形状</param>
    /// <param name="blendMode">描画時のブレンドモード</param>
    void CreateParticleGroup(const std::string& name, const std::string& textureFilePath, const ParticleMeshType& meshType, const BlendMode& blendMode = BlendMode::kBlendModeNormal);

    /// <summary>
    /// 指定したグループにパーティクルを発生させる
    /// </summary>
    /// <param name="name">発生対象のグループ名</param>
    /// <param name="transform">発生基準のトランスフォーム</param>
    /// <param name="count">発生させる個数</param>
    /// <param name="param">発生パラメータ</param>
    void Emit(const std::string& name, const Transform& transform, uint32_t count, const EmitterParam& param);

    // --- Setter ---
    /// <summary>
    /// 描画に使用するデフォルトカメラを設定する
    /// </summary>
    /// <param name="camera">カメラへのポインタ</param>
    void SetDefaultCamera(Camera* camera) { this->camera_ = camera; }

    /// <summary>
    /// 指定グループのUVスクロール速度を設定する
    /// </summary>
    /// <param name="name">対象のグループ名</param>
    /// <param name="speed">1秒あたりのUV移動量</param>
    void SetGroupScrollSpeed(const std::string& name, const Vector2& speed);

private:
    friend struct std::default_delete<CPUParticleManager>;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~CPUParticleManager() = default;

    // --- 内部初期化関数 ---
    /// <summary>
    /// ルートシグネチャを作成・初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void RootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 各ブレンドモード用のグラフィックスパイプラインを生成・初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

private:
    // --- シングルトン / 定数 ---
    static std::unique_ptr<CPUParticleManager> instance_;
    const uint32_t kMaxInstanceCount = 10000;

    // --- 外部システム参照 ---
    SrvManager* srvManager_ = nullptr;
    DirectXCommon* dxCommon_ = nullptr;
    WinApp* winApp_ = nullptr;
    Camera* camera_ = nullptr;

    // --- DirectXパイプラインリソース ---
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_;
    std::array<Microsoft::WRL::ComPtr<ID3D12PipelineState>, static_cast<size_t>(BlendMode::kCount)> graphicsPipelineStates_;

    // --- 頂点・モデルリソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    VertexData* vertexData_ = nullptr;
    ModelData model_;

    // --- パーティクル管理データ ---
    std::unordered_map<std::string, ParticleGroup> particleGroups_;
    std::mt19937 randomEngine_;
    bool useBillboard_ = false;
};
}