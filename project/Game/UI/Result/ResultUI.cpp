#include "ResultUI.h"
#include "../../Loder/GameScoreManager.h"
#include "../Engine/2d/Sprite.h"
#include "../Engine/base/WinApp.h"
#include "../Engine/io/Input.h"
#include "../Engine/scene/SceneManager.h"
#include "../Game/Loder/StageDataLoad.h"
#include "../resources/nlohmann/json.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

using namespace MyEngine;
using json = nlohmann::json;

void ResultUI::Initialize()
{
    numberList_ = {
        "resources/UI/number/GameNumber0.png",
        "resources/UI/number/GameNumber1.png",
        "resources/UI/number/GameNumber2.png",
        "resources/UI/number/GameNumber3.png",
        "resources/UI/number/GameNumber4.png",
        "resources/UI/number/GameNumber5.png",
        "resources/UI/number/GameNumber6.png",
        "resources/UI/number/GameNumber7.png",
        "resources/UI/number/GameNumber8.png",
        "resources/UI/number/GameNumber9.png"
    };

    // ランダムエンジン初期化
    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    // ステージの敵の数を調べる
    popEnemyFilePath_ = StageDataLoad::GetInstance()->GetEnemyPopData();
    maxEnemies();

    // 撃破点/最大Hit数を読み込む
    numberOfDefeats_ = GameScoreManager::GetInstance()->GetTotalScore();
    maxHitCount_ = GameScoreManager::GetInstance()->GetMaxHitCount();

    // ウインドウ
    resultWindowUI_ = std::make_unique<Sprite>();
    resultWindowUI_->Initialize("resources/UI/ResultWindow.png");
    resultWindowUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 2.0f, WinApp::kClientHeight_ / 8.0f * 4.0f));
    resultWindowUI_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    // リザルト
    resultUI_ = std::make_unique<Sprite>();
    resultUI_->Initialize("resources/UI/ResultUI1.png");
    resultUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 2.0f, WinApp::kClientHeight_ / 8.0f * 1.0f));
    resultUI_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    // 撃破数
    defeats_ = std::make_unique<Sprite>();
    defeats_->Initialize("resources/UI/ResultUI2.png");
    defeats_->SetPosition(Vector2(WinApp::kClientWidth_ / 3.0f, WinApp::kClientHeight_ / 8.0f * 3.0f)); // 中心位置
    defeats_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    // 最大hit数
    maxHITUI_ = std::make_unique<Sprite>();
    maxHITUI_->Initialize("resources/UI/ResultUI3.png");
    maxHITUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 3.0f, WinApp::kClientHeight_ / 8.0f * 5.0f));
    maxHITUI_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    // 勲章
    medalUI_ = std::make_unique<Sprite>();
    medalUI_->Initialize("resources/UI/medal.png");
    medalUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 4.0f * 3.0f, WinApp::kClientHeight_ / 8.0f * 3.0f));
    medalUI_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    // 案内
    selectUI_ = std::make_unique<Sprite>();
    selectUI_->Initialize("resources/UI/ResultUI4_a.png");
    selectUI_->SetPosition(Vector2(WinApp::kClientWidth_ / 2.0f, WinApp::kClientHeight_ / 8.0f * 7.0f)); // 中心位置
    selectUI_->SetAnchorPoint(Vector2(0.5f, 0.5f));

    resultUIBaseSize_ = resultUI_->GetSize();
    defeatsBaseSize_ = defeats_->GetSize();
    maxHITBaseSize_ = maxHITUI_->GetSize();
    resultWindowSize_ = resultWindowUI_->GetSize();

    isUIDraw_ = false;
    SetNumber();
}

void ResultUI::Update()
{
    auto* input = Input::GetInstance();
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    if (input->IsControllerConnected()) {
        selectUI_->SetTexture("resources/UI/ResultUI4_b.png");
    } else {
        selectUI_->SetTexture("resources/UI/ResultUI4_a.png");
    }

    if (isUIDraw_ && !isAllAnimationEnd_) {
        if (!isWindowAnimationEnd_) {
            WindowOpen(deltaTime);
        } else {
            ResultUIUpdate(deltaTime);
            NumberUpdate(deltaTime);
        }
    }

    resultUI_->Update();
    defeats_->Update();
    selectUI_->Update();
    maxHITUI_->Update();
    medalUI_->Update();
    resultWindowUI_->Update();

    for (auto& sprite : defeatsNumber_) {
        if (sprite) {
            sprite->Update();
        }
    }
    for (auto& sprite : animationDefeatsNumber_) {
        if (sprite) {
            sprite->Update();
        }
    }
    for (auto& sprite : maxHitNumber_) {
        if (sprite) {
            sprite->Update();
        }
    }
    for (auto& sprite : animationMaxHitNumber_) {
        if (sprite) {
            sprite->Update();
        }
    }
}

