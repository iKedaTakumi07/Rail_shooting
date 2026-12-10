#pragma once
#include "../../externals/DirectXTex/DirectXTex.h"
#include <cstdint>
#include <d3d12.h>
#include <memory>
#include <wrl.h>
namespace MyEngine {
class DirectXCommon;
class SrvManager;

class OffscreenSurface {
public:
    // 初期化
    void Initialize(DirectXCommon* dxcommon, SrvManager* srvManager, uint32_t rtvIndex);

    // ハンドル取得
    D3D12_GPU_DESCRIPTOR_HANDLE GetSRVHandle() { return srvHandleGPU_; }
    D3D12_GPU_DESCRIPTOR_HANDLE GetDepthSRVHandle() const { return depthSrvHandleGPU_; }

    // 引数を追加して、シーン描画とポストプロセス描画を区別できるようにする
    void PreDraw(bool isSceneDraw = false); // 描画先をこのテクスチャに切り替える
    void PostDraw(); // 描画を終了し、テクスチャとして使える状態にする

    // 割り込み描画
    void BeginInterruptDraw(bool attachDepth);
    void EndInterruptDraw();

    void TransitionDepthToShaderResource();
    void TransitionDepthToWritable();

private:
    void TransitionTo(D3D12_RESOURCE_STATES nextState);
    void TransitionDepthTo(D3D12_RESOURCE_STATES nextState);

private:
    // メンバ変数として保持しておく必要があるもの
    DirectXCommon* dxCommon_ = nullptr;
    SrvManager* srvManager_ = nullptr;

    Microsoft::WRL::ComPtr<ID3D12Resource> resource_;
    D3D12_RESOURCE_STATES currentState_ = D3D12_RESOURCE_STATE_RENDER_TARGET; // ステートを追跡
    D3D12_RESOURCE_STATES currentDepthState_ = D3D12_RESOURCE_STATE_DEPTH_WRITE; // 深度も追跡

    uint32_t rtvIndex_;
    uint32_t srvIndex_;

    D3D12_CPU_DESCRIPTOR_HANDLE rtvHandleCPU_;
    D3D12_GPU_DESCRIPTOR_HANDLE srvHandleGPU_;

    uint32_t depthSrvIndex_;
    D3D12_GPU_DESCRIPTOR_HANDLE depthSrvHandleGPU_;
};
}