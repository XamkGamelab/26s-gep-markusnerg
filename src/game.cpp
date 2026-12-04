#include "game.hpp"

#include "inputmanager.hpp"
#include "resourcemanager.hpp"
#include "spriterenderer.hpp"
#include "texture.hpp"
#include "time.hpp"

#include <glad/gl.h>

#include <glm/gtc/matrix_transform.hpp>

#include <iostream>

bool Game::init()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
        return false;
    }

    if (!initWindowAndContext())
    {
        return false;
    }

    if (!initGlad())
    {
        return false;
    }

    const char* basePath = SDL_GetBasePath();
    if (basePath == nullptr)
    {
        std::cerr << "SDL_GetBasePath failed: " << SDL_GetError() << std::endl;
        return false;
    }

    m_assetDirectory = std::string(basePath) + "assets/";

    if (!m_renderer.Init(m_assetDirectory + "shaders/"))
    {
        std::cerr << "Renderer2D initialization failed" << std::endl;
        return false;
    }

    m_enemyTexture = ResourceManager::Instance().LoadTexture(
        m_assetDirectory + "awesomeface.png");

    if (m_enemyTexture == nullptr)
    {
        std::cerr << "Failed to load enemy texture" << std::endl;
        return false;
    }

    m_towerTypes.push_back(TowerTypes::Cannon());
    m_towerTypes.push_back(TowerTypes::Rapid());

    m_renderer.SetViewport(kDefaultWidth, kDefaultHeight);
    m_scene.SetViewportSize(kDefaultWidth, kDefaultHeight);
    m_scene.GetCamera().SetZoom(kCameraZoom);

    buildScene();

    m_isRunning = true;

    std::cout << "Game initialized." << std::endl;
    std::cout << "1 = spawn Runner, 2 = spawn Brute" << std::endl;
    std::cout << "3 = select Cannon, 4 = select Rapid, left click = build" << std::endl;
    std::cout << "WASD/Q/E/R = camera, ESC = quit" << std::endl;
    std::cout << "Selected tower: " << m_towerTypes[m_selectedTower].name << std::endl;

    return true;
}

void Game::buildScene()
{
    m_level.Build(m_scene);
}

void Game::spawnEnemy(const EnemyStats& stats)
{
    GameObject* enemyObject = m_scene.CreateGameObject("Enemy_" + stats.name);

    SpriteRenderer* sprite = enemyObject->AddComponent<SpriteRenderer>();
    sprite->SetTexture(m_enemyTexture);
    sprite->SetLayer(kEnemyLayer);

    EnemyComponent* enemy = enemyObject->AddComponent<EnemyComponent>();
    enemy->Configure(stats, &m_level.GetWaypoints());

    enemy->SetOnKilled(
        [this](EnemyComponent& killed)
        {
            ++m_killedCount;

            std::cout << killed.GetTypeName() << " killed, reward "
                      << killed.GetReward() << std::endl;
        });

    enemy->SetOnReachedBase(
        [this](EnemyComponent& escaped)
        {
            ++m_escapedCount;

            std::cout << escaped.GetTypeName() << " reached the base" << std::endl;
        });
}

bool Game::placeTower(int gridX, int gridY)
{
    if (!m_level.CanPlaceTower(gridX, gridY))
    {
        std::cout << "Cannot build on tile (" << gridX << ", " << gridY << ")" << std::endl;
        return false;
    }

    const TowerStats& stats = m_towerTypes[m_selectedTower];

    GameObject* towerObject = m_scene.CreateGameObject("Tower_" + stats.name);

    const glm::vec2 world = m_level.GridToWorld(gridX, gridY);
    towerObject->GetTransform().SetPosition(world.x, world.y);

    SpriteRenderer* sprite = towerObject->AddComponent<SpriteRenderer>();
    sprite->SetLayer(kTowerLayer);

    TowerComponent* tower = towerObject->AddComponent<TowerComponent>();
    tower->Configure(stats, &m_scene);
    tower->SetGridPosition(gridX, gridY);

    m_level.SetOccupied(gridX, gridY, true);

    std::cout << "Built " << stats.name << " at (" << gridX << ", " << gridY << ")"
              << std::endl;

    return true;
}

void Game::handleMouseInput()
{
    const InputManager& input = InputManager::Instance();

    if (!input.IsMouseDown(SDL_BUTTON_LEFT))
    {
        return;
    }

    const glm::vec2 world = screenToWorld(input.GetMousePosition());

    int gridX = 0;
    int gridY = 0;

    if (!m_level.WorldToGrid(world, gridX, gridY))
    {
        return;
    }

    placeTower(gridX, gridY);
}

int Game::countLivingEnemies() const
{
    int count = 0;

    for (const std::unique_ptr<GameObject>& gameObject : m_scene.GetGameObjects())
    {
        const EnemyComponent* enemy = gameObject->GetComponent<EnemyComponent>();

        if (enemy != nullptr && enemy->IsAlive())
        {
            ++count;
        }
    }

    return count;
}

bool Game::initWindowAndContext()
{
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 6);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    m_window = SDL_CreateWindow(
        "GEP 26S - Tower Defense",
        kDefaultWidth,
        kDefaultHeight,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);

    if (m_window == nullptr)
    {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << std::endl;
        return false;
    }

    m_glContext = SDL_GL_CreateContext(m_window);
    if (m_glContext == nullptr)
    {
        std::cerr << "SDL_GL_CreateContext failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
        return false;
    }

    if (!SDL_GL_MakeCurrent(m_window, m_glContext))
    {
        std::cerr << "SDL_GL_MakeCurrent failed: " << SDL_GetError() << std::endl;
        return false;
    }

    SDL_GL_SetSwapInterval(1);

    return true;
}

