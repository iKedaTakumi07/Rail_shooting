#include "PlayerStatusLoader.h"
#include "../../externals/imgui/imgui.h"
#include <filesystem>
#include <fstream>
using namespace MyEngine;

PlayerStatusLoader::PlayerStatusLoader(const std::string& filePath)
    : filePath_(filePath)
{
}

bool PlayerStatusLoader::Load()
{
    std::ifstream ifs(filePath_);
    if (!ifs.is_open()) {
        return Save();
    }

    json root;
    try {
        ifs >> root;
    } catch (const json::parse_error&) {
        return false;
    }

    if (!root.contains("player") || !root["player"].is_object()) {
        return Save();
    }

    const json& p = root["player"];
    PlayerStatus def; // フォールバック用デフォルト値

    // 1. 基本・体力・当たり判定
    status_.maxHp = p.value("maxHp", def.maxHp);
    status_.damage = p.value("damage", def.damage);
    status_.invincibleTime = p.value("invincibleTime", def.invincibleTime);
    status_.colliderRadius = p.value("colliderRadius", def.colliderRadius);
    if (p.contains("modelExtents")) {
        status_.modelExtents = JsonToVector3(p["modelExtents"], def.modelExtents);
    }
    if (p.contains("powerUnitPos")) {
        status_.powerUnitPos = JsonToVector3(p["powerUnitPos"], def.powerUnitPos);
    }

    // 2. 移動・速度
    status_.characterSpeed = p.value("characterSpeed", def.characterSpeed);
    status_.acceleration = p.value("acceleration", def.acceleration);
    status_.shiftUpSpeed = p.value("shiftUpSpeed", def.shiftUpSpeed);
    status_.friction = p.value("friction", def.friction);
    status_.moveLimitX = p.value("moveLimitX", def.moveLimitX);
    status_.moveLimitY = p.value("moveLimitY", def.moveLimitY);

    // 3. 機体傾き
    status_.maxRollShift = p.value("maxRollShift", def.maxRollShift);
    status_.maxRollNormal = p.value("maxRollNormal", def.maxRollNormal);
    status_.maxPitchAngle = p.value("maxPitchAngle", def.maxPitchAngle);
    status_.maxYawAngle = p.value("maxYawAngle", def.maxYawAngle);
    status_.shiftYawFactor = p.value("shiftYawFactor", def.shiftYawFactor);

    // 4. ホバリング揺れ
    status_.hoverSpeed = p.value("hoverSpeed", def.hoverSpeed);
    status_.hoverAmount = p.value("hoverAmount", def.hoverAmount);
    status_.swaySpeed = p.value("swaySpeed", def.swaySpeed);
    status_.swayAmountZ = p.value("swayAmountZ", def.swayAmountZ);
    status_.swayAmountX = p.value("swayAmountX", def.swayAmountX);

    // 5. ローリング
    status_.rollingTimer = p.value("rollingTimer", def.rollingTimer);
    status_.rollingCoolTimer = p.value("rollingCoolTimer", def.rollingCoolTimer);
    status_.inputReceptionHours = p.value("inputReceptionHours", def.inputReceptionHours);

    // 6. ブースト・ブレーキ
    status_.speedChangeTimer = p.value("speedChangeTimer", def.speedChangeTimer);
    status_.speedChangeCoolTimer = p.value("speedChangeCoolTimer", def.speedChangeCoolTimer);

    // 7. 射撃・ロックオン
    status_.shotCoolTime = p.value("shotCoolTime", def.shotCoolTime);
    status_.chargeTime = p.value("chargeTime", def.chargeTime);
    status_.lockonAngleThreshold = p.value("lockonAngleThreshold", def.lockonAngleThreshold);
    status_.chargeReticleDist = p.value("chargeReticleDist", def.chargeReticleDist);
    status_.longReticleDist = p.value("longReticleDist", def.longReticleDist);
    status_.shortReticleDist = p.value("shortReticleDist", def.shortReticleDist);

    return true;
}

