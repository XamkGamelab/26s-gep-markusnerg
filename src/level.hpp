#pragma once

#include <glm/glm.hpp>

#include <vector>

class Scene;

enum class TileType
{
    Buildable,
    Path,
    Spawn,
    Base
};

class Level
{
public:
    Level() = default;

    void Build(Scene& scene);

    int GetWidth() const;
    int GetHeight() const;
    float GetTileSize() const;

    bool IsInside(int gridX, int gridY) const;

    TileType GetTile(int gridX, int gridY) const;

    bool IsBuildable(int gridX, int gridY) const;
    bool IsOccupied(int gridX, int gridY) const;
    void SetOccupied(int gridX, int gridY, bool occupied);

    bool CanPlaceTower(int gridX, int gridY) const;

    glm::vec2 GridToWorld(int gridX, int gridY) const;
    bool WorldToGrid(const glm::vec2& worldPosition, int& outGridX, int& outGridY) const;

    const std::vector<glm::vec2>& GetWaypoints() const;

    glm::vec2 GetSpawnPosition() const;
    glm::vec2 GetBasePosition() const;

    void ClearOccupancy();

private:
    void Parse();
    void BuildWaypoints();

    int Index(int gridX, int gridY) const;

    int   m_width    = 0;
    int   m_height   = 0;
    float m_tileSize = 1.0f;

    std::vector<TileType> m_tiles;
    std::vector<bool>     m_occupied;

    std::vector<glm::vec2> m_waypoints;

    glm::vec2 m_spawnPosition{ 0.0f, 0.0f };
    glm::vec2 m_basePosition{ 0.0f, 0.0f };
};
