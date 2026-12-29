#include "ArmBoss.h"
#include "../../../Engine/2d/Sprite.h"
#include "../../../Engine/3d/CameraManager.h"
#include "../../../Engine/3d/Model.h"
#include "../../../Engine/3d/ModelManager.h"
#include "../../../Engine/3d/Object3d.h"
#include "../../../Engine/base/TextureManager.h"
#include "../../../Engine/scene/SceneManager.h"
#include "../../Collision/CollisionManager.h"
#include "../../Player/MainBody/Player.h"
#include "../Bullet/EnemyHomingBullet.h"
#include "../Bullet/LaserBeamBullet.h"
#include "../Bullet/TargetBullet.h"
#include <algorithm>
#include <memory>

ArmBoss::ArmBoss() = default;
ArmBoss::~ArmBoss() = default;
