#pragma once
#include "../../../Engine/2d/Sprite.h"
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>
#include "../../../Engine/base/Math.h"

struct HitUIData {
    std::unique_ptr<MyEngine::Sprite> hitSprite; // HITスプライト
    std::array<std::unique_ptr<MyEngine::Sprite>, 2> digitSprites; // 数字スプライト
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
    std::array<std::string, 10> numberList_; // マクロもどき

    std::vector<HitUIData> sprites_;
};
