#include "Sprite.h"
#include "../base/TextureManager.h"
#include "SpriteCommon.h"
#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h"
#endif // USE_IMGUI

/**
 * @brief スプライト描画の共通設定・リソースを管理するシングルトンクラス
 *
 * ルートシグネチャおよびグラフィックスパイプラインステートを生成・保持し、
 * スプライト描画前の共通設定（PSO・ルートシグネチャ・プリミティブトポロジ）を行う。
 */

namespace MyEngine {
void Sprite::Initialize(const std::string& texturefilePath)
{
    textureFilePath_ = texturefilePath;

    VertexResourceInitialize();
    MaterialResourceInitialize();
    TransMatrixResourceInitialize();
    IndexResourceInitialize();

    AdjustTextureSize(textureFilePath_);

    TransferVertices();
}

void Sprite::VertexResourceInitialize()
{
    vertexResource_ = SpriteCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(MyEngine::VertexData) * 4);
    // リソースの先端のアドレスから使う
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    // 使用するサイズ
    vertexBufferView_.SizeInBytes = sizeof(MyEngine::VertexData) * 4;
    // 1ツ当たりのサイズ
    vertexBufferView_.StrideInBytes = sizeof(MyEngine::VertexData);

    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));
}

void Sprite::MaterialResourceInitialize()
{
    // Sprite用のマテリアルリソースを作る
    materialResource_ = SpriteCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(MyEngine::Material));
    // mapして書き込み
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

    // 今回は白を書き込んでみる
    materialData_->color = MyEngine::Vector4(1.0f, 1.0f, 1.0f, 1.0f);

    materialData_->enableEnvironmentMap = false;
    materialData_->uvTransform = MyEngine::MakeIdentity4x4();
}

void Sprite::TransMatrixResourceInitialize()
{

    transformationMatrixResource_ = SpriteCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(MyEngine::TransformationMatrix));

    // 書き込むためのアドレス取得
    transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
    // 単位行列を書き込む
    transformationMatrixData_->WVP = MyEngine::MakeIdentity4x4();
    transformationMatrixData_->world = MyEngine::MakeIdentity4x4();
}

void Sprite::IndexResourceInitialize()
{

    // インデックスリソースにデータを書き込む
    indexResource_ = SpriteCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(uint32_t) * 6);
    // リソースの先頭のアドレスから使う
    indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
    // 使用するリソースのサイズはインデックス6つ分のサイズ
    indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;
    // インデックスはuint32_Tとする
    indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

    // インデックスリソースにデータを書きこむ
    indexResource_->Map(0, nullptr, reinterpret_cast<void**>(&indexData_));
    indexData_[0] = 0;
    indexData_[1] = 1;
    indexData_[2] = 2;
    indexData_[3] = 1;
    indexData_[4] = 3;
    indexData_[5] = 2;
}

void Sprite::TransferVertices()
{
    float left = 0.0f - anchorPoint_.x;
    float fullRight = 1.0f - anchorPoint_.x;
    float rigth = left + (fullRight - left) * gaugeRateRight_;
    float fulltop = 0.0f - anchorPoint_.y;
    float bottom = 1.0f - anchorPoint_.y;
    float top = bottom + (fulltop - bottom) * gaugeRateTop_;

    // 左右反転,上下反転
    if (isFlipX_) {
        left = -left;
        rigth = -rigth;
    }
    if (isFlipY_) {
        top = -top;
        bottom = -bottom;
    }

    const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetadata(textureFilePath_);
    float tex_left = textureLeftTop_.x / metadata.width;
    float tex_right = (textureLeftTop_.x + textureSize_.x * gaugeRateRight_) / metadata.width;
    float tex_top = (textureLeftTop_.y + textureSize_.y * (1.0f - gaugeRateTop_)) / metadata.height;
    float tex_bottom = (textureLeftTop_.y + textureSize_.y) / metadata.height;

    // 頂点リソースにデータを書き込む
    vertexData_[0].position = { left, bottom, 0.0f, 1.0f };
    vertexData_[0].texcoord = { tex_left, tex_bottom };
    vertexData_[0].normal = { 0.0f, 0.0f, -1.0f };
    vertexData_[1].position = { left, top, 0.0f, 1.0f };
    vertexData_[1].texcoord = { tex_left, tex_top };
    vertexData_[1].normal = { 0.0f, 0.0f, -1.0f };
    vertexData_[2].position = { rigth, bottom, 0.0f, 1.0f };
    vertexData_[2].texcoord = { tex_right, tex_bottom };
    vertexData_[2].normal = { 0.0f, 0.0f, -1.0f };
    vertexData_[3].position = { rigth, top, 0.0f, 1.0f };
    vertexData_[3].texcoord = { tex_right, tex_top };
    vertexData_[3].normal = { 0.0f, 0.0f, -1.0f };
}

void Sprite::AdjustTextureSize(const std::string& texturefilePath)
{
    // テクスチャメタデータを取得
    const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetadata(texturefilePath);

    textureSize_.x = static_cast<float>(metadata.width);
    textureSize_.y = static_cast<float>(metadata.height);
    // 画像サイズをテクスチャサイズに合わせる
    size_ = textureSize_;
}

void Sprite::Update()
{
    // sprite用
    transform_.translate = { position_.x, position_.y, 0.0f };
    transform_.rotate = { 0.0f, 0.0f, rotation_ };
    transform_.scale = { size_.x, size_.y, 1.0f };

    MyEngine::Matrix4x4 worldMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    MyEngine::Matrix4x4 viewMatrixSprite = MyEngine::MakeIdentity4x4();
    MyEngine::Matrix4x4 projectionMatrixSprite = MyEngine::MakeOrthographicMatrix(0.0f, 0.0f, float(WinApp::GetInstance()->kClientWidth), float(WinApp::GetInstance()->kClientHeight), 0.0f, 100.0f);
    MyEngine::Matrix4x4 worldViewProjectionMatrixSprite = Multiply(worldMatrix, Multiply(viewMatrixSprite, projectionMatrixSprite));
    transformationMatrixData_->WVP = worldViewProjectionMatrixSprite;
    transformationMatrixData_->world = worldMatrix;
}

void Sprite::Draw()
{
    // Spriteの描画
    // VertexBufferView
    SpriteCommon::GetInstance()->GetDxCommon()->GetCommandList()->IASetVertexBuffers(0, 1, &vertexBufferView_);
    // IndexBufferView
    SpriteCommon::GetInstance()->GetDxCommon()->GetCommandList()->IASetIndexBuffer(&indexBufferView_);

    // マテリアルCBufferの場所を設定
    SpriteCommon::GetInstance()->GetDxCommon()->GetCommandList()->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    // wvp用のCBufferの場所を設定
    SpriteCommon::GetInstance()->GetDxCommon()->GetCommandList()->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());

    SpriteCommon::GetInstance()->GetDxCommon()->GetCommandList()->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandelGPU(textureFilePath_));

    // 描画
    SpriteCommon::GetInstance()->GetDxCommon()->GetCommandList()->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

void Sprite::SetTexture(const std::string& texturefilePath, bool resetSize)
{
    textureFilePath_ = texturefilePath;

    if (resetSize) {
        AdjustTextureSize(textureFilePath_);
    }

    TransferVertices();
}
}