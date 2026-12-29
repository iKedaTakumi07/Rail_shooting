#pragma once
#include "../../base/DirectXCommon.h"
#include <d3d12.h>
#include <memory>
#include <wrl.h>

namespace MyEngine {
class Camera;

/**
 * @brief スカイボックス描画の共通設定・リソースを管理するシングルトンクラス
 *
 * ルートシグネチャおよびグラフィックスパイプラインステートを生成・保持し、
 * スカイボックス描画前の共通設定（PSO・ルートシグネチャ・プリミティブトポロジ）を行う。
 */
class SkyBoxCommon {
public:
    /**
     * @brief SkyBoxCommonのコンストラクタ呼び出しをクラス内部に制限するための鍵クラス
     */
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class SkyBoxCommon;
    };

    // passkeyを受け取るコンストラクタ
    explicit SkyBoxCommon(ConstructorKey) { }

    // Singleton 取得
    static SkyBoxCommon* GetInstance();

    // 初期化
    void Initialize(DirectXCommon* dxcommon);

    // 共通描画設定
    void PrepareObjectDraw();

    // get
    DirectXCommon* GetDxCommon() const { return dxCommon_; }
    Camera* GetDefaultCamera() const { return defaultCamera_; }

    // set
    void SetDefaultCamera(Camera* camera) { this->defaultCamera_ = camera; }

    // コピー禁止
    SkyBoxCommon(const SkyBoxCommon&) = delete;
    SkyBoxCommon& operator=(const SkyBoxCommon&) = delete;

private:
    friend struct std::default_delete<SkyBoxCommon>;

    // コンストラクタ・デストラクタは private
    // SkyBoxCommon() = default;
    ~SkyBoxCommon() = default;

private:
    Camera* defaultCamera_ = nullptr;

    // ルートシグネチャの作成
    void RootSignatureInitialize(DirectXCommon* dxcommon);

    // グラフィックスパイプラインの生成
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

    DirectXCommon* dxCommon_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_ = nullptr;
};
}