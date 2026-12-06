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
        return dist(randomEngine);
    };

private:
    MyEngine::Camera* camera_ = nullptr; // カメラポインタ
    std::string objPatan_; // オブジェクトバターン
    std::mt19937 randomEngine;

    static inline const int maxFrontSideMetrorite = 5;
    static inline const int maxBackSideMetrorite = 15;

    std::unique_ptr<MyEngine::Model> ObjectModel;
    MyEngine::Vector3 ChangePos = { -20.0f, 10.0f, -40.0f };
    MyEngine::Vector3 speedMin = { -3.0f, -1.0f, -1.0f };
    MyEngine::Vector3 speedMax = { -0.5f, 1.0f, 1.0f };

    MyEngine::Vector3 randomeFrontSidePosMax = { 40.0f, 10.0f, -11.0f };
    MyEngine::Vector3 randomeFrontSidePosMin = { 20.0f, -10.0f, -20.0f };
    std::array<MyEngine::Transform, maxFrontSideMetrorite> frontSidetransform_;
    std::array<std::unique_ptr<MyEngine::Object3d>, maxFrontSideMetrorite> frontSideMetroriteObject_;
    std::array<MyEngine::Vector3, maxFrontSideMetrorite> frontSideSpeed = { 0.0f, 0.0f, 0.0f }; // 隕石の速度

    MyEngine::Vector3 randomeBackSidePosMax = { 40.0f, 10.0f, 22.0f };
    MyEngine::Vector3 randomeBackSidePosMin = { 20.0f, -10.0f, 11.0f };
    std::array<MyEngine::Transform, maxBackSideMetrorite> backSidetransform_;
    std::array<std::unique_ptr<MyEngine::Object3d>, maxBackSideMetrorite> backSideMetroriteObject_;
    std::array<MyEngine::Vector3, maxBackSideMetrorite> backSideSpeed = { 0.0f, 0.0f, 0.0f }; // 隕石の速度
};
