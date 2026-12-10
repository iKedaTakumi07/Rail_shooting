#pragma once
#include "../externals/DirectXTex/d3dx12.h"

#include "../../externals/DirectXTex/DirectXTex.h"
#include "Math.h"
#include "WinApp.h"
#include <array>
#include <cassert>
#include <chrono>
#include <d3d12.h>
#include <dxcapi.h>
#include <dxgi1_6.h>
#include <wrl.h>

namespace MyEngine {
class DirectXCommon {
public:
    D3D12_CPU_DESCRIPTOR_HANDLE GetRTVCPUDescriptorHandle(uint32_t index);

    D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPUDescriptorHandle(uint32_t index);
    D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGPUDescriptorHandle(uint32_t index);

    D3D12_CPU_DESCRIPTOR_HANDLE GetDSVCPUDescriptorHandle() const;

    // rtvを獲得するためのやつ
    uint32_t AllocateRTVIndex()
    {
        assert(nextRtvIndex_ < kMaxRTVCount_); // 16個超えたらエラー
        return nextRtvIndex_++;
    }

    // シェーダーのコンパイル
    Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(const std::wstring& filePath, const wchar_t* profile);
    // バッフアリソースの生成
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(size_t sizwInBytes);
    // テクスチャリソースの生成
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(const DirectX::TexMetadata& metadata);
    // テクスチャデータの転送
    void UploadTextureData(const Microsoft::WRL::ComPtr<ID3D12Resource>& texture, const DirectX::ScratchImage& mipImages);

    void FlushTextureUploads();

    // 初期化
    void Initialize();

    void PreDraw();
    void PostDraw();

    void ExecuteCommandListAndWait();
    void FlushCommandQueue();

    // getter
    ID3D12Device* GetDevice() const
    {
        return device_.Get();
    };
    ID3D12GraphicsCommandList* GetCommandList() const { return commandList_.Get(); }
    ID3D12CommandQueue* GetCommandQueue() const { return commandQueue_.Get(); }
    HANDLE GetfenceEvent() { return fenceEvent_; }
    ID3D12Resource* GetDepthStencilResource() { return depthStencilResource_.Get(); }

    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);
    // オフスクリーンレンダリング用テクスチャの生成（汎用化）
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateRenderTextureResource(uint32_t width, uint32_t height, DXGI_FORMAT format, const Vector4& clearColor);

    size_t GetSwapChainResourcesNum() const { return swapChainResources_.size(); }

    // 最大SRV
    static const uint32_t kMaxSRVCount_;

private:
    // WindowsAPI
    WinApp* winApp_ = nullptr;

    void DeviceInitialize();
    // DirectX12デバイス
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    // DXGIファクトリ-
    Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_;

    void CommonInitialize();
    // コマンドキュー
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
    // コマンドリストを生成する
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
    // コマンドアロケータを生成する
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;

    void UploadBufferInitialize();
    static constexpr uint64_t kUploadBufferSize_ = 32 * 1024 * 1024;
    Microsoft::WRL::ComPtr<ID3D12Resource> uploadBuffer_;
    uint64_t uploadBufferOffset_ = 0;
    bool hasPendingUploads_ = false;
    // 32MB超の超巨大テクスチャ用フォールバック一時保持リスト
    std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> fallbackIntermediateResources_;

    void SwapChainInitialize();
    // スワップチェーンを生成する
    Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;
    DXGI_SWAP_CHAIN_DESC1 swapChainDesc_ { };

    void DepthBufferInitialize();
    // Resourceの設定
    Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;

    void DescriptorInitialize();
    uint32_t desriptorSizeSRV_;
    uint32_t desriptorSizeRTV_;
    uint32_t desriptorSizeDSV_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvDescripotrHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;

    void RtvInitialize();
    // SwapChainResource
    std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, 2> swapChainResources_;
    D3D12_RENDER_TARGET_VIEW_DESC rtvDesc_ { };

    // ディスクリプタテーブル用の数
    static inline const int kMaxRTVCount_ = 16;
    uint32_t nextRtvIndex_ = 2;

    // RTVを二つ作るのでディスクリプタを2つ用意[更新]オフスクリーンように増やした
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[kMaxRTVCount_];
    static D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize, uint32_t index);
    static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize, uint32_t index);

    void DepthStencilInitialize();

    void fenceInitialize();
    // 初期値0でfenceを作る
    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
    uint64_t fenceValue_ = 0;
    HANDLE fenceEvent_;

    void ViewportInitialize();
    // びゅーポート
    D3D12_VIEWPORT viewport_ { };

    void ScissorRectInitialize();
    // シザー矩形
    D3D12_RECT scissorRect_ { };

    void DxcCompilerInitialize();
    // dxcCompilerを初期化
    Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
    Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
    Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;

    void ImguiInitialize();

    // FPS固定初期化
    void InitializeFixFPS();
    void UpdateFixFPS();
    // 記録時間FPS固定用
    std::chrono::steady_clock::time_point reference_;
};
}