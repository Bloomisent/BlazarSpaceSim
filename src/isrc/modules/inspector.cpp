#include <raylib.h>

#include "../../include/modules/inspector.h"

#define RAYGUI_IMPLEMENTATION
#include "../../include/raygui.h"

PlanetInspector::PlanetInspector() = default;

void PlanetInspector::ApplyDarkStyle() {
    GuiSetStyle(DEFAULT, BACKGROUND_COLOR, 0x161616FF);
    GuiSetStyle(DEFAULT, LINE_COLOR, 0x2A2A2AFF);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 14);
    GuiSetStyle(DEFAULT, BORDER_WIDTH, 0);

    GuiSetStyle(LABEL, TEXT_COLOR_NORMAL, 0xA0A0A0FF);
    GuiSetStyle(TEXTBOX, BASE_COLOR_NORMAL, 0x222222FF);
    GuiSetStyle(TEXTBOX, BASE_COLOR_FOCUSED, 0x2D2D2DFF);
    GuiSetStyle(TEXTBOX, BASE_COLOR_PRESSED, 0x1A1A1AFF);
    GuiSetStyle(TEXTBOX, TEXT_COLOR_NORMAL, 0xE0E0E0FF);
    GuiSetStyle(TEXTBOX, TEXT_COLOR_PRESSED, 0xFFFFFFFF);
    GuiSetStyle(TEXTBOX, BORDER_WIDTH, 1);
    GuiSetStyle(TEXTBOX, BORDER_COLOR_PRESSED, 0x555555FF);

    GuiSetStyle(TOGGLE, BASE_COLOR_NORMAL, 0x1D1D1DFF);
    GuiSetStyle(TOGGLE, BASE_COLOR_FOCUSED, 0x2A2A2AFF);
    GuiSetStyle(TOGGLE, BASE_COLOR_PRESSED, 0x111111FF);
    GuiSetStyle(TOGGLE, TEXT_COLOR_NORMAL, 0x888888FF);
    GuiSetStyle(TOGGLE, TEXT_COLOR_PRESSED, 0xFFFFFFFF);
    GuiSetStyle(TOGGLE, GROUP_PADDING, 0);

    GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x1D1D1DFF);
    GuiSetStyle(BUTTON, BASE_COLOR_FOCUSED, 0x2C2C2CFF);
    GuiSetStyle(BUTTON, BASE_COLOR_PRESSED, 0x121212FF);
    GuiSetStyle(BUTTON, TEXT_COLOR_NORMAL, 0x999999FF);
    GuiSetStyle(BUTTON, TEXT_COLOR_FOCUSED, 0xFFFFFFFF);
}

