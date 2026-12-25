#include <raylib.h>
#include <vector>

#include "../include/utilities.h"
#include "../include/core/spacemath.h"

extern SupernovaEffect supernovas[];
extern std::vector<BaseStar*> stars;
extern std::vector<NeutronStar*>  nstars;
extern std::vector<Nebula*> nebulas;

extern BaseStar* blackhole;

float random_float(float min, float max) {
    return min + (rand() / (float)RAND_MAX) * (max - min);
}

Vector3 random_pos() {
    return { (float)(rand() % 250000 - 125000), FLAT_PLANE, (float)(rand() % 250000 - 125000) };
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
