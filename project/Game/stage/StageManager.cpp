#define NOMINMAX

#include "StageManager.h"
#include "../../Engine/base/PostProcess.h"
#include "../../Engine/scene/SceneManager.h"
#include "../../resources/nlohmann/json.hpp"
#include "../Particle/field/WindStreakParticle.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>

using namespace MyEngine;
using json = nlohmann::json;

void StageManager::Initialize(const std::string& filePath)
{
    jsonFilePath_ = filePath;
    isBossCutscene_ = false;
    isBossBattle_ = false;
    scrollSpeedMultiplier_ = 1.0f;
    targetSpeedMultiplier_ = 1.0f;
    currentZ_ = -kScrollSpeed * 5.0f; // 進行速度の5秒分前

    PostProcess::GetInstance()->SetRadialBlurParam(Vector2(0.5f, 0.5f), 0.0f);
    PostProcess::GetInstance()->SetRadialBlur(false);

    windStreakParitcle_ = std::make_unique<WindStreakParitcle>();
    windStreakParitcle_->Initialize();

    LoadStageData(jsonFilePath_);
}

void StageManager::Update()
{
    if (isBossCutscene_ || isPaused_) {
        return;
    }

    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();

    float t = 1.0f - std::exp(-kSpeedLerpRate * deltaTime);
    scrollSpeedMultiplier_ += (targetSpeedMultiplier_ - scrollSpeedMultiplier_) * t;

    currentZ_ += kScrollSpeed * scrollSpeedMultiplier_ * deltaTime;
    BulrUpdate();

    windStreakParitcle_->Update(scrollSpeedMultiplier_);
}

void StageManager::Draw3D()
{
    // いらぬ
}

void StageManager::SetScrollSpeedMultiplier(int speedDir)
{
    if (speedDir > 0) {
        targetSpeedMultiplier_ = 1.5f; // ブースト時の目標倍率
    } else if (speedDir < 0) {
        targetSpeedMultiplier_ = 0.5f; // ブレーキ時の目標倍率
    } else {
        targetSpeedMultiplier_ = 1.0f; // 通常巡行の目標倍率
    }
}

void StageManager::BulrUpdate()
{
    constexpr float kBlurThreshold = 1.005f;

    // ブラー消去
    if (scrollSpeedMultiplier_ <= kBlurThreshold) {
        if (PostProcess::GetInstance()->IsRadialBlur()) {
            PostProcess::GetInstance()->SetRadialBlurParam(Vector2(0.5f, 0.5f), 0.0f);
            PostProcess::GetInstance()->SetRadialBlur(false);
        }
        return;
    }

    // ブースト域（1.0 < scrollSpeedMultiplier_ <= kBoostMultiplier）のブラー適用
    if (!PostProcess::GetInstance()->IsRadialBlur()) {
        PostProcess::GetInstance()->SetRadialBlur(true);
    }

    float denom = std::max(kBoostMultiplier - 1.0f, 0.0001f);
    float t = std::clamp((scrollSpeedMultiplier_ - 1.0f) / denom, 0.0f, 1.0f);
    float kBlurWidth = blurMultiplier_ * t;

    PostProcess::GetInstance()->SetRadialBlurParam(Vector2(0.5f, 0.5f), kBlurWidth);
}

void StageManager::ResetBoostEffects()
{
    targetSpeedMultiplier_ = 1.0f;
    scrollSpeedMultiplier_ = 1.0f;

    if (PostProcess::GetInstance()->IsRadialBlur()) {
        PostProcess::GetInstance()->SetRadialBlurParam(Vector2(0.5f, 0.5f), 0.0f);
        PostProcess::GetInstance()->SetRadialBlur(false);
    }

    if (windStreakParitcle_) {
        windStreakParitcle_->Update(scrollSpeedMultiplier_);
    }
}

Vector3 StageManager::CalcRailPosition()
{
    const auto& points = stageData_.controlPoints;

    if (points.empty()) {
        return { 0.0f, 0.0f, currentZ_ };
    }
    if (points.size() == 1) {
        return { points[0].position.x, points[0].position.y, currentZ_ };
    }
    if (currentZ_ <= points[0].position.z) {
        return { points[0].position.x, points[0].position.y, currentZ_ };
    }

    for (size_t i = 0; i < points.size() - 1; ++i) {
        const Vector3& p1 = points[i].position;
        const Vector3& p2 = points[i + 1].position;

        if (currentZ_ >= p1.z && currentZ_ <= p2.z) {
            float dz = p2.z - p1.z;
            float t = (dz > 0.0001f) ? (currentZ_ - p1.z) / dz : 0.0f;

            const Vector3& p0 = (i == 0) ? p1 : points[i - 1].position;
            const Vector3& p3 = (i + 2 < points.size()) ? points[i + 2].position : p2;

            return CatmullRom(p0, p1, p2, p3, t);
        }
    }

    const Vector3& lastP = points.back().position;
    return { lastP.x, lastP.y, currentZ_ };
}

MyEngine::Vector2 StageManager::CalcRailMoveLimit() const
{
    const auto& points = stageData_.controlPoints;
    constexpr float kDefaultLimitX = 8.0f;
    constexpr float kDefaultLimitY = 5.0f;

    if (points.empty()) {
        return { kDefaultLimitX, kDefaultLimitY };
    }
    if (points.size() == 1 || currentZ_ <= points[0].position.z) {
        return { points[0].limitX, points[0].limitY };
    }

    for (size_t i = 0; i < points.size() - 1; ++i) {
        const auto& p1 = points[i];
        const auto& p2 = points[i + 1];

        if (currentZ_ >= p1.position.z && currentZ_ <= p2.position.z) {
            float dz = p2.position.z - p1.position.z;
            float t = (dz > 0.0001f) ? (currentZ_ - p1.position.z) / dz : 0.0f;

            // 移動限界はオーバーシュート防止のため線形補間(std::lerp)で算出
            float lx = std::lerp(p1.limitX, p2.limitX, t);
            float ly = std::lerp(p1.limitY, p2.limitY, t);
            return { std::max(0.5f, lx), std::max(0.5f, ly) };
        }
    }

    const auto& lastP = points.back();
    return { lastP.limitX, lastP.limitY };
}

void StageManager::LoadStageData(const std::string& filePath)
{
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return;
    }

    json data;
    try {
        file >> data;
    } catch (const json::parse_error& e) {
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;
        return;
    }

    stageData_.controlPoints.clear();
    stageData_.stageID = 0;

    if (data.contains("stage_id") && data["stage_id"].is_number()) {
        stageData_.stageID = data.value("stage_id", 0);
    } else {
        std::cerr << "Warning: 'stage_id' is missing or not a number." << std::endl;
    }

    if (data.contains("control_points") && data["control_points"].is_array()) {
        for (const auto& pointData : data["control_points"]) {
            if (pointData.is_object()) {
                RailControlPoint cp;
                cp.position.x = pointData.value("x", 0.0f);
                cp.position.y = pointData.value("y", 0.0f);
                cp.position.z = pointData.value("z", 0.0f);
                cp.limitX = std::max(0.5f, pointData.value("limitX", 8.0f));
                cp.limitY = std::max(0.5f, pointData.value("limitY", 5.0f));
                stageData_.controlPoints.push_back(cp);
            }
        }
    }

    // z座標昇順でソート
    std::sort(stageData_.controlPoints.begin(), stageData_.controlPoints.end(),
        [](const RailControlPoint& a, const RailControlPoint& b) { return a.position.z < b.position.z; });
}
