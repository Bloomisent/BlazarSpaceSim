#pragma once

#include <raylib.h>
#include <string>
#include <vector>

enum class SpawnMode {
    Still = 0,
    Orbit,
    Binary,
    Launch
};

enum CelestialObject {
    CO_ASTEROID,
    CO_MOON,
    CO_ROCKY_PLANET,
    CO_GAS_PLANET,
    CO_STAR,
    CO_NEUTRON_STAR,
    CO_NEBULA,
    CO_BLACK_HOLE
};

struct SpawnPreset {
    std::string name;
    int categoryIndex;  // 0: All, 1: Stars, 2: Planets, 3: Moons, etc.
    int badgeCount = 0;
    Texture2D thumbnail{};   // preview texture
    Color fallbackColor = LIGHTGRAY;
    bool isCrescentIcon = false;

    CelestialObject type = CO_ASTEROID;
    float mass = 0;
    float radius = 1;
};

struct SpawnConfig {
    int selectedPresetIndex = 0;
    SpawnMode mode = SpawnMode::Orbit;
    bool retrogradeOrbit = false;
    char eccentricity[16] = "0";
    bool editingEccentricity = false;
};

class SpawnDrawer {
public:
    SpawnDrawer();

    bool Draw(Rectangle bounds, std::vector<SpawnPreset>& presets);

    const SpawnConfig& GetConfig() const { return config; }
    bool IsOpen() const { return isOpen; }
    void SetOpen(bool open) { isOpen = open; }

private:
    bool isOpen = true;
    int activeCategory = 3;
    int rightTab = 0;       // 0: Mode, 1: View
    Vector2 gridScroll = { 0.0f, 0.0f };
    Rectangle gridView = { 0.0f, 0.0f, 0.0f, 0.0f };
    SpawnConfig config;

    void DrawTopBar(Rectangle barBounds);
    bool DrawPresetGrid(Rectangle gridBounds, std::vector<SpawnPreset>& presets);
    void DrawRightPanel(Rectangle panelBounds);
};
