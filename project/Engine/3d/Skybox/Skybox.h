#pragma once
#include "../../base/Math.h"
#include <cstdint>
#include <d3d12.h>
#include <string>
#include <wrl.h>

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
    // --- ライフサイクル ---
    /// <summary>
    /// スカイボックスの各種リソースを初期化する
    /// </summary>
    /// <param name="texturefilePath">キューブマップテクスチャのファイルパス</param>
    void Initialize(const std::string& texturefilePath);

    /// <summary>
    /// 座標変換行列（WVP・ワールド行列）を更新する
    /// </summary>
    void Update();

    /// <summary>
    /// スカイボックスの描画コマンドを発行する
    /// </summary>
    void Draw();

    // --- Getter ---
    /// <summary>
    /// 使用しているテクスチャのファイルパスを取得する
    /// </summary>
    /// <returns>テクスチャのファイルパス</returns>
    const std::string& GetTextureFilePath() const { return texturefilePath_; }

    // --- Setter ---
    /// <summary>
    /// 描画に使用するカメラを設定する
    /// </summary>
    /// <param name="camera">カメラへのポインタ</param>
    void SetCamera(Camera* camera) { this->camera_ = camera; }

private:
    // --- 内部初期化関数 ---
    /// <summary>
    /// 頂点・インデックスバッファリソースおよび各ビューを初期化する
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

private:
    // --- 外部システム参照 ---
    SkyBoxCommon* skyBoxCommon_ = nullptr;
    Camera* camera_ = nullptr;

    // --- 頂点・インデックスリソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    D3D12_INDEX_BUFFER_VIEW indexBufferView_ { };
    SkyboxVertexData* vertexData_ = nullptr;
    uint32_t* indexData_ = nullptr;

    // --- 定数バッファリソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    Microsoft::WRL::ComPtr<ID3D12Resource> transformationMatrixResource_;
    Material* materialData_ = nullptr;
    TransformationMatrix* transformationMatrixData_ = nullptr;

    // --- テクスチャ情報 ---
    uint32_t textureIndex_ = 0;
    std::string texturefilePath_;
};
}