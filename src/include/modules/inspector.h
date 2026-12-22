#pragma once

#include <raylib.h>
#include <cstring>
#include <string>
#include <vector>
#include <variant>
#include <optional>

#include "../types.h"

struct PropertyRow {
    std::string label;
    char value[32] = {};
    std::string unit;
    bool hasLock = false;
    bool locked = false;
    bool editing = false;

    PropertyRow(std::string lbl, const char* val, std::string u, bool hLock = false, bool lck = false, bool edit = false) : label(std::move(lbl)), unit(std::move(u)), hasLock(hLock), locked(lck), editing(edit)  {
        if (val) {
            std::strncpy(value, val, sizeof(value) - 1);
            value[sizeof(value) - 1] = '\0';
        }
    }
};

struct BodyData {
    std::string name =  "Unknown Object";
    std::string mass = "0";
    std::string radius = "0";
    std::string age = "0";
    std::string velocity = "0";

    std::string subtitle = "Unknown";
    std::vector<PropertyRow> basicProps;
    std::vector<PropertyRow> motionProps;
    std::vector<PropertyRow> climateProps;
    std::vector<PropertyRow> materialProps;
    std::variant<std::monostate, Asteroid*, Moon*, Planet*, BaseStar*, NeutronStar*, Nebula*> CelestialBody; // star, planet, etc.
};

struct BodyVisuals {
    decltype(Planet::pos) pos;
    decltype(Planet::size) size;
    decltype(Planet::color) color;
};

std::optional<BodyVisuals> getVisuals(const auto& variant) {
    return std::visit([](const auto& arg) -> std::optional<BodyVisuals> {
        using T = std::decay_t<decltype(arg)>;
        if constexpr (!std::is_same_v<T, std::monostate>) {
            if (arg) return BodyVisuals{ arg->pos, arg->size, arg->color };
        }
        return std::nullopt;
    }, variant);
}

class BodyInspector {
public:
    BodyInspector();

    static void ApplyDarkStyle();

    // Pass your offscreen RenderTexture2D pointer to render the live 3D view
    void Draw(Rectangle bounds, BodyData& data, const RenderTexture2D* previewTarget = nullptr);

    bool IsOpen() const { return isOpen; }
    void SetOpen(bool open) { isOpen = open; }

private:
    bool isOpen = true;
    bool isVisible = true;
    int activeTab = 0;
    Vector2 scrollOffset = { 0.0f, 0.0f };
    Rectangle scrollView = { 0.0f, 0.0f, 0.0f, 0.0f };

    void DrawPropertyList(Rectangle listBounds, std::vector<PropertyRow>& rows);
};
