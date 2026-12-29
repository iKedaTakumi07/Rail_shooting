#pragma once
#include "../../Engine/base/Math.h"
#include "../../resources/nlohmann/json.hpp"
#include <memory>
#include <vector>

namespace MyEngine {
class Model;
class Object3d;
}

class StageDataPreview {
public:
    enum class Mode {
        kNone,
        kEnemy,
        kObject,
        kRail
    };

    StageDataPreview() = default;
    ~StageDataPreview();

    /// <summary>
    /// 共有Boxモデルの初期化
    /// </summary>
    void Initialize();

    /// <summary>
    /// 毎フレーム更新
    /// </summary>
    void Update(float deltaTime,
        const nlohmann::ordered_json& enemyJson,
        const nlohmann::ordered_json& objectJson,
        const nlohmann::ordered_json& railJson);

    /// <summary>
    /// 半透明Boxの描画
    /// </summary>
    void Draw();

    // モード・選択制御
    void SetEnabled(bool enabled) { isEnabled_ = enabled; }
    bool IsEnabled() const { return isEnabled_; }

    void SetMode(Mode mode) { mode_ = mode; }
    Mode GetMode() const { return mode_; }

    void SetSelectedEnemy(int enemyIdx, int waypointSegmentIdx = -1)
    {
        if (selectedEnemyIndex_ != enemyIdx || selectedWaypointIndex_ != waypointSegmentIdx) {
            selectedEnemyIndex_ = enemyIdx;
            selectedWaypointIndex_ = waypointSegmentIdx;
            enemyLoopTimer_ = 0.0f;
        }
    }

    void SetSelectedObject(int objectIdx) { selectedObjectIndex_ = objectIdx; }

    void SetSelectedRailSegment(int segmentIdx)
    {
        if (selectedRailSegment_ != segmentIdx) {
            selectedRailSegment_ = segmentIdx;
            railLoopTimer_ = 0.0f;
        }
    }
    void SetRailLoopDuration(float duration) { railLoopDuration_ = (duration > 0.1f) ? duration : 0.1f; }
    float GetRailLoopDuration() const { return railLoopDuration_; }

private:
    void EnsureBoxObjects(size_t count);
    void UpdateEnemyPreview(float deltaTime, const nlohmann::ordered_json& enemyJson);
    void UpdateObjectPreview(const nlohmann::ordered_json& objectJson);
    void UpdateRailPreview(float deltaTime, const nlohmann::ordered_json& railJson);

private:
    bool isEnabled_ = true;
    Mode mode_ = Mode::kEnemy;

    // 選択インデックス
    int selectedEnemyIndex_ = -1;
    int selectedWaypointIndex_ = -1; // -1: 出現位置のみ / >=0:該当ウェイポイント1区間をループ
    int selectedObjectIndex_ = -1;
    int selectedRailSegment_ = -1; // [i+1] をループ

    // ループ再生タイマー
    float enemyLoopTimer_ = 0.0f;
    float railLoopTimer_ = 0.0f;
    float railLoopDuration_ = 2.5f;

    // 共有Boxモデルと描画プール
    std::unique_ptr<MyEngine::Model> boxModel_;
    std::vector<std::unique_ptr<MyEngine::Object3d>> previewObjects_;
    size_t activeDrawCount_ = 0;
};
