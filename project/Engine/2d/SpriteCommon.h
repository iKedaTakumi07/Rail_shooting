#pragma once
#include "../base/DirectXCommon.h"
#include "wrl.h"
#include <memory>

namespace MyEngine {
/**
 * @brief スプライト描画の共通設定・リソースを管理するシングルトンクラス
 *
 * ルートシグネチャおよびグラフィックスパイプラインステートを生成・保持し、
 * スプライト描画前の共通設定（PSO・ルートシグネチャ・プリミティブトポロジ）を行う。
 */
class SpriteCommon {
public:
    /**
     * @brief SpriteCommonのコンストラクタ呼び出しをクラス内部に制限するための鍵クラス
     */
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class SpriteCommon;
    };

    // passkeyを受け取るコンストラクタ
    explicit SpriteCommon(ConstructorKey) { }
    // Singleton 取得
    static SpriteCommon* GetInstance();

    // 初期化
    void Initialize(DirectXCommon* dxcommon);

    DirectXCommon* GetDxCommon() const { return dxCommon_; }

    // 共通描画設定
    void PrepareSpriteDraw();

    SpriteCommon(const SpriteCommon&) = delete;
    SpriteCommon& operator=(const SpriteCommon&) = delete;

private:
    friend struct std::default_delete<SpriteCommon>;

    // SpriteCommon() = default;
    ~SpriteCommon() = default;

private:
    // ルートシグネチャの作成
    void RootSignatureInitialize(DirectXCommon* dxcommon);

    // グラフィックスパイプラインの生成
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

    DirectXCommon* dxCommon_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_ = nullptr;
};
}