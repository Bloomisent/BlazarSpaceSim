#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cmath>

#include <typeinfo>
#include <string>
#include <format>
#include <variant>
#include <vector>
#include <algorithm>

#define RLIGHTS_IMPLEMENTATION

#include <raylib.h>
#include <rlgl.h>
#include <raymath.h>
#include <rcamera.h>

#include "include/utilities.h"
#include "include/tween.h"
#include "include/types.h"
#include "include/config.h"
#include "include/core/spacemath.h"
#include "include/core/chunk.h"
#include "include/modules/inspector.h"
#include "include/modules/spawn.h"

// ----------------------------------------------------------------------------
//  Data
// ----------------------------------------------------------------------------

std::vector<Star*> stars(STAR_LIMIT, nullptr);
std::vector<NeutronStar*> nstars(NEUTRONSTAR_LIMIT, nullptr);
std::vector<Nebula*> nebulas(NEBULA_LIMIT, nullptr);

std::vector<std::variant<GasPlanet*, RockyPlanet*>> roguePlanets(ROGUE_PLANET_LIMIT, static_cast<GasPlanet*>(nullptr));

Star* blackhole;
SupernovaEffect supernovas[MAX_SUPERNOVAS] = {};
ChunkManager chunkManager;

Texture2D* starTexture;
Texture2D* planetTexture;

Camera3D cam = {};

float max_object_radius = 0.0f;

// ----------------------------------------------------------------------------
//  Main
// ----------------------------------------------------------------------------

