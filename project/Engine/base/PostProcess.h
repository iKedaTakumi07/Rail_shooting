#pragma once
#include "DirectXCommon.h"
#include "Math.h"
#include <algorithm>
#include <memory>
namespace MyEngine {
class Camera;
class OffscreenSurface;
class SrvManager;

class PostProcess {
public:
    // 割り込みタイミング
    enum class InterruptScene {
        kNone, // 割り込みなし
        kObject3d, // 3Dオブジェクト描画時
        kParticle, // パーティクル描画時
        kSprite, // スプライト(UI)描画時
    };

    struct VignetteData {
        float scale;
        float exponent;
        float padding[2]; // 4バイト×2 = 8バイトの余白を作り、全体で16バイトにする
    };
    struct GIntensity {
        float intensity;
        float padding[3];
    };

    struct FilterData {
        int32_t kernelSize; // 3, 5, 7 など
        float sigma; // ガウシアンフィルター用の標準偏差（Boxでは未使用）
        float padding[2]; // 16バイトアライメント調整用
    };

    struct BlurData {
        Vector2 kCenter; // 中心点
        float kBlurwidth; // ぼかしの幅
        float padding[1];
    };

    // アウトライン用
    struct LuminanceOutlineData {
        float weightMultiplier;
        float padding[3];
    };
    struct DepthOutlineData {
        Matrix4x4 projectionInverse;
        float weightMultiplier;
        float padding[3];
    };

    // dissolve用
    struct DissolveData {
        Vector4 thresholdcolor;
        Vector3 edegcolor;
        float gthreshold;
        float edgeWidth;
        float padding[3];
    };

    struct LetterboxData {
        float heightRate;
        float feather;
        float padding[2];
    };

    struct FadeData {
        Vector4 color;
        float factor;
        float padding[3];
    };

    enum class EffectType {
        Grayscale,
        Sepiascale,
        DepthOutline,
        LuminanceOutline,
        BoxFilter,
        GaussianFilter,
        RadialBlur,
        Vignette,
        Dissolve,
        Random,
        Letterbox,
        Fade,
        Count,
    };

    struct EffectPassConfig {
        bool isDoubleDraw = false; // 2重描画するか(多分一生false)
        bool isEarlyExecuted = false; // 現フレームで早期描画されたか
    };

    // コンストラクタに渡すための鍵
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class PostProcess;
    };

    // passkeyを受け取るコンストラクタ
    explicit PostProcess(ConstructorKey) { }

    // Singleton 取得
    static PostProcess* GetInstance();

    // 初期化
    void Initialize(DirectXCommon* dxcommon, SrvManager* srvManager);

    // 更新
    void Update();

    // 外部からエフェクトを一斉実行
    void Execute(OffscreenSurface* surfaceA, OffscreenSurface* surfaceB);

    // 共通描画設定
    void DrawNormal();

    // ========================
    // 各描画
    // ========================

    void DrawGrayscale(); // グレイスケール
    void DrawSepiascale(); // セピア調
    void DrawVignette(); // ヴィネッティング
    void DrawBoxFilterHorizontal(); // ボックスフィルターX
    void DrawBoxFilterVertical(); // ボックスフィルターY
    void DrawGaussianFilterHorizontal(); // ガウシアンフィルターx
    void DrawGaussianFilterVertical(); // ガウシアンフィルターy
    void DrawLuminanceOutLine(); // 輝度アウトライン
    void DrawDepthOutLine(); // 深度アウトライン
    void DrawRadialBlur(); // ブラー
    void DrawDissolve(); // ディゾルブ
    void DrawRandom(); // ランダムノイズ
    void DrawLetterBox(); // レターボックス
    void DrawFade(); // カラーアウト/イン

    // ImGuiのUIを描画する関数
    void DrawImGui();

public:
    // get //

    DirectXCommon* GetDxCommon() const { return dxCommon_; }
    Camera* GetDefaultCamera() const { return defaultCamera_; }

