#include <raylib.h>
#include "../include/types.h"

Nebula* Nebula_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float size, float mass, int age) {
    Nebula* object = new Nebula();
    InitNames(object, name, " | Nebula");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->mass          = mass;
    object->mass_changed  = 0;
    object->age           = age;
    object->dead          = false;
    return object;
}

NeutronStar* NeutronStar_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float size, float mass, int age) {
    NeutronStar* object = new NeutronStar();
    InitNames(object, name, " | Neutron Star");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->rotation      = 180;
    object->tilt          = 0.9f;
    object->beamLength    = object->size * 100.0f;
    object->segments      = 4;
    object->mass          = mass;
    object->mass_changed  = 0;
    object->age           = age;
    object->dead          = false;
    return object;
}

BaseStar* BaseStar_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float size, float mass, Star_System* star_system, int age) {
    BaseStar* object = new BaseStar();
    InitNames(object, name, " | Star");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->original_mass = mass;
    object->mass          = mass;
    object->age           = age;
    object->phase         = 0;
    object->mass_changed  = 0;
    object->system        = star_system;
    object->inOrbit       = true;
    object->dead          = false;
    object->black_hole    = false;
    object->orbit         = {};
    return object;
}

Planet* Planet_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float size, float mass, int age) {
    Planet* object = new Planet();
    InitNames(object, name, " | Planet");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->original_mass = mass;
    object->mass          = mass;
    object->age           = age;
    object->dead          = false;
    object->orbit         = {};
    return object;
}

Moon* Moon_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float size, float mass, Planet* parent, int age) {
    Moon* object = new Moon();
    InitNames(object, name, " | Moon");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->original_mass = mass;
    object->mass          = mass;
    object->parent        = parent;
    object->age           = age;
    object->dead          = false;
    object->orbit         = {};
    return object;
}

Asteroid* Asteroid_Create(const char* name, Vector3 pos, Color color, Vector3 velocity, float size, float mass, int age) {
    Asteroid* object = new Asteroid();
    InitNames(object, name, " | Asteroid");
    object->pos           = pos;
    object->velocity      = velocity;
    object->color         = color;
    object->size          = size;
    object->original_mass = mass;
    object->mass          = mass;
    object->age           = age;
    object->dead          = false;
    object->orbit         = {};
    return object;
}
