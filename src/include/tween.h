#ifndef TWEEN_H
#define TWEEN_H

#include <raylib.h>
#include <raymath.h>
#include <stdbool.h>

typedef enum {
    EASE_LINEAR,
    EASE_SINE_IN_OUT,
    EASE_QUAD_IN_OUT,
    EASE_CUBIC_IN_OUT,
    EASE_BOUNCE_OUT
} EasingStyle;

typedef struct {
    Vector3* target;
    Vector3 startValue;
    Vector3 endValue;
    float duration;
    float elapsed;
    EasingStyle easing;
    bool isPlaying;
    bool isCompleted;
} Tween;

void InitTweenService(void);
Tween* CreateTween(Vector3* target, Vector3 endValue, float duration, EasingStyle easing);
void PlayTween(Tween* tween);
void PauseTween(Tween* tween);
void DestroyTween(Tween* tween);
void UpdateTweenService(float dt);
void CloseTweenService(void);

#endif // TWEEN_H
