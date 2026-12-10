#include "TextureManager.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include <cassert>
#include <filesystem>
#include <format>
namespace MyEngine {
uint32_t TextureManager::kSRVIndexTop_ = 1;

std::unique_ptr<TextureManager> TextureManager::instance_ = nullptr;

TextureManager* TextureManager::GetInstance()
{
    if (instance_ == nullptr) {
        instance_ = std::make_unique<TextureManager>(ConstructorKey());
    }
    return instance_.get();
}

void TextureManager::Finalize()
{
    instance_ = nullptr;
}

void TextureManager::Initialize(DirectXCommon* DirectXCollision, SrvManager* srvManager)
{
    this->dxCommon_ = DirectXCollision;
    this->srvManager_ = srvManager;

    textureDatas_.reserve(DirectXCommon::kMaxSRVCount_);
}

void TextureManager::LoadTexture(const std::string& filePath)
{
    if (textureDatas_.contains(filePath)) {
        return;
    }

    if (!std::filesystem::exists(filePath)) {
        std::string errorMsg = std::format("[TextureManager Error] File not found: {}\n", filePath);
        OutputDebugStringA(errorMsg.c_str());
        assert(false && "Texture file does not exist. Check file path.");
        return;
    }

    // テクスチャファイルを読み込んでプログラムで使えるようにする
    DirectX::ScratchImage image { };
    std::wstring filePathW = StringUtility::ConvertString(filePath);
    HRESULT hr;

    if (filePathW.ends_with(L".dds")) { //.ddsで終わっていたらddsとみなす。
        hr = DirectX::LoadFromDDSFile(filePathW.c_str(), DirectX::DDS_FLAGS_NONE, nullptr, image);
    } else {
        hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);
    }
    assert(SUCCEEDED(hr));

    // ミップマップの作成
    DirectX::ScratchImage mipImages { };
    if (DirectX::IsCompressed(image.GetMetadata().format) || (image.GetMetadata().width == 1 && image.GetMetadata().height == 1)) {
        mipImages = std::move(image);
    } else {
        hr = DirectX::GenerateMipMaps(
            image.GetImages(),
            image.GetImageCount(),
            image.GetMetadata(),
            DirectX::TEX_FILTER_SRGB,
            0,
            mipImages);

        // ミップマップ生成が失敗した場合、または結果の解像度が 0 の場合は元画像を使用
        if (FAILED(hr) || mipImages.GetMetadata().width == 0 || mipImages.GetMetadata().height == 0) {
            mipImages = std::move(image);
        }
    }

    // 【事前ガード】寸法が 1 以上であることを検証
    assert(mipImages.GetMetadata().width > 0 && mipImages.GetMetadata().height > 0 && "Texture dimensions must be at least 1x1.");

    // 追加したテクスチャデータの参照を取得
    TextureData& textureData = textureDatas_[filePath];

    textureData.filePath = filePath;
    textureData.metadata = mipImages.GetMetadata();
    textureData.resource = dxCommon_->CreateTextureResource(textureData.metadata);

    // テクスチャデータの要素数番号からSRVのインデクスを計算
    uint32_t srvIndex = static_cast<uint32_t>(textureDatas_.size() - 1) + kSRVIndexTop_;
    assert(textureDatas_.size() + kSRVIndexTop_ < DirectXCommon::kMaxSRVCount_);

    textureData.srvIndex = srvManager_->Allocate();
    textureData.srvHandleCPU = srvManager_->GetCPUDescriptorHandle(textureData.srvIndex);
    textureData.srvHandleGPU = srvManager_->GetGPUDescriptorHandle(textureData.srvIndex);

    // SRVの生成
    srvManager_->CreateSRVforTexture2D(textureData.srvIndex, textureData.resource.Get(), textureData.metadata, UINT(textureData.metadata.mipLevels));

    dxCommon_->UploadTextureData(textureData.resource, mipImages);
}

void TextureManager::FlushUploads()
{
    if (dxCommon_) {
        dxCommon_->FlushTextureUploads();
    }
}

uint32_t TextureManager::GetTextureIndexByFilePath(const std::string& filePath)
{
    // 読み込み済みテクスチャを検索

    if (textureDatas_.contains(filePath)) {
        uint32_t textureIndex = GetSrvIndex(filePath);
        return textureIndex;
    }

    assert(0);
    return 0;
}

D3D12_GPU_DESCRIPTOR_HANDLE TextureManager::GetSrvHandelGPU(const std::string& filePath)
{
    TextureData& textureData = textureDatas_[filePath];
    return textureData.srvHandleGPU;
}

uint32_t TextureManager::GetSrvIndex(const std::string& filePath)
{
    TextureData& textureData = textureDatas_[filePath];
    return textureData.srvIndex;
}

const DirectX::TexMetadata& TextureManager::GetMetadata(const std::string& filePath)
{
    TextureData& textureData = textureDatas_[filePath];
    return textureData.metadata;
}
}