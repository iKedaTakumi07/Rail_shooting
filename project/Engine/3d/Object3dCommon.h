#pragma once
#include "../base/DirectXCommon.h"
#include "../base/TextureManager.h"
#include <memory>
#include <vector>

namespace MyEngine {
class Camera;

/**
 * @brief 3Dオブジェクト描画の共通設定・パイプラインを管理するシングルトンクラス
 *
 * 通常モデル・スキンモデル・Compute Shader・デバッグ用ライン描画それぞれの
 * ルートシグネチャおよびパイプラインステートを生成・保持し、描画前の共通設定を行う。
 */
class Object3dCommon {
public:
    /**
     * @brief Object3dCommonのコンストラクタ呼び出しをクラス内部に制限するための鍵クラス
     */
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class Object3dCommon;
    };

    // --- コンストラクタ / シングルトン管理 ---
    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit Object3dCommon(ConstructorKey) { }

    Object3dCommon(const Object3dCommon&) = delete;
    Object3dCommon& operator=(const Object3dCommon&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>Object3dCommonのインスタンス</returns>
    static Object3dCommon* GetInstance();

    // --- ライフサイクル ---
    /// <summary>
    /// 通常描画・スキン描画・CS・デバッグライン用の各パイプラインを初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    /// <param name="srvManager">SrvManagerへのポインタ</param>
    void Initialize(DirectXCommon* dxcommon, SrvManager* srvManager);

    // --- 描画前準備 / 描画 ---
    /// <summary>
    /// 通常3Dオブジェクト描画用のルートシグネチャ・PSO・トポロジを設定する
    /// </summary>
    void PrepareObjectDraw();

    /// <summary>
    /// スキンモデル描画用のルートシグネチャ・PSO・トポロジを設定する
    /// </summary>
    void PrepareSkinObjectDraw();

    /// <summary>
    /// Compute Shaderスキニング用のルートシグネチャ・PSOを設定する
    /// </summary>
    void PrepareCSObjectDraw();

#ifdef USE_IMGUI
    /// <summary>
    /// デバッグ用ライン描画用のルートシグネチャ・PSO・トポロジを設定する
    /// </summary>
    void PreLineObjectDraw();

    /// <summary>
    /// デバッグ用の線描画を一括実行する（フレームワーク層）
    /// </summary>
    /// <param name="lineVertices">描画する線の頂点リスト（Vector4: x,y,z,1.0f）</param>
    /// <param name="camera">使用するカメラ</param>
    void DrawLines(const std::vector<Vector4>& lineVertices, Camera* camera);
#endif

    // --- Getter ---
    /// <summary>
    /// 保持しているDirectXCommonを取得する
    /// </summary>
    /// <returns>DirectXCommonへのポインタ</returns>
    DirectXCommon* GetDxCommon() const { return dxCommon_; }

    /// <summary>
    /// 保持しているSrvManagerを取得する
    /// </summary>
    /// <returns>SrvManagerへのポインタ</returns>
    SrvManager* GetSrvManager() const { return srvManager_; }

    /// <summary>
    /// デフォルトカメラを取得する
    /// </summary>
    /// <returns>Cameraへのポインタ</returns>
    Camera* GetDefaultCamera() const { return defaultCamera_; }

    // --- Setter ---
    /// <summary>
    /// 描画に使用するデフォルトカメラを設定する
    /// </summary>
    /// <param name="camera">Cameraへのポインタ</param>
    void SetDefaultCamera(Camera* camera) { this->defaultCamera_ = camera; }

private:
    friend struct std::default_delete<Object3dCommon>;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~Object3dCommon() = default;

    // --- 内部パイプライン初期化関数 ---
    /// <summary>
    /// 通常描画用ルートシグネチャを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void RootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 通常描画用グラフィックスパイプラインを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// スキンモデル描画用ルートシグネチャを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void SkinRootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// スキンモデル描画用グラフィックスパイプラインを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void SkinPipelineInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// スキニングCompute Shader用ルートシグネチャを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void CSRootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// スキニングCompute Shader用パイプラインステートを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void CSPipelineInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// デバッグ用ライン描画パイプラインを生成する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void LinePipelineInitialize(DirectXCommon* dxcommon);

private:
    // --- 外部システム参照 ---
    DirectXCommon* dxCommon_ = nullptr;
    SrvManager* srvManager_ = nullptr;
    Camera* defaultCamera_ = nullptr;

    // --- 通常描画パイプライン ---
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_ = nullptr;

    // --- スキンモデルパイプライン ---
    Microsoft::WRL::ComPtr<ID3D12RootSignature> skinRootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> skinPipelineState_ = nullptr;

    // --- Compute Shader パイプライン ---
    Microsoft::WRL::ComPtr<ID3D12RootSignature> csRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> csPipelineState_;

    // --- デバッグライン描画パイプライン・リソース ---
    Microsoft::WRL::ComPtr<ID3D12RootSignature> lineRootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> linePipelineState_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> lineVertexBuffer_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW lineVertexBufferView_ { };
    UINT lineVertexBufferSize_ = 0;
    Microsoft::WRL::ComPtr<ID3D12Resource> lineWvpResource_ = nullptr;
    Matrix4x4* lineWvpData_ = nullptr;
};
}