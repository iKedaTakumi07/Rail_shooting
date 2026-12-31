#pragma once
#include "../base/Math.h"
#include "../externals/DirectXTex/DirectXTex.h"
#include <algorithm>
#include <cstdint>
#include <d3d12.h>
#include <string>
#include <wrl.h>

namespace MyEngine {
class SpriteCommon;
class WinApp;
class TextureManager;

/**
 * @brief 2Dスプライト描画を行うクラス
 *
 * 頂点・インデックス・マテリアル・座標変換行列の各バッファを管理し、
 * 位置・回転・サイズ・アンカーポイント・反転・テクスチャ切り出し・ゲージ表示などの
 * 制御および描画処理を行う。
 */
class Sprite {
public:
    /// <summary>
    /// スプライトの初期化を行う
    /// </summary>
    /// <param name="texturefilePath">使用するテクスチャのファイルパス</param>
    void Initialize(const std::string& texturefilePath);

    /// <summary>
    /// 座標変換行列などの更新処理を行う
    /// </summary>
    void Update();

    /// <summary>
    /// スプライトの描画コマンドを発行する
    /// </summary>
    void Draw();

    /// <summary>
    /// 表示位置を取得する
    /// </summary>
    /// <returns>表示位置（スクリーン座標）</returns>
    const MyEngine::Vector2& GetPosition() const { return position_; }

    /// <summary>
    /// 回転角を取得する
    /// </summary>
    /// <returns>回転角（ラジアン）</returns>
    float GetRotation() const { return rotation_; }

    /// <summary>
    /// 乗算カラーを取得する
    /// </summary>
    /// <returns>RGBAカラー</returns>
    const MyEngine::Vector4& GetColor() const { return materialData_->color; }

    /// <summary>
    /// 描画サイズを取得する
    /// </summary>
    /// <returns>幅と高さのサイズ</returns>
    const MyEngine::Vector2& GetSize() const { return size_; }

    /// <summary>
    /// テクスチャインデックスを取得する
    /// </summary>
    /// <returns>テクスチャインデックス</returns>
    uint32_t GetTextureIndex() const { return textureIndex_; }

    /// <summary>
    /// アンカーポイントを取得する
    /// </summary>
    /// <returns>アンカーポイント（0.0f〜1.0f）</returns>
    const MyEngine::Vector2& GetAnchorPoint() const { return anchorPoint_; }

    /// <summary>
    /// 左右反転フラグを取得する
    /// </summary>
    /// <returns>左右反転している場合は true</returns>
    bool GetIsFlipX() const { return isFlipX_; }

    /// <summary>
    /// 上下反転フラグを取得する
    /// </summary>
    /// <returns>上下反転している場合は true</returns>
    bool GetIsFlipY() const { return isFlipY_; }

    /// <summary>
    /// テクスチャ切り出しの左上座標を取得する
    /// </summary>
    /// <returns>左上座標（ピクセル単位）</returns>
    const MyEngine::Vector2& GetTextureLeftTop() const { return textureLeftTop_; }

    /// <summary>
    /// テクスチャ切り出しサイズを取得する
    /// </summary>
    /// <returns>切り出しサイズ（ピクセル単位）</returns>
    const MyEngine::Vector2& GetTextureSize() const { return textureSize_; }

    /// <summary>
    /// 使用するテクスチャを変更する
    /// </summary>
    /// <param name="textureFilePath">新しいテクスチャのファイルパス</param>
    /// <param name="resetSize">サイズをテクスチャ元サイズにリセットするかどうか</param>
    void SetTexture(const std::string& textureFilePath, bool resetSize = true);

    /// <summary>
    /// 表示位置を設定する
    /// </summary>
    /// <param name="position">表示位置（スクリーン座標）</param>
    void SetPosition(const MyEngine::Vector2& position) { this->position_ = position; }

    /// <summary>
    /// 回転角を設定する
    /// </summary>
    /// <param name="rotation">回転角（ラジアン）</param>
    void SetRotation(float rotation) { this->rotation_ = rotation; }

    /// <summary>
    /// 乗算カラーを設定する
    /// </summary>
    /// <param name="color">RGBAカラー</param>
    void SetColor(const MyEngine::Vector4& color) { materialData_->color = color; }

    /// <summary>
    /// 描画サイズを設定する
    /// </summary>
    /// <param name="size">幅と高さのサイズ</param>
    void SetSize(const MyEngine::Vector2& size) { this->size_ = size; }

    /// <summary>
    /// アンカーポイントを設定し、頂点データを更新する
    /// </summary>
    /// <param name="anchorPoint">アンカーポイント（0.0f〜1.0f）</param>
    void SetAnchorPoint(const MyEngine::Vector2& anchorPoint)
    {
        this->anchorPoint_ = anchorPoint;
        TransferVertices();
    }