void ResultUI::SpritDraw()
{
    if (!isUIDraw_) {
        return;
    }

    resultWindowUI_->Draw();

    if (!isWindowAnimationEnd_) {
        return;
    }

    maxHITUI_->Draw();
    medalUI_->Draw();
    resultUI_->Draw();
    defeats_->Draw();

    if (isNumberAnimationEnd_) {
        for (auto& sprite : defeatsNumber_) {
            if (sprite) {
                sprite->Draw();
            }
        }
        for (auto& sprite : maxHitNumber_) {
            if (sprite) {
                sprite->Draw();
            }
        }
        selectUI_->Draw(); // ステージセレクト
    } else {
        for (auto& sprite : animationDefeatsNumber_) {
            if (sprite) {
                sprite->Draw(); // ダミー演出
            }
        }
        for (auto& sprite : animationMaxHitNumber_) {
            if (sprite) {
                sprite->Draw();
            }
        }
    }
}

void ResultUI::StartAnimation()
{
    isUIDraw_ = true;
    windowUITimer_ = kwindowUIDuration_;
    animatonUITimer_ = kAnimatonUIDuration_;
    numberAnimationTimer_ = 2.0f;

    isWindowAnimationEnd_ = false;
    isUIAnimationEnd_ = false;
    isNumberAnimationEnd_ = false;
    isAllAnimationEnd_ = false;

    resultWindowUI_->SetSize({ resultWindowSize_.x, 0.0f });
    resultUI_->SetSize({ resultUIBaseSize_.x, 0.0f });
    defeats_->SetSize({ defeatsBaseSize_.x, 0.0f });
    maxHITUI_->SetSize({ maxHITBaseSize_.x, 0.0f });
}

void ResultUI::SkipAnimation()
{
    isWindowAnimationEnd_ = true;
    isAllAnimationEnd_ = true;
    isNumberAnimationEnd_ = true;
    isUIAnimationEnd_ = true;

    resultWindowUI_->SetSize(resultWindowSize_);
    maxHITUI_->SetSize(maxHITBaseSize_);
    resultUI_->SetSize(resultUIBaseSize_);
    defeats_->SetSize(defeatsBaseSize_);
}

void ResultUI::WindowOpen(float deltaTime)
{
    // 早期リターン
    if (isWindowAnimationEnd_) {
        return;
    }

    windowUITimer_ -= deltaTime;
    float t = std::clamp(1.0f - (windowUITimer_ / kwindowUIDuration_), 0.0f, 1.0f);
    if (t >= 1.0f) {
        isWindowAnimationEnd_ = true;
    }

    resultWindowUI_->SetSize({ resultWindowSize_.x, resultWindowSize_.y * t });
}

void ResultUI::SetNumber()
{
    // 1000以上かどうか(カンスト999)
    int tempDefeats = std::clamp(numberOfDefeats_, 0, 999);
    digits_[0] = tempDefeats / 100; // 百の位
    digits_[1] = (tempDefeats / 10) % 10; // 十の位
    digits_[2] = tempDefeats % 10; // 一の位

    // 最大HIT数
    int tempMaxHit = std::clamp(maxHitCount_, 0, 999);
    maxHitDigits_[0] = tempMaxHit / 100;
    maxHitDigits_[1] = (tempMaxHit / 10) % 10;
    maxHitDigits_[2] = tempMaxHit % 10;

    // 文字のスペース
    float startX = WinApp::kClientWidth_ / 2.0f;
    float startY = WinApp::kClientHeight_ / 8.0f * 3.0f;
    float maxHitStartY = WinApp::kClientHeight_ / 8.0f * 5.0f;
    float spriteSpacing = 64.0f;

    // 撃破点
    for (size_t i = 0; i < defeatsNumber_.size(); ++i) {
        defeatsNumber_[i] = std::make_unique<Sprite>();
        defeatsNumber_[i]->Initialize(numberList_[digits_[i]]);

        // 横並びに配置（X軸にオフセットを加算）
        Vector2 pos(startX + (i * spriteSpacing), startY);
        defeatsNumber_[i]->SetPosition(pos);
        defeatsNumber_[i]->SetAnchorPoint(Vector2(0.5f, 0.5f));
    }

    for (size_t i = 0; i < animationDefeatsNumber_.size(); ++i) {
        animationDefeatsNumber_[i] = std::make_unique<Sprite>();
        animationDefeatsNumber_[i]->Initialize(numberList_[digits_[i]]);

        // 横並びに配置（X軸にオフセットを加算）
        Vector2 pos(startX + (i * spriteSpacing), startY);
        animationDefeatsNumber_[i]->SetPosition(pos);
        animationDefeatsNumber_[i]->SetAnchorPoint(Vector2(0.5f, 0.5f));
    }

    // 最大HIT
    for (size_t i = 0; i < maxHitNumber_.size(); ++i) {
        maxHitNumber_[i] = std::make_unique<Sprite>();
        maxHitNumber_[i]->Initialize(numberList_[maxHitDigits_[i]]);
        maxHitNumber_[i]->SetPosition(Vector2(startX + (i * spriteSpacing), maxHitStartY));
        maxHitNumber_[i]->SetAnchorPoint(Vector2(0.5f, 0.5f));
    }

    for (size_t i = 0; i < animationMaxHitNumber_.size(); ++i) {
        animationMaxHitNumber_[i] = std::make_unique<Sprite>();
        animationMaxHitNumber_[i]->Initialize(numberList_[maxHitDigits_[i]]);
        animationMaxHitNumber_[i]->SetPosition(Vector2(startX + (i * spriteSpacing), maxHitStartY));
        animationMaxHitNumber_[i]->SetAnchorPoint(Vector2(0.5f, 0.5f));
    }
}

