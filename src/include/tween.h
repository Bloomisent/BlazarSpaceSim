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
    Vector3* target;        // Pointer to the Vector3 being animated (e.g., &star->pos)
    Vector3 startValue;     // Starting value snapshot
    Vector3 endValue;       // Target value to reach
    float duration;         // Duration in seconds
    float elapsed;          // Time elapsed
    EasingStyle easing;     // Easing function type
    bool isPlaying;         // Active state flag
    bool isCompleted;       // Completion flag
} Tween;

// Initialize the TweenService system
void InitTweenService(void);

// Create a new tween on a Vector3 target (e.g., Position, Scale, Rotation)
Tween* CreateTween(Vector3* target, Vector3 endValue, float duration, EasingStyle easing);

// Start or resume playing a tween
void PlayTween(Tween* tween);

// Pause a tween
void PauseTween(Tween* tween);

// Destroy and free a tween object
void DestroyTween(Tween* tween);

// Update all active tweens (Call ONCE per frame in your main loop)
void UpdateTweenService(float dt);

// Clean up all memory allocated by TweenService on shutdown
void CloseTweenService(void);

#endif // TWEEN_H
