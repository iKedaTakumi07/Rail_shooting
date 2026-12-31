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
#include <vector>
#include <wrl.h>

namespace MyEngine {

/**
 * @brief DirectX 12の基盤（デバイス・コマンド・スワップチェーン・ヒープ・リソース生成・同期）を管理するクラス
 */
class DirectXCommon {
public:
    // --- 定数 ---
    static const uint32_t kMaxSRVCount_;

    // --- ライフサイクル / 描画制御 ---
    /// <summary>
    /// DirectX 12の各種基盤リソースとDXCコンパイラ、FPS固定処理を初期化する
    /// </summary>
    void Initialize();

    /// <summary>
    /// フレーム描画前のバリア遷移・レンダーターゲット設定・画面クリアを行う
    /// </summary>
    void PreDraw();

    /// <summary>
    /// フレーム描画後のバリア遷移・深度クリア・コマンドキュー実行と画面提示を行う
    /// </summary>
    void PostDraw();

    /// <summary>
    /// コマンドリストを実行し、GPU処理完了までフェンスで待機する
    /// </summary>
    void ExecuteCommandListAndWait();

    /// <summary>
    /// コマンドリストの実行・スワップチェーン提示・GPU同期・FPS固定処理を行う
    /// </summary>
    void FlushCommandQueue();

    // --- リソース生成 / シェーダーコンパイル / テクスチャ転送 ---
    /// <summary>
    /// 指定したシェーダーファイルをDXCでコンパイルする
    /// </summary>
    /// <param name="filePath">HLSLファイルのパス</param>
    /// <param name="profile">シェーダープロファイル（例: L"vs_6_0"）</param>
    /// <returns>コンパイル済みシェーダーバイナリ</returns>
    Microsoft::WRL::ComPtr<IDxcBlob> CompileShader(const std::wstring& filePath, const wchar_t* profile);

    /// <summary>
    /// 指定サイズのアップロードヒープバッファリソースを生成する
    /// </summary>
    /// <param name="sizwInBytes">バッファサイズ（バイト）</param>
    /// <returns>生成されたバッファリソース</returns>
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateBufferResource(size_t sizwInBytes);

    /// <summary>
    /// メタデータを基にテクスチャリソースを生成する
    /// </summary>
    /// <param name="metadata">テクスチャのメタデータ</param>
    /// <returns>生成されたテクスチャリソース</returns>
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateTextureResource(const DirectX::TexMetadata& metadata);

    /// <summary>
    /// オフスクリーンレンダリング用のレンダーターゲットテクスチャを生成する
    /// </summary>
    /// <param name="width">テクスチャ幅</param>
    /// <param name="height">テクスチャ高さ</param>
    /// <param name="format">ピクセルフォーマット</param>
    /// <param name="clearColor">クリアカラー</param>
    /// <returns>生成されたテクスチャリソース</returns>
    Microsoft::WRL::ComPtr<ID3D12Resource> CreateRenderTextureResource(uint32_t width, uint32_t height, DXGI_FORMAT format, const Vector4& clearColor);

    /// <summary>
    /// ディスクリプタヒープを生成する
    /// </summary>
    /// <param name="heapType">ヒープ種別</param>
    /// <param name="numDescriptors">ディスクリプタ数</param>
    /// <param name="shaderVisible">シェーダーから可視にする場合は true</param>
    /// <returns>生成されたディスクリプタヒープ</returns>
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> CreateDescriptorHeap(D3D12_DESCRIPTOR_HEAP_TYPE heapType, UINT numDescriptors, bool shaderVisible);

    /// <summary>
    /// テクスチャのサブリソースデータを共有アップロードバッファ経由でGPUへ転送するコマンドを記録する
    /// </summary>
    /// <param name="texture">転送先テクスチャリソース</param>
    /// <param name="mipImages">転送するミップマップ画像データ</param>
    void UploadTextureData(const Microsoft::WRL::ComPtr<ID3D12Resource>& texture, const DirectX::ScratchImage& mipImages);

    /// <summary>
    /// 記録済みのテクスチャ転送コマンドを即時実行し、完了まで待機する
    /// </summary>
    void FlushTextureUploads();

    // --- ディスクリプタハンドル / RTV割り当て ---
    /// <summary>
    /// 新しいRTVインデックスを割り当てて返す
    /// </summary>
    /// <returns>割り当てられたRTVインデックス</returns>
    uint32_t AllocateRTVIndex()
    {
        assert(nextRtvIndex_ < kMaxRTVCount_);
        return nextRtvIndex_++;
    }

