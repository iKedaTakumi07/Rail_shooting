#pragma once
#include "../Engine/base/PostProcess.h"
#include <string>

class SceneTransition {
public:
    enum class State {
        kNone, // 遷移なし
        kIn, // フェードイン（画面が現れる）
        kOut // フェードアウト（画面が溶けて消える）
    };

    void Initialize(const std::string& maskTexturePath);
    void Start(State state, float duration);
    void Update(float deltaTime);

    bool IsFinished() const { return isFinished_; }
    State GetState() const { return currentState_; }
    void SetMask(const std::string& maskTexturePath) const;

private:
    State currentState_ = State::kNone;
    float duration_ = 1.0f;
    float timer_ = 0.0f;
    bool isFinished_ = false;

    MyEngine::PostProcess::dissolveData maskData_ { };
};
