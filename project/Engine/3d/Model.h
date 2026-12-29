#pragma once
#include "../base/Math.h"
#include <d3d12.h>
#include <wrl.h>
namespace MyEngine {
class ModelCommon;

/**
 * @brief 3Dモデルのメッシュ・マテリアルリソースおよび描画処理を管理するクラス
 *
 * 頂点・インデックス・マテリアル・スキニング情報の各バッファを保持し、
 * 通常モデル描画・スキンモデル描画・Compute Shader用描画を行う。
 */
class Model {
public:
    // 初期化
    void Initialize(const std::string& directorypath, const std::string& filename);

    void Draw();

    // スキンモデル用
    void Draw(const SkinCluster& skinCluster);
    // CS用
    void CSDraw(const SkinCluster& skinCluster);

    // Get
    Material* GetMaterialData() const { return materialData_; }
    const ModelData& GetModelData() const { return modelData_; }

    // Set
    void SetTextureFilePath(const std::string& textureFilePath) { modelData_.material.textureFilePath = textureFilePath; }
    void SetEvnTexturefilePath(const std::string& texturefilePath) { texturefilePath_ = texturefilePath; }
    void SetMaterialDataEvnironmentCoefficient(const float num) { materialData_->evnironmentCoefficient = num; }
    void SetMaterialColor(const Vector4& color) { materialData_->color = color; }

    SkinCluster CreateSkinCluster(const Microsoft::WRL::ComPtr<ID3D12Device>& device, const Skeleton& skeleton, const ModelData& modelData,
        const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize);

private:
    void VertexResourceInitialize();
    void IndexResourceInitialize();
    void MaterialResourceInitialize();
    void SkinningInformationResourceInitialize();

    ModelCommon* modelCommon_ = nullptr;

    ModelData modelData_;
    Microsoft::WRL::ComPtr<ID3D12Resource> vertexResource_;
    D3D12_VERTEX_BUFFER_VIEW vertexBufferView_ { };
    VertexData* vertexData_ = nullptr;

    // インデックス
    Microsoft::WRL::ComPtr<ID3D12Resource> indexResource_;
    D3D12_INDEX_BUFFER_VIEW indexBufferView_ { };
    uint32_t* indexData_ = nullptr;

    // Model用のマテリアルリソースを作る
    Microsoft::WRL::ComPtr<ID3D12Resource> materialResource_;
    // バッファリソース
    Material* materialData_;
    std::string texturefilePath_;

    Microsoft::WRL::ComPtr<ID3D12Resource> skinningInformationResource_;
};
}