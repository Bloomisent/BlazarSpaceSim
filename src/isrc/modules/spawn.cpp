#include <cstring>
#include "../../include/modules/spawn.h"
#include "../../include/raylib/raygui.h"

SpawnDrawer::SpawnDrawer() = default;

bool SpawnDrawer::Draw(Rectangle bounds, std::vector<SpawnPreset>& presets) {
    if (!isOpen) return false;

    DrawRectangleRec(bounds, GetColor(0x161616FF));
    DrawLine((int)bounds.x, (int)bounds.y, (int)(bounds.x + bounds.width), (int)bounds.y, GetColor(0x2D2D2DFF));

    const float topBarH = 44.0f;
    DrawTopBar({ bounds.x, bounds.y, bounds.width, topBarH });

    float bodyY = bounds.y + topBarH;
    float bodyH = bounds.height - topBarH;
    float leftW = bounds.width * 0.62f;
    float rightW = bounds.width - leftW;

    bool presetTriggered = DrawPresetGrid({ bounds.x, bodyY, leftW, bodyH }, presets);

    DrawLine((int)(bounds.x + leftW), (int)bodyY, (int)(bounds.x + leftW), (int)(bounds.y + bounds.height), GetColor(0x282828FF));
    DrawRightPanel({ bounds.x + leftW, bodyY, rightW, bodyH });

    return presetTriggered;
}

void SpawnDrawer::DrawTopBar(Rectangle barBounds) {
    DrawRectangleRec(barBounds, GetColor(0x1D1D1DFF));
    DrawText("Add", (int)barBounds.x + 14, (int)barBounds.y + 12, 18, GetColor(0xDCDCDCFF));

    const char* categories[] = { "#147#", "#148#", "#194#", "#195#", "#143#", "#192#", "#146#", "#44#", "#181#" };
    const int catCount = 9;
    float tabW = 46.0f;
    float startX = barBounds.x + 64.0f;

    for (int i = 0; i < catCount; ++i) {
        Rectangle tabRect = { startX + i * tabW, barBounds.y, tabW, barBounds.height };
        bool isSelected = (activeCategory == i);

        if (isSelected) {
            DrawRectangleRec(tabRect, GetColor(0x262230FF));
            DrawRectangle((int)tabRect.x, (int)(tabRect.y + tabRect.height - 3), (int)tabRect.width, 3, GetColor(0x7B5EA7FF));
        }

        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x00000000);
        GuiSetStyle(BUTTON, TEXT_COLOR_NORMAL, isSelected ? 0xFFFFFFFF : 0x888888FF);
        if (GuiButton(tabRect, categories[i])) {
            activeCategory = i;
        }
    }

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x1D1D1DFF);
    GuiSetStyle(BUTTON, TEXT_COLOR_NORMAL, 0x999999FF);

    if (GuiButton({ barBounds.x + barBounds.width - 112, barBounds.y + 6, 32, 32 }, "#42#")) { /* Search */ }
    if (GuiButton({ barBounds.x + barBounds.width - 76, barBounds.y + 6, 32, 32 }, "#116#")) { /* Collapse */ }
    if (GuiButton({ barBounds.x + barBounds.width - 40, barBounds.y + 6, 32, 32 }, "#113#")) { isOpen = false; }
}

bool SpawnDrawer::DrawPresetGrid(Rectangle gridBounds, std::vector<SpawnPreset>& presets) {
    bool triggered = false;

    std::vector<int> filteredIndices;
    for (int i = 0; i < (int)presets.size(); ++i) {
        if (activeCategory == 0 || presets[i].categoryIndex == activeCategory) {
            filteredIndices.push_back(i);
        }
    }

    const int rows = 2;
    const float cardW = 86.0f;
    const float cardH = 114.0f;
    const float thumbSize = 76.0f;
    const float gapX = 10.0f;
    const float gapY = 8.0f;

    int cols = ((int)filteredIndices.size() + 1) / rows;
    if (cols < 1) cols = 1;

    Rectangle contentBounds = { 0, 0, cols * (cardW + gapX) + 16.0f, gridBounds.height - 14.0f };
    GuiScrollPanel(gridBounds, nullptr, contentBounds, &gridScroll, &gridView);

    BeginScissorMode((int)gridView.x, (int)gridView.y, (int)gridView.width, (int)gridView.height);
    for (int idx = 0; idx < (int)filteredIndices.size(); ++idx) {
        int presetIdx = filteredIndices[idx];
        const auto& item = presets[presetIdx];

        int col = idx / rows;
        int row = idx % rows;

        float x = gridBounds.x + gridScroll.x + 12.0f + col * (cardW + gapX);
        float y = gridBounds.y + gridScroll.y + 10.0f + row * (cardH + gapY);

        Rectangle thumbRect = { x, y, thumbSize, thumbSize };
        bool hovered = CheckCollisionPointRec(GetMousePosition(), thumbRect);
        bool selected = (config.selectedPresetIndex == presetIdx);

        DrawRectangleRec(thumbRect, BLACK);

        if (item.thumbnail.id > 0) {
            DrawTexturePro(
                item.thumbnail,
                { 0, 0, (float)item.thumbnail.width, (float)item.thumbnail.height },
                thumbRect,
                { 0, 0 }, 0.0f, WHITE
            );
        } else if (item.isCrescentIcon) {
            Vector2 c = { x + thumbSize * 0.52f, y + thumbSize * 0.5f };
            DrawCircleV(c, 16.0f, WHITE);
            DrawCircleV({ c.x - 7.0f, c.y - 4.0f }, 14.0f, BLACK);
        } else {
            DrawCircleGradient(
                (Vector2){
                    x + thumbSize * 0.5f,
                    y + thumbSize * 0.5f
                },
                26.0f,
                item.fallbackColor,
                ColorBrightness(item.fallbackColor, -0.65f)
            );
        }

        if (item.badgeCount > 0) {
            DrawText(TextFormat("%d", item.badgeCount), (int)x + 5, (int)y + 4, 11, GetColor(0xCCCCCCFF));
        }

        if (selected) {
            DrawRectangleLinesEx({ x - 2, y - 2, thumbSize + 4, thumbSize + 4 }, 2.0f, GetColor(0x7B5EA7FF));
        } else if (hovered) {
            DrawRectangleLinesEx(thumbRect, 1.0f, GetColor(0x555555FF));
        }

        DrawText(item.name.c_str(), (int)x, (int)(y + thumbSize + 5), 11, selected ? WHITE : GetColor(0xBBBBBBFF));

        if (hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            config.selectedPresetIndex = presetIdx;
            triggered = true;
        }
    }
    EndScissorMode();

    return triggered;
}

