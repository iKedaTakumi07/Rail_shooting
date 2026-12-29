#include "StageDataLoad.h"

std::unique_ptr<StageDataLoad> StageDataLoad::instance_ = nullptr;

StageDataLoad* StageDataLoad::GetInstance()
{
    if (!instance_) {

        instance_ = std::make_unique<StageDataLoad>(ConstructorKey());
    }
    return instance_.get();
}

void StageDataLoad::SetStage(int loadstage)
{
    loadNumber_ = loadstage;
    if (loadNumber_ == 1) {
        loadStageObjectData_ = "resources/StageData/stageObjectData0.json";
        loadStageData_ = "resources/StageData/stageData0.json";
        loadEnemyPopData_ = "resources/StageData/enemyPopData0.json";
    } else if (loadNumber_ == 2) {
        loadStageObjectData_ = "resources/StageData/stageObjectData1.json";
        loadStageData_ = "resources/StageData/stageData1.json";
        loadEnemyPopData_ = "resources/StageData/enemyPopData1.json";
    } else if (loadNumber_ == 3) {
        loadStageObjectData_ = "resources/StageData/stageObjectData2.json";
        loadStageData_ = "resources/StageData/stageData2.json";
        loadEnemyPopData_ = "resources/StageData/enemyPopData2.json";
    }
}
