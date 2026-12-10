#include "Model.h"
#include "../base/TextureManager.h"
#include "ModelCommon.h"
#include "Object3d.h"

namespace MyEngine {
void Model::Initialize(const std::string& directorypath, const std::string& filename)
{
    modelCommon_ = ModelCommon::GetInstance();

    modelData_ = Object3d::LoadObjFile(directorypath, filename);

    // 頂点データ初期化
    VertexResourceInitialize();
    IndexResourceInitialize();
    MaterialResourceInitialize();
    SkinningInformationResourceInitialize(); // CS用
}

void Model::Draw()
{
    modelCommon_->GetDxCommon()->GetCommandList()->IASetVertexBuffers(0, 1, &vertexBufferView_);

    modelCommon_->GetDxCommon()->GetCommandList()->IASetIndexBuffer(&indexBufferView_);

    modelCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    modelCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandelGPU(modelData_.material.textureFilePath));

    if (!texturefilePath_.empty()) {
        modelCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootDescriptorTable(7, TextureManager::GetInstance()->GetSrvHandelGPU(texturefilePath_));
    } else {
        // Skyboxがない場合は、既にロードされている適当なテクスチャをダミーとしてバインドしてエラーを防ぐ
        modelCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootDescriptorTable(7, TextureManager::GetInstance()->GetSrvHandelGPU("resources/rostock_laage_airport_4k.dds"));
    }

    modelCommon_->GetDxCommon()->GetCommandList()->DrawIndexedInstanced(UINT(modelData_.indices.size()), 1, 0, 0, 0);
}

void Model::Draw(const SkinCluster& skinCluster)
{
    modelCommon_->GetDxCommon()->GetCommandList()->IASetVertexBuffers(0, 1, &skinCluster.outputVerticesBufferView);

    modelCommon_->GetDxCommon()->GetCommandList()->IASetIndexBuffer(&indexBufferView_);

    modelCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    modelCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandelGPU(modelData_.material.textureFilePath));

    if (!texturefilePath_.empty()) {
        modelCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootDescriptorTable(7, TextureManager::GetInstance()->GetSrvHandelGPU(texturefilePath_));
    } else {
        // Skyboxがない場合は、既にロードされている適当なテクスチャをダミーとしてバインドしてエラーを防ぐ
        modelCommon_->GetDxCommon()->GetCommandList()->SetGraphicsRootDescriptorTable(7, TextureManager::GetInstance()->GetSrvHandelGPU("resources/rostock_laage_airport_4k.dds"));
    }

    modelCommon_->GetDxCommon()->GetCommandList()->DrawIndexedInstanced(UINT(modelData_.indices.size()), 1, 0, 0, 0);
}

void Model::CSDraw(const SkinCluster& skinCluster)
{
    auto cmdList = modelCommon_->GetDxCommon()->GetCommandList();

    // b0
    cmdList->SetComputeRootConstantBufferView(0, skinningInformationResource_->GetGPUVirtualAddress());

    // t0
    cmdList->SetComputeRootShaderResourceView(1, skinCluster.paletteResource->GetGPUVirtualAddress());

    // t1
    cmdList->SetComputeRootShaderResourceView(2, vertexResource_->GetGPUVirtualAddress());

    // t2
    cmdList->SetComputeRootShaderResourceView(3, skinCluster.influenceResource->GetGPUVirtualAddress());

    // u0
    cmdList->SetComputeRootUnorderedAccessView(4, skinCluster.outputVerticesResource->GetGPUVirtualAddress());

    // 2. コンピュートシェーダーを実行 (スレッドグループ数を計算)
    // HLSL側が [numthreads(1024, 1, 1)] なので、1024で割る（切り上げ処理）
    uint32_t numVertices = static_cast<uint32_t>(modelData_.vertices.size());
    uint32_t groupCount = (numVertices + 1023) / 1024;

    cmdList->Dispatch(groupCount, 1, 1);
}

void Model::VertexResourceInitialize()
{
    vertexResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * modelData_.vertices.size());
    // リソースの先端のアドレスから使う
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    // 使用するサイズ
    vertexBufferView_.SizeInBytes = UINT(sizeof(VertexData) * modelData_.vertices.size());
    // 1ツ当たりのサイズ
    vertexBufferView_.StrideInBytes = sizeof(VertexData);

    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));
    std::memcpy(vertexData_, modelData_.vertices.data(), sizeof(VertexData) * modelData_.vertices.size());
}

void Model::IndexResourceInitialize()
{
    size_t sizeInBytes = sizeof(uint32_t) * modelData_.indices.size();

    // バッファリソースの作成
    indexResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeInBytes);

    // インデックスバッファビュー
    indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
    indexBufferView_.SizeInBytes = UINT(sizeInBytes);
    indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

    // GPUマッピング
    indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));
    std::memcpy(indexData_, modelData_.indices.data(), sizeInBytes);

    indexResource_->Unmap(0, nullptr);
}

void Model::MaterialResourceInitialize()
{
    // model用のマテリアルリソースを作る
    materialResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeof(Material));
    // mapして書き込み
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

    // 今回は白を書き込んでみる
    materialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    materialData_->enableEnvironmentMap = false;
    materialData_->shininess = 20.0f;
    materialData_->uvTransform = MakeIdentity4x4();
    materialData_->evnironmentCoefficient = 0.0f;
}

void Model::SkinningInformationResourceInitialize()
{
    skinningInformationResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeof(uint32_t));

    uint32_t* mappedData = nullptr;
    skinningInformationResource_->Map(0, nullptr, reinterpret_cast<void**>(&mappedData));

    *mappedData = static_cast<uint32_t>(modelData_.vertices.size());

    skinningInformationResource_->Unmap(0, nullptr);
}
}