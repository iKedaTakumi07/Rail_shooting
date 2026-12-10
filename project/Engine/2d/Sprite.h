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

class Sprite {
public:
    // 初期化
    void Initialize(const std::string& texturefilePath);

    // 更新
    void Update();

    // 更新
    void Draw();

    // getter
    const MyEngine::Vector2& GetPosition() const { return position_; }
    const float GetRotation() const { return rotation_; }
    const MyEngine::Vector4& GetColor() const { return materialData_->color; }
    const MyEngine::Vector2& GetSize() const { return size_; }
    const uint32_t GettextureIndex() const { return textureIndex_; }
    const MyEngine::Vector2& GetAnchorPoint() const { return anchorPoint_; }
    const bool GetisFlipX_() const { return isFlipX_; }
    const bool GetisFlipY_() const { return isFlipY_; }
    const MyEngine::Vector2& GettextureLeftTop() const { return textureLeftTop_; }
    const MyEngine::Vector2& GetextureSize() const { return textureSize_; }

    // setter
    void SetTexture(const std::string& texturefilePath, bool resetSize = true);
    void SetPosition(const MyEngine::Vector2& position) { this->position_ = position; }
    void SetRotation(const float rotation) { this->rotation_ = rotation; }
    void SetColor(const MyEngine::Vector4& color) { materialData_->color = color; }
    void SetSize(const MyEngine::Vector2& size) { this->size_ = size; }
    void SetAnchorPoint(const MyEngine::Vector2& anchorPoint)
    {
        this->anchorPoint_ = anchorPoint;
        TransferVertices();
    }
    void SetisFlipX_(const bool isFlipX_)
    {
        this->isFlipX_ = isFlipX_;
        TransferVertices();
    }
    void SetisFlipY_(const bool isFlipY_)
    {
        this->isFlipY_ = isFlipY_;
        TransferVertices();
    }
    void SettextureLeftTop(const MyEngine::Vector2& textureLeftTop)
    {
        this->textureLeftTop_ = textureLeftTop;
        TransferVertices();
    }
    void SettextureSize(const MyEngine::Vector2& textureSize)
    {
        this->textureSize_ = textureSize;
        TransferVertices();
    }
    void SetGaugeRateRight(const float rate)
    {
        this->gaugeRateRiget_ = std::clamp(rate, 0.0f, 1.0f);
        TransferVertices();
    }
    void SetGaugeRateTop(const float rate)
    {
        this->gaugeRateTop_ = std::clamp(rate, 0.0f, 1.0f);
        TransferVertices();
    }

private:
    void VertexResourceInitialize();
    void MaterialResourceInitialize();
    void TransMatrixResourceInitialize();
    void IndexResourceInitialize();

    void TransferVertices();

    void AdjustTextureSize(const std::string& texturefilePath);

    // Sprite用の頂点リソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    MyEngine::VertexData* vertexData_ = nullptr;
    uint32_t* indexData_ = nullptr;

    // 頂点バッファビューを作る
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    D3D12_INDEX_BUFFER_VIEW indexBufferView_ { };

    // Sprite用のマテリアルリソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;

    // バッファリソース
    MyEngine::Material* materialData_;

    // バッファリソース
    MyEngine::TransformationMatrix* transformationMatrixData_;

    // Sprite用のtransformMatrix用のリソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

    // 動かす用のtransform
    MyEngine::Transform transform_ { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    MyEngine::Vector2 position_ = { 0.0f, 0.0f };
    float rotation_ = 0.0f;
    MyEngine::Vector2 size_ { 640.0f, 360.0f };
    float gaugeRateTop_ = 1.0f; // 上のフロップ
    float gaugeRateRiget_ = 1.0f; // 右側のクロップ

    uint32_t textureIndex_ = 0;

    // アンカーポイント
    MyEngine::Vector2 anchorPoint_ = { 0.0f, 0.0f };
    // フリップ
    bool isFlipX_ = false;
    bool isFlipY_ = false;
    // テクスチャ左上座標
    MyEngine::Vector2 textureLeftTop_ = { 0.0f, 0.0f };
    // テクスチャ切り出しサイズ
    MyEngine::Vector2 textureSize_ = { 100.0f, 100.0f };

    std::string texturefilePath_;
};
}