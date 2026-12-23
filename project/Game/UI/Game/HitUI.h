#pragma once
#include "../../../Engine/2d/Sprite.h"
#include "../../../Engine/base/Math.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct HitUIData {
    std::unique_ptr<MyEngine::Sprite> hitSprite; // HITスプライト
    std::vector<std::unique_ptr<MyEngine::Sprite>> digitSprites; // 数字スプライト
    int digitCount = 0; // 数字カウント
    float lifeTimer = 0.0f; // ライフカウント
};

class HitUI {
public:
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class HitUI;
    };

    explicit HitUI(ConstructorKey) { }

    static HitUI* GetInstance();

    HitUI(const HitUI&) = delete;
    HitUI& operator=(const HitUI&) = delete;

public:
    void Initialize();

    /// <summary>
    /// 配置（スクリーン座標とスコアを受け取る）
    /// </summary>
    void SetUp(int score, const MyEngine::Vector3& position);

    /// <summary>
    /// 更新
    /// </summary>
    void Update();

    /// <summary>
    /// 表示消去
    /// </summary>
    void Clear();

    /// <summary>
    /// 描画
    /// </summary>
    void Draw();

private:
    friend struct std::default_delete<HitUI>;
    ~HitUI() = default;

private:
    static std::unique_ptr<HitUI> instance_;
    static constexpr float kLifeTimeMax = 2.0f;
    static constexpr float kDigitWidth = 32.0f; // 数字1桁の幅
    static constexpr float kDigitHeight = 48.0f; // 数字1桁の高さ
    static constexpr float kHitWidth = 96.0f; // hitスプライトの幅
    static constexpr float kHitHeight = 48.0f; // hitスプライトの高さ
    static constexpr float kDigitSpacing = 32.0f; // 重なり防止
    static constexpr float kHitGapX = 4.0f; // 数字とhitの隙間(px)

    std::array<std::string, 10> numberList_; // マクロもどき

    std::vector<HitUIData> sprites_;
};
