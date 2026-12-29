#define NOMINMAX

#include "StageDataPreview.h"
#include "../../Engine/3d/Model.h"
#include "../../Engine/3d/ModelManager.h"
#include "../../Engine/3d/Object3d.h"
#include <algorithm>
#include <cmath>

using namespace MyEngine;
using json = nlohmann::ordered_json;

StageDataPreview::~StageDataPreview() = default;

void StageDataPreview::Initialize()
{
    ModelManager::GetInstance()->LoadModel("cube.obj");
    boxModel_ = std::make_unique<Model>();
    boxModel_->Initialize("resources", "cube.obj");
    boxModel_->SetMaterialColor(Vector4(1.0f, 1.0f, 1.0f, 0.45f));
}

void StageDataPreview::Update(float deltaTime, const nlohmann::ordered_json& enemyJson, const nlohmann::ordered_json& objectJson, const nlohmann::ordered_json& railJson)
{
    activeDrawCount_ = 0;
    if (!isEnabled_ || !boxModel_) {
        return;
    }

    switch (mode_) {
    case Mode::kEnemy:
        UpdateEnemyPreview(deltaTime, enemyJson);
        break;
    case Mode::kObject:
        UpdateObjectPreview(objectJson);
        break;
    case Mode::kRail:
        UpdateRailPreview(deltaTime, railJson);
        break;
    case Mode::kNone:
    default:
        break;
    }
}

void StageDataPreview::Draw()
{
    if (!isEnabled_) {
        return;
    }
    for (size_t i = 0; i < activeDrawCount_; ++i) {
        if (previewObjects_[i]) {
            previewObjects_[i]->Draw();
        }
    }
}

void StageDataPreview::EnsureBoxObjects(size_t count)
{
    while (previewObjects_.size() < count) {
        auto obj = std::make_unique<Object3d>();
        obj->Initialize();
        obj->SetModel(boxModel_.get());
        previewObjects_.push_back(std::move(obj));
    }
}

void StageDataPreview::UpdateEnemyPreview(float deltaTime, const nlohmann::ordered_json& enemyJson)
{
    if (!enemyJson.contains("enemies") || !enemyJson["enemies"].is_array()) {
        return;
    }
    const auto& enemies = enemyJson["enemies"];
    if (selectedEnemyIndex_ < 0 || selectedEnemyIndex_ >= static_cast<int>(enemies.size())) {
        return;
    }

    const auto& item = enemies[selectedEnemyIndex_];
    Vector3 spawnPos = { 0.0f, 0.0f, 40.0f };
    if (item.contains("pos") && item["pos"].is_object()) {
        spawnPos.x = item["pos"].value("x", 0.0f);
        spawnPos.y = item["pos"].value("y", 0.0f);
        spawnPos.z = item["pos"].value("z", 40.0f);
    }

    // ウェイポイント1区間ループ再生
    Vector3 drawPos = spawnPos;
    bool hasWpPreview = false;

    if (selectedWaypointIndex_ >= 0 && item.contains("waypoints") && item["waypoints"].is_array()) {
        const auto& waypoints = item["waypoints"];
        if (selectedWaypointIndex_ < static_cast<int>(waypoints.size())) {
            const auto& wp = waypoints[selectedWaypointIndex_];

            // 始点（
            Vector3 startPos = spawnPos;
            if (selectedWaypointIndex_ > 0 && waypoints[selectedWaypointIndex_ - 1].contains("pos")) {
                const auto& prev = waypoints[selectedWaypointIndex_ - 1]["pos"];
                startPos = { prev.value("x", 0.0f), prev.value("y", 0.0f), prev.value("z", 40.0f) };
            }

            // 終点
            Vector3 endPos = startPos;
            if (wp.contains("pos") && wp["pos"].is_object()) {
                endPos = { wp["pos"].value("x", 0.0f), wp["pos"].value("y", 0.0f), wp["pos"].value("z", 40.0f) };
            }

            float moveDur = std::max(0.05f, wp.value("moveDuration", 1.5f));
            float stayDur = std::max(0.0f, wp.value("stayDuration", 1.0f));
            float cycle = moveDur + stayDur;

            enemyLoopTimer_ = std::fmod(enemyLoopTimer_ + deltaTime, cycle);
            float t = std::clamp(enemyLoopTimer_ / moveDur, 0.0f, 1.0f);

            drawPos = {
                std::lerp(startPos.x, endPos.x, t),
                std::lerp(startPos.y, endPos.y, t),
                std::lerp(startPos.z, endPos.z, t)
            };

            // 0: 移動中プレビュー 1: 始点マーカー 2: 終点マーカー
            EnsureBoxObjects(3);
            previewObjects_[0]->SetScale({ 1.5f, 1.5f, 1.5f });
            previewObjects_[0]->SetTranslate(drawPos);

            previewObjects_[0]->Update();

            previewObjects_[1]->SetScale({ 0.7f, 0.7f, 0.7f });
            previewObjects_[1]->SetTranslate(startPos);
            previewObjects_[1]->Update();

            previewObjects_[2]->SetScale({ 0.7f, 0.7f, 0.7f });
            previewObjects_[2]->SetTranslate(endPos);
            previewObjects_[2]->Update();

            activeDrawCount_ = 3;
            hasWpPreview = true;
        }
    }

    if (!hasWpPreview) {
        EnsureBoxObjects(1);
        previewObjects_[0]->SetScale({ 1.5f, 1.5f, 1.5f });
        previewObjects_[0]->SetTranslate(spawnPos);
        previewObjects_[0]->Update();
        activeDrawCount_ = 1;
    }
}

