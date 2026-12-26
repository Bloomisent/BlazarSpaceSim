#pragma once

#include <raylib.h>
#include <vector>

#include "../include/types.h"
#include "../include/config.h"
#include "../include/core/chunk.h"

float random_float(float min, float max);
Vector3 random_pos();
Color random_color();
void generate_random_name(char* out_name, int max_len);

bool IsPointInCameraView(Vector3 point, Camera3D camera);
Texture2D GenerateGasGiantTexture(unsigned int seed);
