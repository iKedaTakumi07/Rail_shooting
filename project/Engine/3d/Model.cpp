#include "Model.h"
#include "../base/TextureManager.h"
#include "ModelCommon.h"
#include "Object3d.h"

namespace MyEngine {
void Model::Initialize(const std::string& directorypath, const std::string& filename)
{
    modelCommon_ = ModelCommon::GetInstance();
    modelData_ = Object3d::LoadObjFile(directorypath, filename);

    // 各種GPUリソースを初期化
    VertexResourceInitialize();
    IndexResourceInitialize();
    MaterialResourceInitialize();
    SkinningInformationResourceInitialize();
}

void Model::Draw()
{
    auto* commandList = modelCommon_->GetDxCommon()->GetCommandList();

    // 頂点・インデックスバッファおよびマテリアル・テクスチャを設定
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->IASetIndexBuffer(&indexBufferView_);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandelGPU(modelData_.material.textureFilePath));

    // 環境マップテクスチャを設定（未設定時はダミーテクスチャを使用）
    if (!texturefilePath_.empty()) {
        commandList->SetGraphicsRootDescriptorTable(7, TextureManager::GetInstance()->GetSrvHandelGPU(texturefilePath_));
    } else {
        commandList->SetGraphicsRootDescriptorTable(7, TextureManager::GetInstance()->GetSrvHandelGPU("resources/rostock_laage_airport_4k.dds"));
    }

    commandList->DrawIndexedInstanced(UINT(modelData_.indices.size()), 1, 0, 0, 0);
}

void Model::Draw(const SkinCluster& skinCluster)
{
    auto* commandList = modelCommon_->GetDxCommon()->GetCommandList();

    // スキニング済み出力頂点バッファおよびインデックス・マテリアルを設定
    commandList->IASetVertexBuffers(0, 1, &skinCluster.outputVerticesBufferView);
    commandList->IASetIndexBuffer(&indexBufferView_);
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandelGPU(modelData_.material.textureFilePath));

    // 環境マップテクスチャを設定（未設定時はダミーテクスチャを使用）
    if (!texturefilePath_.empty()) {
        commandList->SetGraphicsRootDescriptorTable(7, TextureManager::GetInstance()->GetSrvHandelGPU(texturefilePath_));
    } else {
        commandList->SetGraphicsRootDescriptorTable(7, TextureManager::GetInstance()->GetSrvHandelGPU("resources/rostock_laage_airport_4k.dds"));
    }

    commandList->DrawIndexedInstanced(UINT(modelData_.indices.size()), 1, 0, 0, 0);
}

void Model::CSDraw(const SkinCluster& skinCluster)
{
    auto* cmdList = modelCommon_->GetDxCommon()->GetCommandList();

    // Compute Shader用のCBV/SRV/UAVを設定（b0, t0, t1, t2, u0）
    cmdList->SetComputeRootConstantBufferView(0, skinningInformationResource_->GetGPUVirtualAddress());
    cmdList->SetComputeRootShaderResourceView(1, skinCluster.paletteResource->GetGPUVirtualAddress());
    cmdList->SetComputeRootShaderResourceView(2, vertexResource_->GetGPUVirtualAddress());
    cmdList->SetComputeRootShaderResourceView(3, skinCluster.influenceResource->GetGPUVirtualAddress());
    cmdList->SetComputeRootUnorderedAccessView(4, skinCluster.outputVerticesResource->GetGPUVirtualAddress());

    // スレッドグループ数（1グループ1024スレッド、切り上げ）を算出してディスパッチ
    uint32_t numVertices = static_cast<uint32_t>(modelData_.vertices.size());
    uint32_t groupCount = (numVertices + 1023) / 1024;
    cmdList->Dispatch(groupCount, 1, 1);
}

void Model::VertexResourceInitialize()
{
    // 頂点バッファリソースおよびビューを生成して頂点データを転送
    vertexResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeof(VertexData) * modelData_.vertices.size());
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = UINT(sizeof(VertexData) * modelData_.vertices.size());
    vertexBufferView_.StrideInBytes = sizeof(VertexData);

    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));
    std::memcpy(vertexData_, modelData_.vertices.data(), sizeof(VertexData) * modelData_.vertices.size());
}

void Model::IndexResourceInitialize()
{
    size_t sizeInBytes = sizeof(uint32_t) * modelData_.indices.size();

    // インデックスバッファリソースおよびビューを生成してデータを転送
    indexResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeInBytes);
    indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
    indexBufferView_.SizeInBytes = UINT(sizeInBytes);
    indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

    indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));
    std::memcpy(indexData_, modelData_.indices.data(), sizeInBytes);
    indexResource_->Unmap(0, nullptr);
}

void Model::MaterialResourceInitialize()
{
    // マテリアル用定数バッファを生成して初期値を書き込み
    materialResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeof(Material));
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

    materialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    materialData_->enableEnvironmentMap = false;
    materialData_->shininess = 20.0f;
    materialData_->uvTransform = MakeIdentity4x4();
    materialData_->evnironmentCoefficient = 0.0f;
}

void Model::SkinningInformationResourceInitialize()
{
    // スキニングCompute Shader用の頂点数バッファを生成して書き込み
    skinningInformationResource_ = modelCommon_->GetDxCommon()->CreateBufferResource(sizeof(uint32_t));
    uint32_t* mappedData = nullptr;
    skinningInformationResource_->Map(0, nullptr, reinterpret_cast<void**>(&mappedData));
    *mappedData = static_cast<uint32_t>(modelData_.vertices.size());
    skinningInformationResource_->Unmap(0, nullptr);
}
}