#pragma once

#include <raylib.h>
#include <cmath>

typedef struct {
    float a;      // Semi-major axis
    float e;      // Eccentricity (0.0 to < 1.0)
    float i;      // Inclination (radians)
    float Omega;  // Longitude of ascending node (radians)
    float omega;  // Argument of periapsis (radians)
    float M0;     // Initial mean anomaly (radians)
} OrbitElements;

Vector3 GetKeplerPosition(OrbitElements orb, float parentMass, float time);
float SolveEccentricAnomaly(float M, float e);
