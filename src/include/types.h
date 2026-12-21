#pragma once

#include <raylib.h>
#include <vector>
#include "spacemath.h"
#include "tween.h"

struct Star_System;   // forward declaration

struct Nebula {
    char    name[16];
    char    full_name[100];
    Vector3 pos;
    Vector3 velocity;
    Color   color;
    float   mass;
    float   size;
    int     mass_changed;
    int     age;
    bool    dead;
    OrbitElements orbit;
};

struct NeutronStar {
    char    name[16];
    char    full_name[100];
    Vector3 pos;
    Vector3 velocity;
    Color   color;
    float   mass;
    float   rotation;
    float   tilt;
    float   beamLength;
    int     segments;
    float   size;
    int     mass_changed;
    int     age;
    bool    dead;
};

struct BaseStar {
    char         name[16];
    char         full_name[100];
    Vector3      pos;
    Vector3      velocity;
    Color        color;
    float        size;
    float        original_mass;
    float        mass;
    int          phase;
    int          mass_changed;
    float        age;          // float so aging is framerate-independent
    Star_System* system;
    bool         inOrbit;
    bool         dead;
    bool         black_hole;
    OrbitElements orbit;
};

struct Planet {
    char          name[16];
    char          full_name[100];
    Vector3       pos;
    Vector3       velocity;
    Color         color;
    float         size;
    float         original_mass;
    float         mass;
    OrbitElements orbit;
    int           age;
    bool          dead;
};

struct Moon {
    char          name[16];
    char          full_name[100];
    Vector3       pos;
    Vector3       velocity;
    Color         color;
    Planet*       parent;
    float         size;
    float         original_mass;
    float         mass;
    int           age;
    OrbitElements orbit;
    bool          dead;
};

struct Asteroid {
    char          name[16];
    char          full_name[100];
    Vector3       pos;
    Vector3       velocity;
    Color         color;
    float         size;
    float         original_mass;
    float         mass;
    int           age;
    bool          dead;
    OrbitElements orbit;
};

struct Star_System {
    BaseStar*              central_star = nullptr;
    std::vector<Planet*>   planets;
    std::vector<Moon*>     moons;
    std::vector<Asteroid*> asteroids;
    int                    age = 0;
};

struct SupernovaEffect {
    Vector3 pos;
    Vector3 scale;
    Tween*  tween;
    bool    active;
};
