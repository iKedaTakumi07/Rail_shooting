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
    loadNumber = loadstage;
    if (loadNumber == 1) {
        loadStageObjectData = "resources/StageData/stageObjectData1.json";
        loadStageData = "resources/StageData/stageData1.json";
        loadEnemyPopDat = "resources/StageData/enemyPopData1.json";
    } else if (loadNumber == 2) {
        loadStageObjectData = "resources/StageData/stageObjectData2.json";
        loadStageData = "resources/StageData/stageData2.json";
        loadEnemyPopDat = "resources/StageData/enemyPopData2.json";
    }
}