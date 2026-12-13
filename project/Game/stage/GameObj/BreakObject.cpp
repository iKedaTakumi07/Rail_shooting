#include "BreakObject.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/Math.h"

using namespace MyEngine;
void BreakObject::Initialize(const MyEngine::Vector3& pos, const MyEngine::Vector3& scale)
{
    ModelManager::GetInstance()->LoadModel("stage/stageObjectCube.obj");
    camera_ = CameraManager::GetInstance()->GetActiveCamera();

    transform_.translate = pos;
    transform_.scale = scale;
    transform_.rotate = { 0.0f, 0.0f, 0.0f };

    object3d_ = std::make_unique<Object3d>();
    object3d_->Initialize();

    objectModel_ = std::make_unique<Model>();
    objectModel_->Initialize("resources/stage", "stageObjectCube.obj"); // 指定したパターンに
    object3d_->SetModel(objectModel_.get());

    object3d_->SetTranslate(transform_.translate);
    object3d_->SetScale(transform_.scale);
    object3d_->SetRotate(transform_.rotate);

    ResetPrevPosition(transform_.translate);
}

void BreakObject::Update()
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

void BreakObject::Draw()
{
    object3d_->Draw();
}

void BreakObject::SetTexture(const std::string& texturePath)
{
    objectModel_->SetTextureFilePath("texturePath");
}

MyEngine::AllAABB BreakObject::GetAllAABB() const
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
    compound.dividBoxes.push_back(aabb);

    return compound;
}

MyEngine::AllOBB BreakObject::GetAllOBB() const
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

    // 穴が開いているわけではないのでそのまま
    OBB box;
    box.center = transform_.translate;
    box.orientations[0] = orientations[0];
    box.orientations[1] = orientations[1];
    box.orientations[2] = orientations[2];
    box.size = extents;

    compound.dividBoxes.push_back(box);

    return compound;
}

void BreakObject::OnCollision(Collider* other)
{
    if (other->GetCollisionGroup() == CollisionGroup::kPlayerBullet) {
        hp_ -= dameg_;
        if (hp_ <= 0) {
            hp_ = 0;
            isAvile_ = false;
        }
    }
}
