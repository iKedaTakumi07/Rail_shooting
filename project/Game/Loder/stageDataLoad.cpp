#include "stageDataLoad.h"

std::unique_ptr<stageDataLoad> stageDataLoad::instance_ = nullptr;

stageDataLoad* stageDataLoad::GetInstance()
{
    if (!instance_) {

        instance_ = std::make_unique<stageDataLoad>(ConstructorKey());
    }
    return instance_.get();
}

void stageDataLoad::SetStage(int loadstage)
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