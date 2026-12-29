#include "StageObjectManager.h"
#include "../../Engine/3d/CameraManager.h"
#include "../../Engine/3d/ModelManager.h"
#include "../../Engine/3d/Object3d.h"
#include "../../Engine/base/Math.h"
#include "../../resources/nlohmann/json.hpp"
#include "../Player/MainBody/Player.h"
#include "../stage/GameObj/BaseObject.h"
#include "GameObj/BreakObject.h"
#include "GameObj/MoveObject.h"
#include "GameObj/ObjectCube.h"
#include "GameObj/ObjectRoof.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <optional>

using namespace MyEngine;
using json = nlohmann::ordered_json;

void StageObjectManager::Initialize(const std::string& filePath, Player* player)
{
    ModelManager::GetInstance()->LoadModel("stage/stageGraunod.obj");

    popObjFilePath_ = filePath;
    player_ = player;

    GrauondInitialize();
    LoadJsonPopData(popObjFilePath_);
}

void StageObjectManager::Update()
{

    if (player_ && !disableAutoSpawn_) {
        Vector3 pos = player_->GetTranslate();
        while (currentSpawnIndex_ < popDatas_.size() && pos.z >= popDatas_[currentSpawnIndex_].spawn_Z) {
            PopEnemyCheck(popDatas_[currentSpawnIndex_]);
            currentSpawnIndex_++;
        }
    }

    for (auto& obj : stageObjects_) {
        obj->Update();
    }

    std::erase_if(stageObjects_, [](const std::unique_ptr<BaseObject>& obj) {
        return !obj->GetIsAvile();
    });

    GrauondUpdate();
}

void StageObjectManager::ClearUpdate()
{
    // クリア状態なので地面等更新しない
    for (auto& obj : stageObjects_) {
        obj->Update();
    }
}

void StageObjectManager::Draw()
{

    for (auto& obj : stageObjects_) {
        obj->Draw();
    }
}

void StageObjectManager::GrauondDraw()
{
    // 見やすさの都合で地形を先に描画ァ

    // 奥から描画
    grauond3d3_->Draw();
    grauond3d2_->Draw();
    grauond3d_->Draw();
}

void StageObjectManager::LoadJsonPopData(const std::string& filePath)
{
    const std::string& targetPath = filePath.empty() ? popObjFilePath_ : filePath;
    std::ifstream file(targetPath);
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
    if (data.contains("Object") && data["Object"].is_array()) {
        for (const auto& objData : data["Object"]) {
            StageObjectPopData popdata;

            // objectType を取得
            if (objData.contains("objectType") && objData["objectType"].is_string()) {
                popdata.objectType = objData.value("objectType", "ObjectCube");
            } else {
                popdata.objectType = "ObjectCube";
            }

            // テクスチャパスを取得
            if (objData.contains("texture") && objData["texture"].is_string()) {
                popdata.texturePath = objData.value("texture", "");
            } else {
                popdata.texturePath = "";
            }

            popdata.spawn_Z = objData.value("spawn_z", 0.0f);

            if (objData.contains("pos")) {
                const auto& posData = objData["pos"];
                popdata.popPosition.x = posData.value("x", 0.0f);
                popdata.popPosition.y = posData.value("y", 0.0f);
                popdata.popPosition.z = posData.value("z", 40.0f);
            } else {
                popdata.popPosition = { 0.0f, 0.0f, 40.0f };
            }

            if (objData.contains("Scale")) {
                const auto& scaleData = objData["Scale"];
                popdata.sizeScale.x = scaleData.value("x", 2.0f);
                popdata.sizeScale.y = scaleData.value("y", 2.0f);
                popdata.sizeScale.z = scaleData.value("z", 2.0f);
            } else {
                popdata.sizeScale = { 1.0f, 1.0f, 1.0f };
            }

            popDatas_.push_back(popdata);
        }
    }

    // sort
    std::sort(popDatas_.begin(), popDatas_.end(), [](const StageObjectPopData& a, const StageObjectPopData& b) {
        return a.spawn_Z < b.spawn_Z;
    });
}

AllAABB StageObjectManager::GetAllAABB() const
{
    {
        AllAABB compound;
        AABB box;
        float playerZ = player_ ? player_->GetTranslate().z : 0.0f;

        box.min = { center_.x - size_.x, center_.y - size_.y, playerZ - 100.0f };
        box.max = { center_.x + size_.x, center_.y + size_.y, playerZ + 300.0f };

        compound.wholeBox = box;
        compound.dividBoxes.push_back(box);
        return compound;
    }
}

AllOBB StageObjectManager::GetAllOBB() const
{
    AllOBB compound;
    OBB box;
    float playerZ = player_ ? player_->GetTranslate().z : 0.0f;

    box.center = { center_.x, center_.y, playerZ + 100.0f };
    box.orientations[0] = { 1.0f, 0.0f, 0.0f };
    box.orientations[1] = { 0.0f, 1.0f, 0.0f };
    box.orientations[2] = { 0.0f, 0.0f, 1.0f };
    box.size = { size_.x, 0.5f, 400.0f };

    compound.wholeBox = box;
    compound.dividBoxes.push_back(box);
    return compound;
}

