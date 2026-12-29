#pragma once
#include <cstdint>
#include <d3d12.h>
#include <string>
#include <wrl.h>

#include "../../base/Math.h"

namespace MyEngine {
class SkyBoxCommon;
class Camera;
class WinApp;
class TextureManager;
/**
 * @brief 3D空間の背景（スカイボックス）を描画するクラス
 *
 * 立方体メッシュの頂点・インデックスおよびマテリアル・座標変換行列リソースを管理し、
 * カメラの回転のみを反映したビュー行列を用いて背景を描画する。
 */
class Skybox {
public:
    // 初期化
    void Initialize(const std::string& texturefilePath);

    // 更新
    void Update();

    // 更新
    void Draw();

    // Set
    void SetCamera(Camera* camera) { this->camera_ = camera; }

    // Get
    const std::string& GetTextureFilePath() const { return texturefilePath_; }

private:
    void VertexResourceInitialize();
    void MaterialResourceInitialize();
    void TransMatrixResourceInitialize();

private:
    SkyBoxCommon* skyBoxCommon_ = nullptr;
    Camera* camera_ = nullptr;

    SkyboxVertexData* vertexData_ = nullptr;

    // Skybox用のマテリアルリソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    // バッファリソース
    Material* materialData_;

    // 頂点バッファビューを作る
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    D3D12_INDEX_BUFFER_VIEW indexBufferView_ { };
    // Skybox用の頂点リソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;

    // バッファリソース
    TransformationMatrix* transformationMatrixData_;

    // Skybox用のtransformMatrix用のリソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;

    uint32_t textureIndex_ = 0;
    uint32_t* indexData_ = nullptr;
    std::string texturefilePath_;
};
}