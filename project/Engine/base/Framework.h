#pragma once
#include <memory>

#include "../3d/Camera.h"
#include "../3d/CameraManager.h"
#include "../3d/LightManager.h"
#include "../io/Input.h"
#include "../scene/base/AbstractSceneFactory.h"
#include "../scene/base/BaseScene.h"
#include "DirectXCommon.h"
#include "ImGuiManager.h"
#include "OffscreenSurface.h"
#include "PostProcess.h"
#include "SrvManager.h"

namespace MyEngine {
class WinApp;
class SpriteCommon;
class Object3dCommon;
class ModelCommon;

/**
 * @brief ゲームアプリケーション全体のライフサイクルを管理する基底フレームワーククラス
 *
 * ウィンドウ・DirectX・入力・オーディオ・各種マネージャー・オフスクリーン描画などの
 * 初期化・更新・終了処理を一括で制御する。
 */
class Framework {
public:
    // --- デストラクタ ---
    /// <summary>
    /// 仮想デストラクタ
    /// </summary>
    virtual ~Framework() = default;

    // --- ライフサイクル ---
    /// <summary>
    /// 初期化・メインループ（更新/描画）・終了処理を実行する
    /// </summary>
    void Run();

    /// <summary>
    /// エンジン基盤および各マネージャーを初期化する
    /// </summary>
    virtual void Initialize();

    /// <summary>
    /// 入力・カメラ・ライト・パーティクル等の毎フレーム更新を行う
    /// </summary>
    virtual void Update();

    /// <summary>
    /// 描画処理を行う（派生クラスで実装）
    /// </summary>
    virtual void Draw() = 0;

    /// <summary>
    /// 各種マネージャーおよびリソースの終了処理を行う
    /// </summary>
    virtual void Finalize();

    // --- 終了制御 ---
    /// <summary>
    /// 終了リクエストが出ているか判定する
    /// </summary>
    /// <returns>終了する場合は true</returns>
    virtual bool IsEndRequst();

    /// <summary>
    /// アプリケーションの終了をリクエストする
    /// </summary>
    void RequestEnd() { endRequst_ = true; }

    // --- Getter ---
    /// <summary>
    /// ベースシーンへのポインタを取得する
    /// </summary>
    /// <returns>BaseSceneへのポインタ</returns>
    BaseScene* GetBaseScene() { return baseScene_.get(); }

    /// <summary>
    /// DirectXCommonへのポインタを取得する
    /// </summary>
    /// <returns>DirectXCommonへのポインタ</returns>
    DirectXCommon* GetDirectXCommon() { return dxCommon_.get(); }

    /// <summary>
    /// SrvManagerへのポインタを取得する
    /// </summary>
    /// <returns>SrvManagerへのポインタ</returns>
    SrvManager* GetSrvManager() { return srvManager_.get(); }

    /// <summary>
    /// ImGuiManagerへのポインタを取得する
    /// </summary>
    /// <returns>ImGuiManagerへのポインタ</returns>
    ImGuiManager* GetImGuiManager() { return imguiManager_.get(); }

    /// <summary>
    /// メインのオフスクリーンサーフェスを取得する
    /// </summary>
    /// <returns>OffscreenSurfaceへのポインタ</returns>
    OffscreenSurface* GetOffScreenSurface() { return offscreenSurface_.get(); }

    /// <summary>
    /// 分離フィルター用の中間オフスクリーンサーフェスを取得する
    /// </summary>
    /// <returns>OffscreenSurfaceへのポインタ</returns>
    OffscreenSurface* GetOffScreenSurfaceB() { return offscreenSurfaceB_.get(); }

private:
    // --- 終了フラグ ---
    bool endRequst_ = false;

    // --- 基盤システム ---
    std::unique_ptr<DirectXCommon> dxCommon_ = nullptr;
    std::unique_ptr<SrvManager> srvManager_ = nullptr;
    std::unique_ptr<ImGuiManager> imguiManager_ = nullptr;

    // --- シーン管理 ---
    std::unique_ptr<BaseScene> baseScene_ = nullptr;
    std::unique_ptr<AbstractSceneFactory> sceneFactory_ = nullptr;

    // --- 描画ターゲット / ポストプロセス ---
    std::unique_ptr<OffscreenSurface> offscreenSurface_ = nullptr;
    std::unique_ptr<OffscreenSurface> offscreenSurfaceB_ = nullptr;
    std::unique_ptr<PostProcess> postProcess_ = nullptr;
};
}