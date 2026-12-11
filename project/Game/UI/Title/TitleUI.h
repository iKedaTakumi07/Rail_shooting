#pragma once

#include <memory>
namespace MyEngine {
class Sprite;
}
class TitleUI {
public:
    // 初期化
    void Initialize();

    // 毎フレーム更新
    void Update();

    // 描画
    void Draw();
    void SpriteDraw();

public:
    bool GetIsEndGame() const { return isEndGame_; }
    bool GetIsStartGame() const { return isStartGame_; }
    bool GetIsLock() const { return isLock_; }

private:
    void StartGameUpdate();
    void EndGameUpdate();

private:
    enum class State {
        kNull = -1,
        kStartGame,
        kEndGame,
    };

    // 選択したもの
    State selectState_ = State::kNull;
    bool isLock_ = false;
    bool isEndGame_ = false;
    bool isStartGame_ = false;

    float prevStickY_ = 0.0f;

    // UI(スプライト)
    std::unique_ptr<MyEngine::Sprite> titleSelect_;
    std::unique_ptr<MyEngine::Sprite> titleNotSelect_;
    std::unique_ptr<MyEngine::Sprite> titleSelectEnd_;
    std::unique_ptr<MyEngine::Sprite> titleSelectStart_;

    std::unique_ptr<MyEngine::Sprite> titleScene_;
    std::unique_ptr<MyEngine::Sprite> titleScenestateUI_;
};
