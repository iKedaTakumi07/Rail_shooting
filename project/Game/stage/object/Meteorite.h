#pragma once
#include "../../../Engine/base/Math.h"
#include <array>
#include <memory>
#include <random>
#include <string>

namespace MyEngine {
class Model;
class Camera;
class Object3d;
}

class Meteorite {
public:
    void Initialize();

    void Update();

    void Draw();

private:
    float randomFloat(const float min, const float max)
    {
        std::uniform_real_distribution<float> dist(min, max);
        return dist(randomEngine_);
    };

private:
    MyEngine::Camera* camera_ = nullptr; // カメラポインタ
    std::string objPatan_; // オブジェクトバターン
    std::mt19937 randomEngine_;

    static inline const int kMaxFrontSideMetrorite = 5;
    static inline const int kMaxBackSideMetrorite = 15;

    std::unique_ptr<MyEngine::Model> objectModel_;
    MyEngine::Vector3 changePos_ = { -20.0f, 10.0f, -40.0f };
    MyEngine::Vector3 speedMin_ = { -3.0f, -1.0f, -1.0f };
    MyEngine::Vector3 speedMax_ = { -0.5f, 1.0f, 1.0f };

    MyEngine::Vector3 randomeFrontSidePosMax_ = { 40.0f, 10.0f, -11.0f };
    MyEngine::Vector3 randomeFrontSidePosMin_ = { 20.0f, -10.0f, -20.0f };
    std::array<MyEngine::Transform, kMaxFrontSideMetrorite> frontSidetransform_;
    std::array<std::unique_ptr<MyEngine::Object3d>, kMaxFrontSideMetrorite> frontSideMetroriteObject_;
    std::array<MyEngine::Vector3, kMaxFrontSideMetrorite> frontSideSpeed_ = { 0.0f, 0.0f, 0.0f }; // 隕石の速度

    MyEngine::Vector3 randomeBackSidePosMax_ = { 40.0f, 10.0f, 22.0f };
    MyEngine::Vector3 randomeBackSidePosMin_ = { 20.0f, -10.0f, 11.0f };
    std::array<MyEngine::Transform, kMaxBackSideMetrorite> backSidetransform_;
    std::array<std::unique_ptr<MyEngine::Object3d>, kMaxBackSideMetrorite> backSideMetroriteObject_;
    std::array<MyEngine::Vector3, kMaxBackSideMetrorite> backSideSpeed_ = { 0.0f, 0.0f, 0.0f }; // 隕石の速度
};
