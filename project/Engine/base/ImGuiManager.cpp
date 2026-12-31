#include "ImGuiManager.h"
#include "DirectXCommon.h"
#include "SrvManager.h"
#include "WinApp.h"

namespace MyEngine {
void ImGuiManager::Initialize([[maybe_unused]] DirectXCommon* dxCommon, [[maybe_unused]] SrvManager* srvManager)
{
#ifdef USE_IMGUI
    winApp_ = WinApp::GetInstance();
    dxCommon_ = dxCommon;
    srvManager_ = srvManager;

    // ImGuiコンテキストを生成しダークスタイルを適用
    ImGui::CreateContext();
    ImGui::StyleColorsDark();

    // Win32バックエンドを初期化
    ImGui_ImplWin32_Init(winApp_->GetHwnd());

    // DX12バックエンドの初期化情報を設定
    ImGui_ImplDX12_InitInfo initInfo = { };
    initInfo.Device = dxCommon_->GetDevice();
    initInfo.CommandQueue = dxCommon->GetCommandQueue();
    initInfo.NumFramesInFlight = static_cast<int>(dxCommon_->GetSwapChainResourcesNum());
    initInfo.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    initInfo.DSVFormat = DXGI_FORMAT_D24_UNORM_S8_UINT;
    initInfo.SrvDescriptorHeap = srvManager_->GetdescriptorHeap().Get();
    initInfo.UserData = srvManager_;

    // SrvManager経由でSRVを確保するコールバックを登録
    initInfo.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE* out_gpu_handle) {
        SrvManager* srvManager = static_cast<SrvManager*>(info->UserData);
        uint32_t index = srvManager->Allocate();
        *out_cpu_handle = srvManager->GetCPUDescriptorHandle(index);
        *out_gpu_handle = srvManager->GetGPUDescriptorHandle(index);
    };

    // SRV解放機能は未実装のため何もしないコールバックを登録
    initInfo.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE out_cpu_handle, D3D12_GPU_DESCRIPTOR_HANDLE out_gpu_handle) {
        (void)info;
        (void)out_cpu_handle;
        (void)out_gpu_handle;
    };

    // DX12バックエンドを初期化
    ImGui_ImplDX12_Init(&initInfo);
#endif
}

void ImGuiManager::Begin()
{
#ifdef USE_IMGUI
    // 新規フレームの受付を開始
    ImGui_ImplDX12_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
#endif
}

void ImGuiManager::End()
{
#ifdef USE_IMGUI
    // 描画用データを確定
    ImGui::Render();
#endif
}

void ImGuiManager::Draw()
{
#ifdef USE_IMGUI
    ID3D12GraphicsCommandList* commandList = dxCommon_->GetCommandList();

    // SRVディスクリプタヒープを設定してImGuiを描画
    ID3D12DescriptorHeap* ppHeaps[] = { srvManager_->GetdescriptorHeap().Get() };
    commandList->SetDescriptorHeaps(_countof(ppHeaps), ppHeaps);
    ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), commandList);
#endif
}

void ImGuiManager::Finalize()
{
#ifdef USE_IMGUI
    // バックエンドとコンテキストを破棄
    ImGui_ImplDX12_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
#endif
}
}