#define NOMINMAX

#include "EnemyManager.h"
#include "../UI/Game/HitUI.h"
#include "Boss/ArmBoss.h"
#include "Normal/CircleMoveEnemy.h"
#include "Normal/FixedEnemy.h"
#include "Normal/LaserEnemy.h"
#include "Normal/NormalMoveEnemy.h"
#include "Normal/ThreeShotsEnemy.h"
#include "base/BaseEnemy.h"
#include "boss/FourEyesBoss.h"

#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/base/TextureManager.h"

#include "../../Engine/3d/CameraManager.h"
#include "../../Engine/audio/SoundManager.h"
#include "../../resources/nlohmann/json.hpp"
#include "../Loader/GameScoreManager.h"
#include <algorithm>

#include <fstream>
#include <iostream>

using namespace MyEngine;
using json = nlohmann::ordered_json;

void EnemyManager::Initialize(Player* player, const std::string& filePath)
{
    ModelManager::GetInstance()->LoadModel("baseEnemy/FixedEnemy.obj");

    player_ = player;
    popEnemyFilePath_ = filePath;
    currentSpawnIndex_ = 0;

    enemyHud_ = std::make_unique<EnemyHud>();
    enemyHud_->Initialize();

    LoadJsonPopData();
}

void EnemyManager::Update()
{
    GameScoreManager::GetInstance()->Update();

    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    Vector3 pos = player_->GetTranslate();

    // チュートリアルのみ例外
    if (!disableAutoSpawn_) {
        while (currentSpawnIndex_ < popDatas_.size() && pos.z >= popDatas_[currentSpawnIndex_].spawn_Z) {
            PopEnemyCheck(popDatas_[currentSpawnIndex_]);
            currentSpawnIndex_++;
        }
    }

    for (auto& enemy : enemies_) {
        // 敵更新
        enemy->Update();

        // スコア加算
        int defeatedCount = enemy->ConsumeDefeatCount();

        for (int i = 0; i < defeatedCount; ++i) {
            int addedScore = GameScoreManager::GetInstance()->OnEnemyDefeated(enemy->GetScore());

            // 2体以上の同時撃破時のみ撃破点を表示
            int simKillCount = GameScoreManager::GetInstance()->GetSimultaneousKillCount();
            if (simKillCount >= 2) {
                HitUI::GetInstance()->SetUp(addedScore, enemy->GetTranslate());
            }
        }
    }

    // 死亡している奴ら削除
    std::erase_if(enemies_, [](const std::unique_ptr<BaseEnemy>& enemy) {
        return !enemy->GetIsAvile();
    });

    // UI更新
    enemyHud_->Update(enemies_, camera_);
}

void EnemyManager::UpdatePause()
{
    for (auto& enemy : enemies_) {
        enemy->UpdatePause();
    }
}

void EnemyManager::Draw()
{
    for (auto& enemy : enemies_) {
        enemy->Draw();
    }
}

void EnemyManager::SpriteDraw()
{
    enemyHud_->Draw();
}

void EnemyManager::ReloadJson(const std::string& filePath)
{
    if (!filePath.empty()) {
        popEnemyFilePath_ = filePath;
    }

    enemies_.clear();
    GameScoreManager::GetInstance()->Reset();
    LoadJsonPopData();

    // 進行中のプレイヤー位置に合わせてスポンインデックスをスキップ同期
    currentSpawnIndex_ = 0;
    if (player_) {
        float currentZ = player_->GetTranslate().z;
        while (currentSpawnIndex_ < popDatas_.size() && popDatas_[currentSpawnIndex_].spawn_Z <= currentZ) {
            if (popDatas_[currentSpawnIndex_].popPosition.z >= currentZ) {
                PopEnemyCheck(popDatas_[currentSpawnIndex_]);
            }
            currentSpawnIndex_++;
        }
    }
}

BaseEnemy* EnemyManager::GetEnemyById(uint32_t id) const
{
    if (id == 0)
        return nullptr;

    // 対象のIDを検索
    for (const auto& enemy : enemies_) {
        if (enemy->GetId() == id) {
            return enemy.get();
        }
    }

    // 破棄されている場合はnullptr
    return nullptr;
}