int main() {
    HORIZON_YELLOW.a = 185;
    srand((unsigned int)time(nullptr));

    SetConfigFlags(FLAG_WINDOW_ALWAYS_RUN | FLAG_VSYNC_HINT);
    InitWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Blazar Space Simulator");
    ClearWindowState(FLAG_WINDOW_HIDDEN | FLAG_WINDOW_MINIMIZED);
	SetWindowPosition(100, 50);
	SetWindowFocused();

	rlSetClipPlanes(0.01, 100000.0);

	InitAudioDevice();
    InitTweenService();

    Image logo = LoadImage("resources/images/icon.png");
    SetWindowIcon(logo);
    UnloadImage(logo);

    std::vector<Star_System*> star_systems(STAR_LIMIT, nullptr);

    // Camera
    cam.position   = { 0.0f, start_y, 1.0f };
    cam.target     = { 0.0f, 0.0f, 0.0f };
    cam.up         = { 0.0f, 1.0f, 0.0f };
    cam.fovy       = 60.0f;
    cam.projection = CAMERA_PERSPECTIVE;

    bool camera_rotate_around = false;
    float starOrbitYaw = PI / 4.0f;
    float starOrbitPitch = 0.25f;
    float starOrbitDistance = 100.0f;

    constexpr float ORBIT_SENSITIVITY = 0.005f;
    constexpr float MIN_ORBIT_PITCH = -1.5f;
    constexpr float MAX_ORBIT_PITCH = 1.5f;

    //DisableCursor();
    SetTargetFPS(60);

    // Assets
    Texture2D starlight = LoadTexture("resources/images/starlight.png");
    if (starlight.id == 0) {
        TraceLog(LOG_WARNING, "starlight.png failed to load, generating a glow sprite");
        Image glow = GenImageGradientRadial(128, 128, 0.0f, WHITE, { 255, 255, 255, 0 });
        starlight  = LoadTextureFromImage(glow);
        UnloadImage(glow);
    }

    Music background = LoadMusicStream("resources/audio/ambient.mp3");
    SetMusicVolume(background, 0.325f);

    PlayMusicStream(background);

    const Color DEFAULT_STAR_COLOR = WHITE;
    const Color PALE_YELLOW = { 255, 255, 197, 255 };

    // Lighting Shader

    Shader lightingShader = LoadShader("resources/shaders/glsl330/lighting.vs", "resources/shaders/glsl330/lighting.fs");
    if (lightingShader.id == 0) {
        TraceLog(LOG_ERROR, "Failed to load lighting shader");
    }
    int ambientLoc = GetShaderLocation(lightingShader, "ambient");

    Vector4 ambient = {0.5f, 0.5f, 0.5f, 0.1f};

    SetShaderValue(
        lightingShader,
        ambientLoc,
        &ambient,
        SHADER_UNIFORM_VEC4
    );

    int lightPositionLoc = GetShaderLocation(lightingShader, "lights[0].position");
    int lightColorLoc = GetShaderLocation(lightingShader, "lights[0].color");
    int lightIntensityLoc = GetShaderLocation(lightingShader, "lights[0].intensity");
    int lightEnabledLoc = GetShaderLocation(lightingShader, "lights[0].enabled");
    int lightTypeLoc = GetShaderLocation(lightingShader, "lights[0].type");

    // ------------------------------------------------------------------------
    //  Stars and their systems
    // ------------------------------------------------------------------------

    // Star Texture
    Image img = GenImageCellular(512, 512, 64);
    starTexture = (Texture2D*)malloc(1 * sizeof(Texture2D));
    *starTexture = LoadTextureFromImage(img);
    UnloadImage(img);

    planetTexture = (Texture2D*)malloc(sizeof(Texture2D));
    *planetTexture = GenerateGasGiantTexture(GetRandomValue(0, 100000));

    Model unitSphere = LoadModelFromMesh(GenMeshSphere(1.0f, 32, 32));
    SetTextureFilter(*starTexture, TEXTURE_FILTER_BILINEAR);

    Model planetModel = LoadModelFromMesh(GenMeshSphere(1.0f, 32, 32));
    SetTextureFilter(*planetTexture, TEXTURE_FILTER_BILINEAR);
    planetModel.materials[0].shader = lightingShader;

    for (int s = 0; s < STAR_LIMIT; s++) {
        char  temp_name[16];
        float radius = 0.0f;

        float age = (int)random_float(1.0f, 55.0f);

        generate_random_name(temp_name, sizeof(temp_name));
        radius = STAR_BASE_RADIUS + (STAR_MAX_RADIUS - STAR_BASE_RADIUS) * powf(random_float(0.0f, 1.0f), 3.0f);

        Vector3 star_pos = random_pos();
        star_pos.y = FLAT_PLANE;

        stars[s] = Star_Create(temp_name, star_pos, DEFAULT_STAR_COLOR, (Vector3){ 0.0f, 0.0f, 0.0f }, radius, std::pow(radius, (1/0.8f)), nullptr, age, starTexture);

        Star_System* system = new Star_System();
        star_systems[s] = system;
        system->central_star = stars[s];
        system->age = age;
        system->planets.reserve(PLANET_LIMIT);
        system->moons.reserve(PLANET_LIMIT * MOON_LIMIT);
        system->asteroids.reserve(ASTEROID_LIMIT);
        stars[s]->system = system;

        // Planets (and moons)
        bool* gassy = (bool*)malloc(sizeof(bool));
        *gassy = false;
        for (int p = 0; p < PLANET_LIMIT; p++) {
            generate_random_name(temp_name, sizeof(temp_name));

            auto choose = [gassy, temp_name, radius](){
                std::variant<GasPlanet*, RockyPlanet*> res;
                if (random_float(-10, 10) > 0) {
                    res = RockyPlanet_Create(temp_name, { 0 }, random_color(), { 0 }, radius, radius * 10.0f, 0);
                } else {
                    *gassy = true;
                    GasPlanet* g = GasPlanet_Create(temp_name, { 0 }, random_color(), { 0 }, radius, radius * 10.0f, 0);
                    res = g;
                }
                return res;
            };
            std::variant<GasPlanet*, RockyPlanet*> planet = choose();
            system->planets.push_back(planet);
            radius = (*gassy) ? random_float(GAS_PLANET_BASE_RADIUS, GAS_PLANET_MAX_RADIUS) : random_float(ROCKY_PLANET_BASE_RADIUS, ROCKY_PLANET_MAX_RADIUS);
            float mass = (*gassy) ? std::pow(radius, 1) : std::pow(radius, (1/0.29));

            std::visit([&](auto* ptr) {
                ptr->radius = radius;
                ptr->mass = mass;
                RandomizeOrbit(ptr->orbit, stars[s]->radius * 5.0f + (p + 1) * 235.0f, 0.01f, 0.15f, 0.05f);
            }, planet);

            if (gassy) {
                int planet_moons = rand() % (MOON_LIMIT + 1);

                /*std::visit([&](auto* ptr) {
                    *ptr->texture = GenerateGasGiantTexture(GetRandomValue(0, 100000));
                }, planet);*/ // make it generate the texture when the planet is actually loaded in.
            } else {
                std::visit([&](auto* ptr) {
                    ptr->texture = planetTexture;
                }, planet);
            }

            int moonAmount = rand() % (MOON_LIMIT + 1);

            for (int m = 0; m < moonAmount; m++) {
                generate_random_name(temp_name, sizeof(temp_name));
                radius = random_float(MOON_BASE_RADIUS, MOON_MAX_RADIUS);

                Moon* moon = Moon_Create(temp_name, { 0 }, random_color(), { 0 }, radius, radius * 10.0f, planet, 0);
                system->moons.push_back(moon);
                std::visit([&](auto* ptr) {
                    RandomizeOrbit(moon->orbit, ptr->radius * 10.0f + (m + 1) * 12.0f, 0.01f, 0.08f, 0.1f);
                }, planet);
            }
        }
        free(gassy);

        // Asteroids
        for (int a = 0; a < ASTEROID_LIMIT; a++) {
            generate_random_name(temp_name, sizeof(temp_name));
            radius = random_float(ASTEROID_BASE_RADIUS, ASTEROID_MAX_RADIUS);

            Asteroid* asteroid = Asteroid_Create(temp_name, { 0 }, BROWN, { 0 }, radius, radius * 24.0f, 0);
            system->asteroids.push_back(asteroid);
            RandomizeOrbit(asteroid->orbit, stars[s]->radius * 12.0f + (a + 1) * 35.0f, 0.05f, 0.35f, 0.25f);
        }
    }

    // ------------------------------------------------------------------------
    //  Neutron stars
    // ------------------------------------------------------------------------
    for (int n = 0; n < NEUTRONSTAR_LIMIT; n++) {
        char temp_name[16];
        generate_random_name(temp_name, sizeof(temp_name));

        float   size = random_float(NEUTRONSTAR_BASE_RADIUS, NEUTRONSTAR_MAX_RADIUS);
        Vector3 pos  = random_pos();
        pos.y = FLAT_PLANE;

        Vector3 velocity = { random_float(2.5f, 60.0f), 0, random_float(2.5f, 60.0f) };
        nstars[n] = NeutronStar_Create(temp_name, pos, WHITE, velocity, size, size * 450.0f, 0);
    }

    // ------------------------------------------------------------------------
    //  Nebulas
    // ------------------------------------------------------------------------
    for (int n = 0; n < NEBULA_LIMIT; n++) {
        char temp_name[16];
        generate_random_name(temp_name, sizeof(temp_name));

        float   size = random_float(NEBULA_BASE_RADIUS, NEBULA_MAX_RADIUS);
        Vector3 pos  = random_pos();
        pos.y = FLAT_PLANE;

        Vector3 velocity = { random_float(2.5f, 60.0f), 0, random_float(2.5f, 60.0f) };

        Color c = random_color();
        c.a = 90;
        nebulas[n] = Nebula_Create(temp_name, pos, c, velocity, size, size * 450.0f, 0);
    }

    // ------------------------------------------------------------------------
    //  Rogue Planets
    // ------------------------------------------------------------------------
    bool* gassy = (bool*)malloc(sizeof(bool));
    *gassy = false;
    for (int n = 0; n < ROGUE_PLANET_LIMIT; n++) {
        float size = 0;
        char temp_name[16];
        generate_random_name(temp_name, sizeof(temp_name));

        auto choose = [gassy, temp_name, size](){
            std::variant<GasPlanet*, RockyPlanet*> res;
            if (random_float(-10, 10) > 0) {
                res = RockyPlanet_Create(temp_name, { 0 }, random_color(), { 0 }, size, size * 10.0f, 0);
            } else {
                *gassy = true;
                res = GasPlanet_Create(temp_name, { 0 }, random_color(), { 0 }, size, size * 10.0f, 0);
            }
            return res;
        };
        std::variant<GasPlanet*, RockyPlanet*> planet = choose();
        size = (*gassy) ? random_float(GAS_PLANET_BASE_RADIUS, GAS_PLANET_MAX_RADIUS) : random_float(ROCKY_PLANET_BASE_RADIUS, ROCKY_PLANET_MAX_RADIUS);

        std::visit([&](auto* ptr) {
            ptr->radius = size;
            ptr->pos = random_pos();
        }, planet);
        roguePlanets[n] = planet;
    }

    // ------------------------------------------------------------------------
    //  Galaxies
    // ------------------------------------------------------------------------
    const float separation = 1640000.0f;
    const float impact = 6000.0f;                                    // sideways offset
    const float vEsc = sqrtf(2.0f * GRAVITY_G * (2 * CORE_MASS) / separation);
    const float rel  = 0.6f * vEsc;                                // below escape: they fall together

    BuildGalaxy(0, { -separation / GALAXY_COUNT, random_float(-54, 65), -(fmod(rand() + 1.0f, impact)) / GALAXY_COUNT }, {  rel / 3, 0, 0 },  1.0f, "Andromeda");
    BuildGalaxy(1, { separation / GALAXY_COUNT, random_float(-54, 65), (fmod(rand() + 1.0f, impact)) / (GALAXY_COUNT-1) }, { -rel / 3, 0, 0 },  1.0f, "Milky Way");
    BuildGalaxy(2, { (-separation / GALAXY_COUNT) * 2, random_float(-54, 65),  (fmod(rand() + 1.0f, impact)) / (GALAXY_COUNT-1) }, { rel / 3, 0, 0 },  1.0f, "Triangulum");

    blackhole = stars[0]; // for planets that are spawned in
    std::vector<Star*> galacticCores = {
        stars[1], // Andromeda Core
        stars[STARS_PER_GALAXY + 1],  // Milky Way Core
        stars[(STARS_PER_GALAXY * 2) + 1]  // Triangulum Core
    }; // Built in galaxies

    // Galaxy creator

    for (int n = 3; n < GALAXY_COUNT; n++) {
        char name[16];
        generate_random_name(name, sizeof(name));

        Vector3 pos = random_pos(); pos.y = random_float(-54.0f, 65.0f); pos.z = pos.x += random_float(separation, -separation);

        float spin = random_float(-1.0f, 1.0f);
        BuildGalaxy(n, pos, { random_float(-90.0f, 90.0f), random_float(-1.8f, -1.8f), random_float(-90.0f, 90.0f) }, spin, name);
        galacticCores.push_back(stars[(STARS_PER_GALAXY * n) + 1]);
    }

    for (auto core : galacticCores) {
        core->SuperMassive_Blackhole = true;
    }

    // ------------------------------------------------------------------------
    //  Lensing shader
    // ------------------------------------------------------------------------
    Shader lensingShader = LoadShader(0, "resources/shaders/glsl330/lensing.fs");

    int lensPosLoc = GetShaderLocation(lensingShader, "lensScreenPos");
    int depthLoc = GetShaderLocation(lensingShader, "depthTexture");
    int lensRadiusLoc = GetShaderLocation(lensingShader, "lensRadius");
    int behindCamLoc = GetShaderLocation(lensingShader, "isBehindCamera");
    int lensCountLoc = GetShaderLocation(lensingShader, "lensCount");
    int strengthLoc = GetShaderLocation(lensingShader, "lensingStrength");
    int aspectLoc = GetShaderLocation(lensingShader, "aspectRatio");

    float lensingStrength = 3.315f;
    float aspectRatio = (float)SCREEN_WIDTH / (float)SCREEN_HEIGHT;
    SetShaderValue(lensingShader, strengthLoc, &lensingStrength, SHADER_UNIFORM_FLOAT);
    SetShaderValue(lensingShader, aspectLoc,   &aspectRatio,     SHADER_UNIFORM_FLOAT);

    RenderTexture2D target = { 0 };

    target.id = rlLoadFramebuffer();

    if (target.id > 0) {
        rlEnableFramebuffer(target.id);

        // Colour attachment
        target.texture.id = rlLoadTexture(
            nullptr,
            SCREEN_WIDTH,
            SCREEN_HEIGHT,
            PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,
            1
        );

        target.texture.width = SCREEN_WIDTH;
        target.texture.height = SCREEN_HEIGHT;
        target.texture.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        target.texture.mipmaps = 1;

        // Sampleable depth attachment (false = use a texture, not renderbuffer)
        target.depth.id = rlLoadTextureDepth(
            SCREEN_WIDTH,
            SCREEN_HEIGHT,
            false
        );

        target.depth.width = SCREEN_WIDTH;
        target.depth.height = SCREEN_HEIGHT;
        target.depth.format = 19;
        target.depth.mipmaps = 1;

        rlFramebufferAttach(
            target.id,
            target.texture.id,
            RL_ATTACHMENT_COLOR_CHANNEL0,
            RL_ATTACHMENT_TEXTURE2D,
            0
        );

        rlFramebufferAttach(
            target.id,
            target.depth.id,
            RL_ATTACHMENT_DEPTH,
            RL_ATTACHMENT_TEXTURE2D,
            0
        );

        bool complete = rlFramebufferComplete(target.id);

        if (!rlFramebufferComplete(target.id)) TraceLog(LOG_ERROR, "Depth framebuffer creation failed");
        rlDisableFramebuffer();
    }

    static float timeScale = 1.0f;
    static float totalTime = 0.0f;

    bool view_stars = false;

    int current_star_index = 1;
    Star* current_star = stars[current_star_index];
    Star* cam_viewed_star = nullptr;

    bool can_move = true;

    Vector2 mouse = GetMouseDelta();
    Vector2 cam_rot = { 0.0f, 0.0f };

    // UI

    BodyInspector::ApplyDarkStyle();
    BodyInspector inspector;

    RenderTexture2D previewRT = LoadRenderTexture(360, 250); // off screen renderer

    Camera3D previewCam = { 0 };
    previewCam.position = { 0.0f, 1.5f, 4.0f };
    previewCam.target = { 0.0f, 0.0f, 0.0f };
    previewCam.up = { 0.0f, 1.0f, 0.0f };
    previewCam.fovy = 45.0f;
    previewCam.projection = CAMERA_PERSPECTIVE;

    BodyData* body = new BodyData();
    body->name = std::string(current_star->name);
    body->mass = std::format("{}", current_star->mass/SUN_MASS);
    body->radius = std::format("{}", current_star->radius/SUN_RADIUS);
    body->age = std::format("{}", current_star->age/10000);

    Vector3 vel = current_star->velocity;
    std::string vel_str = "{ " + std::format("{}", vel.x)  + ", " + std::format("{}", vel.y) + ", " + std::format("{}", vel.z) + " }";
    body->velocity = vel_str;

    body->CelestialBody = current_star;

    body->basicProps = {
        { "Name", body->name.c_str(), "", true,  true }, // locked feature, change in the future
        { "Mass", body->mass.c_str(),  "Suns", true,  true }, // locked feature, change in the future
        { "Radius", body->radius.c_str(),  "Suns", true,  true }, // locked feature, change in the future | yeah no lmao
        { "Age", body->age.c_str(),  "G years", true,  true }, // locked feature, change in the future
        { "Total Velocity", body->velocity.c_str(),  "km/s", true,  true } // locked feature, change in the future
    };
    body->motionProps = {
        { "Semi-major Axis",     "1.00",  "AU",      true,  true }, // locked feature, change in the future
        { "Eccentricity",        "0.017", "",        true,  true } // locked feature, change in the future
    };

    SpawnDrawer store;
    std::vector<SpawnPreset> presets = {
        { "Small Moon",   3, 0, {/* preview texture here */},  WHITE, true, CO_MOON, MOON_BASE_RADIUS*4.5, MOON_BASE_RADIUS/3  },
        { "Earth",        2, 0, {/* preview texture here */}, {  70, 130, 220, 255 }, false, CO_ROCKY_PLANET, ROCKY_PLANET_BASE_RADIUS*1.45, ROCKY_PLANET_BASE_RADIUS },
        { "Jupiter",      2, 0, {/* preview texture here */}, {  70, 130, 220, 255 }, false, CO_GAS_PLANET, GAS_PLANET_BASE_RADIUS*15, GAS_PLANET_BASE_RADIUS*5.25 },
        { "Sun",          1, 0, {/* preview texture here */}, { 255, 200, 60, 255 }, false, CO_STAR, SUN_MASS, SUN_RADIUS },
        { "Stephson-218", 1, 0, {/* preview texture here */}, { 255, 10, 10, 255 }, false, CO_STAR, SUN_MASS*45, SUN_RADIUS*1850 },
        { "TON-618", 1, 0, {/* preview texture here */}, { 0, 0, 0, 0 }, false, CO_BLACK_HOLE, SUN_MASS*40700000000, SUN_RADIUS*208000 },
    };
    Rectangle inspectorBounds = (Rectangle){ SCREEN_WIDTH-350, 0, 350, SCREEN_HEIGHT };
    Rectangle objectStoreBounds = (Rectangle){ 0, SCREEN_HEIGHT-325.0f, SCREEN_WIDTH-inspectorBounds.width, 325.0f };

    float preview_body_rotation = 0.0f;

    // ========================================================================
    //  Main loop
    // ========================================================================
    //
    constexpr double dt = 1.0 / 60.0; // 1 second divided by 60 frames
    constexpr int MAX_SUBSTEPS = 32;

    double accumulator = 0.0;

    Mesh cube = GenMeshCube(1.0f, 1.0f, 1.0f);
    Model skybox = LoadModelFromMesh(cube);

    skybox.materials[0].shader = LoadShader("resources/shaders/glsl330/skybox.vs", "resources/shaders/glsl330/skybox.fs");
    SetShaderValue(skybox.materials[0].shader, GetShaderLocation(skybox.materials[0].shader, "environmentMap"), (int[1]){ MATERIAL_MAP_CUBEMAP }, SHADER_UNIFORM_INT);

    int starImageSize = 1024;
    Image starImg = GenImageColor(starImageSize * 6, starImageSize, BLACK);

    for (int i = 0; i < 4000; i++) {
        int x = GetRandomValue(0, (starImageSize * 6) - 1);
        int y = GetRandomValue(0, starImageSize - 1);
        unsigned char brightness = (unsigned char)GetRandomValue(120, 255);

        Color starColor = (Color){ brightness, brightness, brightness, 255 };
        if (i % 5 == 0) starColor.b = 255;
        else if (i % 7 == 0) starColor.r = 255;

        ImageDrawPixel(&starImg, x, y, starColor);

        if (i % 10 == 0 && x + 1 < starImageSize * 6 && y + 1 < starImageSize) ImageDrawRectangle(&starImg, x, y, 2, 2, starColor);
    }

    skybox.materials[0].maps[MATERIAL_MAP_CUBEMAP].texture = LoadTextureCubemap(starImg, CUBEMAP_LAYOUT_LINE_HORIZONTAL);
    UnloadImage(starImg);

    while (!WindowShouldClose()) {
        UpdateMusicStream(background);

        const double frameDt = std::min(static_cast<double>(GetFrameTime()), 0.25);
        accumulator += frameDt * timeScale;

        int steps = 0;

        while (accumulator >= dt && steps < MAX_SUBSTEPS) { // physics updater
            chunkManager.UpdateBuckets(stars, nstars, nebulas, roguePlanets);
            UpdateStarsGravityChunked(galacticCores, chunkManager, static_cast<float>(dt));

            // note: other physics updaters can go here

            totalTime += dt;

            accumulator -= dt;
            steps++;
        }

        if (steps == MAX_SUBSTEPS && accumulator >= dt) {
            accumulator = std::fmod(accumulator, dt);
        }

        int renderChunks = static_cast<int>(std::ceil((view_out * CHUNK_LOAD_MULTIPLIER) / static_cast<float>(CHUNK_SIZE)));

        preview_body_rotation += 20.0f * GetFrameTime();

        BeginTextureMode(previewRT);
            ClearBackground(BLACK);
            BeginMode3D(previewCam);
                if (auto vis = getVisuals(body->CelestialBody)) {
                    DrawSphereEx({0.0f, 0.0f, 0.0f}, (int)(vis->radius / 3) % 2, 6, 6, vis->color);
                } else {
                    DrawSphereWires({ 0.0f, 0.0f, 0.0f }, 1.41f, 16, 16, DARKBLUE);
                }
            EndMode3D();
        EndTextureMode();

        // ---- Simulation ----------------------------------------------------
        UpdateTweenService(frameDt);
        UpdateSupernovas();

        // ---- Camera input --------------------------------------------------
        const float move = CAMERA_SPEED * frameDt;

        if (can_move) {
            if (IsKeyDown(KEY_W)) CameraMoveForward(&cam, move, true);
            if (IsKeyDown(KEY_S)) CameraMoveForward(&cam, -move, true);
            if (IsKeyDown(KEY_D)) CameraMoveRight(&cam, move, true);
            if (IsKeyDown(KEY_A)) CameraMoveRight(&cam, -move, true);

            if (IsKeyDown(KEY_E)) CameraMoveUp(&cam, move);
            if (IsKeyDown(KEY_Q)) CameraMoveUp(&cam, -move);
        }

        if (IsKeyDown(KEY_O)) CAMERA_SPEED += 55;
        if (IsKeyDown(KEY_L)) CAMERA_SPEED -= 55;

        if (IsKeyDown(KEY_KP_9)) cam.fovy += 5.5f;
        if (IsKeyDown(KEY_KP_6)) cam.fovy -= 5.5f;

        Vector2 mouseToPos = GetMousePosition();

        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(mouseToPos, objectStoreBounds)) {
            const SpawnConfig& cfg = store.GetConfig();
            if (cfg.selectedPresetIndex >= presets.size() || cfg.selectedPresetIndex < 0) continue;
            const SpawnPreset& chosen = presets[cfg.selectedPresetIndex];

            // TODO: store, do it soon jackass (i am, dumb fuck)

            CelestialObject type = chosen.type;
            float mass = chosen.mass;
            float radius = chosen.radius;
            std::string name = chosen.name;

            Ray mouseRay = GetScreenToWorldRay(mouseToPos, cam);
            if (fabsf(mouseRay.direction.y) < 0.0001f) continue;

            float t = (FLAT_PLANE - mouseRay.position.y) / mouseRay.direction.y;

            if (t < 0.0f) continue;

            Vector3 mouseToWorld = Vector3Add(mouseRay.position, Vector3Scale(mouseRay.direction, t));
            mouseToWorld.y = FLAT_PLANE;

            if (type == CO_BLACK_HOLE || type == CO_STAR) {
                Star* newborn = Star_Create(name.c_str(), mouseToWorld, (type == CO_STAR) ? chosen.fallbackColor : BLACK, (Vector3){ 0.0f, 0.0f, 0.0f }, radius, mass, nullptr, 0, starTexture);
                if (type == CO_BLACK_HOLE) {
                    snprintf(newborn->full_name, sizeof(newborn->full_name), "%s | Supermassive Black Hole", newborn->name);
                    newborn->SuperMassive_Blackhole = newborn->black_hole = true;
                }
                stars.push_back(newborn);
            } else if (type == CO_ROCKY_PLANET) {
                std::variant<GasPlanet*, RockyPlanet*> newborn = RockyPlanet_Create(name.c_str(), mouseToWorld, BLUE, (Vector3){ 0.0f, 0.0f, 0.0f }, radius, mass, 0);
                roguePlanets.push_back(newborn);
            } else if (type == CO_GAS_PLANET) {
                std::variant<GasPlanet*, RockyPlanet*> newborn = GasPlanet_Create(name.c_str(), mouseToWorld, BLUE, (Vector3){ 0.0f, 0.0f, 0.0f }, radius, mass, 0);
                roguePlanets.push_back(newborn);
            }
        }

        if (IsMouseButtonPressed(MOUSE_RIGHT_BUTTON)) { DisableCursor(); }

        if (IsMouseButtonDown(MOUSE_RIGHT_BUTTON)) cam_rot = mouse;
        else cam_rot = {0.0f, 0.0f};

        if (IsMouseButtonReleased(MOUSE_RIGHT_BUTTON)) { EnableCursor(); }

        if (IsKeyDown(KEY_EQUAL)) timeScale = fminf(timeScale * 2.0f, 600.0f);
        if (IsKeyDown(KEY_MINUS)) timeScale = fmaxf(timeScale * 0.5f, 0.25f);

        if (IsKeyPressed(KEY_SEMICOLON)) {
            view_stars = !view_stars;
            can_move = !view_stars;

            if (view_stars && current_star) {
                starOrbitYaw = PI / 4.0f;
                starOrbitPitch = 0.25f;

                starOrbitDistance = std::max(
                    current_star->radius * 17.0f,
                    20.0f
                );
            }
        }

        if (IsKeyPressed(KEY_LEFT) && view_stars) {
            current_star_index--;
            if (current_star_index<0){
                current_star_index = stars.size() - 1;
            } else if (current_star_index == 0) {
                current_star_index = stars.size() - 1;
            }
            current_star = stars[current_star_index];

            std::string type = "Star"; // change this as we allow other bodies to be viewed (with typeof())
            body->subtitle = type;

            body->name = std::string(current_star->name);
            body->mass = std::format("{}", current_star->mass/SUN_MASS);
            body->radius = std::format("{}", current_star->radius/SUN_RADIUS);
            body->age = std::format("{}", current_star->age/10000);

            Vector3 vel = current_star->velocity;
            std::string vel_str = "{ " + std::format("{}", vel.x)  + ", " + std::format("{}", vel.y) + ", " + std::format("{}", vel.z) + " }";
            body->velocity = vel_str;

            body->basicProps = {
                { "Name",           body->name.c_str(),     "",        true, true },
                { "Mass",           body->mass.c_str(),     "Suns",    true, true },
                { "Radius",         body->radius.c_str(),   "Suns",      true, true },
                { "Age",            body->age.c_str(),      "G years", true, true },
                { "Total Velocity", body->velocity.c_str(), "km/s",    true, true }
            };

            body->CelestialBody = current_star;
        }
        if (IsKeyPressed(KEY_RIGHT) && view_stars) {
            current_star_index++;
            if (current_star_index >= stars.size()){
                current_star_index = 1;
            } else if (current_star_index == 0) {
                current_star_index = 1;
            }
            current_star = stars[current_star_index];

            std::string type = "Star"; // change this as we allow other bodies to be viewed (with typeof())
            body->subtitle = type;

            body->name = std::string(current_star->name);
            body->mass = std::format("{}", current_star->mass/SUN_MASS);
            body->radius = std::format("{}", current_star->radius/SUN_RADIUS);
            body->age = std::format("{}", current_star->age/10000);

            Vector3 vel = current_star->velocity;
            std::string vel_str = "{ " + std::format("{}", vel.x)  + ", " + std::format("{}", vel.y) + ", " + std::format("{}", vel.z) + " }";
            body->velocity = vel_str;

            body->basicProps = {
                { "Name",           body->name.c_str(),     "",        true, true },
                { "Mass",           body->mass.c_str(),     "Suns",    true, true },
                { "Radius",         body->radius.c_str(),   "Suns",      true, true },
                { "Age",            body->age.c_str(),      "G years", true, true },
                { "Total Velocity", body->velocity.c_str(), "km/s",    true, true }
            };

            body->CelestialBody = current_star;
        }

        if (body->name.length() >= 14) {
            strcpy(current_star->name, body->name.c_str());
        }
        current_star->mass = TextToFloat(body->mass.c_str())*SUN_MASS;
        current_star->radius = TextToFloat(body->radius.c_str())*SUN_RADIUS;
        current_star->age = TextToFloat(body->age.c_str())*G_YEAR;

        body->basicProps = {
            { "Name",           body->name.c_str(),     "",        true, true },
            { "Mass",           body->mass.c_str(),     "Suns",    true, true },
            { "Radius",         body->radius.c_str(),   "Suns",      true, true },
            { "Age",            body->age.c_str(),      "G years", true, true },
            body->basicProps[4]
        };

        if (IsKeyPressed(KEY_X)) inspector.SetOpen(!inspector.IsOpen());
        if (IsKeyPressed(KEY_Z)) store.SetOpen(!store.IsOpen());

        if (CAMERA_SPEED <= 0) CAMERA_SPEED = 1;

        if (view_stars && current_star && !current_star->dead) {
            if (cam_viewed_star != current_star) cam_viewed_star = current_star;

            cam.position = current_star->pos;
            cam.position.x += current_star->radius * 1.45f;
            cam.position.z += current_star->radius * 1.45f;
            cam.target = current_star->pos;
        } else {
            cam_viewed_star = nullptr;
        }

        // ---- Camera rotation --------------------------------------------

        mouse = GetMouseDelta();
        if (view_stars && current_star && !current_star->dead) {
            if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
                starOrbitYaw -= cam_rot.x * ORBIT_SENSITIVITY;
                starOrbitPitch += cam_rot.y * ORBIT_SENSITIVITY;

                starOrbitPitch = Clamp(
                    starOrbitPitch,
                    MIN_ORBIT_PITCH,
                    MAX_ORBIT_PITCH
                );
            }

            float cp = cosf(starOrbitPitch);

            Vector3 offset = {
                sinf(starOrbitYaw) * cp,
                sinf(starOrbitPitch),
                cosf(starOrbitYaw) * cp
            };

            cam.position = Vector3Add(
                current_star->pos,
                Vector3Scale(offset, starOrbitDistance)
            );

            cam.target = current_star->pos;
            cam_viewed_star = current_star;
        } else {
            cam_viewed_star = nullptr;

            UpdateCameraPro(
                &cam,
                (Vector3){ 0.0f, 0.0f, 0.0f },
                (Vector3){ cam_rot.x * 0.05f, cam_rot.y * 0.05f, 0.0f },
                0.0f
            );
        }

        Matrix viewMat = GetCameraMatrix(cam);
        Vector3 camForward = { -viewMat.m2, -viewMat.m6, -viewMat.m10 };

        // ---- Gravitational lens uniforms ----------------------------------
        Vector2 lensScreenPos[MAX_LENSES];
        float lensRadius[MAX_LENSES];
        int lensBehind[MAX_LENSES];
        float lensViewDepth[MAX_LENSES];
        int lensCount = 0;

        for (size_t i = 0; i < stars.size() && lensCount < MAX_LENSES; i++) {
            Star* s = stars[i];
            if (s->dead || !s->black_hole) continue;

            Vector3 camToBh   = Vector3Subtract(s->pos, cam.position);
            if (sqrt((camToBh.x*camToBh.x)+(camToBh.y*camToBh.y)+(camToBh.z*camToBh.z)) > view_out) continue;
            Vector2 screenPos = GetWorldToScreen(s->pos, cam);
            float distToCam = fmaxf(Vector3Distance(s->pos, cam.position), 1.0f);

            float fovRadians = cam.fovy * DEG2RAD;

            lensViewDepth[lensCount] = Vector3DotProduct(camToBh, camForward);

            lensScreenPos[lensCount] = { screenPos.x / (float)SCREEN_WIDTH, 1.0f - (screenPos.y / (float)SCREEN_HEIGHT) };

            // fuck i need to learn physics more ✌️
            float schwarzschildRadius = (2.0f * GRAVITY_G * s->mass) / (SIM_SPEED_OF_LIGHT * SIM_SPEED_OF_LIGHT);
            lensRadius[lensCount] = (schwarzschildRadius / (distToCam * tanf(fovRadians * 0.5f))) * 0.5f;
            lensBehind[lensCount] = (Vector3DotProduct(camToBh, camForward) <= 0.0f) ? 1 : 0;

            TraceLog(LOG_INFO, "BH mass: %.9e", s->mass);
            TraceLog(LOG_INFO, "Schwarzschild radius: %.9e", schwarzschildRadius);
            TraceLog(LOG_INFO, "Camera distance: %.9e", distToCam);
            TraceLog(LOG_INFO, "FOV radians: %.9e", fovRadians);
            TraceLog(LOG_INFO, "Projected lens radius: %.9e", lensRadius[lensCount]);

            lensCount++;

            TraceLog(LOG_INFO, "TON-618 lens radius: %f", lensRadius[lensCount]);
        }
        TraceLog(LOG_INFO, "Active lenses: %d", lensCount);

        int depthLoc = GetShaderLocation(lensingShader, "depthTexture");
        int nearLoc = GetShaderLocation(lensingShader, "nearPlane");
        int farLoc = GetShaderLocation(lensingShader, "farPlane");
        int lensDepthLoc = GetShaderLocation(lensingShader, "lensViewDepth");

        float nearPlane = rlGetCullDistanceNear();
        float farPlane = rlGetCullDistanceFar();

        SetShaderValue(lensingShader, nearLoc, &nearPlane, SHADER_UNIFORM_FLOAT);
        SetShaderValue(lensingShader, farLoc, &farPlane, SHADER_UNIFORM_FLOAT);

        SetShaderValueV(lensingShader, lensPosLoc, lensScreenPos, SHADER_UNIFORM_VEC2,  lensCount);
        SetShaderValueV(lensingShader, lensRadiusLoc, lensRadius, SHADER_UNIFORM_FLOAT, lensCount);
        SetShaderValueV(lensingShader, behindCamLoc, lensBehind, SHADER_UNIFORM_INT, lensCount);
        SetShaderValueV(lensingShader, lensDepthLoc, lensViewDepth, SHADER_UNIFORM_FLOAT, lensCount);
        SetShaderValue(lensingShader, lensCountLoc,  &lensCount, SHADER_UNIFORM_INT);

        // ---- Age, evolve and orbit every system ---------------------------
        //
        auto Vector3Magnitude = [](Vector3 a){
            return sqrt((a.x * a.x) + (a.y * a.y) + (a.z * a.z));
        };
        for (int i = 0; i < STAR_LIMIT; i++) {
            Star* star = star_systems[i]->central_star;
            if (star->dead) continue;

            float age_speed = random_float(5.0f, 125.0f);
            star->age += age_speed * dt;
            float distance = Vector3Magnitude(cam.position) <= Vector3Magnitude(star->pos) ? Vector3Distance(star->pos, cam.position) : Vector3Distance(star->pos, cam.position);
            int d = 1;
            if (distance > 60000.0f) {
                d = 35;
                continue;
            } else if (distance > 12000.0f) {
                d = 5;
                continue;
            }
            if (((int)totalTime%d) == 0) {
                EvolveStar(star, PALE_YELLOW);
                Star* targ = nullptr;
                for (Star* bh : galacticCores) {
                    if (targ == nullptr) { targ = bh; continue; }
                    if (Vector3Distance(cam.position, bh->pos) < Vector3Distance(cam.position, targ->pos)) {
                        targ = bh;
                    }
                }
                UpdateSystemOrbits(star_systems[i], star, targ, totalTime);
            }
        }

        // ---- Rotate every neutron star ------------------------------------

        for (NeutronStar* nstar:nstars) {
            if (nstar->dead) continue;

            float age_speed = random_float(5.0f, 125.0f);
            nstar->age += age_speed * dt;
            nstar->rotation = fmodf(nstar->rotation + 15.0f * frameDt, 2.0f * PI);
        }

        // ---- Collisions ----------------------------------------------------
        for (Star* starA : stars) {
            if (starA->dead) continue;
            chunkManager.ForEachNearbyBody(starA->pos, CHUNK_SIZE, [&](SpatialBody& body) {
                if (starA->dead) return;
                if (auto* starB = std::get_if<Star*>(&body)) {
                    if (*starB != starA && !(*starB)->dead && CheckCollisionSpheres(starA->pos, starA->radius * 0.5f, (*starB)->pos, (*starB)->radius * 0.5f)) {
                        MergeStars(starA, *starB);
                    }
                }
            });
        }

        for (NeutronStar* starA : nstars) {
            if (starA->dead) continue;
            chunkManager.ForEachNearbyBody(starA->pos, CHUNK_SIZE, [&](SpatialBody& body) {
                if (starA->dead) return;
                if (auto* starB = std::get_if<NeutronStar*>(&body)) {
                    if (*starB != starA && !(*starB)->dead && CheckCollisionSpheres(starA->pos, starA->radius * 0.5f, (*starB)->pos, (*starB)->radius * 0.5f)) {
                        MergeStars(starA, *starB);
                    }
                }
            });
        }

        for (Star* starA : stars) {
            if (starA->dead) continue;
            chunkManager.ForEachNearbyBody(starA->pos, CHUNK_SIZE, [&](SpatialBody& body) {
                if (starA->dead) return;
                if (auto* starB = std::get_if<NeutronStar*>(&body)) {
                    if (!(*starB)->dead && CheckCollisionSpheres(starA->pos, starA->radius * 0.5f, (*starB)->pos, (*starB)->radius * 0.5f)) {
                        MergeStars(starA, *starB);
                    }
                }
            });
        }

        galacticCores.erase(
            std::remove_if(galacticCores.begin(), galacticCores.end(), [](Star* core) { return !core || core->dead; }),
            galacticCores.end()
        );

        // Register any newly collapsed black holes so their gravity is felt universe-wide
        for (Star* star : stars) {
            if (star && !star->dead && star->black_hole) {
                if (std::find(galacticCores.begin(), galacticCores.end(), star) == galacticCores.end()) {
                    galacticCores.push_back(star);
                }
            }
        }

        // ---- Render 3D scene to texture -----------------------------------
        BeginTextureMode(target);
            ClearBackground(BLACK);
            BeginMode3D(cam);
            rlDisableBackfaceCulling(); // Render the inside of the cube
                rlDisableDepthMask();       // Prevent skybox from blocking 3D objects
                DrawModel(skybox, (Vector3){0, 0, 0}, 1.0f, WHITE);
            rlEnableBackfaceCulling();
            rlEnableDepthMask();

            chunkManager.ForEachNearbyBody(cam.position, (renderChunks * CHUNK_SIZE) + max_object_radius, [&](SpatialBody& body) {
                if (auto* starPtr = std::get_if<Star*>(&body)) {
                    Star* star = *starPtr;
                    if (!star->dead && !star->black_hole) {
                        Color tint = star->color;
                        if (tint.r == 255 && tint.g == 255 && tint.b == 255) {
                            tint = { 255, 220, 150, 255 };
                        }
                        unitSphere.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = *star->texture;
                        DrawModel(unitSphere, star->pos, star->radius, tint);
                    }
                    if (max_object_radius < star->radius) {
                        max_object_radius = star->radius;
                    }
                    if (star->system != nullptr) {
                        for (std::variant<GasPlanet*, RockyPlanet*> p : star->system->planets) {
                            std::visit([&](auto* ptr) {
                                if (!ptr->dead && Vector3Distance(ptr->pos, cam.position) < view_out) {
                                    if (ptr->texture == nullptr) {
                                        if (typeid(*ptr) == typeid(GasPlanet))
                                            *ptr->texture = GenerateGasGiantTexture(GetRandomValue(0, 100000));
                                        else
                                            ptr->texture = planetTexture;
                                    }
                                    SetMaterialTexture(&planetModel.materials[0], MATERIAL_MAP_DIFFUSE, *ptr->texture);
                                    Vector3 lightPosition = star->pos;

                                    Vector4 lightColor = {
                                        star->color.r / 255.0f,
                                        star->color.g / 255.0f,
                                        star->color.b / 255.0f,
                                        1.0f
                                    };

                                    float lightIntensity = 100000.0f;
                                    int lightEnabled = 1;
                                    int lightType = 1; // LIGHT_POINT

                                    SetShaderValue(lightingShader, lightPositionLoc, &lightPosition, SHADER_UNIFORM_VEC3);
                                    SetShaderValue(lightingShader, lightColorLoc, &lightColor, SHADER_UNIFORM_VEC4);
                                    SetShaderValue(lightingShader, lightIntensityLoc, &lightIntensity, SHADER_UNIFORM_FLOAT);
                                    SetShaderValue(lightingShader, lightEnabledLoc, &lightEnabled, SHADER_UNIFORM_INT);
                                    SetShaderValue(lightingShader, lightTypeLoc, &lightType, SHADER_UNIFORM_INT);
                                    DrawModel(planetModel, ptr->pos, ptr->radius, ptr->color);
                                }
                            }, p);
                        }
                        for (Moon* m : star->system->moons) {
                            if (!m->dead && Vector3Distance(m->pos, cam.position) < view_out)
                                DrawSphereEx(m->pos, m->radius, 8, 8, m->color);
                        }
                        for (Asteroid* a : star->system->asteroids) {
                            if (!a->dead && Vector3Distance(a->pos, cam.position) < view_out)
                                DrawSphereEx(a->pos, a->radius, 6, 6, a->color);
                        }
                    }
                } else if (auto* nsPtr = std::get_if<NeutronStar*>(&body)) {
                    NeutronStar* nstar = (*nsPtr);
                    if (!nstar->dead) DrawSphereEx(nstar->pos, nstar->radius, 16, 16, nstar->color);
                } else if (auto* nebPtr = std::get_if<Nebula*>(&body)) {
                    Nebula* nebula = (*nebPtr);
                    if (!nebula->dead) DrawSphereEx(nebula->pos, nebula->radius, 16, 16, nebula->color);
                    if (max_object_radius < nebula->radius) {
                        max_object_radius = nebula->radius;
                    }
                } else if (auto* gasPtr = std::get_if<GasPlanet*>(&body)) {
                    GasPlanet* gas = (*gasPtr);
                    Vector3 lightPosition = { 0.0f };
                    Vector4 lightColor = { 0.0f };
                    float lightIntensity = 1.0f;
                    int lightEnabled = 1;
                    int lightType = 1;

                    chunkManager.ForEachNearbyBody(gas->pos, renderChunks * CHUNK_SIZE, [&](SpatialBody& body) {
                        if (auto* starPtr = std::get_if<Star*>(&body)) {
                            Star* star = *starPtr;

                            lightPosition = star->pos;
                            lightColor += {
                                star->color.r / 255.0f,
                                star->color.g / 255.0f,
                                star->color.b / 255.0f,
                                1.0f
                            };
                            lightIntensity += Vector3Distance(star->pos, gas->pos) * 15.0f;
                        }
                    });

                    SetShaderValue(lightingShader, lightPositionLoc, &lightPosition, SHADER_UNIFORM_VEC3);
                    SetShaderValue(lightingShader, lightColorLoc, &lightColor, SHADER_UNIFORM_VEC4);
                    SetShaderValue(lightingShader, lightIntensityLoc, &lightIntensity, SHADER_UNIFORM_FLOAT);
                    SetShaderValue(lightingShader, lightEnabledLoc, &lightEnabled, SHADER_UNIFORM_INT);
                    SetShaderValue(lightingShader, lightTypeLoc, &lightType, SHADER_UNIFORM_INT);
                    if (!gas->dead) {
                        if (gas->texture == nullptr) {
                            if (typeid(*gas) == typeid(GasPlanet))
                                *gas->texture = GenerateGasGiantTexture(GetRandomValue(0, 100000));
                            else
                                gas->texture = planetTexture;
                        }
                        SetMaterialTexture(&planetModel.materials[0], MATERIAL_MAP_DIFFUSE, *gas->texture);
                        DrawModel(planetModel, gas->pos, gas->radius, gas->color);
                    }
                } else if (auto* rockyPtr = std::get_if<RockyPlanet*>(&body)) {
                    RockyPlanet* rocky = (*rockyPtr);
                    Vector3 lightPosition = { 0.0f };
                    Vector4 lightColor = { 0.0f };
                    float lightIntensity = 1.0f;
                    int lightEnabled = 1;
                    int lightType = 1;

                    chunkManager.ForEachNearbyBody(rocky->pos, renderChunks * CHUNK_SIZE, [&](SpatialBody& body) {
                        if (auto* starPtr = std::get_if<Star*>(&body)) {
                            Star* star = *starPtr;

                            lightPosition = star->pos;
                            lightColor += {
                                star->color.r / 255.0f,
                                star->color.g / 255.0f,
                                star->color.b / 255.0f,
                                1.0f
                            };
                            lightIntensity += Vector3Distance(star->pos, rocky->pos) * 15.0f;
                        }
                    });

                    SetShaderValue(lightingShader, lightPositionLoc, &lightPosition, SHADER_UNIFORM_VEC3);
                    SetShaderValue(lightingShader, lightColorLoc, &lightColor, SHADER_UNIFORM_VEC4);
                    SetShaderValue(lightingShader, lightIntensityLoc, &lightIntensity, SHADER_UNIFORM_FLOAT);
                    SetShaderValue(lightingShader, lightEnabledLoc, &lightEnabled, SHADER_UNIFORM_INT);
                    SetShaderValue(lightingShader, lightTypeLoc, &lightType, SHADER_UNIFORM_INT);
                    if (!rocky->dead) {
                        if (rocky->texture == nullptr) {
                            if (typeid(*rocky) == typeid(RockyPlanet))
                                rocky->texture = starTexture; // TODO: generate a rocky planet texture here
                            else
                                rocky->texture = planetTexture;
                        }
                        SetMaterialTexture(&planetModel.materials[0], MATERIAL_MAP_DIFFUSE, *rocky->texture);
                        DrawModel(planetModel, rocky->pos, rocky->radius, rocky->color);
                    }
                }
            });

            rlSetBlendMode(BLEND_ADDITIVE);
            chunkManager.ForEachNearbyBody(cam.position, (renderChunks * CHUNK_SIZE) + max_object_radius, [&](SpatialBody& body) {
                if (auto* starPtr = std::get_if<Star*>(&body)) {
                    Star* star = *starPtr;
                    if (star->dead) return;
                    if (!star->black_hole) {
                        DrawBillboard(cam, starlight, star->pos, star->radius * 13.0f, WHITE);
                    }
                }
            });

            rlDisableDepthMask();
            for (int i = 0; i < MAX_SUPERNOVAS; i++) {
                if (supernovas[i].active) DrawSupernovaFireball(supernovas[i], starlight, cam);
            }
            rlEnableDepthMask();

            rlSetBlendMode(BLEND_ALPHA);
            chunkManager.ForEachNearbyBody(cam.position, (renderChunks * CHUNK_SIZE) + max_object_radius, [&](SpatialBody& body) {
                if (auto* starPtr = std::get_if<Star*>(&body)) {
                    Star* star = *starPtr;
                    if (!star->dead && star->black_hole) {
                        float schwarzschildRadius = (2.0f * GRAVITY_G * star->mass) /  (SIM_SPEED_OF_LIGHT * SIM_SPEED_OF_LIGHT);
                        DrawSphereEx(star->pos, schwarzschildRadius, 32, 32, BLACK);
                    }
                }
            });
            for (int n = 0; n < NEUTRONSTAR_LIMIT; n++) {
                NeutronStar* nstar = nstars[n];
                if (nstar->dead) continue;

                Vector3 dir = { sinf(nstar->tilt) * cosf(nstar->rotation), cosf(nstar->tilt), sinf(nstar->tilt) * sinf(nstar->rotation) };

                for (int side = -1; side <= 1; side += 2) {
                    Vector3 axis = Vector3Scale(dir, (float)side);
                    for (int s = 0; s < nstar->segments; s++) {
                        float t0 = (float)s / nstar->segments;
                        float t1 = (float)(s + 1) / nstar->segments;
                        float tm = 0.5f * (t0 + t1);

                        Vector3 a  = Vector3Add(nstar->pos, Vector3Scale(axis, nstar->beamLength * t0));
                        Vector3 b  = Vector3Add(nstar->pos, Vector3Scale(axis, nstar->beamLength * t1));
                        float r0 = nstar->radius * 0.3f + t0 * nstar->beamLength * 0.05f;
                        float r1 = nstar->radius * 0.3f + t1 * nstar->beamLength * 0.05f;

                        Color c = { 170, 205, 255, (unsigned char)(70.0f * powf(1.0f - tm, 1.5f)) };
                        DrawCylinderEx(a, b, r0, r1, 8, c);
                    }
                }
            }
            rlEnableBackfaceCulling();
            rlEnableDepthMask();
            rlSetBlendMode(BLEND_ALPHA);
            EndMode3D();
        EndTextureMode();

        // lensing shader & labels
        BeginDrawing();
            ClearBackground(BLACK);

            BeginShaderMode(lensingShader);
                SetShaderValueTexture(lensingShader, depthLoc, target.depth);

                DrawTextureRec(
                    target.texture,
                    { 0, 0, (float)target.texture.width, (float)-target.texture.height },
                    { 0, 0 },
                    WHITE
                );

            EndShaderMode();

            // Labels
            chunkManager.ForEachNearbyBody(cam.position, renderChunks * CHUNK_SIZE, [&](SpatialBody& body) {
                if (auto* starPtr = std::get_if<Star*>(&body)) {
                    Star* star = *starPtr;
                    if (star->dead) return;

                    DrawLabel(star->full_name, star->pos, cam, camForward, LABEL_MAX_DEPTH * star->radius * 8.5, star->black_hole);
                    /*if (IsPointInCameraView(star->pos, cam)) {
                        Vector2 screenPos = GetWorldToScreen(star->pos, cam);
                        DrawCircleV(screenPos, star->size / 50.0f, star->color);
                    }*/

                    if (star->system != nullptr) {
                        for (std::variant<GasPlanet*, RockyPlanet*> p : star->system->planets) {
                            std::visit([&](const auto* ptr) {
                                if (!ptr->dead) {
                                    DrawLabel(ptr->full_name, ptr->pos, cam, camForward, LABEL_MAX_DEPTH, false);
                                }
                            }, p);
                        }
                        for (Moon* m : star->system->moons) {
                            if (!m->dead) DrawLabel(m->full_name, m->pos, cam, camForward, LABEL_MAX_DEPTH, false);
                        }
                    }
                } else if (auto* nsPtr = std::get_if<NeutronStar*>(&body)) {
                    if (!(*nsPtr)->dead) {
                        DrawLabel((*nsPtr)->full_name, (*nsPtr)->pos, cam, camForward, LABEL_MAX_DEPTH * (*nsPtr)->radius * 7.5, false);
                    }
                } else if (auto* nebPtr = std::get_if<Nebula*>(&body)) {
                    if (!(*nebPtr)->dead) {
                        DrawLabel((*nebPtr)->full_name, (*nebPtr)->pos, cam, camForward, LABEL_MAX_DEPTH * (*nebPtr)->radius * 7.5, false);
                    }
                } else if (auto* gasPtr = std::get_if<GasPlanet*>(&body)) {
                    if (!(*gasPtr)->dead) {
                        DrawLabel((*gasPtr)->full_name, (*gasPtr)->pos, cam, camForward, LABEL_MAX_DEPTH, false);
                    }
                } else if (auto* rkyPtr = std::get_if<RockyPlanet*>(&body)) {
                    if (!(*rkyPtr)->dead) {
                        DrawLabel((*rkyPtr)->full_name, (*rkyPtr)->pos, cam, camForward, LABEL_MAX_DEPTH, false);
                    }
                } else if (auto* moonPtr = std::get_if<Moon*>(&body)) {
                    if (!(*moonPtr)->dead) {
                        DrawLabel((*moonPtr)->full_name, (*moonPtr)->pos, cam, camForward, LABEL_MAX_DEPTH * 7.5, false);
                    }
                } else if (auto* astPtr = std::get_if<Asteroid*>(&body)) {
                    if (!(*astPtr)->dead) {
                        DrawLabel((*astPtr)->full_name, (*astPtr)->pos, cam, camForward, LABEL_MAX_DEPTH * 7.5, false);
                    }
                }
            });

            ChunkCoord camChunk = ChunkManager::WorldToChunk(cam.position);

            for (Star* star : stars) {
                if (!star || star->dead || star->black_hole) continue;

                ChunkCoord starChunk = ChunkManager::WorldToChunk(star->pos);
                bool isLoaded = std::abs(starChunk.x - camChunk.x) <= renderChunks && std::abs(starChunk.y - camChunk.y) <= renderChunks && std::abs(starChunk.z - camChunk.z) <= renderChunks;

                if (!isLoaded) {
                    Vector3 toStar = Vector3Subtract(star->pos, cam.position);
                    if (Vector3DotProduct(toStar, camForward) <= 0.0f) continue;

                    Vector2 screenPos = GetWorldToScreen(star->pos, cam);
                    if (screenPos.x < -10.0f || screenPos.x > SCREEN_WIDTH + 10.0f || screenPos.y < -10.0f || screenPos.y > SCREEN_HEIGHT + 10.0f) {
                        continue;
                    }

                    float radius = (star->mass > 1800.0f) ? (star->radius / 2300.0f) : 0.95f;
                    DrawCircleV(screenPos, radius, star->color);
                }
            }

            inspector.Draw(inspectorBounds, *body, &previewRT);
            store.Draw(objectStoreBounds, presets);

            DrawFPS(10, 10);
        EndDrawing();
    }

    // ========================================================================
    //  Cleanup
    // ========================================================================
    for (int i = 0; i < STAR_LIMIT; i++) {
        if (star_systems[i] != nullptr) {
            for (auto& p : star_systems[i]->planets) {
                std::visit([](auto* ptr) { delete ptr; }, p);
            }
            for (Moon*     m : star_systems[i]->moons)     delete m;
            for (Asteroid* a : star_systems[i]->asteroids) delete a;
            star_systems[i]->planets.clear();
            star_systems[i]->moons.clear();
            star_systems[i]->asteroids.clear();
            delete star_systems[i];
        }
        delete stars[i];
    }
    for (NeutronStar* n : nstars) delete n;

    delete body;

    UnloadTexture(*starTexture);
    unitSphere.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = { 0 };
    UnloadModel(unitSphere);

    UnloadMusicStream(background);

    UnloadTexture(starlight);
    UnloadRenderTexture(target);
    UnloadRenderTexture(previewRT);
    UnloadShader(lensingShader);

    free(starTexture);

    CloseTweenService();
    CloseWindow();
    return 0;
}
