#include "level.hpp"

#include "gameobject.hpp"
#include "scene.hpp"
#include "spriterenderer.hpp"

#include <cmath>
#include <iostream>
#include <string>

namespace
{
    const char* kLayout[] = {
        "....................",
        "....................",
        "S###############....",
        "...............#....",
        "...............#....",
        "....############....",
        "....#...............",
        "....#...............",
        "....###############B",
        "....................",
        "...................."
    };

    const int kGridPath[][2] = {
        {  0, 2 },
        { 15, 2 },
        { 15, 5 },
        {  4, 5 },
        {  4, 8 },
        { 19, 8 }
    };

    constexpr float kTileRenderScale = 0.94f;
    constexpr int   kTileLayer       = -10;

    glm::vec4 TileColor(TileType type)
    {
        switch (type)
        {
        case TileType::Path:
            return glm::vec4(0.45f, 0.36f, 0.28f, 1.0f);

        case TileType::Spawn:
            return glm::vec4(0.70f, 0.25f, 0.25f, 1.0f);

        case TileType::Base:
            return glm::vec4(0.25f, 0.45f, 0.75f, 1.0f);

        case TileType::Buildable:
        default:
            return glm::vec4(0.22f, 0.34f, 0.24f, 1.0f);
        }
    }
}

void Level::Parse()
{
    m_height = static_cast<int>(sizeof(kLayout) / sizeof(kLayout[0]));
    m_width  = static_cast<int>(std::string(kLayout[0]).size());

    m_tiles.assign(static_cast<std::size_t>(m_width * m_height), TileType::Buildable);
    m_occupied.assign(static_cast<std::size_t>(m_width * m_height), false);

    for (int y = 0; y < m_height; ++y)
    {
        const std::string row = kLayout[y];

        for (int x = 0; x < m_width && x < static_cast<int>(row.size()); ++x)
        {
            TileType type = TileType::Buildable;

            switch (row[static_cast<std::size_t>(x)])
            {
            case '#': type = TileType::Path;  break;
            case 'S': type = TileType::Spawn; break;
            case 'B': type = TileType::Base;  break;
            default:  type = TileType::Buildable; break;
            }

            m_tiles[static_cast<std::size_t>(Index(x, y))] = type;

            if (type == TileType::Spawn)
            {
                m_spawnPosition = GridToWorld(x, y);
            }
            else if (type == TileType::Base)
            {
                m_basePosition = GridToWorld(x, y);
            }
        }
    }
}

void Level::BuildWaypoints()
{
    m_waypoints.clear();

    const int count = static_cast<int>(sizeof(kGridPath) / sizeof(kGridPath[0]));

    for (int i = 0; i < count; ++i)
    {
        m_waypoints.push_back(GridToWorld(kGridPath[i][0], kGridPath[i][1]));
    }
}

void Level::Build(Scene& scene)
{
    Parse();
    BuildWaypoints();

    for (int y = 0; y < m_height; ++y)
    {
        for (int x = 0; x < m_width; ++x)
        {
            const TileType type = GetTile(x, y);

            GameObject* tile = scene.CreateGameObject(
                "Tile_" + std::to_string(x) + "_" + std::to_string(y));

            const glm::vec2 world = GridToWorld(x, y);
            tile->GetTransform().SetPosition(world.x, world.y);

            SpriteRenderer* sprite = tile->AddComponent<SpriteRenderer>();
            sprite->SetSize(m_tileSize * kTileRenderScale, m_tileSize * kTileRenderScale);
            sprite->SetColor(TileColor(type));
            sprite->SetLayer(kTileLayer);
        }
    }

    std::cout << "Level built: " << m_width << "x" << m_height
              << " tiles, " << m_waypoints.size() << " waypoints" << std::endl;
}

int Level::Index(int gridX, int gridY) const
{
    return gridY * m_width + gridX;
}

int Level::GetWidth() const
{
    return m_width;
}

int Level::GetHeight() const
{
    return m_height;
}

float Level::GetTileSize() const
{
    return m_tileSize;
}

bool Level::IsInside(int gridX, int gridY) const
{
    return gridX >= 0 && gridX < m_width && gridY >= 0 && gridY < m_height;
}

TileType Level::GetTile(int gridX, int gridY) const
{
    if (!IsInside(gridX, gridY))
    {
        return TileType::Buildable;
    }

    return m_tiles[static_cast<std::size_t>(Index(gridX, gridY))];
}

bool Level::IsBuildable(int gridX, int gridY) const
{
    return IsInside(gridX, gridY) && GetTile(gridX, gridY) == TileType::Buildable;
}

bool Level::IsOccupied(int gridX, int gridY) const
{
    if (!IsInside(gridX, gridY))
    {
        return true;
    }

    return m_occupied[static_cast<std::size_t>(Index(gridX, gridY))];
}

void Level::SetOccupied(int gridX, int gridY, bool occupied)
{
    if (!IsInside(gridX, gridY))
    {
        return;
    }

    m_occupied[static_cast<std::size_t>(Index(gridX, gridY))] = occupied;
}

bool Level::CanPlaceTower(int gridX, int gridY) const
{
    return IsBuildable(gridX, gridY) && !IsOccupied(gridX, gridY);
}

glm::vec2 Level::GridToWorld(int gridX, int gridY) const
{
    const float worldX = (static_cast<float>(gridX) - (m_width  - 1) * 0.5f) * m_tileSize;
    const float worldY = ((m_height - 1) * 0.5f - static_cast<float>(gridY)) * m_tileSize;

    return glm::vec2(worldX, worldY);
}

bool Level::WorldToGrid(const glm::vec2& worldPosition, int& outGridX, int& outGridY) const
{
    const float rawX = worldPosition.x / m_tileSize + (m_width  - 1) * 0.5f;
    const float rawY = (m_height - 1) * 0.5f - worldPosition.y / m_tileSize;

    outGridX = static_cast<int>(std::lround(rawX));
    outGridY = static_cast<int>(std::lround(rawY));

    return IsInside(outGridX, outGridY);
}

const std::vector<glm::vec2>& Level::GetWaypoints() const
{
    return m_waypoints;
}

glm::vec2 Level::GetSpawnPosition() const
{
    return m_spawnPosition;
}

glm::vec2 Level::GetBasePosition() const
{
    return m_basePosition;
}

void Level::ClearOccupancy()
{
    m_occupied.assign(m_occupied.size(), false);
}
