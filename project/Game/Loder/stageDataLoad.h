#pragma once
#include <memory>
#include <string>
#include <unordered_map>

class StageDataLoad {
public:
    class ConstructorKey {
    private:
        ConstructorKey() = default;
        friend class StageDataLoad;
    };

    explicit StageDataLoad(ConstructorKey) { }

    static StageDataLoad* GetInstance();

    StageDataLoad(const StageDataLoad&) = delete;
    StageDataLoad& operator=(const StageDataLoad&) = delete;

public:
    void SetStage(int loadstage);

    const std::string& GetStageObjectData() const { return loadStageObjectData_; };
    const std::string& GetStageData() const { return loadStageData_; };
    const std::string& GetEnemyPopData() const { return loadEnemyPopData_; };
    const int GetloadNumber() const { return loadNumber_; };
    const int GetMaxStage() const { return maxStage_; }

private:
    friend struct std::default_delete<StageDataLoad>;

    ~StageDataLoad() = default;

private:
    static std::unique_ptr<StageDataLoad> instance_;

    static constexpr int maxStage_ = 2;
    int loadNumber_ = 1;
    std::string loadStageObjectData_;
    std::string loadStageData_;
    std::string loadEnemyPopData_;
};