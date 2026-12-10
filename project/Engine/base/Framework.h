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

class Framework {
public:
    virtual ~Framework() = default;

    // 実行
    void Run();

    // 初期化
    virtual void Initialize();

    // 更新
    virtual void Update();

    // 描画
    virtual void Draw() = 0;

    // 終了
    virtual void Finalize();

    virtual bool IsEndRequst();
    void RequestEnd() { endRequst_ = true; }

    // get
    BaseScene* GetBaseScene() { return baseScene_.get(); }
    DirectXCommon* GetDirectXCommon() { return dxCommon_.get(); }
    SrvManager* GetSrvManager() { return srvManager_.get(); }
    ImGuiManager* GetImGuiManager() { return imguiManager_.get(); }
    OffscreenSurface* GetOffScreenSurface() { return offscreenSurface_.get(); } // そのほか
    OffscreenSurface* GetOffScreenSurfaceB() { return offscreenSurfaceB_.get(); } // 分離フィルターの中間バッフア

private:
    // ゲーム終了クラス
    bool endRequst_ = false;

    // dxCommon
    std::unique_ptr<DirectXCommon> dxCommon_ = nullptr;
    // srvマネージャー
    std::unique_ptr<SrvManager> srvManager_ = nullptr;
    // IMGUIマネージャー
    std::unique_ptr<ImGuiManager> imguiManager_ = nullptr;

    // ベースシーン
    std::unique_ptr<BaseScene> baseScene_ = nullptr;
    // シーンファクトリー
    std::unique_ptr<AbstractSceneFactory> sceneFactory_ = nullptr;
    // offscreen()
    std::unique_ptr<OffscreenSurface> offscreenSurface_ = nullptr;
    std::unique_ptr<OffscreenSurface> offscreenSurfaceB_ = nullptr; // 分離フィルターの中間バッフア
    // postProcess
    std::unique_ptr<PostProcess> postProcess_ = nullptr;
};
}