void StageObjectManager::ReloadJson(const std::string& filePath)
{
    if (!filePath.empty()) {
        popObjFilePath_ = filePath;
    }

    stageObjects_.clear();
    LoadJsonPopData(popObjFilePath_);

    // 進行中のプレイヤー位置に合わせてスポンインデックスをスキップ同期
    currentSpawnIndex_ = 0;
    if (player_) {
        float currentZ = player_->GetTranslate().z;
        while (currentSpawnIndex_ < popDatas_.size() && popDatas_[currentSpawnIndex_].spawn_Z <= currentZ) {
            if (popDatas_[currentSpawnIndex_].popPosition.z - currentZ >= kDespawnDistance) {
                PopEnemyCheck(popDatas_[currentSpawnIndex_]);
            }
            currentSpawnIndex_++;
        }
    }
}

std::optional<MyEngine::Vector3> StageObjectManager::GetPositionById(uint32_t id, const std::string& className) const
{
    if (id == 0) {
        return std::nullopt;
    }

    for (const auto& obj : stageObjects_) {
        if (obj->GetId() == id) {
            // 死亡済み、または指定クラスと一致しない場合は無効
            if (!obj->GetIsAvile() || !IsMatchClassName(obj.get(), className)) {
                return std::nullopt;
            }
            return obj->GetPosition();
        }
    }
    return std::nullopt;
}

BaseObject* StageObjectManager::GetObjectById(uint32_t id, const std::string& className) const
{
    if (id == 0) {
        return nullptr;
    }

    for (const auto& obj : stageObjects_) {
        if (obj->GetId() == id && obj->GetIsAvile() && IsMatchClassName(obj.get(), className)) {
            return obj.get();
        }
    }
    return nullptr;
}

void StageObjectManager::PopEnemyCheck(const StageObjectPopData& data)
{
    std::unique_ptr<BaseObject> newObj;
    if (data.objectType == "ObjectCube") {
        newObj = std::make_unique<ObjectCube>();
        newObj->Initialize(data.popPosition, data.sizeScale);
    } else if (data.objectType == "ObjectRoof") {
        newObj = std::make_unique<ObjectRoof>();
        newObj->Initialize(data.popPosition, data.sizeScale);
    } else if (data.objectType == "MoveObject") {
        newObj = std::make_unique<MoveObject>();
        newObj->Initialize(data.popPosition, data.sizeScale);
    } else if (data.objectType == "BreakObject") {
        newObj = std::make_unique<BreakObject>();
        newObj->Initialize(data.popPosition, data.sizeScale);
    } else {
        // 未定義タイプ時は視認用デフォルトを生成
        newObj = std::make_unique<ObjectCube>();
        newObj->Initialize(Vector3 { 0.0f, 0.0f, 0.0f }, Vector3 { 1.0f, 1.0f, 1.0f });
    }

    // JSON側でテクスチャが指定されていれば切り替え
    if (!data.texturePath.empty()) {
        newObj->SetTexture(data.texturePath);
    }

    newObj->SetId(nextObjectId_++);
    if (nextObjectId_ == 0) {
        nextObjectId_ = 1;
    }

    stageObjects_.push_back(std::move(newObj));
}

void StageObjectManager::GrauondInitialize()
{
    grauond3d_ = std::make_unique<Object3d>();
    grauond3d2_ = std::make_unique<Object3d>();
    grauond3d3_ = std::make_unique<Object3d>();
    grauond3d_->Initialize();
    grauond3d2_->Initialize();
    grauond3d3_->Initialize();

    grauondModel_ = std::make_unique<Model>();
    grauondModel_->Initialize("resources/stage", "stageGraunod.obj");
    grauond3d_->SetModel(grauondModel_.get());
    grauond3d2_->SetModel(grauondModel_.get());
    grauond3d3_->SetModel(grauondModel_.get());
    grauond3d_->SetScale(grauondtransform_.scale);
    grauond3d2_->SetScale(grauondtransform_.scale);
    grauond3d3_->SetScale(grauondtransform_.scale);

    section_ = 0;
    grauondtransform_.translate.z = 0.0f;
    grauondtransform2_.translate.z = kGrauondSize;
    grauondtransform3_.translate.z = kGrauondSize * 2;

    grauondtransform_.translate.y = center_.y;
    grauondtransform2_.translate.y = center_.y;
    grauondtransform3_.translate.y = center_.y;
}

void StageObjectManager::GrauondUpdate()
{
    Vector3 pos = player_->GetTranslate();
    if (pos.z >= grauondtransform_.translate.z + kGrauondSize) {
        grauondtransform_.translate.z = grauondtransform2_.translate.z;
        grauondtransform2_.translate.z = grauondtransform3_.translate.z;
        grauondtransform3_.translate.z = grauondtransform3_.translate.z + kGrauondSize;
    }

    grauond3d_->SetTranslate(grauondtransform_.translate);
    grauond3d2_->SetTranslate(grauondtransform2_.translate);
    grauond3d3_->SetTranslate(grauondtransform3_.translate);
    grauond3d_->SetRotate(grauondtransform_.rotate);
    grauond3d2_->SetRotate(grauondtransform_.rotate);
    grauond3d3_->SetRotate(grauondtransform_.rotate);

    grauond3d_->Update();
    grauond3d2_->Update();
    grauond3d3_->Update();
}

bool StageObjectManager::IsMatchClassName(const BaseObject* obj, const std::string& className) const
{
    if (className.empty()) {
        return true;
    }
    if (className == "breakObject" || className == "BreakObject") {
        return dynamic_cast<const BreakObject*>(obj) != nullptr;
    }
    if (className == "ObjectCube") {
        return dynamic_cast<const ObjectCube*>(obj) != nullptr;
    }
    if (className == "ObjectRoof") {
        return dynamic_cast<const ObjectRoof*>(obj) != nullptr;
    }
    if (className == "MoveObject") {
        return dynamic_cast<const MoveObject*>(obj) != nullptr;
    }
    return false;
}
