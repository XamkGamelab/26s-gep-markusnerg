#pragma once

#include "icomponent.hpp"

#include <glm/glm.hpp>

#include <string>

class EnemyComponent;
class Scene;
class SpriteRenderer;

struct TowerStats
{
    std::string name     = "Tower";
    float       damage   = 20.0f;
    float       range    = 2.5f;
    float       cooldown = 0.8f;
    int         cost     = 50;
    float       size     = 0.8f;
    glm::vec4   color{ 0.7f, 0.7f, 0.7f, 1.0f };
    glm::vec4   beamColor{ 1.0f, 1.0f, 1.0f, 1.0f };
};

namespace TowerTypes
{
    TowerStats Cannon();
    TowerStats Rapid();
}

class ShotEffectComponent : public IComponent
{
public:
    explicit ShotEffectComponent(GameObject* owner, float lifetime = 0.08f);

    void Update(float deltaTime) override;

private:
    float m_remaining = 0.08f;
};

class TowerComponent : public IComponent
{
public:
    explicit TowerComponent(GameObject* owner);

    void Configure(const TowerStats& stats, Scene* scene);

    void Update(float deltaTime) override;

    const TowerStats& GetStats() const;
    const std::string& GetTypeName() const;

    int GetGridX() const;
    int GetGridY() const;
    void SetGridPosition(int gridX, int gridY);

private:
    EnemyComponent* FindTarget() const;
    void Fire(EnemyComponent& target);
    void SpawnBeam(const glm::vec2& from, const glm::vec2& to);

    glm::vec2 GetPosition() const;

    TowerStats m_stats;

    Scene* m_scene = nullptr;

    float m_cooldownTimer = 0.0f;

    int m_gridX = 0;
    int m_gridY = 0;
};
