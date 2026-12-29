#pragma once
#include "../base/DirectXCommon.h"
#include "../base/TextureManager.h"
#include <memory>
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

    // passkeyを受け取るコンストラクタ
    explicit Object3dCommon(ConstructorKey) { }

    // Singleton 取得
    static Object3dCommon* GetInstance();

    // 初期化
    void Initialize(DirectXCommon* dxcommon, SrvManager* srvManager);

    // 共通描画設定
    void PrepareObjectDraw();
    // スキンモデル用
    void PrepareSkinObjectDraw();
    // CS
    void PrepareCSObjectDraw();
#ifdef USE_IMGUI
    void PreLineObjectDraw();

    /// <summary>
    /// デバッグ用の線描画を一括実行する（フレームワーク層）
    /// </summary>
    /// <param name="lineVertices">描画する線の頂点リスト（Vector4: x,y,z,1.0f）</param>
    /// <param name="camera">使用するカメラ</param>
    void DrawLines(const std::vector<Vector4>& lineVertices, Camera* camera);
#endif // USE_IMGUI

    // get
    DirectXCommon* GetDxCommon() const { return dxCommon_; }
    SrvManager* GetSrvManager() const { return srvManager_; }
    Camera* GetDefaultCamera() const { return defaultCamera_; }

    // set
    void SetDefaultCamera(Camera* camera) { this->defaultCamera_ = camera; }

    // コピー禁止
    Object3dCommon(const Object3dCommon&) = delete;
    Object3dCommon& operator=(const Object3dCommon&) = delete;

private:
    friend struct std::default_delete<Object3dCommon>;

    // コンストラクタ・デストラクタは private
    // Object3dCommon() = default;
    ~Object3dCommon() = default;

private:
    Camera* defaultCamera_ = nullptr;
    SrvManager* srvManager_ = nullptr;

    // ルートシグネチャの作成
    void RootSignatureInitialize(DirectXCommon* dxcommon);

    // グラフィックスパイプラインの生成
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

    DirectXCommon* dxCommon_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_ = nullptr;

    // スキンモデル
    void SkinRootSignatureInitialize(DirectXCommon* dxcommon);
    void SkinPipelineInitialize(DirectXCommon* dxcommon);

    Microsoft::WRL::ComPtr<ID3D12RootSignature> skinRootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> skinPipelineState_ = nullptr;

    // Cs用パイプライン
    void CSRootSignatureInitialize(DirectXCommon* dxcommon);
    void CSPipelineInitialize(DirectXCommon* dxcommon);

    Microsoft::WRL::ComPtr<ID3D12RootSignature> csRootSignature_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> csPipelineState_;

    // ラインパイプラインの生成
    void LinePipelineInitialize(DirectXCommon* dxcommon);

    // lineDraw用
    Microsoft::WRL::ComPtr<ID3D12RootSignature> lineRootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> linePipelineState_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> lineVertexBuffer_ = nullptr;
    D3D12_VERTEX_BUFFER_VIEW lineVertexBufferView_ { };
    UINT lineVertexBufferSize_ = 0;

    Microsoft::WRL::ComPtr<ID3D12Resource> lineWvpResource_ = nullptr;
    Matrix4x4* lineWvpData_ = nullptr;
};
}