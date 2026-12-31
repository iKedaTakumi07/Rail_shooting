#pragma once
#include "../base/DirectXCommon.h"
#include <d3d12.h>
#include <string>
#include <vector>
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
    // --- 定数 ---
    static constexpr size_t kMaxPointLights = 64;

    /**
     * @brief 複数の点光源データを定数バッファへまとめて転送するための構造体
     */
    struct PointLightGroup {
        PointLight pointLights[kMaxPointLights];
        int32_t numPointLights;
        float padding[3]; // 16バイトアライメント調整用
    };

    // --- シングルトン管理 ---
    LightManager(const LightManager&) = delete;
    LightManager& operator=(const LightManager&) = delete;

    /// <summary>
    /// シングルトンインスタンスを取得する
    /// </summary>
    /// <returns>LightManagerのインスタンス</returns>
    static LightManager* GetInstance();

    // --- ライフサイクル ---
    /// <summary>
    /// 平行光源・点光源・スポットライトの定数バッファを初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// 平行光源の向き正規化およびアクティブな点光源データのバッファ転送を行う
    /// </summary>
    void Update();

    /// <summary>
    /// ImGuiで各種ライトのパラメータ操作UIを描画する
    /// </summary>
    void DrawImGui();

    // --- 点光源登録管理 ---
    /// <summary>
    /// アクティブな点光源リストへライトを登録する
    /// </summary>
    /// <param name="light">登録する点光源へのポインタ</param>
    void RegisterPointLight(PointLight* light);

    /// <summary>
    /// アクティブな点光源リストからライトの登録を解除する
    /// </summary>
    /// <param name="light">解除する点光源へのポインタ</param>
    void UnregisterPointLight(PointLight* light);

    // --- Getter（GPU仮想アドレス） ---
    /// <summary>
    /// 平行光源用定数バッファのGPU仮想アドレスを取得する
    /// </summary>
    /// <returns>GPU仮想アドレス</returns>
    D3D12_GPU_VIRTUAL_ADDRESS GetDirectionalLightAddress() const { return directionalLightResource_->GetGPUVirtualAddress(); }

    /// <summary>
    /// 点光源グループ用定数バッファのGPU仮想アドレスを取得する
    /// </summary>
    /// <returns>GPU仮想アドレス</returns>
    D3D12_GPU_VIRTUAL_ADDRESS GetPointLightAddress() const { return pointLightResource_->GetGPUVirtualAddress(); }

    /// <summary>
    /// スポットライト用定数バッファのGPU仮想アドレスを取得する
    /// </summary>
    /// <returns>GPU仮想アドレス</returns>
    D3D12_GPU_VIRTUAL_ADDRESS GetSpotLightAddress() const { return spotLightResource_->GetGPUVirtualAddress(); }

    // --- Setter ---
    /// <summary>
    /// 平行光源のパラメータを設定する
    /// </summary>
    /// <param name="light">設定する平行光源データ</param>
    void SetDirectionalLight(const DirectionalLight& light)
    {
        if (directionalLightData_) {
            *directionalLightData_ = light;
        }
    }

    /// <summary>
    /// スポットライトのパラメータを設定する
    /// </summary>
    /// <param name="light">設定するスポットライトデータ</param>
    void SetSpotLight(const SpotLight& light)
    {
        if (spotLightData_) {
            *spotLightData_ = light;
        }
    }

private:
    // --- コンストラクタ / デストラクタ ---
    /// <summary>
    /// デフォルトコンストラクタ
    /// </summary>
    LightManager() = default;

    /// <summary>
    /// デストラクタ
    /// </summary>
    ~LightManager() = default;

    // --- 内部初期化関数 ---
    /// <summary>
    /// 平行光源用の定数バッファを作成・初期化する
    /// </summary>
    void DirectionalLightInitialize();

    /// <summary>
    /// 点光源グループ用の定数バッファを作成・初期化する
    /// </summary>
    void PointLightInitialize();

    /// <summary>
    /// スポットライト用の定数バッファを作成・初期化する
    /// </summary>
    void SpotLightInitialize();

private:
    // --- 平行光源リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> directionalLightResource_;
    DirectionalLight* directionalLightData_ = nullptr;

    // --- 点光源リソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> pointLightResource_;
    PointLightGroup* pointLightData_ = nullptr;
    std::vector<PointLight*> activePointLights_;

    // --- スポットライトリソース ---
    Microsoft::WRL::ComPtr<ID3D12Resource> spotLightResource_;
    SpotLight* spotLightData_ = nullptr;
};
}