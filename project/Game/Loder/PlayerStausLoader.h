#pragma once
#include "../../Engine/base/Math.h"
#include "../../resources/nlohmann/json.hpp"
#include <string>

using json = nlohmann::ordered_json;

/// <summary>
/// JSONで管理するプレイヤーのステータス一式
/// </summary>
struct PlayerStatus {
    // 基本・体力・当たり判定
    int maxHp = 100;
    int damage = 2;
    float invincibleTime = 1.0f;
    float colliderRadius = 0.4f;
    MyEngine::Vector3 modelExtents = { 2.8f, 0.6f, 2.3f };
    MyEngine::Vector3 powerUnitPos = { 0.0f, 0.05f, -0.75f };

    // 移動・速度・制限範囲
    float characterSpeed = 0.4f;
    float acceleration = 0.02f;
    float shiftUpSpeed = 1.25f;
    float friction = 0.87f;
    float moveLimitX = 8.0f;
    float moveLimitY = 5.0f;
    float moveMinLimitZ = 2.0f;
    float moveMaxLimitZ = 10.0f;

    // 機体の傾き（ラジアン）
    float maxRollShift = 1.5707963f; // pi * 0.5
    float maxRollNormal = 0.35f;
    float maxPitchAngle = 0.45f;
    float maxYawAngle = 0.35f;
    float shiftYawFactor = 0.2f;

    // 静止時のホバリング揺れ
    float hoverSpeed = 2.5f;
    float hoverAmount = 0.015f;
    float swaySpeed = 4.0f;
    float swayAmountZ = 0.025f;
    float swayAmountX = 0.015f;

    // ローリング設定
    float rollingTimer = 0.6f;
    float rollingCoolTimer = 1.0f;
    float inputReceptionHours = 0.35f;

    // ブースト・ブレーキ設定
    float speedChangeTimer = 3.0f;
    float speedChangeCoolTimer = 3.0f;

    // 射撃・チャージ・ロックオン
    float shotCoolTime = 0.20f;
    float chargeTime = 1.0f;
    float lockonAngleThreshold = 0.99f;
    float chargeReticleDist = 160.0f;
    float longReticleDist = 75.0f;
    float shortReticleDist = 50.0f;
};

class PlayerStatusLoader {
public:
    explicit PlayerStatusLoader(const std::string& filePath = "resources/json/playerStatus.json");

    // ろーど
    bool Load();

    // セーブ
    bool Save() const;

    // imgui描画
    bool DrawImGui();

    const PlayerStatus& GetStatus() const { return status_; }
    PlayerStatus& GetMutableStatus() { return status_; }

private:
    static json Vector3ToJson(const MyEngine::Vector3& v);
    static MyEngine::Vector3 JsonToVector3(const json& j, const MyEngine::Vector3& defaultVal);

private:
    std::string filePath_;
    PlayerStatus status_;
};
