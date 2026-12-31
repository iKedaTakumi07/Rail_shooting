#include "Skybox.h"
#include "../../3d/Camera.h"
#include "../../base/TextureManager.h"
#include "SkyBoxCommon.h"

namespace MyEngine {
void Skybox::Initialize(const std::string& texturefilePath)
{
    skyBoxCommon_ = SkyBoxCommon::GetInstance();
    texturefilePath_ = texturefilePath;

    // 各種GPUリソースを初期化
    VertexResourceInitialize();
    MaterialResourceInitialize();
    TransMatrixResourceInitialize();
}

void Skybox::Update()
{
    // ワールド行列を単位行列で設定
    MyEngine::Matrix4x4 worldMatrix = MakeIdentity4x4();

    // ビュー行列から平行移動成分を無効化し、カメラの回転のみを反映
    MyEngine::Matrix4x4 viewMatrix = camera_->GetViewMatrix();
    viewMatrix.m[3][0] = 0.0f;
    viewMatrix.m[3][1] = 0.0f;
    viewMatrix.m[3][2] = 0.0f;

    // 遠近投影行列を取得してWVP行列を合成・転送
    MyEngine::Matrix4x4 projectionMatrix = camera_->GetProjectionMatrix();
    transformationMatrixData_->WVP = Multiply(worldMatrix, Multiply(viewMatrix, projectionMatrix));
    transformationMatrixData_->world = worldMatrix;
}

void Skybox::Draw()
{
    auto* commandList = SkyBoxCommon::GetInstance()->GetDxCommon()->GetCommandList();

    // 頂点バッファビューおよびインデックスバッファビューを設定
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->IASetIndexBuffer(&indexBufferView_);

    // マテリアル・WVP用の定数バッファとキューブマップSRVを設定
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandelGPU(texturefilePath_));

    // インデックス付き描画を実行（6面 × 2三角形 × 3頂点 = 36）
    commandList->DrawIndexedInstanced(36, 1, 0, 0, 0);
}

void Skybox::VertexResourceInitialize()
{
    auto* dxCommon = SkyBoxCommon::GetInstance()->GetDxCommon();

    // 頂点バッファリソースおよびビューを生成（6面 × 4頂点 = 24）
    vertexResource_ = dxCommon->CreateBufferResource(sizeof(SkyboxVertexData) * 24);
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = sizeof(SkyboxVertexData) * 24;
    vertexBufferView_.StrideInBytes = sizeof(SkyboxVertexData);
    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));

    // インデックスバッファリソースおよびビューを生成（6面 × 6インデックス = 36）
    indexResource_ = dxCommon->CreateBufferResource(sizeof(uint32_t) * 36);
    indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
    indexBufferView_.SizeInBytes = sizeof(uint32_t) * 36;
    indexBufferView_.Format = DXGI_FORMAT_R32_UINT;
    indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));

    // 右面 (X+)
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

    // 全6面分のインデックスを生成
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
    // マテリアル用定数バッファを生成して初期値を書き込み
    materialResource_ = SkyBoxCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(Material));
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

    materialData_->color = Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    materialData_->enableEnvironmentMap = false;
    materialData_->uvTransform = MakeIdentity4x4();
}

void Skybox::TransMatrixResourceInitialize()
{
    // 座標変換行列用定数バッファを生成して単位行列で初期化
    transformationMatrixResource_ = SkyBoxCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(TransformationMatrix));
    transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));

    transformationMatrixData_->WVP = MakeIdentity4x4();
    transformationMatrixData_->world = MakeIdentity4x4();
}
}