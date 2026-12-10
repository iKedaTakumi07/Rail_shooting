#pragma once
namespace MyEngine {
class ResultScene;

class IResultSceneState {
public:
    virtual ~IResultSceneState() = default;

    virtual void Enter(ResultScene& scene) { (void)scene; }
    virtual void Update(ResultScene& scene, float deltaTime) = 0;
    virtual void Exit(ResultScene& scene) { (void)scene; }
};

class SceneChange : public IResultSceneState {
public:
    void Enter(ResultScene& scene) override;
    void Update(ResultScene& scene, float deltaTime) override;

private:
    float stateTimer_ = 1.0f;
};

class PlayerView : public IResultSceneState {
public:
    void Update(ResultScene& scene, float deltaTime) override;

private:
    float stateTimer_ = 1.0f;
};

class ResultUpdateNow : public IResultSceneState {
public:
    void Enter(ResultScene& scene) override;
    void Update(ResultScene& scene, float deltaTime) override;
};

class ResultWait : public IResultSceneState {
public:
    void Update(ResultScene& scene, float deltaTime) override;
};

class PlanetEscape : public IResultSceneState {
public:
    void Enter(ResultScene& scene) override;
    void Update(ResultScene& scene, float deltaTime) override;
};

class ReturnSelect : public IResultSceneState {
public:
    void Enter(ResultScene& scene) override;
    void Update(ResultScene& scene, float deltaTime) override;

private:
    float stateTimer_ = 1.0f;
};
}