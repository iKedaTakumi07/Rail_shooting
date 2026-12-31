#include "Sprite.h"
#include "../base/TextureManager.h"
#include "SpriteCommon.h"
#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h"
#endif // USE_IMGUI

namespace MyEngine {
void Sprite::Initialize(const std::string& texturefilePath)
{
    textureFilePath_ = texturefilePath;

    // 各種GPUリソースの初期化
    VertexResourceInitialize();
    MaterialResourceInitialize();
    TransMatrixResourceInitialize();
    IndexResourceInitialize();

    // テクスチャサイズに合わせて初期サイズを設定し、頂点データを転送
    AdjustTextureSize(textureFilePath_);
    TransferVertices();
}

void Sprite::VertexResourceInitialize()
{
    // 頂点バッファリソースを生成（四角形分の4頂点）
    vertexResource_ = SpriteCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(MyEngine::VertexData) * 4);
    // 頂点バッファビューの設定
    vertexBufferView_.BufferLocation = vertexResource_->GetGPUVirtualAddress();
    vertexBufferView_.SizeInBytes = sizeof(MyEngine::VertexData) * 4;
    vertexBufferView_.StrideInBytes = sizeof(MyEngine::VertexData);

    // 書き込み用アドレスを取得
    vertexResource_->Map(0, nullptr, reinterpret_cast<void**>(&vertexData_));
}

void Sprite::MaterialResourceInitialize()
{
    // マテリアル用定数バッファリソースを生成
    materialResource_ = SpriteCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(MyEngine::Material));
    // マップして書き込み用アドレスを取得
    materialResource_->Map(0, nullptr, reinterpret_cast<void**>(&materialData_));

    // 初期値として白・環境マップ無効・単位UV変換行列を設定
    materialData_->color = MyEngine::Vector4(1.0f, 1.0f, 1.0f, 1.0f);
    materialData_->enableEnvironmentMap = false;
    materialData_->uvTransform = MyEngine::MakeIdentity4x4();
}

void Sprite::TransMatrixResourceInitialize()
{
    // 座標変換行列用定数バッファリソースを生成
    transformationMatrixResource_ = SpriteCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(MyEngine::TransformationMatrix));

    // 書き込み用アドレスを取得し、単位行列で初期化
    transformationMatrixResource_->Map(0, nullptr, reinterpret_cast<void**>(&transformationMatrixData_));
    transformationMatrixData_->WVP = MyEngine::MakeIdentity4x4();
    transformationMatrixData_->world = MyEngine::MakeIdentity4x4();
}

void Sprite::IndexResourceInitialize()
{
    // インデックスバッファリソースを生成（三角形2枚分の6インデックス）
    indexResource_ = SpriteCommon::GetInstance()->GetDxCommon()->CreateBufferResource(sizeof(uint32_t) * 6);
    // インデックスバッファビューの設定
    indexBufferView_.BufferLocation = indexResource_->GetGPUVirtualAddress();
    indexBufferView_.SizeInBytes = sizeof(uint32_t) * 6;
    indexBufferView_.Format = DXGI_FORMAT_R32_UINT;

    // インデックスデータを書き込み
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
    // アンカーポイントとゲージ割合から四辺のローカル座標を算出
    float left = 0.0f - anchorPoint_.x;
    float fullRight = 1.0f - anchorPoint_.x;
    float rigth = left + (fullRight - left) * gaugeRateRight_;
    float fulltop = 0.0f - anchorPoint_.y;
    float bottom = 1.0f - anchorPoint_.y;
    float top = bottom + (fulltop - bottom) * gaugeRateTop_;

    // 左右反転・上下反転の適用
    if (isFlipX_) {
        left = -left;
        rigth = -rigth;
    }
    if (isFlipY_) {
        top = -top;
        bottom = -bottom;
    }

    // テクスチャメタデータからUV座標を正規化して算出
    const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetadata(textureFilePath_);
    float tex_left = textureLeftTop_.x / metadata.width;
    float tex_right = (textureLeftTop_.x + textureSize_.x * gaugeRateRight_) / metadata.width;
    float tex_top = (textureLeftTop_.y + textureSize_.y * (1.0f - gaugeRateTop_)) / metadata.height;
    float tex_bottom = (textureLeftTop_.y + textureSize_.y) / metadata.height;

    // 頂点バッファへ各頂点データ（座標・UV・法線）を書き込み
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
    // テクスチャメタデータを取得し、切り出しサイズおよび描画サイズに反映
    const DirectX::TexMetadata& metadata = TextureManager::GetInstance()->GetMetadata(texturefilePath);

    textureSize_.x = static_cast<float>(metadata.width);
    textureSize_.y = static_cast<float>(metadata.height);
    size_ = textureSize_;
}

void Sprite::Update()
{
    // トランスフォーム情報（位置・回転・スケール）を更新
    transform_.translate = { position_.x, position_.y, 0.0f };
    transform_.rotate = { 0.0f, 0.0f, rotation_ };
    transform_.scale = { size_.x, size_.y, 1.0f };

    // ワールド・ビュー・正射影行列からWVP行列を算出して転送
    MyEngine::Matrix4x4 worldMatrix = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
    MyEngine::Matrix4x4 viewMatrixSprite = MyEngine::MakeIdentity4x4();
    MyEngine::Matrix4x4 projectionMatrixSprite = MyEngine::MakeOrthographicMatrix(0.0f, 0.0f, float(WinApp::GetInstance()->kClientWidth), float(WinApp::GetInstance()->kClientHeight), 0.0f, 100.0f);
    MyEngine::Matrix4x4 worldViewProjectionMatrixSprite = Multiply(worldMatrix, Multiply(viewMatrixSprite, projectionMatrixSprite));
    transformationMatrixData_->WVP = worldViewProjectionMatrixSprite;
    transformationMatrixData_->world = worldMatrix;
}

void Sprite::Draw()
{
    auto* commandList = SpriteCommon::GetInstance()->GetDxCommon()->GetCommandList();

    // 頂点バッファビューおよびインデックスバッファビューを設定
    commandList->IASetVertexBuffers(0, 1, &vertexBufferView_);
    commandList->IASetIndexBuffer(&indexBufferView_);

    // マテリアル・WVP用の定数バッファとテクスチャSRVを設定
    commandList->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootConstantBufferView(1, transformationMatrixResource_->GetGPUVirtualAddress());
    commandList->SetGraphicsRootDescriptorTable(2, TextureManager::GetInstance()->GetSrvHandelGPU(textureFilePath_));

    // インデックス付き描画を実行
    commandList->DrawIndexedInstanced(6, 1, 0, 0, 0);
}

void Sprite::SetTexture(const std::string& texturefilePath, bool resetSize)
{
    textureFilePath_ = texturefilePath;

    // 指定時のみ描画サイズをテクスチャサイズに合わせる
    if (resetSize) {
        AdjustTextureSize(textureFilePath_);
    }

    // 変更後のテクスチャ情報で頂点データを再転送
    TransferVertices();
}
}