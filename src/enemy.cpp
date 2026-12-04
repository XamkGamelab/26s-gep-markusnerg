#include "enemy.hpp"

#include "gameobject.hpp"
#include "spriterenderer.hpp"

#include <algorithm>

namespace EnemyTypes
{
    EnemyStats Runner()
    {
        EnemyStats stats;
        stats.name      = "Runner";
        stats.maxHealth = 60.0f;
        stats.speed     = 3.2f;
        stats.reward    = 8;
        stats.size      = 0.5f;
        stats.color     = glm::vec4(0.95f, 0.85f, 0.35f, 1.0f);

        return stats;
    }

    EnemyStats Brute()
    {
        EnemyStats stats;
        stats.name      = "Brute";
        stats.maxHealth = 220.0f;
        stats.speed     = 1.3f;
        stats.reward    = 22;
        stats.size      = 0.8f;
        stats.color     = glm::vec4(0.60f, 0.45f, 0.95f, 1.0f);

        return stats;
    }
}

EnemyComponent::EnemyComponent(GameObject* owner)
    : IComponent(owner)
{
}

void EnemyComponent::Configure(const EnemyStats& stats, const std::vector<glm::vec2>* waypoints)
{
    m_stats     = stats;
    m_waypoints = waypoints;
    m_health    = stats.maxHealth;

    m_targetIndex = 1;
    m_alive       = true;
    m_reachedBase = false;

    GameObject* owner = GetOwner();

    if (owner != nullptr && m_waypoints != nullptr && !m_waypoints->empty())
    {
        const glm::vec2 start = (*m_waypoints)[0];
        owner->GetTransform().SetPosition(start.x, start.y);
    }

    SpriteRenderer* sprite = FindSprite();

    if (sprite != nullptr)
    {
        sprite->SetSize(m_stats.size, m_stats.size);
        sprite->SetColor(m_stats.color);
    }
}

SpriteRenderer* EnemyComponent::FindSprite() const
{
    GameObject* owner = GetOwner();

    if (owner == nullptr)
    {
        return nullptr;
    }

    return owner->GetComponent<SpriteRenderer>();
}

void EnemyComponent::Update(float deltaTime)
{
    if (!m_alive || m_waypoints == nullptr || m_waypoints->size() < 2)
    {
        return;
    }

    GameObject* owner = GetOwner();

    if (owner == nullptr)
    {
        return;
    }

    glm::vec2 position = glm::vec2(owner->GetTransform().GetPosition());

    float remaining = m_stats.speed * deltaTime;

    while (remaining > 0.0f && m_targetIndex < m_waypoints->size())
    {
        const glm::vec2 target = (*m_waypoints)[m_targetIndex];
        const glm::vec2 delta  = target - position;

        const float distance = glm::length(delta);

        if (distance <= 0.0001f)
        {
            ++m_targetIndex;
            continue;
        }

        if (distance <= remaining)
        {
            position   = target;
            remaining -= distance;
            ++m_targetIndex;
        }
        else
        {
            position += (delta / distance) * remaining;
            remaining = 0.0f;
        }
    }

    owner->GetTransform().SetPosition(position.x, position.y);

    if (m_targetIndex >= m_waypoints->size())
    {
        ReachBase();
    }
}

void EnemyComponent::TakeDamage(float amount)
{
    if (!m_alive || amount <= 0.0f)
    {
        return;
    }

    m_health -= amount;

    if (m_health <= 0.0f)
    {
        m_health = 0.0f;
        ApplyDamageTint();
        Die();
        return;
    }

    ApplyDamageTint();
}

void EnemyComponent::ApplyDamageTint()
{
    SpriteRenderer* sprite = FindSprite();

    if (sprite == nullptr || m_stats.maxHealth <= 0.0f)
    {
        return;
    }

    const float fraction = std::clamp(m_health / m_stats.maxHealth, 0.0f, 1.0f);

    const glm::vec4 damaged(0.85f, 0.15f, 0.15f, 1.0f);

    sprite->SetColor(damaged + (m_stats.color - damaged) * fraction);
}

void EnemyComponent::Die()
{
    if (!m_alive)
    {
        return;
    }

    m_alive = false;

    if (m_onKilled)
    {
        m_onKilled(*this);
    }

    GameObject* owner = GetOwner();

    if (owner != nullptr)
    {
        owner->Destroy();
    }
}

void EnemyComponent::ReachBase()
{
    if (!m_alive)
    {
        return;
    }

    m_alive       = false;
    m_reachedBase = true;

    if (m_onReachedBase)
    {
        m_onReachedBase(*this);
    }

    GameObject* owner = GetOwner();

    if (owner != nullptr)
    {
        owner->Destroy();
    }
}

bool EnemyComponent::IsAlive() const
{
    return m_alive;
}

bool EnemyComponent::HasReachedBase() const
{
    return m_reachedBase;
}

float EnemyComponent::GetHealth() const
{
    return m_health;
}

float EnemyComponent::GetMaxHealth() const
{
    return m_stats.maxHealth;
}

int EnemyComponent::GetReward() const
{
    return m_stats.reward;
}

const std::string& EnemyComponent::GetTypeName() const
{
    return m_stats.name;
}

glm::vec2 EnemyComponent::GetPosition() const
{
    const GameObject* owner = GetOwner();

    if (owner == nullptr)
    {
        return glm::vec2(0.0f, 0.0f);
    }

    return glm::vec2(owner->GetTransform().GetPosition());
}

void EnemyComponent::SetOnKilled(std::function<void(EnemyComponent&)> callback)
{
    m_onKilled = std::move(callback);
}

void EnemyComponent::SetOnReachedBase(std::function<void(EnemyComponent&)> callback)
{
    m_onReachedBase = std::move(callback);
}
