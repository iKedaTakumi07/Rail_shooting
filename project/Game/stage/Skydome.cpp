#include "Skydome.h"
#include "../../Engine/3d/CameraManager.h"
#include "../../Engine/3d/ModelManager.h"
#include "../../Engine/3d/Object3d.h"
#include "../../Engine/base/Math.h"
#include "../../Engine/base/TextureManager.h"

using namespace MyEngine;

void Skydome::Initialize()
{

    ModelManager::GetInstance()->LoadModel("skydone/skydome.obj");

    camera_ = CameraManager::GetInstance()->GetActiveCamera();

    transform_.translate = { 0.0f, 0.0f, 0.0f };
    transform_.scale = { 1.0f, 1.0f, 1.0f };
    transform_.rotate = { 0.0f, 0.0f, 0.0f };

    object3d_ = std::make_unique<Object3d>();
    object3d_->Initialize();

    objectModel_ = std::make_unique<Model>();
    objectModel_->Initialize("resources/skydone", "skydome.obj"); // 指定したパターンに

    object3d_->SetModel(objectModel_.get());

    object3d_->SetTranslate(transform_.translate);
    object3d_->SetScale(transform_.scale);
    object3d_->SetRotate(transform_.rotate);
}

void Skydome::Update()
{
    // 天球の外に出ないように調整
    Vector3 pos = camera_->GetTranslate();

    object3d_->SetTranslate(pos);
    object3d_->Update();
}

void Skydome::Draw()
{
    object3d_->Draw();
}

void Skydome::SetTexture(const std::string& maskTexturePath) const
{
    TextureManager::GetInstance()->LoadTexture(maskTexturePath);
    objectModel_->SetTextureFilePath(maskTexturePath);
    object3d_->SetModel(objectModel_.get());
}
