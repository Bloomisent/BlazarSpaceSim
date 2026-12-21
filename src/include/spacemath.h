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

Vector3 GetKeplerPosition(OrbitElements orb, float parentMass, float time) {
    float G = 100.0f; // Match your simulation's G constant
    float mu = G * parentMass;

    // 1. Mean Motion & Mean Anomaly
    float n = sqrtf(mu / (orb.a * orb.a * orb.a));
    float M = fmodf(orb.M0 + n * time, 2.0f * PI);

    // 2. Solve Eccentric Anomaly (E)
    float E = M;
    for (int it = 0; it < 8; it++) {
        float f = E - orb.e * sinf(E) - M;
        float f_prime = 1.0f - orb.e * cosf(E);
        E -= f / f_prime;
    }

    // 3. True Anomaly (v) & Radius (r)
    float sinE = sinf(E);
    float cosE = cosf(E);
    float r = orb.a * (1.0f - orb.e * cosE);

    float sinV = (sqrtf(1.0f - orb.e * orb.e) * sinE) / (1.0f - orb.e * cosE);
    float cosV = (cosE - orb.e) / (1.0f - orb.e * cosE);
    float v = atan2f(sinV, cosV);

    // 4. Position in Orbital Plane
    float x_prime = r * cosf(v);
    float z_prime = r * sinf(v);

    // 5. Rotate to 3D Space
    float cosO = cosf(orb.Omega), sinO = sinf(orb.Omega);
    float cosw = cosf(orb.omega), sinw = sinf(orb.omega);
    float cosi = cosf(orb.i),     sini = sinf(orb.i);

    Vector3 pos;
    pos.x = x_prime * (cosw * cosO - sinw * cosi * sinO) - z_prime * (sinw * cosO + cosw * cosi * sinO);
    pos.y = x_prime * (sinw * sini)                      + z_prime * (cosw * sini);
    pos.z = x_prime * (cosw * sinO + sinw * cosi * cosO) - z_prime * (sinw * sinO - cosw * cosi * cosO);

    return pos;
}

float SolveEccentricAnomaly(float M, float e) {
    float E = M; // Initial guess
    for (int i = 0; i < 10; i++) {
        float f = E - e * sinf(E) - M;
        float f_prime = 1.0f - e * cosf(E);
        E = E - (f / f_prime);
    }
    return E;
};