    bool IsGrayscale() const { return enableGrayscale_; } // グレイスケール
    bool IsSepiascale() const { return enableSepiascale_; } // セピアスケール
    bool IsVignette() const { return enableVignette_; } // ヴィネッティング
    bool IsBoxFilter() const { return enableBoxFilter_; } // ボックスフィルター
    bool IsGaussianFilter() const { return enableGaussianFilter_; } // ガウシアンフィルタ
    bool IsLuminanceOutLine() const { return enableLuminanceOutLine_; } // 輝度アウトライン
    bool IstDepthOutLine() const { return enableDepthOutLine_; } // Depthアウトライン
    bool IsRadialBlur() const { return enableRadialBlur_; } // ラジアルブラー
    bool IsDissolve() const { return enableDissolve_; }
    bool IsRandom() const { return enableRandom_; }
    bool IsLetterBox() const { return enableLetterbox_; }
    bool IsFade() const { return enableFade_; }

    VignetteData GetVignetteParam() const { return vignetteParam_; }

    // set
    void SetDepthSrvHandle(const D3D12_GPU_DESCRIPTOR_HANDLE& handle) { this->depthSrvHandle_ = handle; }

    void SetDefaultCamera(Camera* camera) { this->defaultCamera_ = camera; }
    void SetsrvHandle(const D3D12_GPU_DESCRIPTOR_HANDLE& srvHandle) { this->srvHandle_ = srvHandle; }

    void SetEnableGrayscale(const bool enable) { enableGrayscale_ = enable; }
    void SetGrayscaleIntensity(const float intensity) { grayScaleParam_.intensity = intensity; } // グレイスケールパラメーターセット

    void SetEnableSepiascale(const bool enable) { enableSepiascale_ = enable; }
    void SetSepiascaleIntensity(const float intensity) { sepiascaleParam_.intensity = intensity; } // セピアスケールパラメーターセット

    void SetEnableVignette(const bool enable) { enableVignette_ = enable; }
    void SetVignetteParam(const float scale, const float& exponent) // ヴィネッティングパラメーターセット
    {
        vignetteParam_.scale = scale;
        vignetteParam_.exponent = exponent;
    }

    void SetEnableBoxFilter(const bool& enable) { enableBoxFilter_ = enable; }
    void SetKernelSizeBoxFilter(const int& KernelSize) // ボックスフィルターパラメーターセット
    {
        boxKernelSize_ = KernelSize;
        if (boxKernelSize_ % 2 == 0)
            boxKernelSize_++;
        if (boxKernelSize_ >= 31) // オーバーフロー&&過度なエフェクト対策
            boxKernelSize_ = 31;
    }

    void SetEnableGaussianFilter(bool enable) { enableGaussianFilter_ = enable; }
    void SetKernelSizeGaussianFilter(int KernelSize) // ガウシアンフィルタカーネルサイズセット
    {
        gaussianKernelSize_ = KernelSize;
        if (gaussianKernelSize_ % 2 == 0)
            gaussianKernelSize_++;
        if (gaussianKernelSize_ >= 31) // オーバーフロー&&過度なエフェクト対策
            gaussianKernelSize_ = 31;
    };
    void SetSigmaGaussianFilter(float Sigma) { gaussianSigma_ = Sigma; } // ガウシアンフィルタぼかし強度

    void SetEnableLuminanceOutLine(bool enable) { enableLuminanceOutLine_ = enable; }
    void SetLuminanceOutlineWeight(float weight) { luminanceParam_.weightMultiplier = weight; } // 輝度アウトラインパラメーターセット

    void SetDepthOutLine(bool enable) { enableDepthOutLine_ = enable; }
    void SetDepthOutlineWeight(float weight) { weightMultiplierParam_ = weight; } // Depthアウトラインパラメーターセット

    void SetRadialBlur(bool enabel) { enableRadialBlur_ = enabel; }
    void SetRadialBlurParam(Vector2 Center, float kBlurwidth) // ラジアルブラーパラメーターセット
    {
        radialBlurParam_.kCenter = Center;
        radialBlurParam_.kBlurwidth = kBlurwidth;
    }

    void SetDissolve(bool enabel) { enableDissolve_ = enabel; }
    /// <summary>
    /// パラメータセット
    /// </summary>
    /// <param name="thresholdcolor">閾値の色</param>
    /// <param name="Edegcolor">閾値に近い部分の色</param>
    /// <param name="gthreshold">閾値の値</param>
    /// <param name="edgeWidth">閾値に近い範囲</param>
    void SetDissolveParam(const Vector4& thresholdcolor, const Vector3& Edegcolor, float gthreshold, float edgeWidth)
    {
        dissolveParam_.thresholdcolor = thresholdcolor;
        dissolveParam_.edegcolor = Edegcolor;
        dissolveParam_.gthreshold = gthreshold;
        dissolveParam_.edgeWidth = edgeWidth;
    }