bool PlayerStatusLoader::Save() const
{
    std::filesystem::path path(filePath_);
    if (path.has_parent_path()) {
        std::filesystem::create_directories(path.parent_path());
    }

    // ordered_json により、ここで挿入した順序がそのままJSONに書き出される
    json p = json::object();

    // 1. 基本・体力・当たり判定
    p["maxHp"] = status_.maxHp;
    p["damage"] = status_.damage;
    p["invincibleTime"] = status_.invincibleTime;
    p["colliderRadius"] = status_.colliderRadius;
    p["modelExtents"] = Vector3ToJson(status_.modelExtents);
    p["powerUnitPos"] = Vector3ToJson(status_.powerUnitPos);

    // 2. 移動・速度
    p["characterSpeed"] = status_.characterSpeed;
    p["acceleration"] = status_.acceleration;
    p["shiftUpSpeed"] = status_.shiftUpSpeed;
    p["friction"] = status_.friction;
    p["moveLimitX"] = status_.moveLimitX;
    p["moveLimitY"] = status_.moveLimitY;

    // 3. 機体傾き
    p["maxRollShift"] = status_.maxRollShift;
    p["maxRollNormal"] = status_.maxRollNormal;
    p["maxPitchAngle"] = status_.maxPitchAngle;
    p["maxYawAngle"] = status_.maxYawAngle;
    p["shiftYawFactor"] = status_.shiftYawFactor;

    // 4. ホバリング揺れ
    p["hoverSpeed"] = status_.hoverSpeed;
    p["hoverAmount"] = status_.hoverAmount;
    p["swaySpeed"] = status_.swaySpeed;
    p["swayAmountZ"] = status_.swayAmountZ;
    p["swayAmountX"] = status_.swayAmountX;

    // 5. ローリング
    p["rollingTimer"] = status_.rollingTimer;
    p["rollingCoolTimer"] = status_.rollingCoolTimer;
    p["inputReceptionHours"] = status_.inputReceptionHours;

    // 6. ブースト・ブレーキ
    p["speedChangeTimer"] = status_.speedChangeTimer;
    p["speedChangeCoolTimer"] = status_.speedChangeCoolTimer;

    // 7. 射撃・ロックオン
    p["shotCoolTime"] = status_.shotCoolTime;
    p["chargeTime"] = status_.chargeTime;
    p["lockonAngleThreshold"] = status_.lockonAngleThreshold;
    p["chargeReticleDist"] = status_.chargeReticleDist;
    p["longReticleDist"] = status_.longReticleDist;
    p["shortReticleDist"] = status_.shortReticleDist;

    json root = json::object();
    root["player"] = p;

    std::ofstream ofs(filePath_);
    if (!ofs.is_open()) {
        return false;
    }

    // インデント幅4で整形出力
    ofs << root.dump(4) << std::endl;
    return true;
}