void EnemyManager::LoadJsonPopData()
{
    std::ifstream file(popEnemyFilePath_);
    if (!file.is_open())
        return;

    json data;
    try {
        file >> data;
    } catch (const json::parse_error& e) {
        std::cerr << "JSON Parse Error: " << e.what() << std::endl;
        return;
    }

    popDatas_.clear();

    if (data.contains("enemies") && data["enemies"].is_array()) {
        for (const auto& enemyData : data["enemies"]) {
            EnemyPopData popData;

            // 絶対に代入するもの
            popData.enemyPopType = enemyData.value("type", "FixedEnemy");
            popData.spawn_Z = enemyData.value("spawn_z", 0.0f);
            popData.hp = enemyData.value("hp", 5);

            if (enemyData.contains("pos")) {
                const auto& posData = enemyData["pos"];
                popData.popPosition.x = posData.value("x", 0.0f);
                popData.popPosition.y = posData.value("y", 0.0f);
                popData.popPosition.z = posData.value("z", 40.0f);
            } else {
                popData.popPosition = { 0.0f, 0.0f, 40.0f };
            }

            int defaultScore = (popData.enemyPopType == "FourEyesBoss" || popData.enemyPopType == "ArmBoss") ? 50 : 1;
            popData.score = enemyData.value("score", defaultScore);

            popData.useBullet = enemyData.value("UseBullet", "TargetBullet");

            // 追尾弾のみ
            if (popData.useBullet == "HomingBullet") {
                popData.homingPower = enemyData.value("homingPower", 0.1f);
            }

            // 固定以外
            if (popData.enemyPopType != "FixedEnemy") {
                if (enemyData.contains("waypoints") && enemyData["waypoints"].is_array()) {
                    for (const auto& wpData : enemyData["waypoints"]) {
                        if (!wpData.is_object()) {
                            continue;
                        }
                        EnemyWaypoint wp;
                        if (wpData.contains("pos") && wpData["pos"].is_object()) {
                            wp.pos.x = wpData["pos"].value("x", popData.popPosition.x);
                            wp.pos.y = wpData["pos"].value("y", popData.popPosition.y);
                            wp.pos.z = wpData["pos"].value("z", popData.popPosition.z);
                        } else {
                            wp.pos = popData.popPosition;
                        }
                        wp.moveDuration = std::max(0.05f, wpData.value("moveDuration", 1.5f));
                        wp.stayDuration = std::max(0.0f, wpData.value("stayDuration", 1.0f));
                        popData.waypoints.push_back(wp);
                    }
                }

                if (enemyData.contains("MoveDirection")) {
                    const auto& posData = enemyData["MoveDirection"];
                    popData.moveDirection.x = posData.value("x", 0.0f);
                    popData.moveDirection.y = posData.value("y", 0.0f);
                    popData.moveDirection.z = posData.value("z", 1.0f);
                } else {
                    popData.moveDirection = { 0.0f, 0.0f, 1.0f };
                }
            }

            // そうにゅ
            popDatas_.push_back(popData);
        }
    }

    // sort
    std::sort(popDatas_.begin(), popDatas_.end(), [](const EnemyPopData& a, const EnemyPopData& b) {
        return a.spawn_Z < b.spawn_Z;
    });
}

void EnemyManager::PopEnemyCheck(const EnemyPopData& data)
{
    // 敵生成
    std::unique_ptr<BaseEnemy> newEnemy = nullptr;

    // タイプごとの初期化
    if (data.enemyPopType == "FixedEnemy") {
        newEnemy = std::make_unique<FixedEnemy>();
    } else if (data.enemyPopType == "NormalMoveEnemy") {
        newEnemy = std::make_unique<NormalMoveEnemy>();
    } else if (data.enemyPopType == "CircleMoveEnemy") {
        newEnemy = std::make_unique<CircleMoveEnemy>();
    } else if (data.enemyPopType == "threeShotsEnemy") {
        newEnemy = std::make_unique<ThreeShotsEnemy>();
    } else if (data.enemyPopType == "FourEyesBoss") {
        newEnemy = std::make_unique<FourEyesBoss>();
    } else if (data.enemyPopType == "LaserEnemy") {
        newEnemy = std::make_unique<LaserEnemy>();
    } else if (data.enemyPopType == "ArmBoss") {
        newEnemy = std::make_unique<ArmBoss>();
    } else {
        // 万が一のエラー対策
        newEnemy = std::make_unique<FixedEnemy>();
    }

    if (data.enemyPopType == "ArmBoss" || data.enemyPopType == "FourEyesBoss") {
        SoundManager::GetInstance()->Play("bossBGM");
        SoundManager::GetInstance()->Stop("gameBGM");
    }

    if (newEnemy) {
        newEnemy->Initialize(data.popPosition);
        newEnemy->SetBasePos(data.popPosition);
        newEnemy->SetTargetPlayer(player_);
        newEnemy->SetMove(data.moveDirection);
        newEnemy->SetWaypoints(data.waypoints); // ウェイポイント受け渡し
        newEnemy->SetHp(data.hp);
        newEnemy->SetScore(data.score);
        // ID割り当て
        newEnemy->SetId(nextEnemyId_++);
        // 今後弾を追加したなら変更
        if (data.useBullet == "HomingBullet") {
            newEnemy->SetHomingPower(data.homingPower);
            newEnemy->SetUseBullet(1); // 1番をHomingBullet
        } else {
            newEnemy->SetUseBullet(0); // 0番をTargetBullet
        }

        if (data.enemyPopType == "LaserEnemy") {
            Vector3 endPos = { data.popPosition.x + data.moveDirection.x, data.popPosition.y + data.moveDirection.y, data.popPosition.z + data.moveDirection.z };
            newEnemy->SetLastStopPos(endPos);
        }

        enemies_.push_back(std::move(newEnemy));
    }
}
