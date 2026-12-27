#include <raylib.h>
#include <vector>

#include "../include/utilities.h"
#include "../include/core/spacemath.h"

extern SupernovaEffect supernovas[];
extern std::vector<Star*> stars;
extern std::vector<NeutronStar*>  nstars;
extern std::vector<Nebula*> nebulas;

extern Star* blackhole;

float random_float(float min, float max) {
    return min + (rand() / (float)RAND_MAX) * (max - min);
}

Vector3 random_pos() {
    return { (float)(rand() % 75000000 - 12500000), FLAT_PLANE, (float)(rand() % 75000000 - 12500000) };
}

Color random_color() {
    return { (unsigned char)(rand() % 256),
             (unsigned char)(rand() % 256),
             (unsigned char)(rand() % 256), 255 };
}

void generate_random_name(char* out_name, int max_len) {
    static const char consonants[] = "bcdfghjklmnprstvwz";
    static const char vowels[]     = "aeiou";

    int len = 6;
    if (len >= max_len) len = max_len - 1;

    for (int i = 0; i < len; i++) {
        out_name[i] = (i % 2 == 0)
            ? consonants[rand() % (sizeof(consonants) - 1)]
            : vowels[rand() % (sizeof(vowels) - 1)];
    }
    out_name[len] = '\0';

    if (out_name[0] >= 'a' && out_name[0] <= 'z') out_name[0] -= 32;   // capitalise
}

bool IsPointInCameraView(Vector3 point, Camera3D camera) {
    Vector3 forward = Vector3Normalize(Vector3Subtract(camera.target, camera.position));
    Vector3 toPoint = Vector3Subtract(point, camera.position);

    if (Vector3DotProduct(forward, toPoint) <= 0.0f) return false;

    Vector2 screenPos = GetWorldToScreen(point, camera);

    return (screenPos.x >= 0 && screenPos.x <= GetScreenWidth() && screenPos.y >= 0 && screenPos.y <= GetScreenHeight());
}

Texture2D GenerateGasGiantTexture(unsigned int seed) {
    constexpr int WIDTH = 1024;
    constexpr int HEIGHT = 512;

    Image image = GenImageColor(WIDTH, HEIGHT, WHITE);

    SetRandomSeed(seed);

    Color colors[] = { // monotone colors
        { 139, 139, 139, 255 },
        { 178, 178, 178, 255 },
        { 208, 208, 208, 255 },
        { 114, 114, 114, 255 },
        { 223, 223, 223, 255 }
    };

    float phase = random_float(0.0f, 6.28f);
    float frequency = random_float(35.0f, 55.0f);

    float intensity = random_float(0.09f, 0.55f);

    for (int y = 0; y < HEIGHT; y++) {
        for (int x = 0; x < WIDTH; x++) {
            float u = (float)x / WIDTH;
            float v = (float)y / HEIGHT;

            // Horizontal atmospheric bands.
            float band = sinf(v * frequency + phase);
            float distortion = sinf(u * 18.0f + v * 12.0f) * intensity;

            band += distortion;

            int index = (int)((band + 1.0f) * 2.5f);
            index = Clamp(index, 0, 4);

            ImageDrawPixel(&image, x, y, colors[index]);
        }
    }

    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);

    return texture;
}