bool PlayerStatusLoader::DrawImGui()
{
    bool changed = false;
#ifdef USE_IMGUI
    if (ImGui::Begin("Player Status Editor")) {
        if (ImGui::Button("Save JSON")) {
            Save();
        }
        ImGui::SameLine();
        if (ImGui::Button("Reload JSON")) {
            if (Load()) {
                changed = true;
            }
        }
        ImGui::Separator();

        if (ImGui::CollapsingHeader("Basic & Collision", ImGuiTreeNodeFlags_DefaultOpen)) {
            changed |= ImGui::DragInt("Max HP", &status_.maxHp, 1, 1, 9999);
            changed |= ImGui::DragInt("Contact Damage", &status_.damage, 1, 0, 999);
            changed |= ImGui::DragFloat("Invincible Time", &status_.invincibleTime, 0.05f, 0.0f, 10.0f);
            changed |= ImGui::DragFloat("AABB Radius", &status_.colliderRadius, 0.05f, 0.1f, 5.0f);
            changed |= ImGui::DragFloat3("OBB Model Extents", &status_.modelExtents.x, 0.1f, 0.1f, 20.0f);
            changed |= ImGui::DragFloat3("Power Unit Pos", &status_.powerUnitPos.x, 0.05f, -10.0f, 10.0f);
        }

        if (ImGui::CollapsingHeader("Movement & Speed", ImGuiTreeNodeFlags_DefaultOpen)) {
            changed |= ImGui::DragFloat("Max Speed", &status_.characterSpeed, 0.01f, 0.01f, 5.0f);
            changed |= ImGui::DragFloat("Acceleration", &status_.acceleration, 0.005f, 0.001f, 1.0f);
            changed |= ImGui::DragFloat("Shift Up Speed", &status_.shiftUpSpeed, 0.05f, 0.5f, 5.0f);
            changed |= ImGui::DragFloat("Friction", &status_.friction, 0.01f, 0.5f, 0.99f);
            changed |= ImGui::DragFloat("Move Limit X", &status_.moveLimitX, 0.1f, 1.0f, 50.0f);
            changed |= ImGui::DragFloat("Move Limit Y", &status_.moveLimitY, 0.1f, 1.0f, 50.0f);
        }

        if (ImGui::CollapsingHeader("Bank & Hover")) {
            changed |= ImGui::DragFloat("Max Roll Shift", &status_.maxRollShift, 0.05f, 0.0f, 3.14f);
            changed |= ImGui::DragFloat("Max Roll Normal", &status_.maxRollNormal, 0.02f, 0.0f, 3.14f);
            changed |= ImGui::DragFloat("Max Pitch Angle", &status_.maxPitchAngle, 0.02f, 0.0f, 3.14f);
            changed |= ImGui::DragFloat("Max Yaw Angle", &status_.maxYawAngle, 0.02f, 0.0f, 3.14f);
            changed |= ImGui::DragFloat("Shift Yaw Factor", &status_.shiftYawFactor, 0.02f, 0.0f, 1.0f);
            changed |= ImGui::DragFloat("Hover Speed", &status_.hoverSpeed, 0.1f, 0.0f, 20.0f);
            changed |= ImGui::DragFloat("Hover Amount", &status_.hoverAmount, 0.005f, 0.0f, 1.0f);
        }

        if (ImGui::CollapsingHeader("Rolling & Boost/Brake")) {
            changed |= ImGui::DragFloat("Rolling Duration", &status_.rollingTimer, 0.05f, 0.1f, 3.0f);
            changed |= ImGui::DragFloat("Rolling CoolTime", &status_.rollingCoolTimer, 0.05f, 0.0f, 5.0f);
            changed |= ImGui::DragFloat("DoubleTap Window", &status_.inputReceptionHours, 0.02f, 0.05f, 1.0f);
            changed |= ImGui::DragFloat("SpeedChange MaxTime", &status_.speedChangeTimer, 0.1f, 0.5f, 10.0f);
            changed |= ImGui::DragFloat("SpeedChange CoolTime", &status_.speedChangeCoolTimer, 0.1f, 0.0f, 10.0f);
        }

        if (ImGui::CollapsingHeader("Weapon & Lockon")) {
            changed |= ImGui::DragFloat("Shot CoolTime", &status_.shotCoolTime, 0.01f, 0.01f, 2.0f);
            changed |= ImGui::DragFloat("Charge Time", &status_.chargeTime, 0.05f, 0.1f, 5.0f);
            changed |= ImGui::DragFloat("Lockon Angle Dot", &status_.lockonAngleThreshold, 0.005f, 0.5f, 1.0f);
            changed |= ImGui::DragFloat("Lockon Max Dist", &status_.chargeReticleDist, 1.0f, 10.0f, 500.0f);
            changed |= ImGui::DragFloat("Long Reticle Dist", &status_.longReticleDist, 1.0f, 10.0f, 300.0f);
            changed |= ImGui::DragFloat("Short Reticle Dist", &status_.shortReticleDist, 1.0f, 5.0f, 200.0f);
        }
    }
    ImGui::End();
#endif
    return changed;
}

json PlayerStatusLoader::Vector3ToJson(const Vector3& v)
{
    json j = json::object();
    j["x"] = v.x;
    j["y"] = v.y;
    j["z"] = v.z;
    return j;
}

Vector3 PlayerStatusLoader::JsonToVector3(const json& j, const Vector3& defaultVal)
{
    if (!j.is_object()) {
        return defaultVal;
    }
    return Vector3 {
        j.value("x", defaultVal.x),
        j.value("y", defaultVal.y),
        j.value("z", defaultVal.z)
    };
}