void PlanetInspector::Draw(Rectangle bounds, PlanetData& data, const RenderTexture2D* previewTarget) {
    if (!isOpen) return;

    DrawRectangleRec(bounds, GetColor(0x161616FF));

    // 1. Header Bar
    const float headerH = 42.0f;
    DrawRectangle((int)bounds.x, (int)bounds.y, (int)bounds.width, (int)headerH, GetColor(0x1D1D1DFF));

    const char* title = data.basicProps.empty() ? "Object" : data.basicProps[0].value;
    DrawText(title, (int)bounds.x + 14, (int)bounds.y + 12, 18, GetColor(0xDCDCDCFF));

    if (GuiButton({ bounds.x + bounds.width - 76, bounds.y + 5, 32, 32 }, isVisible ? "#44#" : "#45#")) {
        isVisible = !isVisible;
    }
    if (GuiButton({ bounds.x + bounds.width - 40, bounds.y + 5, 32, 32 }, "#113#")) {
        isOpen = false;
    }

    // 2. Preview Viewport
    const float previewH = 250.0f;
    Rectangle previewRect = { bounds.x, bounds.y + headerH, bounds.width, previewH };
    DrawRectangleRec(previewRect, BLACK);

    if (previewTarget != nullptr && previewTarget->id > 0) {
        // Negative source height flips the OpenGL RenderTexture vertically
        Rectangle srcRect = {
            0.0f,
            0.0f,
            (float)previewTarget->texture.width,
            -(float)previewTarget->texture.height
        };
        DrawTexturePro(&(previewTarget->texture) ? previewTarget->texture : Texture2D{}, srcRect, previewRect, { 0.0f, 0.0f }, 0.0f, WHITE);
    } else {
        DrawCircleGradient(
            (Vector2){
                previewRect.x + previewRect.width / 2.0f,
                previewRect.y + previewRect.height / 2.0f - 5,
            },
            90.0f,
            GetColor(0x3B76C4FF),
            GetColor(0x0E2442FF)
        );
    }

    DrawText(data.subtitle.c_str(), (int)previewRect.x + 12, (int)(previewRect.y + previewH - 22), 12, GetColor(0xCCCCCCFF));

    // 3. Category Tabs
    const float tabY = previewRect.y + previewH;
    const float tabH = 48.0f;
    Rectangle tabRect = { bounds.x, tabY, bounds.width / 5.0f, tabH };
    GuiToggleGroup(tabRect, "#194#\nBasic;#87#\nMotion;#143#\nClimate;#192#\nMaterials;#146#\nActions", &activeTab);

    // 4. Scrollable Property List
    const float footerH = 44.0f;
    const float listY = tabY + tabH;
    Rectangle listBounds = { bounds.x, listY, bounds.width, bounds.height - (headerH + previewH + tabH + footerH) };

    switch (activeTab) {
        case 0: DrawPropertyList(listBounds, data.basicProps); break;
        case 1: DrawPropertyList(listBounds, data.motionProps); break;
        case 2: DrawPropertyList(listBounds, data.climateProps); break;
        case 3: DrawPropertyList(listBounds, data.materialProps); break;
        default:
            GuiLabel({ listBounds.x + 14, listBounds.y + 16, 200, 24 }, "Actions panel");
            break;
    }

    // 5. Bottom Footer Toolbar
    float footerY = bounds.y + bounds.height - footerH;
    DrawRectangle((int)bounds.x, (int)footerY, (int)bounds.width, (int)footerH, GetColor(0x1D1D1DFF));
    DrawLine((int)bounds.x, (int)footerY, (int)(bounds.x + bounds.width), (int)footerY, GetColor(0x2A2A2AFF));

    GuiButton({ bounds.x + bounds.width / 2.0f - 16, footerY + 6, 32, 32 }, "#191#");
    GuiButton({ bounds.x + bounds.width - 76, footerY + 6, 32, 32 }, "#42#");
    GuiButton({ bounds.x + bounds.width - 40, footerY + 6, 32, 32 }, "#12#");
}

void PlanetInspector::DrawPropertyList(Rectangle listBounds, std::vector<PropertyRow>& rows) {
    Rectangle contentBounds = { 0, 0, listBounds.width - 12, rows.size() * 44.0f + 16 };
    GuiScrollPanel(listBounds, nullptr, contentBounds, &scrollOffset, &scrollView);

    BeginScissorMode((int)scrollView.x, (int)scrollView.y, (int)scrollView.width, (int)scrollView.height);
    for (size_t i = 0; i < rows.size(); ++i) {
        float y = listBounds.y + scrollOffset.y + 12 + (i * 44.0f);
        auto& prop = rows[i];

        GuiLabel({ listBounds.x + 14, y, 122, 30 }, prop.label.c_str());

        float boxW = prop.hasLock ? (listBounds.width - 188.0f) : (listBounds.width - 156.0f);
        Rectangle boxRect = { listBounds.x + 140, y, boxW, 30 };

        if (GuiTextBox(boxRect, prop.value, sizeof(prop.value), prop.editing)) {
            prop.editing = !prop.editing;
        }

        if (!prop.unit.empty()) {
            int unitWidth = MeasureText(prop.unit.c_str(), 13);
            DrawText(prop.unit.c_str(), (int)(boxRect.x + boxRect.width - unitWidth - 8), (int)(y + 8), 13, GetColor(0x888888FF));
        }

        if (prop.hasLock) {
            GuiCheckBox({ listBounds.x + listBounds.width - 40, y + 5, 20, 20 }, nullptr, &prop.locked);
        }
    }
    EndScissorMode();
}
