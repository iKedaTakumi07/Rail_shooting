#pragma once
#include "../../Engine/base/Math.h"
#include <memory>
#include <string>

namespace MyEngine {
class Model;
class Camera;
class Object3d;
}
class Skydome {
public:
    void Initialize();

    void Update();

    void Draw();

    void SetTexture(const std::string& maskTexturePath) const;

private:
private:
    MyEngine::Camera* camera_ = nullptr; // カメラポインタ
    std::string objPatan_; // オブジェクトバターン

    MyEngine::Transform transform_;

    std::unique_ptr<MyEngine::Model> objectModel_;
    std::unique_ptr<MyEngine::Object3d> object3d_;
};
