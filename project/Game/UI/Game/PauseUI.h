#pragma once
#include "../../../Engine/base/Math.h"
#include <memory>
namespace MyEngine {
class Sprite;
}

class PauseUI {
public:
    enum class State {
        kNull = -1,
        kGameReturn, // ゲームへ戻る
        kReset, //  再トライ
        kReturnSelect, // ステージ選択移行
    };

    void Initialize();

    void Update();

    void Draw();

    void SpritDraw();

public:
    void PauseUpdate();

    // GeT関数
    bool GetPause() const { return isPause_; }
    bool GetResetOrder() const { return isResetOrder_; }
    bool GetSelectOrder() const { return isSelectOrder_; }

private:
    bool isPause_ = false; // ポーズ中かどうか
    bool isResetOrder_ = false; // リトライするか
    bool isSelectOrder_ = false; // セレクトシーンに戻るか

    float prevStickY_ = 0.0f;

    // UI(スプライト)
    std::unique_ptr<MyEngine::Sprite> pauseUI1_;
    std::unique_ptr<MyEngine::Sprite> gameReturn_;
    std::unique_ptr<MyEngine::Sprite> reset_;
    std::unique_ptr<MyEngine::Sprite> returnSelect_;

    MyEngine::Vector2 gameReturnBaseSize_ { 1.0f, 1.0f };
    MyEngine::Vector2 resetBaseSize_ { 1.0f, 1.0f };
    MyEngine::Vector2 returnSelectBaseSize_ { 1.0f, 1.0f };

    float size_ = 1.0f; // 可変式スケール倍率
    float maxSize_ = 1.2f;
    float minSize_ = 0.8f;
    float speed_ = 0.5f;

    State nowChoice_ = State::kNull; // 選択状態
};
