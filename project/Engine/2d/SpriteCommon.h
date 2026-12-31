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

    /// <summary>
    /// passkeyを受け取るコンストラクタ
    /// </summary>
    explicit SpriteCommon(ConstructorKey) { }

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>SpriteCommonのインスタンス</returns>
    static SpriteCommon* GetInstance();

    /// <summary>
    /// スプライト共通リソースを初期化する
    /// </summary>
    /// <param name="dxcommon">DirectXCommonへのポインタ</param>
    void Initialize(DirectXCommon* dxcommon);

    /// <summary>
    /// 保持しているDirectXCommonを取得する
    /// </summary>
    /// <returns>DirectXCommonへのポインタ</returns>
    DirectXCommon* GetDxCommon() const { return dxCommon_; }

    /// <summary>
    /// スプライト描画前の共通設定をコマンドリストへ反映する
    /// </summary>
    void PrepareSpriteDraw();

    SpriteCommon(const SpriteCommon&) = delete;
    SpriteCommon& operator=(const SpriteCommon&) = delete;

private:
    friend struct std::default_delete<SpriteCommon>;

    ~SpriteCommon() = default;

private:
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

    DirectXCommon* dxCommon_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_ = nullptr;
};
}