    /// <summary>
    /// 左右反転フラグを設定し、頂点データを更新する
    /// </summary>
    /// <param name="isFlipX">左右反転する場合は true</param>
    void SetIsFlipX(bool isFlipX)
    {
        this->isFlipX_ = isFlipX;
        TransferVertices();
    }

    /// <summary>
    /// 上下反転フラグを設定し、頂点データを更新する
    /// </summary>
    /// <param name="isFlipY">上下反転する場合は true</param>
    void SetIsFlipY(bool isFlipY)
    {
        this->isFlipY_ = isFlipY;
        TransferVertices();
    }

    /// <summary>
    /// テクスチャ切り出しの左上座標を設定し、頂点データを更新する
    /// </summary>
    /// <param name="textureLeftTop">左上座標（ピクセル単位）</param>
    void SetTextureLeftTop(const MyEngine::Vector2& textureLeftTop)
    {
        this->textureLeftTop_ = textureLeftTop;
        TransferVertices();
    }

    /// <summary>
    /// テクスチャ切り出しサイズを設定し、頂点データを更新する
    /// </summary>
    /// <param name="textureSize">切り出しサイズ（ピクセル単位）</param>
    void SetTextureSize(const MyEngine::Vector2& textureSize)
    {
        this->textureSize_ = textureSize;
        TransferVertices();
    }

    /// <summary>
    /// 右方向のゲージ表示割合を設定し、頂点データを更新する
    /// </summary>
    /// <param name="rate">表示割合（0.0f〜1.0fにクランプ）</param>
    void SetGaugeRateRight(float rate)
    {
        this->gaugeRateRight_ = std::clamp(rate, 0.0f, 1.0f);
        TransferVertices();
    }

    /// <summary>
    /// 上方向のゲージ表示割合を設定し、頂点データを更新する
    /// </summary>
    /// <param name="rate">表示割合（0.0f〜1.0fにクランプ）</param>
    void SetGaugeRateTop(float rate)
    {
        this->gaugeRateTop_ = std::clamp(rate, 0.0f, 1.0f);
        TransferVertices();
    }

private:
    /// <summary>
    /// 頂点バッファリソースおよびビューを初期化する
    /// </summary>
    void VertexResourceInitialize();

    /// <summary>
    /// マテリアル定数バッファリソースを初期化する
    /// </summary>
    void MaterialResourceInitialize();

    /// <summary>
    /// 座標変換行列定数バッファリソースを初期化する
    /// </summary>
    void TransMatrixResourceInitialize();

    /// <summary>
    /// インデックスバッファリソースおよびビューを初期化する
    /// </summary>
    void IndexResourceInitialize();

    /// <summary>
    /// 現在の設定値に基づいて頂点座標とUV座標をバッファへ転送する
    /// </summary>
    void TransferVertices();

    /// <summary>
    /// テクスチャの元サイズに合わせてスプライトのサイズを調整する
    /// </summary>
    /// <param name="texturefilePath">対象テクスチャのファイルパス</param>
    void AdjustTextureSize(const std::string& texturefilePath);

private:
    // 頂点・インデックスリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    MyEngine::VertexData* vertexData_ = nullptr;
    uint32_t* indexData_ = nullptr;

    // バッファビュー
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    D3D12_INDEX_BUFFER_VIEW indexBufferView_ { };

    // マテリアルリソース
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

    // マテリアルおよび座標変換行列の書き込み先ポインタ
    MyEngine::Material* materialData_ = nullptr;
    MyEngine::TransformationMatrix* transformationMatrixData_ = nullptr;

    // 座標変換行列リソース
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

    // 描画用トランスフォーム
    MyEngine::Transform transform_ { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    MyEngine::Vector2 position_ = { 0.0f, 0.0f };
    float rotation_ = 0.0f;
    MyEngine::Vector2 size_ { 640.0f, 360.0f };
    float gaugeRateTop_ = 1.0f; // 上側のクロップ割合
    float gaugeRateRight_ = 1.0f; // 右側のクロップ割合

    uint32_t textureIndex_ = 0;

    // アンカーポイント
    MyEngine::Vector2 anchorPoint_ = { 0.0f, 0.0f };
    // 反転フラグ
    bool isFlipX_ = false;
    bool isFlipY_ = false;
    // テクスチャ左上座標
    MyEngine::Vector2 textureLeftTop_ = { 0.0f, 0.0f };
    // テクスチャ切り出しサイズ
    MyEngine::Vector2 textureSize_ = { 100.0f, 100.0f };

    std::string textureFilePath_;
};
}