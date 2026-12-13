#include "ObjectRoof.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/Math.h"

using namespace MyEngine;

void ObjectRoof::Initialize(const MyEngine::Vector3& pos, const MyEngine::Vector3& scale)
{
    ModelManager::GetInstance()->LoadModel("stage/stageCube1.obj");
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    object3d_ = std::make_unique<Object3d>();
    object3d_->Initialize();

    objectModel_ = std::make_unique<Model>();
    objectModel_->Initialize("resources/stage", "stageCube1.obj");
    object3d_->SetModel(objectModel_.get());

    transform_.translate = pos;
    transform_.scale = scale;
    transform_.rotate = { 0.0f, 0.0f, 0.0f };

    object3d_->SetTranslate(transform_.translate);
    object3d_->SetScale(transform_.scale);
    object3d_->SetRotate(transform_.rotate);

    parts_[0] = { { -1.0f, -1.0f, -1.0f }, { -0.5f, 0.5f, 1.0f } }; // 右
    parts_[1] = { { 0.5f, -1.0f, -1.0f }, { 1.0f, 0.5f, 1.0f } }; // 左
    parts_[2] = { { -1.0f, 0.5f, -1.0f }, { 1.0f, 1.0f, 1.0f } }; // 屋根

    ResetPrevPosition(transform_.translate);
}

void ObjectRoof::Update()
{
    camera_ = CameraManager::GetInstance()->GetActiveCamera();
    UpdatePrevPosition(transform_.translate);

    float offsetPosZ = 10.0f;
    if (camera_ && camera_->GetTranslate().z - offsetPosZ >= transform_.translate.z) {
        isAvile_ = false;
    }

    object3d_->SetTranslate(transform_.translate);
    object3d_->SetScale(transform_.scale);
    object3d_->SetRotate(transform_.rotate);
    object3d_->Update();
}

void ObjectRoof::Draw()
{
    object3d_->Draw();
}

void ObjectRoof::SetTexture(const std::string& texturePath)
{
    objectModel_->SetTextureFilePath("texturePath");
}

MyEngine::AllAABB ObjectRoof::GetAllAABB() const
{
    AABB aabb;
    AllAABB compound;
    float sizeX = baseSize_ * transform_.scale.x;
    float sizeY = baseSize_ * transform_.scale.y;
    float sizeZ = baseSize_ * transform_.scale.z;

    float halfSizeX = sizeX * 0.5f;
    float halfSizeY = sizeY * 0.5f;

    // 全体の大きさ(早期リターン用)
    aabb.min = { transform_.translate.x - sizeX, transform_.translate.y - sizeY, transform_.translate.z - sizeZ };
    aabb.max = { transform_.translate.x + sizeX, transform_.translate.y + sizeY, transform_.translate.z + sizeZ };

    compound.wholeBox = aabb;

    // 3分割した当たり判定にする

    AABB leftWall; // 左壁
    leftWall.min = { transform_.translate.x - sizeX, transform_.translate.y - sizeY, transform_.translate.z - sizeZ };
    leftWall.max = { transform_.translate.x - halfSizeX, transform_.translate.y + halfSizeY, transform_.translate.z + sizeZ };
    compound.dividBoxes.push_back(leftWall);

    AABB rightWall; // 右壁
    rightWall.min = { transform_.translate.x + halfSizeX, transform_.translate.y - sizeY, transform_.translate.z - sizeZ };
    rightWall.max = { transform_.translate.x + sizeX, transform_.translate.y + halfSizeY, transform_.translate.z + sizeZ };
    compound.dividBoxes.push_back(rightWall);

    AABB roof;
    roof.min = { transform_.translate.x - sizeX, transform_.translate.y + halfSizeY, transform_.translate.z - sizeZ };
    roof.max = { transform_.translate.x + sizeX, transform_.translate.y + sizeY, transform_.translate.z + sizeZ };
    compound.dividBoxes.push_back(roof);

    return compound;
}

MyEngine::AllOBB ObjectRoof::GetAllOBB() const
{
    AllOBB compound;

    // 方向ベクトル
    Matrix4x4 rotX = MakeRotateXMatrix(transform_.rotate.x);
    Matrix4x4 rotY = MakeRotateYMatrix(transform_.rotate.y);
    Matrix4x4 rotZ = MakeRotateZMatrix(transform_.rotate.z);
    Matrix4x4 rotMat = Multiply(rotX, Multiply(rotY, rotZ));

    Vector3 orientations[3] = {
        Normalize({ rotMat.m[0][0], rotMat.m[0][1], rotMat.m[0][2] }),
        Normalize({ rotMat.m[1][0], rotMat.m[1][1], rotMat.m[1][2] }),
        Normalize({ rotMat.m[2][0], rotMat.m[2][1], rotMat.m[2][2] })
    };

    // 透けるに応じたsize変更
    Vector3 extents = {
        baseSize_ * transform_.scale.x,
        baseSize_ * transform_.scale.y,
        baseSize_ * transform_.scale.z
    };

    // 全体のOBB
    OBB wholeObb;
    wholeObb.center = transform_.translate;
    wholeObb.orientations[0] = orientations[0];
    wholeObb.orientations[1] = orientations[1];
    wholeObb.orientations[2] = orientations[2];
    wholeObb.size = extents;

    compound.wholeBox = wholeObb;

    for (const auto& part : parts_) {

        // ローカルの中心点とサイズを計算
        Vector3 localCenter = {
            (part.aabbMinOffset.x + part.aabbMaxOffset.x) / 2.0f * transform_.scale.x,
            (part.aabbMinOffset.y + part.aabbMaxOffset.y) / 2.0f * transform_.scale.y,
            (part.aabbMinOffset.z + part.aabbMaxOffset.z) / 2.0f * transform_.scale.z
        };
        Vector3 halfSize = {
            (part.aabbMaxOffset.x - part.aabbMinOffset.x) / 2.0f * transform_.scale.x,
            (part.aabbMaxOffset.y - part.aabbMinOffset.y) / 2.0f * transform_.scale.y,
            (part.aabbMaxOffset.z - part.aabbMinOffset.z) / 2.0f * transform_.scale.z
        };

        // ワールド座標の中心位置への変換
        Vector3 worldCenter = {
            transform_.translate.x + (localCenter.x * rotMat.m[0][0] + localCenter.y * rotMat.m[1][0] + localCenter.z * rotMat.m[2][0]),
            transform_.translate.y + (localCenter.x * rotMat.m[0][1] + localCenter.y * rotMat.m[1][1] + localCenter.z * rotMat.m[2][1]),
            transform_.translate.z + (localCenter.x * rotMat.m[0][2] + localCenter.y * rotMat.m[1][2] + localCenter.z * rotMat.m[2][2])
        };

        OBB box;
        box.center = worldCenter;
        box.orientations[0] = orientations[0];
        box.orientations[1] = orientations[1];
        box.orientations[2] = orientations[2];
        box.size = halfSize;

        compound.dividBoxes.push_back(box);
    }

    return compound;
}

void ObjectRoof::OnCollision(Collider* other)
{
    // 判定処理
}
