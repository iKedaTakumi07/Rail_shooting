#define NOMINMAX

#include "HitUI.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/base/Math.h"
#include "../../../Engine/scene/SceneManager.h"
#include <algorithm>
#include <vector>

using namespace MyEngine;
std::unique_ptr<HitUI> HitUI::instance_ = nullptr;

HitUI* HitUI::GetInstance()
{
    if (!instance_) {

        instance_ = std::make_unique<HitUI>(ConstructorKey());
    }
    return instance_.get();
}

void HitUI::Initialize()
{
    // HITスプライト "resources/UI/Game/number/HitUI.png"

    numberList_ = {
        "resources/UI/Game/number/HitUINumber0.png",
        "resources/UI/Game/number/HitUINumber1.png",
        "resources/UI/Game/number/HitUINumber2.png",
        "resources/UI/Game/number/HitUINumber3.png",
        "resources/UI/Game/number/HitUINumber4.png",
        "resources/UI/Game/number/HitUINumber5.png",
        "resources/UI/Game/number/HitUINumber6.png",
        "resources/UI/Game/number/HitUINumber7.png",
        "resources/UI/Game/number/HitUINumber8.png",
        "resources/UI/Game/number/HitUINumber9.png",
    };
}

void HitUI::SetUp(int score, const MyEngine::Vector3& position)
{
    auto* camera = CameraManager::GetInstance()->GetActiveCamera();
    if (!camera) {
        return;
    }

    // 数字を桁ごとに分ける
    int number = std::max(0, score);
    std::vector<int> digits;
    if (number == 0) {
        digits.push_back(0);
    } else {
        while (number > 0) {
            digits.push_back(number % 10);
            number /= 10;
        }
        std::reverse(digits.begin(), digits.end());
    }

    // スクリーン座標に変換
    Vector2 screenPos = WorldToScreen(position, camera);

    // スプライト生成
    const float digitsTotalWidth = static_cast<float>(digits.size()) * kDigitSpacing;
    const float totalWidth = digitsTotalWidth + kHitGapX + kHitWidth;
    const float startX = screenPos.x - (totalWidth * 0.5f);
    const float startY = screenPos.y - (kDigitHeight * 0.5f);

    HitUIData data;
    data.lifeTimer = 0.0f;
    data.digitCount = static_cast<int>(digits.size());

    data.digitSprites.reserve(digits.size());
    for (int i = 0; i < data.digitCount; ++i) {
        auto digitSprite = std::make_unique<Sprite>();
        digitSprite->Initialize(numberList_[digits[i]]);
        digitSprite->SetSize(Vector2(kDigitWidth, kDigitHeight));
        digitSprite->SetPosition(Vector2(startX + kDigitSpacing * i, startY));
        data.digitSprites.push_back(std::move(digitSprite));
    }

    data.hitSprite = std::make_unique<Sprite>();
    data.hitSprite->Initialize("resources/UI/Game/number/HitUI.png");
    data.hitSprite->SetSize(Vector2(kHitWidth, kHitHeight));
    data.hitSprite->SetPosition(Vector2(startX + digitsTotalWidth + kHitGapX, startY));

    sprites_.push_back(std::move(data));

    // リストへ追加
    sprites_.push_back(std::move(data));
}

void HitUI::Update()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    for (auto& data : sprites_) {
        // 時間経過を加算
        data.lifeTimer += deltaTime;

        // 時間経過で透明に
        float alpha = std::clamp(1.0f - (data.lifeTimer / kLifeTimeMax), 0.0f, 1.0f);
        Vector4 color = { 1.0f, 1.0f, 1.0f, alpha };

        if (data.hitSprite) {
            data.hitSprite->SetColor(color);
            data.hitSprite->Update();
        }
        for (int i = 0; i < data.digitCount; ++i) {
            if (data.digitSprites[i]) {
                data.digitSprites[i]->SetColor(color);
                data.digitSprites[i]->Update();
            }
        }
    }

    // 削除
    std::erase_if(sprites_, [](const HitUIData& data) {
        return data.lifeTimer >= kLifeTimeMax;
    });
}

void HitUI::Clear()
{
    sprites_.clear();
}

void HitUI::Draw()
{
    for (auto& data : sprites_) {
        data.hitSprite->Draw();
        for (int i = 0; i < data.digitCount; ++i) {
            if (data.digitSprites[i]) {
                data.digitSprites[i]->Draw();
            }
        }
    }
}
