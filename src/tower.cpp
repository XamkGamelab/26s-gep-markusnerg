#include "tower.hpp"

#include "enemy.hpp"
#include "gameobject.hpp"
#include "scene.hpp"
#include "spriterenderer.hpp"

#include <cmath>

namespace
{
    constexpr float kBeamThickness = 0.09f;
    constexpr int   kBeamLayer     = 5;
}

namespace TowerTypes
{
    TowerStats Cannon()
    {
        TowerStats stats;
        stats.name      = "Cannon";
        stats.damage    = 45.0f;
        stats.range     = 3.0f;
        stats.cooldown  = 1.0f;
        stats.cost      = 60;
        stats.size      = 0.8f;
        stats.color     = glm::vec4(0.35f, 0.55f, 0.85f, 1.0f);
        stats.beamColor = glm::vec4(0.65f, 0.85f, 1.0f, 1.0f);

        return stats;
    }

    TowerStats Rapid()
    {
        TowerStats stats;
        stats.name      = "Rapid";
        stats.damage    = 9.0f;
        stats.range     = 1.9f;
        stats.cooldown  = 0.16f;
        stats.cost      = 35;
        stats.size      = 0.7f;
        stats.color     = glm::vec4(0.90f, 0.55f, 0.20f, 1.0f);
        stats.beamColor = glm::vec4(1.0f, 0.80f, 0.45f, 1.0f);

        return stats;
    }
}

ShotEffectComponent::ShotEffectComponent(GameObject* owner, float lifetime)
    : IComponent(owner)
    , m_remaining(lifetime)
{
}

void ShotEffectComponent::Update(float deltaTime)
{
    m_remaining -= deltaTime;

    if (m_remaining > 0.0f)
    {
        return;
    }

    GameObject* owner = GetOwner();

    if (owner != nullptr)
    {
        owner->Destroy();
    }
}

TowerComponent::TowerComponent(GameObject* owner)
    : IComponent(owner)
{
}

void TowerComponent::Configure(const TowerStats& stats, Scene* scene)
{
    m_stats = stats;
    m_scene = scene;

    m_cooldownTimer = 0.0f;

    GameObject* owner = GetOwner();

    if (owner == nullptr)
    {
        return;
    }

    SpriteRenderer* sprite = owner->GetComponent<SpriteRenderer>();

    if (sprite != nullptr)
    {
        sprite->SetSize(m_stats.size, m_stats.size);
        sprite->SetColor(m_stats.color);
    }
}

glm::vec2 TowerComponent::GetPosition() const
{
    const GameObject* owner = GetOwner();

    if (owner == nullptr)
    {
        return glm::vec2(0.0f, 0.0f);
    }

    return glm::vec2(owner->GetTransform().GetPosition());
}

EnemyComponent* TowerComponent::FindTarget() const
{
    if (m_scene == nullptr)
    {
        return nullptr;
    }

    const glm::vec2 towerPosition = GetPosition();

    EnemyComponent* best = nullptr;

    float bestDistance = m_stats.range;

    for (const std::unique_ptr<GameObject>& gameObject : m_scene->GetGameObjects())
    {
        if (gameObject->IsDestroyed())
        {
            continue;
        }

        EnemyComponent* enemy = gameObject->GetComponent<EnemyComponent>();

        if (enemy == nullptr || !enemy->IsAlive())
        {
            continue;
        }

        const float distance = glm::length(enemy->GetPosition() - towerPosition);

        if (distance <= bestDistance)
        {
            bestDistance = distance;
            best         = enemy;
        }
    }

    return best;
}

void TowerComponent::Update(float deltaTime)
{
    if (m_cooldownTimer > 0.0f)
    {
        m_cooldownTimer -= deltaTime;
    }

    if (m_cooldownTimer > 0.0f)
    {
        return;
    }

    EnemyComponent* target = FindTarget();

    if (target == nullptr)
    {
        return;
    }

    Fire(*target);

    m_cooldownTimer = m_stats.cooldown;
}

void TowerComponent::Fire(EnemyComponent& target)
{
    SpawnBeam(GetPosition(), target.GetPosition());

    target.TakeDamage(m_stats.damage);
}

void TowerComponent::SpawnBeam(const glm::vec2& from, const glm::vec2& to)
{
    if (m_scene == nullptr)
    {
        return;
    }

    const glm::vec2 delta    = to - from;
    const float     distance = glm::length(delta);

    if (distance <= 0.0001f)
    {
        return;
    }

    const glm::vec2 midpoint = from + delta * 0.5f;

    const float angleDegrees =
        glm::degrees(std::atan2(delta.y, delta.x));

    GameObject* beam = m_scene->CreateGameObject("Shot");

    beam->GetTransform().SetPosition(midpoint.x, midpoint.y);
    beam->GetTransform().SetRotation(angleDegrees);

    SpriteRenderer* sprite = beam->AddComponent<SpriteRenderer>();
    sprite->SetSize(distance, kBeamThickness);
    sprite->SetColor(m_stats.beamColor);
    sprite->SetLayer(kBeamLayer);

    beam->AddComponent<ShotEffectComponent>(0.07f);
}

const TowerStats& TowerComponent::GetStats() const
{
    return m_stats;
}

const std::string& TowerComponent::GetTypeName() const
{
    return m_stats.name;
}

int TowerComponent::GetGridX() const
{
    return m_gridX;
}

int TowerComponent::GetGridY() const
{
    return m_gridY;
}

void TowerComponent::SetGridPosition(int gridX, int gridY)
{
    m_gridX = gridX;
    m_gridY = gridY;
}
