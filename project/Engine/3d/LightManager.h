#pragma once
#include "../base/DirectXCommon.h"
#include <d3d12.h>
#include <string>
#include <wrl.h>
namespace MyEngine {

/**
 * @brief シーン内の各種ライトとGPU定数バッファを管理するシングルトンクラス
 *
 * 平行光源・点光源（最大64個）・スポットライトのデータを保持・更新し、
 * 描画時にシェーダーへ渡すGPU仮想アドレスを提供する。
 */
class LightManager {
public:
    static constexpr size_t kMaxPointLights = 64;

    /**
     * @brief 複数の点光源データを定数バッファへまとめて転送するための構造体
     */
    struct PointLightGroup {
        PointLight pointLights[kMaxPointLights];
        int32_t numPointLights;
        float padding[3]; // 16バイトアライメント調整用
    };

    static LightManager* GetInstance();

    void Initialize();
    void Update();
    void DrawImGui();

    void RegisterPointLight(PointLight* light);
    void UnregisterPointLight(PointLight* light);

    // GPUに渡す用のアドレス取得関数
    D3D12_GPU_VIRTUAL_ADDRESS GetDirectionalLightAddress() const { return directionalLightResource_->GetGPUVirtualAddress(); }
    D3D12_GPU_VIRTUAL_ADDRESS GetPointLightAddress() const { return pointLightResource_->GetGPUVirtualAddress(); }
    D3D12_GPU_VIRTUAL_ADDRESS GetSpotLightAddress() const { return spotLightResource_->GetGPUVirtualAddress(); }

    // コピー禁止
    LightManager(const LightManager&) = delete;
    LightManager& operator=(const LightManager&) = delete;

    // Set
    void SetDirectionalLight(const DirectionalLight& light)
    {
        if (directionalLightData_) {
            *directionalLightData_ = light;
        }
    }

    void SetSpotLight(const SpotLight& light)
    {
        if (spotLightData_) {
            *spotLightData_ = light;
        }
    }

private:
    LightManager() = default;
    ~LightManager() = default;

private:
    void DirectionalLightInitialize();
    void PointLightInitialize();
    void SpotLightInitialize();

    // Directional Light
    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    DirectionalLight* directionalLightData_ = nullptr;

    // Point Light
    Microsoft::WRL::ComPtr<ID3D12Resource> pointLightResource_;
    PointLightGroup* pointLightData_ = nullptr;
    std::vector<PointLight*> activePointLights_;

    // Spot Light
    Microsoft::WRL::ComPtr<ID3D12Resource> spotLightResource_;
    SpotLight* spotLightData_ = nullptr;
};
}