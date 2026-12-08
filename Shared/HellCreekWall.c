#include <Shared/HellCreekWall.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static inline float evaluate_hc_rock_profile(float t, uint32_t seed)
{
    if (t <= 0.0f || t >= 1.0f)
        return 0.0f;

    float env = sinf((float)M_PI * t);
    uint32_t variant = (seed ^ (seed >> 16)) & 3;
    float v;

    switch (variant)
    {
    case 0:
        // Stepped prehistoric cliff formation with angular rock shelves
        v = 24.0f + 14.0f * sinf(2.0f * (float)M_PI * t - 0.3f) +
            8.0f * sinf(4.0f * (float)M_PI * t + 0.6f) +
            5.0f * sinf(8.0f * (float)M_PI * t);
        break;
    case 1:
        // Broad basalt protrusion
        v = 22.0f + 16.0f * sinf((float)M_PI * t) +
            7.0f * sinf(3.0f * (float)M_PI * t) +
            4.0f * cosf(5.0f * (float)M_PI * t);
        break;
    case 2:
        // Rugged serrated slate crags
        v = 25.0f + 12.0f * sinf(3.0f * (float)M_PI * t) +
            9.0f * cosf(5.0f * (float)M_PI * t) +
            4.0f * sinf(7.0f * (float)M_PI * t);
        break;
    default:
        // Ancient eroded canyon bluff
        v = 21.0f + 11.0f * sinf(2.0f * (float)M_PI * t + 0.4f) +
            10.0f * cosf(4.0f * (float)M_PI * t - 0.5f) +
            3.0f * sinf(6.0f * (float)M_PI * t);
        break;
    }

    if (v < 0.0f) v = 0.0f;
    return env * v;
}

float rr_hc_wall_bump_v(int32_t edge_x, int32_t cell_y, float world_y, float grid_size)
{
    float u = world_y - (float)cell_y * grid_size;
    float t = u / grid_size;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    uint32_t seed = (uint32_t)(edge_x * 73856093 ^ cell_y * 19349663);
    return evaluate_hc_rock_profile(t, seed);
}

float rr_hc_wall_bump_h(int32_t cell_x, int32_t edge_y, float world_x, float grid_size)
{
    float u = world_x - (float)cell_x * grid_size;
    float t = u / grid_size;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    uint32_t seed = (uint32_t)(cell_x * 83492791 ^ edge_y * 29496729);
    return evaluate_hc_rock_profile(t, seed);
}