void StageDataPreview::UpdateObjectPreview(const nlohmann::ordered_json& objectJson)
{
    if (!objectJson.contains("Object") || !objectJson["Object"].is_array()) {
        return;
    }
    const auto& objects = objectJson["Object"];
    if (selectedObjectIndex_ < 0 || selectedObjectIndex_ >= static_cast<int>(objects.size())) {
        return;
    }

    const auto& item = objects[selectedObjectIndex_];
    Vector3 pos = { 0.0f, 0.0f, 40.0f };
    Vector3 scale = { 1.0f, 1.0f, 1.0f };

    if (item.contains("pos") && item["pos"].is_object()) {
        pos = { item["pos"].value("x", 0.0f), item["pos"].value("y", 0.0f), item["pos"].value("z", 40.0f) };
    }
    if (item.contains("Scale") && item["Scale"].is_object()) {
        scale = { item["Scale"].value("x", 1.0f), item["Scale"].value("y", 1.0f), item["Scale"].value("z", 1.0f) };
    }

    EnsureBoxObjects(1);
    previewObjects_[0]->SetScale(scale);
    previewObjects_[0]->SetTranslate(pos);

    previewObjects_[0]->Update();
    activeDrawCount_ = 1;
}

void StageDataPreview::UpdateRailPreview(float deltaTime, const nlohmann::ordered_json& railJson)
{
    if (!railJson.contains("control_points") || !railJson["control_points"].is_array()) {
        return;
    }
    const auto& points = railJson["control_points"];
    if (points.size() < 2) {
        return;
    }
    if (selectedRailSegment_ < 0 || selectedRailSegment_ + 1 >= static_cast<int>(points.size())) {
        return;
    }

    const auto& p1 = points[selectedRailSegment_];
    const auto& p2 = points[selectedRailSegment_ + 1];

    Vector3 startPos = { p1.value("x", 0.0f), p1.value("y", 0.0f), p1.value("z", 0.0f) };
    Vector3 endPos = { p2.value("x", 0.0f), p2.value("y", 0.0f), p2.value("z", 0.0f) };

    railLoopTimer_ = std::fmod(railLoopTimer_ + deltaTime, railLoopDuration_);
    float t = std::clamp(railLoopTimer_ / railLoopDuration_, 0.0f, 1.0f);

    Vector3 currentPos = {
        std::lerp(startPos.x, endPos.x, t),
        std::lerp(startPos.y, endPos.y, t),
        std::lerp(startPos.z, endPos.z, t)
    };

    // 0: レールカメラ位置ダミーBox 1: 始点 2: 終点
    EnsureBoxObjects(3);
    previewObjects_[0]->SetScale({ 1.2f, 1.2f, 2.0f });
    previewObjects_[0]->SetTranslate(currentPos);
    previewObjects_[0]->Update();

    previewObjects_[1]->SetScale({ 0.6f, 0.6f, 0.6f });
    previewObjects_[1]->SetTranslate(startPos);
    previewObjects_[1]->Update();

    previewObjects_[2]->SetScale({ 0.6f, 0.6f, 0.6f });
    previewObjects_[2]->SetTranslate(endPos);
    previewObjects_[2]->Update();

    activeDrawCount_ = 3;
}
