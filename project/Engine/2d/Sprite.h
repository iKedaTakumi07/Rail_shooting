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
    const MyEngine::Vector2& GetPosition() const { return position; }
    const float GetRotation() const { return rotation; }
    const MyEngine::Vector4& GetColor() const { return materialData->color; }
    const MyEngine::Vector2& GetSize() const { return size; }
    const uint32_t GettextureIndex() const { return textureIndex; }
    const MyEngine::Vector2& GetAnchorPoint() const { return anchorPoint; }
    const bool GetisFlipX_() const { return isFlipX_; }
    const bool GetisFlipY_() const { return isFlipY_; }
    const MyEngine::Vector2& GettextureLeftTop() const { return textureLeftTop; }
    const MyEngine::Vector2& GetextureSize() const { return textureSize; }

    // setter
    void SetTexture(const std::string& texturefilePath, bool resetSize = true);
    void SetPosition(const MyEngine::Vector2& position) { this->position = position; }
    void SetRotation(const float rotation) { this->rotation = rotation; }
    void SetColor(const MyEngine::Vector4& color) { materialData->color = color; }
    void SetSize(const MyEngine::Vector2& size) { this->size = size; }
    void SetAnchorPoint(const MyEngine::Vector2& anchorPoint)
    {
        this->anchorPoint = anchorPoint;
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
        this->textureLeftTop = textureLeftTop;
        TransferVertices();
    }
    void SettextureSize(const MyEngine::Vector2& textureSize)
    {
        this->textureSize = textureSize;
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

    // Sprite用の頂点リソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource;

    MyEngine::VertexData* vertexData = nullptr;
    uint32_t* indexData = nullptr;

    // 頂点バッファビューを作る
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView { };
    D3D12_INDEX_BUFFER_VIEW indexBufferView { };

    // Sprite用のマテリアルリソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource;

    // バッファリソース
    MyEngine::Material* materialData;

    // バッファリソース
    MyEngine::TransformationMatrix* transformationMatrixData;

    // Sprite用のtransformMatrix用のリソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource;

    // 動かす用のtransform
    MyEngine::Transform transform { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };

    MyEngine::Vector2 position = { 0.0f, 0.0f };
    float rotation = 0.0f;
    MyEngine::Vector2 size { 640.0f, 360.0f };
    float gaugeRateTop_ = 1.0f; // 上のフロップ
    float gaugeRateRiget_ = 1.0f; // 右側のクロップ

    uint32_t textureIndex = 0;

    // アンカーポイント
    MyEngine::Vector2 anchorPoint = { 0.0f, 0.0f };
    // フリップ
    bool isFlipX_ = false;
    bool isFlipY_ = false;
    // テクスチャ左上座標
    MyEngine::Vector2 textureLeftTop = { 0.0f, 0.0f };
    // テクスチャ切り出しサイズ
    MyEngine::Vector2 textureSize = { 100.0f, 100.0f };

    void AdjustTextureSize(const std::string& texturefilePath);
    std::string texturefilePath_;
};
}