    /// <summary>
    /// マスクをセット(読み込み不可)
    /// </summary>
    /// <param name="filePath">読み込み済みのファイル</param>
    void SetDissolveMaskTexture(const std::string& filePath)
    {
        maskTextureFilePath_ = filePath;
    }

    /// <summary>
    /// 新しいマスクテクスチャをリストに追加し、ロードする
    /// </summary>
    /// <param name="filePath">追加したいテクスチャのファイルパス</param>
    void AddMaskTexture(const std::string& filePath);

    void SetRandom(bool enable) { enableRandom_ = enable; }

    void SetLetterbox(bool enable) { enableLetterbox_ = enable; }
    void SetLetterboxHeight(float rate) { letterboxParam_.heightRate = std::clamp(rate, 0.0f, 0.5f); }

    void SetFade(bool enable) { enableFade_ = enable; }
    void SetFadeParam(const Vector4& color, float factor)
    {
        fadeParam_.color = color;
        fadeParam_.factor = std::clamp(factor, 0.0f, 1.0f);
    }
    void SetBlackout(float factor) { SetFadeParam({ 0.0f, 0.0f, 0.0f, 1.0f }, factor); } // ブラックアウト固定
    void SetWhiteout(float factor) { SetFadeParam({ 1.0f, 1.0f, 1.0f, 1.0f }, factor); } // ホワイトアウト固定

    void ClearAllEffects() // エフェクト全リセット
    {
        enableGrayscale_ = false;
        enableSepiascale_ = false;
        enableVignette_ = false;
        enableBoxFilter_ = false;
        enableGaussianFilter_ = false;
        enableLuminanceOutLine_ = false;
        enableDepthOutLine_ = false;
        enableRadialBlur_ = false;
        enableDissolve_ = false;
        enableRandom_ = false;
        enableLetterbox_ = false;
        enableFade_ = false;
    }

    // 現フレームのoffscreen登録
    void BeginFrameSurfaces(OffscreenSurface* surfaceA, OffscreenSurface* surfaceB);

    /// <summary>
    /// 早期PostProcess描画
    /// </summary>
    /// <param name="targetEffect">対象のエフェクト</param>
    /// <param name="interruptScene">割り込みタイミング</param>
    void ExecuteEarlyAndBeginInterrupt(EffectType targetEffect, InterruptScene interruptScene);

    /// <summary>
    /// 割り込み終わり処理
    /// </summary>
    void EndInterrupt();

    // 2重描画フラグ
    void SetDoubleDraw(EffectType type, bool enable) { passConfigs_[static_cast<size_t>(type)].isDoubleDraw = enable; }
    bool IsDoubleDraw(EffectType type) const { return passConfigs_[static_cast<size_t>(type)].isDoubleDraw; }

public:
    // コピー禁止
    PostProcess(const PostProcess&) = delete;
    PostProcess& operator=(const PostProcess&) = delete;

private:
    friend struct std::default_delete<PostProcess>;

    // コンストラクタ・デストラクタは private
    // PostProcess() = default;
    ~PostProcess() = default;

private:
    bool IsEffectEnabled(EffectType effect) const;
    void ExecuteSingleEffect(EffectType effect);

    // ルートシグネチャの作成
    void RootSignatureInitialize(DirectXCommon* dxcommon);

    // グラフィックスパイプラインの生成
    void GraphicsPipelineInitialize(DirectXCommon* dxcommon);

private:
    Camera* defaultCamera_ = nullptr;
    DirectXCommon* dxCommon_ = nullptr;
    SrvManager* srvManager_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12RootSignature> rootSignature_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> graphicsPipelineState_ = nullptr;

    /* Grayscale */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateGrayscale_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> grayScaleBuffer_ = nullptr;
    GIntensity* grayscaleData_ = nullptr;
    GIntensity grayScaleParam_ = { 1.0f, { 0.0f, 0.0f, 0.0f } };

    /* SepiaScale */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateSepiascale_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> sepiaScaleBuffer_ = nullptr;
    GIntensity* sepiascaleData_ = nullptr;
    GIntensity sepiascaleParam_ = { 1.0f, { 0.0f, 0.0f, 0.0f } };