    /// <summary>
    /// 指定インデックスのRTV CPUディスクリプタハンドルを取得する
    /// </summary>
    /// <param name="index">RTVインデックス</param>
    /// <returns>CPUディスクリプタハンドル</returns>
    D3D12_CPU_DESCRIPTOR_HANDLE GetRTVCPUDescriptorHandle(uint32_t index);

    /// <summary>
    /// 指定インデックスのSRV CPUディスクリプタハンドルを取得する
    /// </summary>
    /// <param name="index">SRVインデックス</param>
    /// <returns>CPUディスクリプタハンドル</returns>
    D3D12_CPU_DESCRIPTOR_HANDLE GetSRVCPUDescriptorHandle(uint32_t index);

    /// <summary>
    /// 指定インデックスのSRV GPUディスクリプタハンドルを取得する
    /// </summary>
    /// <param name="index">SRVインデックス</param>
    /// <returns>GPUディスクリプタハンドル</returns>
    D3D12_GPU_DESCRIPTOR_HANDLE GetSRVGPUDescriptorHandle(uint32_t index);

    /// <summary>
    /// DSV先頭のCPUディスクリプタハンドルを取得する
    /// </summary>
    /// <returns>CPUディスクリプタハンドル</returns>
    D3D12_CPU_DESCRIPTOR_HANDLE GetDSVCPUDescriptorHandle() const;

    // --- Getter ---
    /// <summary>
    /// DirectX 12デバイスを取得する
    /// </summary>
    /// <returns>ID3D12Deviceへのポインタ</returns>
    ID3D12Device* GetDevice() const { return device_.Get(); }

    /// <summary>
    /// グラフィックスコマンドリストを取得する
    /// </summary>
    /// <returns>ID3D12GraphicsCommandListへのポインタ</returns>
    ID3D12GraphicsCommandList* GetCommandList() const { return commandList_.Get(); }

    /// <summary>
    /// コマンドキューを取得する
    /// </summary>
    /// <returns>ID3D12CommandQueueへのポインタ</returns>
    ID3D12CommandQueue* GetCommandQueue() const { return commandQueue_.Get(); }

    /// <summary>
    /// フェンス待機用イベントハンドルを取得する
    /// </summary>
    /// <returns>イベントハンドル</returns>
    HANDLE GetfenceEvent() { return fenceEvent_; }

    /// <summary>
    /// 深度ステンシルリソースを取得する
    /// </summary>
    /// <returns>ID3D12Resourceへのポインタ</returns>
    ID3D12Resource* GetDepthStencilResource() { return depthStencilResource_.Get(); }

    /// <summary>
    /// スワップチェーンのバックバッファ数を取得する
    /// </summary>
    /// <returns>バックバッファ数</returns>
    size_t GetSwapChainResourcesNum() const { return swapChainResources_.size(); }

private:
    // --- 内部初期化関数 ---
    /// <summary>
    /// DXGIファクトリとD3D12デバイスを初期化する
    /// </summary>
    void DeviceInitialize();

    /// <summary>
    /// コマンドキュー・コマンドアロケータ・コマンドリストを初期化する
    /// </summary>
    void CommonInitialize();

    /// <summary>
    /// テクスチャ転送用の共有アップロードバッファを初期化する
    /// </summary>
    void UploadBufferInitialize();

    /// <summary>
    /// スワップチェーンを初期化する
    /// </summary>
    void SwapChainInitialize();

    /// <summary>
    /// 深度バッファリソースを初期化する
    /// </summary>
    void DepthBufferInitialize();

    /// <summary>
    /// RTV/SRV/DSVの各種ディスクリプタヒープを初期化する
    /// </summary>
    void DescriptorInitialize();

    /// <summary>
    /// スワップチェーン用RTVを初期化する
    /// </summary>
    void RtvInitialize();

    /// <summary>
    /// 深度ステンシルビュー（DSV）を初期化する
    /// </summary>
    void DepthStencilInitialize();

    /// <summary>
    /// GPU同期用フェンスとイベントを初期化する
    /// </summary>
    void FenceInitialize();

    /// <summary>
    /// ビューポートを初期化する
    /// </summary>
    void ViewportInitialize();

    /// <summary>
    /// シザー矩形を初期化する
    /// </summary>
    void ScissorRectInitialize();

