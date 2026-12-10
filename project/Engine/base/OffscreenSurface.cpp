#include "OffscreenSurface.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include "WinApp.h"
namespace MyEngine {
void OffscreenSurface::Initialize(DirectXCommon* dxcommon, SrvManager* srvManager, uint32_t rtvIndex)
{
    dxCommon_ = dxcommon;
    srvManager_ = srvManager;
    this->rtvIndex_ = rtvIndex;

    // テクスチャリソース作成
    Vector4 clearColor = { 0.1f, 0.25f, 0.5f, 1.0f };
    resource_ = dxcommon->CreateRenderTextureResource(WinApp::kClientWidth_, WinApp::kClientHeight_, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, clearColor);

    // RTVの作成
    rtvHandleCPU_ = dxcommon->GetRTVCPUDescriptorHandle(rtvIndex);

    D3D12_RENDER_TARGET_VIEW_DESC rtvDesc { };
    rtvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;

    dxCommon_->GetDevice()->CreateRenderTargetView(resource_.Get(), &rtvDesc, rtvHandleCPU_);

    // SRVの作成
    srvIndex_ = srvManager_->Allocate();
    srvHandleGPU_ = srvManager_->GetGPUDescriptorHandle(srvIndex_);

    D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc { };
    srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srvDesc.Texture2D.MipLevels = 1;

    dxCommon_->GetDevice()->CreateShaderResourceView(resource_.Get(), &srvDesc, srvManager_->GetCPUDescriptorHandle(srvIndex_));

    // 深度用のSRVインデックスをSrvManagerから新しく確保
    depthSrvIndex_ = srvManager_->Allocate();
    depthSrvHandleGPU_ = srvManager_->GetGPUDescriptorHandle(depthSrvIndex_);

    ID3D12Resource* depthResource = dxCommon_->GetDepthStencilResource();

    // depth用のSRVを作る
    D3D12_SHADER_RESOURCE_VIEW_DESC depthTextureSrvDesc { };
    depthTextureSrvDesc.Format = DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    depthTextureSrvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    depthTextureSrvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    depthTextureSrvDesc.Texture2D.MipLevels = 1;

    dxCommon_->GetDevice()->CreateShaderResourceView(depthResource, &depthTextureSrvDesc, srvManager_->GetCPUDescriptorHandle(depthSrvIndex_));

    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

    D3D12_RESOURCE_BARRIER barrier { };
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = resource_.Get();
    // 作成直後は RENDER_TARGET なので、それを PIXEL_SHADER_RESOURCE に変えておく
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

    commandList->ResourceBarrier(1, &barrier);

    currentState_ = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;

    // コマンドを確定させて実行し、完了を待つ（これでステートが PSR で確定する）
    dxCommon_->FlushCommandQueue();
}

void OffscreenSurface::PreDraw(bool isSceneDraw)
{
    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

    // バリア
    TransitionTo(D3D12_RESOURCE_STATE_RENDER_TARGET);

    // メインシーンの描画時のみ深度バッファを結合してクリアする
    if (isSceneDraw) {
        D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = dxCommon_->GetDSVCPUDescriptorHandle();
        commandList->OMSetRenderTargets(1, &rtvHandleCPU_, false, &dsvHandle);
        commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

        // カラーのクリア
        float clearColor[] = { 0.1f, 0.25f, 0.5f, 1.0f };
        commandList->ClearRenderTargetView(rtvHandleCPU_, clearColor, 0, nullptr);
    } else {
        // ポストプロセス中は深度バッファを使わない(nullptr)
        commandList->OMSetRenderTargets(1, &rtvHandleCPU_, false, nullptr);
    }

    // ビューポート・シザーの設定
    D3D12_VIEWPORT viewport = { 0.0f, 0.0f, (float)WinApp::kClientWidth_, (float)WinApp::kClientHeight_, 0.0f, 1.0f };
    D3D12_RECT scissorRect = { 0, 0, WinApp::kClientWidth_, WinApp::kClientHeight_ };
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissorRect);
}

void OffscreenSurface::PostDraw()
{
    TransitionTo(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void OffscreenSurface::BeginInterruptDraw(bool attachDepth)
{
    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

    TransitionTo(D3D12_RESOURCE_STATE_RENDER_TARGET);

    // (割り込み)メインシーンの描画時のみ深度バッファを結合してクリアしない。
    if (attachDepth) {
        TransitionDepthTo(D3D12_RESOURCE_STATE_DEPTH_WRITE);
        D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = dxCommon_->GetDSVCPUDescriptorHandle();
        commandList->OMSetRenderTargets(1, &rtvHandleCPU_, false, &dsvHandle);
    } else {
        commandList->OMSetRenderTargets(1, &rtvHandleCPU_, false, nullptr);
    }

    // ビューポート・シザーの設定
    D3D12_VIEWPORT viewport = { 0.0f, 0.0f, (float)WinApp::kClientWidth_, (float)WinApp::kClientHeight_, 0.0f, 1.0f };
    D3D12_RECT scissorRect = { 0, 0, WinApp::kClientWidth_, WinApp::kClientHeight_ };
    commandList->RSSetViewports(1, &viewport);
    commandList->RSSetScissorRects(1, &scissorRect);
}

void OffscreenSurface::EndInterruptDraw()
{
    // 描画ができるように
    TransitionTo(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void OffscreenSurface::TransitionDepthToShaderResource()
{
    TransitionDepthTo(D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

void OffscreenSurface::TransitionDepthToWritable()
{
    TransitionDepthTo(D3D12_RESOURCE_STATE_DEPTH_WRITE);
}

void OffscreenSurface::TransitionTo(D3D12_RESOURCE_STATES nextState)
{
    // ステートが同じなら早期リターン
    if (currentState_ == nextState) {
        return;
    }

    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();
    // バリア
    D3D12_RESOURCE_BARRIER barrier { };
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    barrier.Transition.pResource = resource_.Get();
    barrier.Transition.StateBefore = currentState_;
    barrier.Transition.StateAfter = nextState;
    commandList->ResourceBarrier(1, &barrier);

    // ステート追跡
    currentState_ = nextState;
}
void OffscreenSurface::TransitionDepthTo(D3D12_RESOURCE_STATES nextState)
{
    if (currentDepthState_ == nextState) {
        return;
    }

    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();
    D3D12_RESOURCE_BARRIER depthBarrier { };
    depthBarrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    depthBarrier.Flags = D3D12_RESOURCE_BARRIER_FLAG_NONE;
    depthBarrier.Transition.pResource = dxCommon_->GetDepthStencilResource();
    depthBarrier.Transition.StateBefore = currentDepthState_;
    depthBarrier.Transition.StateAfter = nextState;
    commandList->ResourceBarrier(1, &depthBarrier);

    currentDepthState_ = nextState;
}
}
