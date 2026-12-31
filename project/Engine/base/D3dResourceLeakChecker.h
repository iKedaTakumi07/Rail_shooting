#pragma once

namespace MyEngine {

/**
 * @brief DirectX 12およびDXGIのリソースリークを終了時に検出・出力するクラス
 */
class D3dResourceLeakChecker {
public:
    // --- デストラクタ ---
    /// <summary>
    /// デストラクタ（生存中のD3D12/DXGIオブジェクトをデバッグ出力へ報告する）
    /// </summary>
    ~D3dResourceLeakChecker();
};
}