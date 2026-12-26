#include <raylib.h>
#include "../include/types.h"

Nebula* Nebula_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age) {
    Nebula* object = new Nebula();
    InitNames(object, name, " | Nebula");
    object->pos = pos;
    object->velocity = velocity;
    object->color = color;
    object->radius = radius;
    object->mass = mass;
    object->mass_changed  = 0;
    object->age = age;
    object->dead = false;
    return object;
}

NeutronStar* NeutronStar_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age) {
    NeutronStar* object = new NeutronStar();
    InitNames(object, name, " | Neutron Star");
    object->pos = pos;
    object->velocity = velocity;
    object->color = color;
    object->radius = radius;
    object->rotation = 180;
    object->tilt = 0.9f;
    object->beamLength = object->radius * 100.0f;
    object->segments = 4;
    object->mass = mass;
    object->mass_changed  = 0;
    object->age = age;
    object->dead = false;
    return object;
}

Star* Star_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, Star_System* star_system, int age, Texture* texture) {
    Star* object = new Star();
    InitNames(object, name, " | Star");
    object->pos  = pos;
    object->velocity = velocity;
    object->color = color;
    object->radius = radius;
    object->original_mass = mass;
    object->mass = mass;
    object->age = age;
    object->phase = 0;
    object->mass_changed = 0;
    object->system = star_system;
    object->inOrbit = true;
    object->dead = false;
    object->black_hole = false;
    object->orbit = {};
    object->texture = texture;
    return object;
}

GasPlanet* GasPlanet_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age) {
    GasPlanet* object = new GasPlanet();
    InitNames(object, name, " | Gas Planet");
    object->pos = pos;
    object->velocity = velocity;
    object->color = color;
    object->radius = radius;
    object->original_mass = mass;
    object->mass = mass;
    object->age = age;
    object->dead = false;
    object->orbit = {};
    return object;
}

RockyPlanet* RockyPlanet_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age) {
    RockyPlanet* object = new RockyPlanet();
    InitNames(object, name, " | Rocky Planet");
    object->pos = pos;
    object->velocity = velocity;
    object->color = color;
    object->radius = radius;
    object->original_mass = mass;
    object->mass = mass;
    object->age = age;
    object->dead = false;
    object->orbit = {};
    return object;
}

Moon* Moon_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, std::variant<GasPlanet*, RockyPlanet*> parent, int age) {
    Moon* object = new Moon();
    InitNames(object, name, " | Moon");
    object->pos = pos;
    object->velocity = velocity;
    object->color = color;
    object->radius = radius;
    object->original_mass = mass;
    object->mass = mass;
    object->parent = parent;
    object->age = age;
    object->dead = false;
    object->orbit = {};
    return object;
}

Asteroid* Asteroid_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float radius, float mass, int age) {
    Asteroid* object = new Asteroid();
    InitNames(object, name, " | Asteroid");
    object->pos = pos;
    object->velocity = velocity;
    object->color = color;
    object->radius = radius;
    object->original_mass = mass;
    object->mass = mass;
    object->age = age;
    object->dead = false;
    object->orbit = {};
    return object;
}
