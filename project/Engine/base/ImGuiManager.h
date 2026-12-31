#pragma once
#include <stdint.h>

#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h"
#include "../externals/imgui/imgui_impl_dx12.h"
#include "../externals/imgui/imgui_impl_win32.h"
#endif

namespace MyEngine {
class WinApp;
class DirectXCommon;
class SrvManager;

/**
 * @brief DirectX 12およびWin32環境におけるImGuiの初期化・フレーム制御・描画を管理するクラス
 */
class ImGuiManager {
public:
    // --- ライフサイクル ---
    /// <summary>
    /// ImGuiのコンテキストおよびWin32/DX12バックエンドを初期化する
    /// </summary>
    /// <param name="dxCommon">DirectXCommonへのポインタ</param>
    /// <param name="srvManager">SrvManagerへのポインタ</param>
    void Initialize(DirectXCommon* dxCommon, SrvManager* srvManager);

    /// <summary>
    /// ImGuiのフレーム受付を開始する
    /// </summary>
    void Begin();

    /// <summary>
    /// ImGuiのフレーム受付を終了し、描画コマンドデータを生成する
    /// </summary>
    void End();

    /// <summary>
    /// 生成されたImGui描画データをコマンドリストへ記録して描画する
    /// </summary>
    void Draw();

    /// <summary>
    /// ImGuiのDX12/Win32バックエンドおよびコンテキストを終了・破棄する
    /// </summary>
    void Finalize();

private:
    // --- 外部システム参照 ---
    WinApp* winApp_ = nullptr;
    DirectXCommon* dxCommon_ = nullptr;
    SrvManager* srvManager_ = nullptr;

    // --- SRV管理 ---
    uint32_t srvIndex_ = 0;
};
}