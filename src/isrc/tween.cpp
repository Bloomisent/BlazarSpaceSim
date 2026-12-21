#include <cstdlib>
#include <cmath>

#include "../include/tween.h"

#define MAX_TWEENS 256

static Tween* activeTweens[MAX_TWEENS] = { 0 };

void InitTweenService(void) {
    for (int i = 0; i < MAX_TWEENS; i++) {
        activeTweens[i] = NULL;
    }
}

static float ApplyEasing(float t, EasingStyle style) {
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    switch (style) {
        case EASE_LINEAR:
            return t;
        case EASE_SINE_IN_OUT:
            return -0.5f * (cosf(PI * t) - 1.0f);
        case EASE_QUAD_IN_OUT:
            return t < 0.5f ? 2.0f * t * t : 1.0f - powf(-2.0f * t + 2.0f, 2.0f) / 2.0f;
        case EASE_CUBIC_IN_OUT:
            return t < 0.5f ? 4.0f * t * t * t : 1.0f - powf(-2.0f * t + 2.0f, 3.0f) / 2.0f;
        case EASE_BOUNCE_OUT: {
            float n1 = 7.5625f;
            float d1 = 2.75f;
            if (t < 1.0f / d1) return n1 * t * t;
            else if (t < 2.0f / d1) { t -= 1.5f / d1; return n1 * t * t + 0.75f; }
            else if (t < 2.5f / d1) { t -= 2.25f / d1; return n1 * t * t + 0.9375f; }
            else { t -= 2.625f / d1; return n1 * t * t + 0.984375f; }
        }
        default:
            return t;
    }
}

Tween* CreateTween(Vector3* target, Vector3 endValue, float duration, EasingStyle easing) {
    Tween* tween = (Tween*)malloc(sizeof(Tween));
    if (!tween) return NULL;

    tween->target = target;
    tween->startValue = *target;
    tween->endValue = endValue;
    tween->duration = duration;
    tween->elapsed = 0.0f;
    tween->easing = easing;
    tween->isPlaying = false;
    tween->isCompleted = false;

    // Register into the global manager array
    for (int i = 0; i < MAX_TWEENS; i++) {
        if (activeTweens[i] == NULL) {
            activeTweens[i] = tween;
            break;
        }
    }

    return tween;
}

void PlayTween(Tween* tween) {
    if (tween != NULL) {
        if (tween->isCompleted) {
            tween->elapsed = 0.0f;
            tween->isCompleted = false;
        }
        tween->startValue = *(tween->target); // Snapshot current value as start
        tween->isPlaying = true;
    }
}

void PauseTween(Tween* tween) {
    if (tween != NULL) tween->isPlaying = false;
}

void DestroyTween(Tween* tween) {
    if (tween == NULL) return;

    for (int i = 0; i < MAX_TWEENS; i++) {
        if (activeTweens[i] == tween) {
            activeTweens[i] = NULL;
            break;
        }
    }
    free(tween);
}

void UpdateTweenService(float dt) {
    for (int i = 0; i < MAX_TWEENS; i++) {
        Tween* t = activeTweens[i];
        if (t != NULL && t->isPlaying && !t->isCompleted) {
            t->elapsed += dt;
            float progress = t->elapsed / t->duration;

            if (progress >= 1.0f) {
                progress = 1.0f;
                t->isPlaying = false;
                t->isCompleted = true;
            }

            float easedProgress = ApplyEasing(progress, t->easing);
            *(t->target) = Vector3Lerp(t->startValue, t->endValue, easedProgress);
        }
    }
}

void CloseTweenService(void) {
    for (int i = 0; i < MAX_TWEENS; i++) {
        if (activeTweens[i] != NULL) {
            free(activeTweens[i]);
            activeTweens[i] = NULL;
        }
    }
}
