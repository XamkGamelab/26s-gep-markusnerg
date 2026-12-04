#include "scene.hpp"

#include "renderer2d.hpp"
#include "spriterenderer.hpp"

#include <algorithm>

Scene::Scene(std::string name)
    : m_name(std::move(name))
{
}

GameObject* Scene::CreateGameObject(const std::string& name)
{
    std::unique_ptr<GameObject> gameObject = std::make_unique<GameObject>(name);

    GameObject* rawPointer = gameObject.get();

    m_pendingObjects.push_back(std::move(gameObject));

    return rawPointer;
}

GameObject* Scene::AddGameObject(std::unique_ptr<GameObject> gameObject)
{
    if (gameObject == nullptr)
    {
        return nullptr;
    }

    GameObject* rawPointer = gameObject.get();

    m_pendingObjects.push_back(std::move(gameObject));

    return rawPointer;
}

bool Scene::RemoveGameObject(GameObject* gameObject)
{
    if (gameObject == nullptr || gameObject->IsDestroyed())
    {
        return false;
    }

    gameObject->Destroy();

    return true;
}

bool Scene::RemoveGameObject(const std::string& name)
{
    return RemoveGameObject(FindGameObject(name));
}

GameObject* Scene::FindGameObject(const std::string& name) const
{
    for (const std::unique_ptr<GameObject>& gameObject : m_gameObjects)
    {
        if (!gameObject->IsDestroyed() && gameObject->GetName() == name)
        {
            return gameObject.get();
        }
    }

    for (const std::unique_ptr<GameObject>& gameObject : m_pendingObjects)
    {
        if (!gameObject->IsDestroyed() && gameObject->GetName() == name)
        {
            return gameObject.get();
        }
    }

    return nullptr;
}

const std::vector<std::unique_ptr<GameObject>>& Scene::GetGameObjects() const
{
    return m_gameObjects;
}

std::size_t Scene::GetGameObjectCount() const
{
    std::size_t count = 0;

    for (const std::unique_ptr<GameObject>& gameObject : m_gameObjects)
    {
        if (!gameObject->IsDestroyed())
        {
            ++count;
        }
    }

    for (const std::unique_ptr<GameObject>& gameObject : m_pendingObjects)
    {
        if (!gameObject->IsDestroyed())
        {
            ++count;
        }
    }

    return count;
}

Camera& Scene::GetCamera()
{
    return m_camera;
}

const Camera& Scene::GetCamera() const
{
    return m_camera;
}

void Scene::SetViewportSize(int width, int height)
{
    m_camera.SetViewportSize(width, height);
}

void Scene::FlushPendingObjects()
{
    if (m_pendingObjects.empty())
    {
        return;
    }

    for (std::unique_ptr<GameObject>& gameObject : m_pendingObjects)
    {
        m_gameObjects.push_back(std::move(gameObject));
    }

    m_pendingObjects.clear();
}

void Scene::RemoveDestroyedObjects()
{
    const auto firstRemoved = std::remove_if(
        m_gameObjects.begin(),
        m_gameObjects.end(),
        [](const std::unique_ptr<GameObject>& gameObject)
        {
            return gameObject->IsDestroyed();
        });

    if (firstRemoved == m_gameObjects.end())
    {
        return;
    }

    m_gameObjects.erase(firstRemoved, m_gameObjects.end());

    m_renderQueue.clear();
}

void Scene::Update(float deltaTime)
{
    FlushPendingObjects();

    const std::size_t count = m_gameObjects.size();

    for (std::size_t index = 0; index < count; ++index)
    {
        m_gameObjects[index]->Update(deltaTime);
    }

    RemoveDestroyedObjects();
}

void Scene::CollectSprites()
{
    m_renderQueue.clear();

    for (const std::unique_ptr<GameObject>& gameObject : m_gameObjects)
    {
        if (!gameObject->IsActive() || gameObject->IsDestroyed())
        {
            continue;
        }

        SpriteRenderer* sprite = gameObject->GetComponent<SpriteRenderer>();

        if (sprite != nullptr)
        {
            m_renderQueue.push_back(sprite);
        }
    }

    std::stable_sort(
        m_renderQueue.begin(),
        m_renderQueue.end(),
        [](const SpriteRenderer* left, const SpriteRenderer* right)
        {
            return left->GetLayer() < right->GetLayer();
        });
}

void Scene::Render(Renderer2D& renderer)
{
    CollectSprites();

    renderer.Begin(m_camera);

    for (SpriteRenderer* sprite : m_renderQueue)
    {
        sprite->Render(renderer);
    }

    renderer.End();
}

void Scene::Clear()
{
    m_renderQueue.clear();
    m_pendingObjects.clear();
    m_gameObjects.clear();
}

const std::string& Scene::GetName() const
{
    return m_name;
}
