#include "../../Engine/base/Math.h"
#include "../Particle/field/WindStreakParticle.h"
#include <memory>
#include <vector>

struct RailControlPoint {
    MyEngine::Vector3 position = { 0.0f, 0.0f, 0.0f };
    float limitX = 8.0f; // この制御点における左右の移動限界
    float limitY = 5.0f; // この制御点における上下の移動限界
};

struct StageData {
    int stageID;
    std::vector<RailControlPoint> controlPoints;
};

class StageManager {
public:
    void Initialize(const std::string& filePath);

    void Update();

    void Draw3D();

    void ReloadJson()
    {
        LoadStageData(jsonFilePath_);
    }

public:
    // Get関数
    float GetCurrentZ() const { return currentZ_; }
    void SetCurrentZ(float z) { currentZ_ = z; }
    bool IsReachedEnd() const
    {
        if (stageData_.controlPoints.empty()) {
            return false;
        }
        return currentZ_ >= stageData_.controlPoints.back().position.z;
    }

    bool IsPaused() const { return isPaused_; }
    void SetPause(bool pause) { isPaused_ = pause; }

    StageData& GetStageData() { return stageData_; }
    const std::string& GetJsonFilePath() const { return jsonFilePath_; }

    void SetScrollSpeedMultiplier(int speedDir);
    float GetScrollSpeedMultiplier() const { return scrollSpeedMultiplier_; }
    void BulrUpdate();
    void ResetBoostEffects();

    // レールの中心座標を求める
    MyEngine::Vector3 CalcRailPosition();
    // 現在の進行Zにおける左右・上下の移動限界範囲を求める（x: limitX, y: limitY）
    MyEngine::Vector2 CalcRailMoveLimit() const;

private:
    /// <summary>
    /// Json読み込み―
    /// </summary>
    /// <param name="filePath">読み込み対象のファイル</param>
    void LoadStageData(const std::string& filePath);

private:
    // 書き込みのデータ
    std::string jsonFilePath_; // 読み込んでいるJSONのパス
    // ステージ内容
    StageData stageData_;

    // 進行制御用
    float currentZ_ = 0.0f; // 現在の進行Z座標
    const float kScrollSpeed = 20.0f; // 前進する速度(ブースト頭で切り替わるカモメ)
    const float kBoostMultiplier = 1.5f; // ブースト時の最大倍率
    const float kBrakeMultiplier = 0.5f; // ブレーキ時の最小倍率
    float scrollSpeedMultiplier_ = 1.0f;
    float targetSpeedMultiplier_ = 1.0f; // 目標進行速度倍率
    const float kSpeedLerpRate = 4.0f; // 加減速の追従スピード
    float blurMultiplier_ = 0.005f; // ブラー倍率

    bool isPaused_ = false; // 特殊停止
    bool isBossCutscene_ = false; // 演出
    bool isBossBattle_ = false; // ボス戦中フラグ

    std::unique_ptr<WindStreakParitcle> windStreakParitcle_;
};