void ResultUI::maxEnemies()
{
    std::ifstream file(popEnemyFilePath_);
    if (!file.is_open())
        return;

    json data;
    try {
        file >> data;
    } catch (const json::parse_error& e) {
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;
        return;
    }

    maxNumberOfEnemies_ = 0;

    if (data.contains("enemies") && data["enemies"].is_array()) {
        maxNumberOfEnemies_ = static_cast<int>(data["enemies"].size());
    }
}

void ResultUI::ResultUIUpdate(float deltaTime)
{
    // 早期リターン
    if (isUIAnimationEnd_) {
        return;
    }

    animatonUITimer_ -= deltaTime;
    float t = std::clamp(1.0f - (animatonUITimer_ / kAnimatonUIDuration_), 0.0f, 1.0f);
    if (t >= 1.0f) {
        isUIAnimationEnd_ = true;
    }

    resultUI_->SetSize({ resultUIBaseSize_.x, resultUIBaseSize_.y * t });
    defeats_->SetSize({ defeatsBaseSize_.x, defeatsBaseSize_.y * t });
    maxHITUI_->SetSize({ maxHITBaseSize_.x, maxHITBaseSize_.y * t });
}

void ResultUI::NumberUpdate(float deltaTime)
{
    // 早期リターン
    if (isNumberAnimationEnd_) {
        return;
    }

    numberAnimationTimer_ -= deltaTime;

    // 両方完了済みなら終わり
    if (numberAnimationTimer_ <= 0.0f) {
        isNumberAnimationEnd_ = true;
    }
    if (isNumberAnimationEnd_ && isUIAnimationEnd_) {
        isAllAnimationEnd_ = true;
    }

    // アニメーション用のスプライトをコロコロ変える
    if (!isNumberAnimationEnd_) {
        std::uniform_int_distribution<int> dist(0, 9);

        if (numberAnimationTimer_ <= 1.5f) {
            animationDefeatsNumber_[0]->SetTexture(numberList_[digits_[0]], false);
        } else {
            animationDefeatsNumber_[0]->SetTexture(numberList_[dist(randomEngine_)], false);
        }
        if (numberAnimationTimer_ <= 1.0f) {
            animationDefeatsNumber_[1]->SetTexture(numberList_[digits_[1]], false);
        } else {
            animationDefeatsNumber_[1]->SetTexture(numberList_[dist(randomEngine_)], false);
        }
        animationDefeatsNumber_[2]->SetTexture(numberList_[dist(randomEngine_)], false); // 位置の位は終わるまでランダム

        // 最大HIT
        if (numberAnimationTimer_ <= 1.5f) {
            animationMaxHitNumber_[0]->SetTexture(numberList_[maxHitDigits_[0]], false);
        } else {
            animationMaxHitNumber_[0]->SetTexture(numberList_[dist(randomEngine_)], false);
        }
        if (numberAnimationTimer_ <= 1.0f) {
            animationMaxHitNumber_[1]->SetTexture(numberList_[maxHitDigits_[1]], false);
        } else {
            animationMaxHitNumber_[1]->SetTexture(numberList_[dist(randomEngine_)], false);
        }
        animationMaxHitNumber_[2]->SetTexture(numberList_[dist(randomEngine_)], false);
    }
}
