#include "Meteorite.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/Math.h"
#include "../../../Engine/base/TextureManager.h"
#include "../../../Engine/scene/SceneManager.h"

using namespace MyEngine;
void Meteorite::Initialize()
{

    ModelManager::GetInstance()->LoadModel("skydone/metrorite.obj");

    std::random_device seedGenerator;
    randomEngine_ = std::mt19937(seedGenerator());

    camera_ = CameraManager::GetInstance()->GetActiveCamera();

    objectModel_ = std::make_unique<Model>();
    objectModel_->Initialize("resources/skydone", "metrorite.obj"); // 指定したパターンに

    for (int i = 0; i < kMaxFrontSideMetrorite; i++) {
        frontSidetransform_[i].translate = {
            randomFloat(randomeFrontSidePosMin_.x, randomeFrontSidePosMax_.x),
            randomFloat(randomeFrontSidePosMin_.y, randomeFrontSidePosMax_.y),
            randomFloat(randomeFrontSidePosMin_.z, randomeFrontSidePosMax_.z)
        };
        frontSidetransform_[i].rotate = { 0.0f, 0.0f, 0.0f };
        frontSidetransform_[i].scale = { 1.0f, 1.0f, 1.0f };

        frontSideMetroriteObject_[i] = std::make_unique<Object3d>();
        frontSideMetroriteObject_[i]->Initialize();
        frontSideMetroriteObject_[i]->SetModel(objectModel_.get());

        frontSideMetroriteObject_[i]->SetTranslate(frontSidetransform_[i].translate);
        frontSideMetroriteObject_[i]->SetScale(frontSidetransform_[i].scale);
        frontSideMetroriteObject_[i]->SetRotate(frontSidetransform_[i].rotate);

        frontSideSpeed_[i] = {
            randomFloat(speedMin_.x, speedMax_.x),
            randomFloat(speedMin_.y, speedMax_.y),
            randomFloat(speedMin_.z, speedMax_.z)
        };
    }
    for (int i = 0; i < kMaxBackSideMetrorite; i++) {
        backSidetransform_[i].translate = {
            randomFloat(randomeBackSidePosMin_.x, randomeBackSidePosMax_.x),
            randomFloat(randomeBackSidePosMin_.y, randomeBackSidePosMax_.y),
            randomFloat(randomeBackSidePosMin_.z, randomeBackSidePosMax_.z)
        };
        backSidetransform_[i].rotate = { 0.0f, 0.0f, 0.0f };
        backSidetransform_[i].scale = { 1.0f, 1.0f, 1.0f };

        backSideMetroriteObject_[i] = std::make_unique<Object3d>();
        backSideMetroriteObject_[i]->Initialize();
        backSideMetroriteObject_[i]->SetModel(objectModel_.get());

        backSideMetroriteObject_[i]->SetTranslate(backSidetransform_[i].translate);
        backSideMetroriteObject_[i]->SetScale(backSidetransform_[i].scale);
        backSideMetroriteObject_[i]->SetRotate(backSidetransform_[i].rotate);

        backSideSpeed_[i] = {
            randomFloat(speedMin_.x, speedMax_.x),
            randomFloat(speedMin_.y, speedMax_.y),
            randomFloat(speedMin_.z, speedMax_.z)
        };
    }
}

void Meteorite::Update()
{
    float deltaTime = SceneManager::GetInstance()->GetDeltaTime();
    if (camera_ != CameraManager::GetInstance()->GetActiveCamera()) {
        camera_ = CameraManager::GetInstance()->GetActiveCamera();
    }

    // 移動ナウ
    for (int i = 0; i < kMaxFrontSideMetrorite; i++) {
        Vector3 cameraPos = camera_->GetTranslate();
        if (changePos_.x + cameraPos.x >= frontSidetransform_[i].translate.x) {
            frontSidetransform_[i].translate = {
                randomFloat(randomeFrontSidePosMin_.x + cameraPos.x, randomeFrontSidePosMax_.x + cameraPos.x),
                randomFloat(randomeFrontSidePosMin_.y + cameraPos.y, randomeFrontSidePosMax_.y + cameraPos.y),
                randomFloat(randomeFrontSidePosMin_.z + cameraPos.z, randomeFrontSidePosMax_.z + cameraPos.z)
            };
        }

        frontSidetransform_[i].translate.x += frontSideSpeed_[i].x * deltaTime;
        frontSidetransform_[i].translate.y += frontSideSpeed_[i].y * deltaTime;
        frontSidetransform_[i].translate.z += frontSideSpeed_[i].z * deltaTime;

        // それっぽく回転もさせとく
        frontSidetransform_[i].rotate.x += frontSideSpeed_[i].x * deltaTime;
        frontSidetransform_[i].rotate.y += frontSideSpeed_[i].y * deltaTime;
        frontSidetransform_[i].rotate.z += frontSideSpeed_[i].z * deltaTime;

        frontSideMetroriteObject_[i]->SetTranslate(frontSidetransform_[i].translate);
        frontSideMetroriteObject_[i]->SetRotate(frontSidetransform_[i].rotate);
        frontSideMetroriteObject_[i]->Update();
    }

    // 奥側の更新
    for (int i = 0; i < kMaxBackSideMetrorite; i++) {
        Vector3 cameraPos = camera_->GetTranslate();
        if (changePos_.x + cameraPos.x >= backSidetransform_[i].translate.x) {
            backSidetransform_[i].translate = {
                randomFloat(randomeBackSidePosMin_.x + cameraPos.x, randomeBackSidePosMax_.x + cameraPos.x),
                randomFloat(randomeBackSidePosMin_.y + cameraPos.y, randomeBackSidePosMax_.y + cameraPos.y),
                randomFloat(randomeBackSidePosMin_.z + cameraPos.z, randomeBackSidePosMax_.z + cameraPos.z)
            };
        }

        backSidetransform_[i].translate.x += backSideSpeed_[i].x * deltaTime;
        backSidetransform_[i].translate.y += backSideSpeed_[i].y * deltaTime;
        backSidetransform_[i].translate.z += backSideSpeed_[i].z * deltaTime;

        // それっぽく回転もさせとく
        backSidetransform_[i].rotate.x += backSideSpeed_[i].x * deltaTime;
        backSidetransform_[i].rotate.y += backSideSpeed_[i].y * deltaTime;
        backSidetransform_[i].rotate.z += backSideSpeed_[i].z * deltaTime;

        backSideMetroriteObject_[i]->SetTranslate(backSidetransform_[i].translate);
        backSideMetroriteObject_[i]->SetRotate(backSidetransform_[i].rotate);
        backSideMetroriteObject_[i]->Update();
    }
}

void Meteorite::Draw()
{
    for (int i = 0; i < kMaxFrontSideMetrorite; i++) {
        frontSideMetroriteObject_[i]->Draw();
    }
    for (int i = 0; i < kMaxBackSideMetrorite; i++) {
        backSideMetroriteObject_[i]->Draw();
    }
}
