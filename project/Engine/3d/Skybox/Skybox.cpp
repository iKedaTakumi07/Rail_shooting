#include "Skybox.h"
#include "../../3d/Camera.h"
#include "../../base/TextureManager.h"
#include "SkyBoxCommon.h"

namespace MyEngine {
void Skybox::Initialize(const std::string& texturefilePath)
{
    skyBoxCommon_ = SkyBoxCommon::GetInstance();

    texturefilePath_ = texturefilePath;

    // 頂点データ
    VertexResourceInitialize();
    MaterialResourceInitialize();
    TransMatrixResourceInitialize();
}

void Skybox::Update()
{
    MyEngine::Matrix4x4 worldMatrix = MakeIdentity4x4();

    // 2. View行列（カメラの回転だけを反映し、平行移動を無効化する）
    MyEngine::Matrix4x4 viewMatrix = camera_->GetViewMatrix();
    viewMatrix.m[3][0] = 0.0f; // X移動をリセット
    viewMatrix.m[3][1] = 0.0f; // Y移動をリセット
    viewMatrix.m[3][2] = 0.0f; // Z移動をリセット

    // 3. Projection行列（遠近投影行列を使用）
    MyEngine::Matrix4x4 projectionMatrix = camera_->GetProjectionMatrix();

    // 合成：WVP
    transformationMatrixData_->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
    transformationMatrixData_->world = worldMatrix;
}

void Skybox::Draw()
{
    // skyBoxの描画
    // VertexBufferView
    SkyBoxCommon::GetInstance()->GetDxCommon()->GetCommandList()->IASetVertexBuffers(0, 1, &vertexBufferView_);
    // IndexBufferView
    SkyBoxCommon::GetInstance()->GetDxCommon()->GetCommandList()->IASetIndexBuffer(&indexBufferView_);

    // マテリアルCBufferの場所を設定
    SkyBoxCommon::GetInstance()->GetDxCommon()->GetCommandList()->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    // wvp用のCBufferの場所を設定
    SkyBoxCommon::GetInstance()->GetDxCommon()->GetCommandList()->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());

    SkyBoxCommon::GetInstance()->GetDxCommon()->GetCommandList()->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandelGPU(texturefilePath_));

    // 描画
    SkyBoxCommon::GetInstance()->GetDxCommon()->GetCommandList()->DrawIndexedInstanced(36, 1, 0, 0, 0);
}