    /// <summary>
    /// DXCシェーダーコンパイラを初期化する
    /// </summary>
    void DxcCompilerInitialize();

    /// <summary>
    /// FPS固定処理の基準時刻を初期化する
    /// </summary>
    void InitializeFixFPS();

    /// <summary>
    /// 60FPS固定のための待機処理を行い、基準時刻を更新する
    /// </summary>
    void UpdateFixFPS();

    // --- 内部ヘルパー関数 ---
    /// <summary>
    /// ヒープ先頭から指定インデックス分のCPUディスクリプタハンドルを計算する
    /// </summary>
    /// <param name="descriptorHeap">対象のディスクリプタヒープ</param>
    /// <param name="descriptorSize">ディスクリプタ1つあたりのサイズ</param>
    /// <param name="index">インデックス</param>
    /// <returns>計算されたCPUディスクリプタハンドル</returns>
    static D3D12_CPU_DESCRIPTOR_HANDLE GetCPUDescriptorHandle(const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize, uint32_t index);

    /// <summary>
    /// ヒープ先頭から指定インデックス分のGPUディスクリプタハンドルを計算する
    /// </summary>
    /// <param name="descriptorHeap">対象のディスクリプタヒープ</param>
    /// <param name="descriptorSize">ディスクリプタ1つあたりのサイズ</param>
    /// <param name="index">インデックス</param>
    /// <returns>計算されたGPUディスクリプタハンドル</returns>
    static D3D12_GPU_DESCRIPTOR_HANDLE GetGPUDescriptorHandle(const Microsoft::WRL::ComPtr<ID3D12DescriptorHeap>& descriptorHeap, uint32_t descriptorSize, uint32_t index);

private:
    // --- 外部システム参照 ---
    WinApp* winApp_ = nullptr;

    // --- デバイス・DXGI ---
    Microsoft::WRL::ComPtr<ID3D12Device> device_;
    Microsoft::WRL::ComPtr<IDXGIFactory7> dxgiFactory_;

    // --- コマンド関連 ---
    Microsoft::WRL::ComPtr<ID3D12CommandQueue> commandQueue_;
    Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commandList_;
    Microsoft::WRL::ComPtr<ID3D12CommandAllocator> commandAllocator_;

    // --- スワップチェーン / RTV ---
    Microsoft::WRL::ComPtr<IDXGISwapChain4> swapChain_;
    DXGI_SWAP_CHAIN_DESC1 swapChainDesc_ { };
    std::array<Microsoft::WRL::ComPtr<ID3D12Resource>, 2> swapChainResources_;
    D3D12_RENDER_TARGET_VIEW_DESC rtvDesc_ { };
    static inline const int kMaxRTVCount_ = 16;
    uint32_t nextRtvIndex_ = 2;
    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandles_[kMaxRTVCount_];

    // --- 深度バッファ ---
    Microsoft::WRL::ComPtr<ID3D12Resource> depthStencilResource_;

    // --- ディスクリプタヒープ・サイズ ---
    uint32_t desriptorSizeSRV_ = 0;
    uint32_t desriptorSizeRTV_ = 0;
    uint32_t desriptorSizeDSV_ = 0;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> rtvDescripotrHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> srvDescriptorHeap_;
    Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> dsvDescriptorHeap_;

    // --- テクスチャアップロード共有バッファ ---
    static constexpr uint64_t kUploadBufferSize_ = 32 * 1024 * 1024;
    Microsoft::WRL::ComPtr<ID3D12Resource> uploadBuffer_;
    uint64_t uploadBufferOffset_ = 0;
    bool hasPendingUploads_ = false;
    std::vector<Microsoft::WRL::ComPtr<ID3D12Resource>> fallbackIntermediateResources_;

    // --- フェンス・同期 ---
    Microsoft::WRL::ComPtr<ID3D12Fence> fence_;
    uint64_t fenceValue_ = 0;
    HANDLE fenceEvent_ = nullptr;

    // --- ビューポート / シザー矩形 ---
    D3D12_VIEWPORT viewport_ { };
    D3D12_RECT scissorRect_ { };

    // --- DXCシェーダーコンパイラ ---
    Microsoft::WRL::ComPtr<IDxcUtils> dxcUtils_;
    Microsoft::WRL::ComPtr<IDxcCompiler3> dxcCompiler_;
    Microsoft::WRL::ComPtr<IDxcIncludeHandler> includeHandler_;

    // --- FPS固定制御 ---
    std::chrono::steady_clock::time_point reference_;
};
}