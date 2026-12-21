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
}

void HitUI::SetUp(int score, const MyEngine::Vector3& position)
{
    // 数字を桁ごとに分ける
    int number = score;
    std::vector<int> digits;
    digits[0] = number / 100; // 百の位
    digits[1] = (number / 10) % 10; // 十の位
    digits[2] = number % 10; // 一の位ist;

    // フォントの位置
    Vector2 screenPos = WorldToScreen(position, CameraManager::GetInstance()->GetActiveCamera());


    // 生成、vectorに挿入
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