void Skybox::VertexResourceInitialize()
{
    vertexResource_ = SkyBoxCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(SkyboxVertexData) * 24);
    // リソースの先端のアドレスから使う
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    // 使用するサイズ
    vertexBufferView_.SizeInBytes = sizeof(SkyboxVertexData) * 24;
    // 1ツ当たりのサイズ
    vertexBufferView_.StrideInBytes = sizeof(SkyboxVertexData);

    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));

    // インデックスリソースにデータを書き込む
    indexResource_ = SkyBoxCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(uint32_t) * 36);
    // リソースの先頭のアドレスから使う
    indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
    // 使用するリソースのサイズはインデックス6つ分のサイズ
    indexBufferView_.SizeInBytes = sizeof(uint32_t) * 36;
    // インデックスはuint32_Tとする
    indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

    // インデックスリソースにデータを書きこむ
    indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));

    vertexData_[0].position = { 1.0f, 1.0f, 1.0f, 1.0f };
    vertexData_[0].texcoord = { 1.0f, 1.0f, 1.0f };
    vertexData_[1].position = { 1.0f, 1.0f, -1.0f, 1.0f };
    vertexData_[1].texcoord = { 1.0f, 1.0f, -1.0f };
    vertexData_[2].position = { 1.0f, -1.0f, 1.0f, 1.0f };
    vertexData_[2].texcoord = { 1.0f, -1.0f, 1.0f };
    vertexData_[3].position = { 1.0f, -1.0f, -1.0f, 1.0f };
    vertexData_[3].texcoord = { 1.0f, -1.0f, -1.0f };

    // 左面 (X-)
    vertexData_[4].position = { -1.0f, 1.0f, -1.0f, 1.0f };
    vertexData_[4].texcoord = { -1.0f, 1.0f, -1.0f };
    vertexData_[5].position = { -1.0f, 1.0f, 1.0f, 1.0f };
    vertexData_[5].texcoord = { -1.0f, 1.0f, 1.0f };
    vertexData_[6].position = { -1.0f, -1.0f, -1.0f, 1.0f };
    vertexData_[6].texcoord = { -1.0f, -1.0f, -1.0f };
    vertexData_[7].position = { -1.0f, -1.0f, 1.0f, 1.0f };
    vertexData_[7].texcoord = { -1.0f, -1.0f, 1.0f };

    // 前面 (Z+)
    vertexData_[8].position = { -1.0f, 1.0f, 1.0f, 1.0f };
    vertexData_[8].texcoord = { -1.0f, 1.0f, 1.0f };
    vertexData_[9].position = { 1.0f, 1.0f, 1.0f, 1.0f };
    vertexData_[9].texcoord = { 1.0f, 1.0f, 1.0f };
    vertexData_[10].position = { -1.0f, -1.0f, 1.0f, 1.0f };
    vertexData_[10].texcoord = { -1.0f, -1.0f, 1.0f };
    vertexData_[11].position = { 1.0f, -1.0f, 1.0f, 1.0f };
    vertexData_[11].texcoord = { 1.0f, -1.0f, 1.0f };

    // 後面 (Z-)
    vertexData_[12].position = { 1.0f, 1.0f, -1.0f, 1.0f };
    vertexData_[12].texcoord = { 1.0f, 1.0f, -1.0f };
    vertexData_[13].position = { -1.0f, 1.0f, -1.0f, 1.0f };
    vertexData_[13].texcoord = { -1.0f, 1.0f, -1.0f };
    vertexData_[14].position = { 1.0f, -1.0f, -1.0f, 1.0f };
    vertexData_[14].texcoord = { 1.0f, -1.0f, -1.0f };
    vertexData_[15].position = { -1.0f, -1.0f, -1.0f, 1.0f };
    vertexData_[15].texcoord = { -1.0f, -1.0f, -1.0f };

    // 上面 (Y+)
    vertexData_[16].position = { -1.0f, 1.0f, -1.0f, 1.0f };
    vertexData_[16].texcoord = { -1.0f, 1.0f, -1.0f };
    vertexData_[17].position = { 1.0f, 1.0f, -1.0f, 1.0f };
    vertexData_[17].texcoord = { 1.0f, 1.0f, -1.0f };
    vertexData_[18].position = { -1.0f, 1.0f, 1.0f, 1.0f };
    vertexData_[18].texcoord = { -1.0f, 1.0f, 1.0f };
    vertexData_[19].position = { 1.0f, 1.0f, 1.0f, 1.0f };
    vertexData_[19].texcoord = { 1.0f, 1.0f, 1.0f };

    // 下面 (Y-)
    vertexData_[20].position = { -1.0f, -1.0f, 1.0f, 1.0f };
    vertexData_[20].texcoord = { -1.0f, -1.0f, 1.0f };
    vertexData_[21].position = { 1.0f, -1.0f, 1.0f, 1.0f };
    vertexData_[21].texcoord = { 1.0f, -1.0f, 1.0f };
    vertexData_[22].position = { -1.0f, -1.0f, -1.0f, 1.0f };
    vertexData_[22].texcoord = { -1.0f, -1.0f, -1.0f };
    vertexData_[23].position = { 1.0f, -1.0f, -1.0f, 1.0f };
    vertexData_[23].texcoord = { 1.0f, -1.0f, -1.0f };

    // インデックス設定 (ループで全6面分生成)
    for (uint32_t i = 0; i < 6; ++i) {
        uint32_t vOff = i * 4;
        uint32_t iOff = i * 6;
        indexData_[iOff] = vOff;
        indexData_[iOff + 1] = vOff + 1;
        indexData_[iOff + 2] = vOff + 2;
        indexData_[iOff + 3] = vOff + 1;
        indexData_[iOff + 4] = vOff + 3;
        indexData_[iOff + 5] = vOff + 2;
    }
}

void Skybox::MaterialResourceInitialize()
{
    // Sprite用のマテリアルリソースを作る
    materialResource_ = SkyBoxCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(Material));
    // mapして書き込み
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

    // 今回は白を書き込んでみる
    materialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);

    materialData_->enableEnvironmentMap = false;
    materialData_->uvTransform = MakeIdentity4x4();
}

void Skybox::TransMatrixResourceInitialize()
{
    transformationMatrixResource_ = SkyBoxCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));

    // 書き込むためのアドレス取得
    transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
    // 単位行列を書き込む
    transformationMatrixData_->WVP = MakeIdentity4x4();
    transformationMatrixData_->world = MakeIdentity4x4();
}
}