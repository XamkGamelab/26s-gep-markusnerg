#pragma once

#include "icomponent.hpp"

#include <glm/glm.hpp>

#include <functional>
#include <string>
#include <vector>

class SpriteRenderer;

struct EnemyStats
{
    std::string name      = "Enemy";
    float       maxHealth = 100.0f;
    float       speed     = 2.0f;
    int         reward    = 10;
    float       size      = 0.6f;
    glm::vec4   color{ 1.0f, 1.0f, 1.0f, 1.0f };
};

namespace EnemyTypes
{
    EnemyStats Runner();
    EnemyStats Brute();
}

class EnemyComponent : public IComponent
{
public:
    explicit EnemyComponent(GameObject* owner);

    void Configure(const EnemyStats& stats, const std::vector<glm::vec2>* waypoints);

    void Update(float deltaTime) override;

    void TakeDamage(float amount);

    bool IsAlive() const;
    bool HasReachedBase() const;

    float GetHealth() const;
    float GetMaxHealth() const;
    int GetReward() const;

    const std::string& GetTypeName() const;

    glm::vec2 GetPosition() const;

    void SetOnKilled(std::function<void(EnemyComponent&)> callback);
    void SetOnReachedBase(std::function<void(EnemyComponent&)> callback);

private:
    void ApplyDamageTint();
    void Die();
    void ReachBase();

    SpriteRenderer* FindSprite() const;

    EnemyStats m_stats;

    const std::vector<glm::vec2>* m_waypoints = nullptr;

    std::size_t m_targetIndex = 1;

    float m_health = 0.0f;

    bool m_alive        = true;
    bool m_reachedBase  = false;

    std::function<void(EnemyComponent&)> m_onKilled;
    std::function<void(EnemyComponent&)> m_onReachedBase;
};
