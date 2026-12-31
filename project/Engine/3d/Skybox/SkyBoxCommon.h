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

    // --- コンストラクタ / シングルトン管理 ---
    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit SkyBoxCommon(ConstructorKey) { }

    SkyBoxCommon(const SkyBoxCommon&) = delete;
    SkyBoxCommon& operator=(const SkyBoxCommon&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>SkyBoxCommonのインスタンス</returns>
    static SkyBoxCommon* GetInstance();

    // --- ライフサイクル / 描画準備 ---
    /// <summary>
    /// スカイボックス共通リソースおよびパイプラインを初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void Initialize(DirectXCommon* dxcommon);

    /// <summary>
    /// スカイボックス描画前の共通設定をコマンドリストへ反映する
    /// </summary>
    void PrepareObjectDraw();

    // --- Getter ---
    /// <summary>
    /// 保持しているDirectXCommonを取得する
    /// </summary>
    /// <returns>DirectXCommonへのポインタ</returns>
    DirectXCommon* GetDxCommon() const { return dxCommon_; }

    /// <summary>
    /// デフォルトカメラを取得する
    /// </summary>
    /// <returns>デフォルトカメラへのポインタ</returns>
    Camera* GetDefaultCamera() const { return defaultCamera_; }

    // --- Setter ---
    /// <summary>
    /// デフォルトカメラを設定する
    /// </summary>
    /// <param name="camera">カメラへのポインタ</param>
    void SetDefaultCamera(Camera* camera) { this->defaultCamera_ = camera; }

private:
    friend struct std::default_delete<SkyBoxCommon>;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~SkyBoxCommon() = default;

    // --- 内部初期化関数 ---
    /// <summary>
    /// ルートシグネチャを作成・初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void RootSignatureInitialize(DirectXCommon* dxcommon);

    /// <summary>
    /// グラフィックスパイプラインステートを生成・初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

private:
    // --- 外部システム参照 ---
    DirectXCommon* dxCommon_ = nullptr;
    Camera* defaultCamera_ = nullptr;

    // --- DirectXパイプラインリソース ---
    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_ = nullptr;
};
}