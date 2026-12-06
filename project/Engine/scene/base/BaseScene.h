#pragma once
namespace MyEngine {
class SceneManager;
class Camera;

class BaseScene {
public:
    virtual ~BaseScene() = default;

    // 初期化
    virtual void Initialize();

    // 終了
    virtual void Finalize();

    // 毎フレーム更新
    virtual void Update();

    // 描画
    virtual void Draw();

    virtual void SetSceneManager(SceneManager* sceneManager) { sceneManager_ = sceneManager; }

    // set

    void SetCamera(Camera* camera) { camera_ = camera; }
    // get
    virtual SceneManager* GetSceneManager() { return sceneManager_; }

    Camera* GetCamera() { return camera_; }

private:
    // シーンマネージャー(貸出)
    SceneManager* sceneManager_ = nullptr;

    Camera* camera_ = nullptr;
};
}