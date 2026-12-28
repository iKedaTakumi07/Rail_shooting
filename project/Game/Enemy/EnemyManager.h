#pragma once
#include "../../Engine/base/Math.h"
#include "EnemyHud.h"
#include "base/BaseEnemy.h"
#include <memory>
#include <unordered_set>
#include <vector>

class FixedEnemy;
class Player;
namespace MyEngine {
class Camera;
}

struct EnemyPopData {
    std::string enemyPopType; // 敵の種類
    float spawn_Z; // 出現するタイミング
    MyEngine::Vector3 popPosition; // 出現場所
    std::string useBullet; // 使う弾の種類
    int hp; // 体力
    int score; // 敵の点数

    // 動く系のみ
    MyEngine::Vector3 moveDirection; // CircleMoveEnemy / LaserEnemy 等で使用
    std::vector<EnemyWaypoint> waypoints; // NormalMoveEnemy / threeShotsEnemy 用
    //

    // 追尾弾のみ
    float homingPower;
    //
};

class EnemyManager {
public:
    void Initialize(Player* player, const std::string& filePath);

    void Update();
    void UpdatePause();

    void Draw();

    void SpriteDraw();

    void ReloadJson(const std::string& filePath = "");

public:
    // Get関数
    const std::vector<std::unique_ptr<BaseEnemy>>& GetEnemyes() const { return enemies_; } // 弾の入手
    bool IsAllPopFinished() const { return currentSpawnIndex_ >= popDatas_.size(); } // 全てpopしたか
    bool IsAllEnemiesCleared() const { return IsAllPopFinished() && enemies_.empty(); } // なおかつ敵が全滅しているか。
    BaseEnemy* GetEnemyById(uint32_t id) const;
    const std::vector<EnemyPopData>& GetPopDatas() const { return popDatas_; }
    void ClearEnemies() { enemies_.clear(); }
    void DisableAutoSpawn(bool disable) { disableAutoSpawn_ = disable; }

    void LoadJsonPopData();

    void PopEnemyCheck(const EnemyPopData& data);

private:
    MyEngine::Camera* camera_ = nullptr; // カメラポインタ
    Player* player_ = nullptr; // ターゲット用のプレイヤーポインタ

    std::vector<std::unique_ptr<BaseEnemy>> enemies_; // 生きている敵のリスト
    std::unique_ptr<EnemyHud> enemyHud_; // UI

    size_t currentSpawnIndex_ = 0; // 次に出現させる敵のインデックス
    std::string popEnemyFilePath_; // 現在読み込んでいるファイル
    std::vector<EnemyPopData> popDatas_; // 読み込んだデータ

    uint32_t nextEnemyId_ = 1; // 敵のIDカウンター

    bool disableAutoSpawn_ = false;
};