    /* vignette */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateVignette_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> vignetteBuffer_ = nullptr;
    VignetteData* vignetteMappedData_ = nullptr;
    VignetteData vignetteParam_ = { 16.0f, 0.8f, { 0.0f, 0.0f } }; // 初期値

    /* BoxFilter */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateBoxFilterX_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateBoxFilterY_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> boxFilterBuffer_ = nullptr;
    FilterData* boxFilterMappedData_ = nullptr;
    FilterData boxFilterParam_;

    /* GaussianFilter */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateGaussianFilterX_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateGaussianFilterY_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> gaussianFilterBuffer_ = nullptr;
    FilterData* gaussianFilterMappedData_ = nullptr;
    FilterData gaussianFilterParam_;

    // Filter用
    int boxKernelSize_ = 3;
    int gaussianKernelSize_ = 3;
    float gaussianSigma_ = 2.0f;

    /* OutLine(輝度) */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateLuminanceOutLine_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> luminanceBuffer_ = nullptr;
    LuminanceOutlineData* luminanceData_ = nullptr;
    LuminanceOutlineData luminanceParam_ = { 6.0f, { 0.0f, 0.0f, 0.0f } };

    /* OutLine(Depth) */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateDepthOutLine_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> outlineBuffer_ = nullptr;
    DepthOutlineData* outlineMappedData_ = nullptr;
    float weightMultiplierParam_ = 1.0f;

    D3D12_GPU_DESCRIPTOR_HANDLE srvHandle_;
    D3D12_GPU_DESCRIPTOR_HANDLE depthSrvHandle_;

    /* RadialBlur */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateRadialBlur_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> radialBlurBuffer_ = nullptr;
    BlurData* radialBlurData_ = nullptr;
    BlurData radialBlurParam_ = { { 0.5f, 0.5f }, 0.01f, { 0.0f } };

    /* Dissolve */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateDissolve_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> dissolveBuffer_ = nullptr;
    DissolveData* dissolveData_ = nullptr;
    DissolveData dissolveParam_ = { { 0.0, 0.0f, 0.0f, 1.0f }, { 1.0f, 0.4f, 0.3f }, 0.5, 0.03f, { 0.0f, 0.0f } };
    std::string maskTextureFilePath_;

    std::vector<std::string> maskTexturePaths_ = {
        "resources/noise0.png",
        "resources/noise1.png"
    };
    int selectedMaskIndex_ = 0;

    /* Random */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateRandom_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> randomBuffer_ = nullptr;
    Material* randomMaterialData_ = nullptr;
    Material randomMaterialParam_;
    std::chrono::steady_clock::time_point lastTime_; // 前フレームの時刻

    /* Letterbox */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateLetterbox_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> letterboxBuffer_ = nullptr;
    LetterboxData* letterboxMappedData_ = nullptr;
    LetterboxData letterboxParam_ = { 0.1f, 0.002f, { 0.0f, 0.0f } };

    /* Fade */
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pipelineStateFade_ = nullptr;
    Microsoft::WRL::ComPtr<ID3D12Resource> fadeBuffer_ = nullptr;
    FadeData* fadeMappedData_ = nullptr;
    FadeData fadeParam_ = { { 0.0f, 0.0f, 0.0f, 1.0f }, 0.0f, { 0.0f, 0.0f, 0.0f } };

    // 現在のモード
    bool enableGrayscale_ = false;
    bool enableSepiascale_ = false;
    bool enableVignette_ = false;
    bool enableBoxFilter_ = false;
    bool enableGaussianFilter_ = false;
    bool enableLuminanceOutLine_ = false;
    bool enableDepthOutLine_ = false;
    bool enableRadialBlur_ = false;
    bool enableDissolve_ = false;
    bool enableRandom_ = false;
    bool enableLetterbox_ = false;
    bool enableFade_ = false;

    // コピーとコピーされるもの
    OffscreenSurface* currentSource_ = nullptr;
    OffscreenSurface* currentDest_ = nullptr;
    bool isInterrupted_ = false;

    // エフェクトの描画順を管理するためのリスト
    std::vector<EffectType> effectOrder_;
    std::array<EffectPassConfig, static_cast<size_t>(EffectType::Count)> passConfigs_ { };
};
}