void SpawnDrawer::DrawRightPanel(Rectangle panelBounds) {
    float cx = panelBounds.x + panelBounds.width * 0.5f;
    float y = panelBounds.y + 12.0f;

    Rectangle modePill = { cx - 72, y, 68, 28 };
    Rectangle viewPill = { cx + 4,  y, 68, 28 };

    DrawRectangleRounded(modePill, 0.5f, 8, rightTab == 0 ? GetColor(0x36363A) : GetColor(0x161616FF));
    DrawRectangleRounded(viewPill, 0.5f, 8, rightTab == 1 ? GetColor(0x36363A) : GetColor(0x161616FF));

    DrawText("Mode", (int)modePill.x + 17, (int)modePill.y + 7, 13, rightTab == 0 ? WHITE : GetColor(0x888888FF));
    DrawText("View", (int)viewPill.x + 19, (int)viewPill.y + 7, 13, rightTab == 1 ? WHITE : GetColor(0x888888FF));

    if (CheckCollisionPointRec(GetMousePosition(), modePill) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) rightTab = 0;
    if (CheckCollisionPointRec(GetMousePosition(), viewPill) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) rightTab = 1;

    y += 42.0f;

    if (rightTab == 0) {
        const char* modeLabels[4] = { "Still", "Orbit", "Binary", "Launch" };
        const char* modeIcons[4]  = { "#195#", "#142#", "#193#", "#42#" };

        float cardW = (panelBounds.width - 42.0f) / 4.0f;
        float cardH = 62.0f;

        for (int i = 0; i < 4; ++i) {
            Rectangle card = { panelBounds.x + 12.0f + i * (cardW + 6.0f), y, cardW, cardH };
            bool isSelected = ((int)config.mode == i);

            DrawRectangleRec(card, isSelected ? GetColor(0x2D243DFF) : GetColor(0x1E1E22FF));
            DrawRectangleLinesEx(card, 1.0f, isSelected ? GetColor(0x7B5EA7FF) : GetColor(0x2C2C30FF));

            GuiDrawIcon(TextToInteger(TextSubtext(modeIcons[i], 1, (int)strlen(modeIcons[i]) - 2)),
                        (int)(card.x + card.width * 0.5f - 8), (int)(card.y + 12), 1,
                        isSelected ? WHITE : GetColor(0xAAAAAAFF));

            int textW = MeasureText(modeLabels[i], 12);
            DrawText(modeLabels[i], (int)(card.x + (card.width - textW) * 0.5f), (int)(card.y + 38), 12,
                     isSelected ? WHITE : GetColor(0xAAAAAAFF));

            if (CheckCollisionPointRec(GetMousePosition(), card) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                config.mode = (SpawnMode)i;
            }
        }

        y += cardH + 22.0f;

        DrawText("Retrograde Orbit", (int)panelBounds.x + 16, (int)y + 4, 13, GetColor(0xCCCCCCFF));
        DrawText(config.retrogradeOrbit ? "On" : "Off", (int)(panelBounds.x + panelBounds.width - 78), (int)y + 4, 13, GetColor(0x888888FF));

        Rectangle toggleRect = { panelBounds.x + panelBounds.width - 48, y, 34, 18 };
        DrawRectangleRounded(toggleRect, 0.8f, 8, config.retrogradeOrbit ? GetColor(0x7B5EA7FF) : GetColor(0x2E2E32FF));
        float knobX = config.retrogradeOrbit ? (toggleRect.x + toggleRect.width - 16) : (toggleRect.x + 2);
        DrawCircle((int)(knobX + 7), (int)(toggleRect.y + 9), 7.0f, WHITE);

        if (CheckCollisionPointRec(GetMousePosition(), toggleRect) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            config.retrogradeOrbit = !config.retrogradeOrbit;
        }

        y += 36.0f;

        DrawText("Orbit Eccentricity", (int)panelBounds.x + 16, (int)y + 6, 13, GetColor(0xCCCCCCFF));
        Rectangle eccBox = { panelBounds.x + panelBounds.width - 104, y, 90, 26 };
        if (GuiTextBox(eccBox, config.eccentricity, sizeof(config.eccentricity), config.editingEccentricity)) {
            config.editingEccentricity = !config.editingEccentricity;
        }
    } else {
        DrawText("Camera & Orbit Overlay settings", (int)panelBounds.x + 16, (int)y + 10, 13, GetColor(0x888888FF));
    }
}
