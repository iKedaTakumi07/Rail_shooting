#include "StageDataEditor.h"
#include "../../Engine/scene/SceneManager.h"
#include "../Enemy/EnemyManager.h"
#include "../Enemy/base/BaseEnemy.h"
#include "../stage/StageManager.h"
#include "../stage/StageObjectManager.h"
#include <fstream>
#include <iostream>

#ifdef USE_IMGUI
#include "../externals/imgui/imgui.h"
#endif

using json = nlohmann::ordered_json;

void StageDataEditor::Initialize(EnemyManager* enemyManager, StageObjectManager* stageObjManager, StageManager* stageManager)
{
    enemyManager_ = enemyManager;
    stageObjManager_ = stageObjManager;
    stageManager_ = stageManager;

    LoadEnemyJson(currentEnemyFilePath_);
    LoadObjectJson(currentObjectFilePath_);

    if (stageManager_) {
        currentRailFilePath_ = stageManager_->GetJsonFilePath();
    }
    LoadRailJson(currentRailFilePath_);

    // プレビュー初期化
    preview_.Initialize();
}

void StageDataEditor::DrawImGui()
{
#ifdef USE_IMGUI
    if (ImGui::Begin("Stage Data Editor (JSON)")) {

        // 表示／非表示チェックボックス
        bool isPreviewEnabled = preview_.IsEnabled();
        if (ImGui::Checkbox("Enable Preview", &isPreviewEnabled)) {
            preview_.SetEnabled(isPreviewEnabled);
        }
        ImGui::Separator();

        if (ImGui::BeginTabBar("EditorTabs")) {
            if (ImGui::BeginTabItem("Enemy Pop Data")) {
                preview_.SetMode(StageDataPreview::Mode::kEnemy); // [追加]
                DrawEnemyEditor();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Stage Object Data")) {
                preview_.SetMode(StageDataPreview::Mode::kObject); // [追加]
                DrawObjectEditor();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("rail Data")) {
                preview_.SetMode(StageDataPreview::Mode::kRail); // [追加]
                DrawRailEditor();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();

    // プレビューの毎フレーム更新
    float deltaTime = MyEngine::SceneManager::GetInstance()->GetDeltaTime();
    preview_.Update(deltaTime, rawEnemyJson_, rawObjectJson_, rawRailJson_);
#endif
}

void StageDataEditor::DrawPreview()
{
    preview_.Draw();
}

void StageDataEditor::LoadEnemyJson(const std::string& filePath)
{
    std::ifstream file(filePath);
    if (!file.is_open())
        return;

    try {
        file >> rawEnemyJson_;
        isEnemyJsonLoaded_ = true;
        currentEnemyFilePath_ = filePath;
    } catch (const json::parse_error& e) {
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;
        isEnemyJsonLoaded_ = false;
    }
}

void StageDataEditor::SaveEnemyJson(const std::string& filePath)
{
    std::ofstream file(filePath);
    if (!file.is_open())
        return;

    // spawn_z でソートしてから保存
    if (rawEnemyJson_.contains("enemies") && rawEnemyJson_["enemies"].is_array()) {
        auto& enemies = rawEnemyJson_["enemies"];
        std::sort(enemies.begin(), enemies.end(), [](const json& a, const json& b) {
            return a.value("spawn_z", 0.0f) < b.value("spawn_z", 0.0f);
        });

        // 羅列を設定
        for (auto& item : enemies) {
            json orderedItem = json::object();
            orderedItem["type"] = item.value("type", "FixedEnemy");
            orderedItem["spawn_z"] = item.value("spawn_z", 0.0f);

            if (item.contains("pos") && item["pos"].is_object()) {
                orderedItem["pos"] = {
                    { "x", item["pos"].value("x", 0.0f) },
                    { "y", item["pos"].value("y", 0.0f) },
                    { "z", item["pos"].value("z", 40.0f) }
                };
            } else {
                orderedItem["pos"] = { { "x", 0.0f }, { "y", 0.0f }, { "z", 40.0f } };
            }

            int defaultScore = (orderedItem["type"] == "FourEyesBoss") ? 50 : 1;
            int currentScore = item.contains("score") ? item.value("score", defaultScore) : item.value("Score", defaultScore);
            orderedItem["score"] = currentScore;

            orderedItem["UseBullet"] = item.value("UseBullet", "TargetBullet");
            if (orderedItem["UseBullet"] == "HomingBullet" && item.contains("homingPower")) {
                orderedItem["homingPower"] = item.value("homingPower", 0.1f);
            }

            orderedItem["hp"] = item.value("hp", 5);

            if (orderedItem["type"] != "FixedEnemy" && item.contains("MoveDirection") && item["MoveDirection"].is_object()) {
                orderedItem["MoveDirection"] = {
                    { "x", item["MoveDirection"].value("x", 0.0f) },
                    { "y", item["MoveDirection"].value("y", 0.0f) },
                    { "z", item["MoveDirection"].value("z", 1.0f) }
                };
            }
            if ((orderedItem["type"] == "NormalMoveEnemy" || orderedItem["type"] == "threeShotsEnemy")
                && item.contains("waypoints") && item["waypoints"].is_array()) {
                orderedItem["waypoints"] = item["waypoints"];
            }

            item = std::move(orderedItem);
        }
    }

    file << rawEnemyJson_.dump(4); // 見やすいようにインデント幅を入れる
    std::cout << "Successfully saved: " << filePath << std::endl;

    // 変更をセーブしたらマネージャーのリロード
    if (enemyManager_) {
        enemyManager_->ReloadJson(filePath);
    }
}

void StageDataEditor::LoadObjectJson(const std::string& filePath)
{
    std::ifstream file(filePath);
    if (!file.is_open())
        return;

    try {
        file >> rawObjectJson_;
        isObjectJsonLoaded_ = true;
        currentObjectFilePath_ = filePath;
    } catch (const json::parse_error& e) {
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;
        isObjectJsonLoaded_ = false;
    }
}

void StageDataEditor::SaveObjectJson(const std::string& filePath)
{
    std::ofstream file(filePath);
    if (!file.is_open())
        return;

    if (rawObjectJson_.contains("Object") && rawObjectJson_["Object"].is_array()) {
        auto& objects = rawObjectJson_["Object"];
        std::sort(objects.begin(), objects.end(), [](const json& a, const json& b) {
            return a.value("spawn_z", 0.0f) < b.value("spawn_z", 0.0f);
        });
    }

    file << rawObjectJson_.dump(4);
    std::cout << "Successfully saved: " << filePath << std::endl;

    if (stageObjManager_) {
        stageObjManager_->ReloadJson(filePath);
    }
}

void StageDataEditor::LoadRailJson(const std::string& filePath)
{
    std::ifstream file(filePath);
    if (!file.is_open())
        return;

    try {
        file >> rawRailJson_;
        isRailJsonLoaded_ = true;
        currentRailFilePath_ = filePath;
    } catch (const json::parse_error& e) {
        std::cerr << "Rail JSON Parse Error: " << e.what() << std::endl;
        isRailJsonLoaded_ = false;
    }
}

void StageDataEditor::SaveRailJson(const std::string& filePath)
{
    std::ofstream file(filePath);
    if (!file.is_open()) {
        return;
    }

    // Z座標昇順でソートして書き出し
    if (rawRailJson_.contains("control_points") && rawRailJson_["control_points"].is_array()) {
        auto& points = rawRailJson_["control_points"];
        std::sort(points.begin(), points.end(), [](const json& a, const json& b) {
            return a.value("z", 0.0f) < b.value("z", 0.0f);
        });
    }

    file << rawRailJson_.dump(4);
    std::cout << "Successfully saved rail data: " << filePath << std::endl;
    file.flush();
    file.close();

    if (stageManager_) {
        stageManager_->ReloadJson(); // StageManagerへ即時反映
    }
}

void StageDataEditor::DrawEnemyEditor()
{
#ifdef USE_IMGUI

    static char pathBuffer[256] = "resources/StageData/enemyPopData1.json";
    ImGui::InputText("File Path##Enemy", pathBuffer, sizeof(pathBuffer));

    if (ImGui::Button("Load JSON##Enemy")) {
        LoadEnemyJson(pathBuffer);
        if (isEnemyJsonLoaded_ && enemyManager_) {
            enemyManager_->ReloadJson(pathBuffer);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Save JSON##Enemy")) {
        SaveEnemyJson(pathBuffer);
    }

    ImGui::Separator();

    if (!isEnemyJsonLoaded_ || !rawEnemyJson_.contains("enemies"))
        return;

    auto& enemies = rawEnemyJson_["enemies"];

    if (ImGui::Button("+ Add New Enemy")) {
        json newEnemy = json::object(
            { { "type", "FixedEnemy" },
                { "spawn_z", 0.0f },
                { "pos", json::object({ { "x", 0.0f }, { "y", 0.0f }, { "z", 40.0f } }) },
                { "score", 1 },
                { "UseBullet", "TargetBullet" },
                { "hp", 5 } });
        enemies.push_back(newEnemy);
    }

    int removeIndex = -1;
    for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
        ImGui::PushID(i);
        auto& item = enemies[i];

        std::string headerLabel = "Enemy [" + std::to_string(i) + "] : " + item.value("type", "Unknown");
        if (ImGui::TreeNode(headerLabel.c_str())) {
            int activeWpIdx = -1;
            // 敵タイプの選択
            const char* enemyTypes[] = { "FixedEnemy", "NormalMoveEnemy", "CircleMoveEnemy", "threeShotsEnemy", "FourEyesBoss", "LaserEnemy", "ArmBoss" };
            std::string currentType = item.value("type", "FixedEnemy");
            int currentTypeIdx = 0;
            for (int t = 0; t < IM_ARRAYSIZE(enemyTypes); ++t) {
                if (currentType == enemyTypes[t]) {
                    currentTypeIdx = t;
                    break;
                }
            }
            if (ImGui::Combo("Type", &currentTypeIdx, enemyTypes, IM_ARRAYSIZE(enemyTypes))) {
                std::string prevType = currentType;
                item["type"] = enemyTypes[currentTypeIdx];
                currentType = enemyTypes[currentTypeIdx];

                int prevDefaultScore = (prevType == "FourEyesBoss" || prevType == "ArmBoss") ? 50 : 1;
                int newDefaultScore = (currentType == "FourEyesBoss" || currentType == "ArmBoss") ? 50 : 1;
                if (item.value("score", prevDefaultScore) == prevDefaultScore) {
                    item["score"] = newDefaultScore;
                }
            }

            // Spawn Z
            float spawnZ = item.value("spawn_z", 0.0f);
            if (ImGui::DragFloat("Spawn Z", &spawnZ, 1.0f)) {
                item["spawn_z"] = spawnZ;
            }

            // Position
            if (!item.contains("pos") || !item["pos"].is_object()) {
                item["pos"] = { { "x", 0.0f }, { "y", 0.0f }, { "z", 0.0f } };
            }
            float pos[3] = {
                item["pos"].value("x", 0.0f),
                item["pos"].value("y", 0.0f),
                item["pos"].value("z", 0.0f)
            };
            if (ImGui::DragFloat3("Position", pos, 0.5f)) {
                item["pos"]["x"] = pos[0];
                item["pos"]["y"] = pos[1];
                item["pos"]["z"] = pos[2];
            }

            // HP
            int hp = item.value("hp", 5);
            if (ImGui::InputInt("HP", &hp)) {
                item["hp"] = hp;
            }

            // score
            int defaultScore = (currentType == "FourEyesBoss" || currentType == "ArmBoss") ? 50 : 1;
            int score = item.contains("score") ? item.value("score", defaultScore) : item.value("Score", defaultScore);
            if (ImGui::InputInt("Score", &score)) {
                item["score"] = (std::max)(0, score);
            }

            // Bullet Type
            const char* bulletTypes[] = { "TargetBullet", "HomingBullet" };
            std::string currentBullet = item.value("UseBullet", "TargetBullet");
            int currentBulletIdx = (currentBullet == "HomingBullet") ? 1 : 0;
            if (ImGui::Combo("Use Bullet", &currentBulletIdx, bulletTypes, IM_ARRAYSIZE(bulletTypes))) {
                item["UseBullet"] = bulletTypes[currentBulletIdx];
            }

            if (currentBulletIdx == 1) {
                float homing = item.value("homingPower", 0.1f);
                if (ImGui::DragFloat("Homing Power", &homing, 0.01f, 0.0f, 1.0f)) {
                    item["homingPower"] = homing;
                }
            }

            // MoveDirection / waypoints (Fixed以外)
            if (currentType == "NormalMoveEnemy" || currentType == "threeShotsEnemy") {
                if (!item.contains("waypoints") || !item["waypoints"].is_array()) {
                    item["waypoints"] = json::array();
                }
                auto& waypoints = item["waypoints"];

                ImGui::Text("[ Waypoints (Spline Move) ]");
                if (ImGui::Button("+ Add Waypoint")) {
                    float lastX = item["pos"].value("x", 0.0f);
                    float lastY = item["pos"].value("y", 0.0f);
                    float lastZ = item["pos"].value("z", 40.0f);
                    if (!waypoints.empty() && waypoints.back().contains("pos")) {
                        lastX = waypoints.back()["pos"].value("x", lastX);
                        lastY = waypoints.back()["pos"].value("y", lastY);
                        lastZ = waypoints.back()["pos"].value("z", lastZ);
                    }
                    waypoints.push_back({ { "pos", { { "x", lastX }, { "y", lastY }, { "z", lastZ } } },
                        { "moveDuration", 1.5f },
                        { "stayDuration", 1.0f } });
                }

                int removeWpIdx = -1;
                for (int w = 0; w < static_cast<int>(waypoints.size()); ++w) {
                    ImGui::PushID(w);
                    auto& wp = waypoints[w];
                    std::string wpLabel = "Waypoint [" + std::to_string(w) + "]";
                    if (ImGui::TreeNode(wpLabel.c_str())) {
                        activeWpIdx = w;
                        if (!wp.contains("pos") || !wp["pos"].is_object()) {
                            wp["pos"] = { { "x", 0.0f }, { "y", 0.0f }, { "z", 40.0f } };
                        }
                        float wpPos[3] = {
                            wp["pos"].value("x", 0.0f),
                            wp["pos"].value("y", 0.0f),
                            wp["pos"].value("z", 40.0f)
                        };
                        if (ImGui::DragFloat3("Position", wpPos, 0.5f)) {
                            wp["pos"]["x"] = wpPos[0];
                            wp["pos"]["y"] = wpPos[1];
                            wp["pos"]["z"] = wpPos[2];
                        }

                        float moveDur = wp.value("moveDuration", 1.5f);
                        if (ImGui::DragFloat("Move Duration (s)", &moveDur, 0.05f, 0.05f, 30.0f)) {
                            wp["moveDuration"] = moveDur;
                        }

                        float stayDur = wp.value("stayDuration", 1.0f);
                        if (ImGui::DragFloat("Stay Duration (s)", &stayDur, 0.05f, 0.0f, 30.0f)) {
                            wp["stayDuration"] = stayDur;
                        }

                        if (ImGui::Button("Delete Waypoint")) {
                            removeWpIdx = w;
                        }
                        ImGui::TreePop();
                    }
                    ImGui::PopID();
                }
                if (removeWpIdx >= 0) {
                    waypoints.erase(removeWpIdx);
                }
            } else if (currentType != "FixedEnemy") {
                if (!item.contains("MoveDirection") || !item["MoveDirection"].is_object()) {
                    item["MoveDirection"] = { { "x", 0.0f }, { "y", 0.0f }, { "z", 1.0f } };
                }
                float moveDir[3] = {
                    item["MoveDirection"].value("x", 0.0f),
                    item["MoveDirection"].value("y", 0.0f),
                    item["MoveDirection"].value("z", 1.0f)
                };
                if (ImGui::DragFloat3("Move Direction", moveDir, 0.1f)) {
                    item["MoveDirection"]["x"] = moveDir[0];
                    item["MoveDirection"]["y"] = moveDir[1];
                    item["MoveDirection"]["z"] = moveDir[2];
                }
            }

            if (ImGui::Button("Delete Enemy")) {
                removeIndex = i;
            }

            preview_.SetSelectedEnemy(i, activeWpIdx);
            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    if (removeIndex >= 0) {
        enemies.erase(removeIndex);
    }
#endif
}

void StageDataEditor::DrawObjectEditor()
{
#ifdef USE_IMGUI
    static char pathBuffer[256] = "resources/StageData/stageObjectData1.json";
    ImGui::InputText("File Path##Object", pathBuffer, sizeof(pathBuffer));

    if (ImGui::Button("Load JSON##Object")) {
        LoadObjectJson(pathBuffer);
        if (isObjectJsonLoaded_ && stageObjManager_) {
            stageObjManager_->ReloadJson(pathBuffer);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Save JSON##Object")) {
        SaveObjectJson(pathBuffer);
    }

    ImGui::Separator();

    if (!isObjectJsonLoaded_ || !rawObjectJson_.contains("Object"))
        return;

    auto& objects = rawObjectJson_["Object"];

    if (ImGui::Button("+ Add New Object")) {
        json newObj = {
            { "objectType", "ObjectCube" },
            { "texture", "" },
            { "spawn_z", 0.0f },
            { "pos", { { "x", 0.0f }, { "y", 0.0f }, { "z", 40.0f } } },
            { "Scale", { { "x", 1.0f }, { "y", 1.0f }, { "z", 1.0f } } },

        };
        objects.push_back(newObj);
    }

    int removeIndex = -1;
    for (int i = 0; i < static_cast<int>(objects.size()); ++i) {
        ImGui::PushID(i);
        auto& item = objects[i];

        std::string currentType = item.value("objectType", "Unknown");
        std::string headerLabel = "Object [" + std::to_string(i) + "] : " + currentType;
        if (ImGui::TreeNode(headerLabel.c_str())) {
            preview_.SetSelectedObject(i);

            // ObjectPatan
            const char* objectTypes[] = { "ObjectCube", "ObjectRoof", "BreakObject", "MoveObject" };
            int currentTypeIdx = 0;
            for (int t = 0; t < IM_ARRAYSIZE(objectTypes); ++t) {
                if (currentType == objectTypes[t]) {
                    currentTypeIdx = t;
                    break;
                }
            }
            if (ImGui::Combo("Object Type", &currentTypeIdx, objectTypes, IM_ARRAYSIZE(objectTypes))) {
                currentType = objectTypes[currentTypeIdx];
                item["objectType"] = currentType;
            }

            // Spawn Z
            float spawnZ = item.value("spawn_z", 0.0f);
            if (ImGui::DragFloat("Spawn Z", &spawnZ, 1.0f)) {
                item["spawn_z"] = spawnZ;
            }

            // Position
            float pos[3] = {
                item["pos"].value("x", 0.0f),
                item["pos"].value("y", 0.0f),
                item["pos"].value("z", 0.0f)
            };
            if (ImGui::DragFloat3("Position", pos, 0.5f)) {
                item["pos"]["x"] = pos[0];
                item["pos"]["y"] = pos[1];
                item["pos"]["z"] = pos[2];
            }

            // Scale
            float scale[3] = {
                item["Scale"].value("x", 1.0f),
                item["Scale"].value("y", 1.0f),
                item["Scale"].value("z", 1.0f)
            };
            if (ImGui::DragFloat3("Scale", scale, 0.1f)) {
                item["Scale"]["x"] = scale[0];
                item["Scale"]["y"] = scale[1];
                item["Scale"]["z"] = scale[2];
            }

            // texture変更
            if (!item.contains("texture") || !item["texture"].is_string()) {
                item["texture"] = "";
            }

            char textureBuf[256] = { };
            std::string currentTexture = item.value("texture", "");
            strcpy_s(textureBuf, currentTexture.c_str());
            if (ImGui::InputText("Texture Path", textureBuf, sizeof(textureBuf))) {
                item["texture"] = std::string(textureBuf);
            }

            if (ImGui::Button("Delete Object")) {
                removeIndex = i;
            }

            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    if (removeIndex >= 0) {
        objects.erase(removeIndex);
    }
#endif
}

void StageDataEditor::DrawRailEditor()
{
#ifdef USE_IMGUI
    static char pathBuffer[256] = "resources/StageData/stageData1.json";
    ImGui::InputText("File Path##Rail", pathBuffer, sizeof(pathBuffer));

    if (ImGui::Button("Load JSON##Rail")) {
        LoadRailJson(pathBuffer);
    }
    ImGui::SameLine();
    if (ImGui::Button("Save JSON##Rail")) {
        SaveRailJson(pathBuffer);
    }

    ImGui::Separator();

    //  1. レールの進行・一時停止制御 UI
    if (stageManager_) {
        ImGui::Text("[ Rail Playback Control ]");
        bool isPaused = stageManager_->IsPaused();
        if (ImGui::Checkbox("Pause Rail Motion", &isPaused)) {
            stageManager_->SetPause(isPaused);
        }

        float currentZ = stageManager_->GetCurrentZ();
        if (ImGui::DragFloat("Current Z Position", &currentZ, 1.0f)) {
            stageManager_->SetCurrentZ(currentZ);
        }
        ImGui::Separator();
    }

    if (!isRailJsonLoaded_ || !rawRailJson_.contains("control_points"))
        return;

    auto& points = rawRailJson_["control_points"];

    // 2. 制御点の追加機能
    if (ImGui::Button("+ Add New Control Point")) {
        float lastZ = 0.0f;
        float lastLimitX = 8.0f;
        float lastLimitY = 5.0f;
        if (!points.empty()) {
            const auto& back = points.back();
            lastZ = back.value("z", 0.0f) + 50.0f;
            lastLimitX = back.value("limitX", 8.0f);
            lastLimitY = back.value("limitY", 5.0f);
        }
        // [修正] limitX / limitY を初期値付きで追加
        json newPoint = {
            { "x", 0.0f },
            { "y", 0.0f },
            { "z", lastZ },
            { "limitX", lastLimitX },
            { "limitY", lastLimitY }
        };
        points.push_back(newPoint);
    }

    int removeIndex = -1;

    // 3. 制御点ごとの編集・削除 UI
    for (int i = 0; i < static_cast<int>(points.size()); ++i) {
        ImGui::PushID(i);
        auto& item = points[i];

        std::string headerLabel = "Point [" + std::to_string(i) + "] Z: " + std::to_string(item.value("z", 0.0f));
        if (ImGui::TreeNode(headerLabel.c_str())) {
            preview_.SetSelectedRailSegment(i);

            float pos[3] = {
                item.value("x", 0.0f),
                item.value("y", 0.0f),
                item.value("z", 0.0f)
            };
            if (ImGui::DragFloat3("Position (X, Y, Z)", pos, 0.5f)) {
                item["x"] = pos[0];
                item["y"] = pos[1];
                item["z"] = pos[2];
            }

            // [追加] この制御点での移動限界範囲を編集
            float limits[2] = {
                item.value("limitX", 8.0f),
                item.value("limitY", 5.0f)
            };
            if (ImGui::DragFloat2("Move Limit (X, Y)", limits, 0.1f, 0.5f, 100.0f)) {
                item["limitX"] = limits[0];
                item["limitY"] = limits[1];
            }

            if (ImGui::Button("Delete Point")) {
                removeIndex = i;
            }

            ImGui::TreePop();
        }
        ImGui::PopID();
    }

    if (removeIndex >= 0) {
        points.erase(removeIndex);
    }
#endif
}
