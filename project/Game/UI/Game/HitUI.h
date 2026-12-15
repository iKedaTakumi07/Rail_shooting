#pragma once
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace MyEngine {
class Sprite;
}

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
    /// <summary>
    /// 配置
    /// </summary>
    /// <param name="number">ヒット数</param>
    void SetUp(int number);

    /// <summary>
    /// 描画
    /// </summary>
    void Draw();

private:
    friend struct std::default_delete<HitUI>;
    ~HitUI() = default;

private:
    static std::unique_ptr<HitUI> instance_;

    std::vector<std::unique_ptr<MyEngine::Sprite>> sprite_;
};