bool Game::initGlad()
{
    const int version = gladLoadGL(reinterpret_cast<GLADloadfunc>(SDL_GL_GetProcAddress));

    if (version == 0)
    {
        std::cerr << "gladLoadGL failed: could not load OpenGL function pointers"
                  << std::endl;

        SDL_GL_DestroyContext(m_glContext);
        m_glContext = nullptr;

        SDL_DestroyWindow(m_window);
        m_window = nullptr;

        SDL_Quit();
        return false;
    }

    std::cout << "GLAD loaded OpenGL "
              << GLAD_VERSION_MAJOR(version) << "."
              << GLAD_VERSION_MINOR(version) << std::endl;

    const GLubyte* renderer = glGetString(GL_RENDERER);

    if (renderer != nullptr)
    {
        std::cout << "Renderer: " << reinterpret_cast<const char*>(renderer) << std::endl;
    }

    return true;
}

glm::vec2 Game::screenToWorld(const glm::vec2& screenPosition) const
{
    const float ndcX = (screenPosition.x / static_cast<float>(m_viewportWidth)) * 2.0f - 1.0f;
    const float ndcY = 1.0f - (screenPosition.y / static_cast<float>(m_viewportHeight)) * 2.0f;

    const Camera& camera = m_scene.GetCamera();

    const glm::mat4 inverseViewProjection =
        glm::inverse(camera.GetProjectionMatrix() * camera.GetViewMatrix());

    const glm::vec4 world = inverseViewProjection * glm::vec4(ndcX, ndcY, 0.0f, 1.0f);

    return glm::vec2(world.x, world.y);
}

void Game::run()
{
    while (m_isRunning)
    {
        Time::Instance().Tick();

        processEvents();
        update(Time::Instance().GetDeltaTime());
        render();
    }
}

void Game::shutdown()
{
    std::cout << "Enemies killed: " << m_killedCount
              << ", escaped: " << m_escapedCount << std::endl;

    m_scene.Clear();
    m_renderer.Shutdown();

    ResourceManager::Instance().Clear();

    if (m_glContext != nullptr)
    {
        SDL_GL_DestroyContext(m_glContext);
        m_glContext = nullptr;
    }

    if (m_window != nullptr)
    {
        SDL_DestroyWindow(m_window);
        m_window = nullptr;
    }

    SDL_Quit();
    std::cout << "Game shut down cleanly." << std::endl;
}

void Game::processEvents()
{
    InputManager::Instance().Update();

    SDL_Event event;

    while (SDL_PollEvent(&event))
    {
        if (event.type == SDL_EVENT_QUIT)
        {
            m_isRunning = false;
        }
        else if (event.type == SDL_EVENT_WINDOW_RESIZED)
        {
            SDL_GetWindowSize(m_window, &m_viewportWidth, &m_viewportHeight);

            m_renderer.SetViewport(m_viewportWidth, m_viewportHeight);
            m_scene.SetViewportSize(m_viewportWidth, m_viewportHeight);
        }

        InputManager::Instance().ProcessEvent(event);
    }
}

void Game::update(float deltaTime)
{
    const InputManager& input = InputManager::Instance();

    if (input.IsKeyDown(SDLK_ESCAPE))
    {
        m_isRunning = false;
        return;
    }

    if (input.IsKeyDown(SDLK_1))
    {
        spawnEnemy(EnemyTypes::Runner());
    }

    if (input.IsKeyDown(SDLK_2))
    {
        spawnEnemy(EnemyTypes::Brute());
    }

    if (input.IsKeyDown(SDLK_3))
    {
        m_selectedTower = 0;
        std::cout << "Selected tower: " << m_towerTypes[m_selectedTower].name
                  << " (cost " << m_towerTypes[m_selectedTower].cost << ")" << std::endl;
    }

    if (input.IsKeyDown(SDLK_4))
    {
        m_selectedTower = 1;
        std::cout << "Selected tower: " << m_towerTypes[m_selectedTower].name
                  << " (cost " << m_towerTypes[m_selectedTower].cost << ")" << std::endl;
    }

    handleMouseInput();

    m_scene.Update(deltaTime);

    updateCamera(deltaTime);
}

void Game::updateCamera(float deltaTime)
{
    const InputManager& input = InputManager::Instance();

    Camera& camera = m_scene.GetCamera();

    glm::vec3 movement{ 0.0f, 0.0f, 0.0f };

    if (input.IsKeyPressed(SDLK_W)) { movement.y += 1.0f; }
    if (input.IsKeyPressed(SDLK_S)) { movement.y -= 1.0f; }
    if (input.IsKeyPressed(SDLK_A)) { movement.x -= 1.0f; }
    if (input.IsKeyPressed(SDLK_D)) { movement.x += 1.0f; }

    if (movement.x != 0.0f || movement.y != 0.0f)
    {
        camera.Move(movement * kCameraSpeed * deltaTime);
    }

    if (input.IsKeyPressed(SDLK_Q))
    {
        camera.SetZoom(camera.GetZoom() + deltaTime * 3.0f);
    }

    if (input.IsKeyPressed(SDLK_E))
    {
        camera.SetZoom(camera.GetZoom() - deltaTime * 3.0f);
    }

    if (input.IsKeyDown(SDLK_R))
    {
        camera.SetPosition(glm::vec3(0.0f, 0.0f, 0.0f));
        camera.SetZoom(kCameraZoom);
    }
}

void Game::render()
{
    m_scene.Render(m_renderer);

    SDL_GL_SwapWindow(m_window);
}
