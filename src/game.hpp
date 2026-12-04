#pragma once

#include "enemy.hpp"
#include "level.hpp"
#include "renderer2d.hpp"
#include "scene.hpp"
#include "tower.hpp"

#include <SDL3/SDL.h>

#include <string>
#include <vector>

class Texture;

class Game
{
public:
    bool init();
    void run();
    void shutdown();

private:
    bool initWindowAndContext();
    bool initGlad();
    void buildScene();

    void processEvents();
    void update(float deltaTime);
    void updateCamera(float deltaTime);
    void render();

    void spawnEnemy(const EnemyStats& stats);
    bool placeTower(int gridX, int gridY);
    void handleMouseInput();

    int countLivingEnemies() const;

    glm::vec2 screenToWorld(const glm::vec2& screenPosition) const;

    SDL_Window*   m_window    = nullptr;
    SDL_GLContext m_glContext = nullptr;

    Renderer2D m_renderer;
    Scene      m_scene{ "TowerDefense" };
    Level      m_level;

    Texture* m_enemyTexture = nullptr;

    std::vector<TowerStats> m_towerTypes;
    std::size_t             m_selectedTower = 0;

    std::string m_assetDirectory;

    int m_viewportWidth  = 1280;
    int m_viewportHeight = 720;

    int m_escapedCount = 0;
    int m_killedCount  = 0;

    bool m_isRunning = false;

    static constexpr int   kDefaultWidth  = 1280;
    static constexpr int   kDefaultHeight = 720;
    static constexpr float kCameraSpeed   = 4.0f;
    static constexpr float kCameraZoom    = 6.0f;
    static constexpr int   kEnemyLayer    = 0;
    static constexpr int   kTowerLayer    = 1;
};
