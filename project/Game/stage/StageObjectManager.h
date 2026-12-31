#pragma once
#include "../../Engine/base/Math.h"
#include "../Collision/Collider.h"
#include "GameObj/BaseObject.h"
#include <memory>
#include <vector>
class Player;

namespace MyEngine {
class Camera;
class Model;
class Object3d;
}
struct StageObjectPopData {
    std::string objectType; // オブジェクトの種類
    std::string texturePath; // 切り替えるテクスチャパス
    float spawn_Z; // 出現するタイミング
    MyEngine::Vector3 popPosition; // 出現場所
    MyEngine::Vector3 sizeScale; // 大きさ
};

class StageObjectManager : public Collider {
public:
    void Initialize(const std::string& filePath, Player* player);

    void Update();
    void ClearUpdate();

    void Draw();
    void GrauondDraw();

public:
    void LoadJsonPopData(const std::string& filePath);

    // 当たり判定は死亡状態時のみ登録
    MyEngine::AllAABB GetAllAABB() const override;
    MyEngine::AllOBB GetAllOBB() const override;

    CollisionGroup GetCollisionGroup() const override { return CollisionGroup::kStageObject; }
    void OnCollision(Collider* other) override { }
    int32_t GetDamage() const override { return 0; }

    // get
    const std::vector<std::unique_ptr<BaseObject>>& GetstageObjects() const { return stageObjects_; };

    void ReloadJson(const std::string& filePath = "");

    std::optional<MyEngine::Vector3> GetPositionById(uint32_t id, const std::string& className) const;
    BaseObject* GetObjectById(uint32_t id, const std::string& className = "") const;

    const std::vector<StageObjectPopData>& GetPopDatas() const { return popDatas_; }
    void ClearStageObjects() { stageObjects_.clear(); }
    void DisableAutoSpawn(bool disable) { disableAutoSpawn_ = disable; }
    void SpawnObject(const StageObjectPopData& data) { PopEnemyCheck(data); }

private:
    void PopEnemyCheck(const StageObjectPopData& data);

    void GrauondInitialize();
    void GrauondUpdate();

    bool IsMatchClassName(const BaseObject* obj, const std::string& className) const;

private:
    std::vector<StageObjectPopData> popDatas_; // 読み込んだデータ
    std::vector<std::unique_ptr<BaseObject>> stageObjects_; // 生きている地形のリスト

    size_t currentSpawnIndex_ = 0; // 次に出現させる敵のインデックス
    std::string popObjFilePath_; // 現在読み込んでいるファイル

    uint32_t nextObjectId_ = 1; // オブジェクトのIDカウンター

    MyEngine::Vector3 center_ { 0.0f, -10.0f, 0.0f }; // 地面高さ
    MyEngine::Vector3 size_ { 500.0f, 1.0f, 200.0f };

    MyEngine::Transform grauondtransform_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } }; // 座標
    MyEngine::Transform grauondtransform2_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    MyEngine::Transform grauondtransform3_ = { { 1.0f, 1.0f, 1.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    const float kGrauondSize = 200.0f;
    int section_ = 0;

    const float kDespawnDistance = -50.0f; // 破棄する基準となるプレイヤーからの相対距離

    Player* player_ = nullptr; // ポインタ
    bool disableAutoSpawn_ = false;

    std::unique_ptr<MyEngine::Model> grauondModel_;
    std::unique_ptr<MyEngine::Object3d> grauond3d_;
    std::unique_ptr<MyEngine::Object3d> grauond3d2_;
    std::unique_ptr<MyEngine::Object3d> grauond3d3_;
};
