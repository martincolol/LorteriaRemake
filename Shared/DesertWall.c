#include <Shared/DesertWall.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

static inline float evaluate_rock_profile(float t, uint32_t seed)
{
    if (t <= 0.0f || t >= 1.0f)
        return 0.0f;

    float env = sinf((float)M_PI * t);
    uint32_t variant = (seed ^ (seed >> 16)) & 3;
    float v;

    switch (variant)
    {
    case 0:
        // Florr-style sandstone crag: dual shelf formation
        v = 28.0f + 16.0f * sinf(2.0f * (float)M_PI * t - 0.4f) +
            10.0f * sinf(4.0f * (float)M_PI * t + 0.5f) +
            6.0f * sinf(8.0f * (float)M_PI * t);
        break;
    case 1:
        // Gentle rocky shelf
        v = 24.0f + 18.0f * sinf((float)M_PI * t) +
            8.0f * sinf(3.0f * (float)M_PI * t) +
            5.0f * cosf(6.0f * (float)M_PI * t);
        break;
    case 2:
        // Rugged serrated sandstone edge
        v = 26.0f + 14.0f * sinf(3.0f * (float)M_PI * t) +
            10.0f * cosf(5.0f * (float)M_PI * t) +
            5.0f * sinf(7.0f * (float)M_PI * t);
        break;
    default:
        // Protruding desert boulder
        v = 32.0f * env + 14.0f * sinf(2.0f * (float)M_PI * t) +
            8.0f * cosf(4.0f * (float)M_PI * t);
        break;
    }

    float res = env * v;
    if (res < 0.0f)
        res = 0.0f;
    return res;
}

float rr_desert_wall_bump_v(int32_t edge_x, int32_t cell_y, float world_y, float grid_size)
{
    float u = world_y - (float)cell_y * grid_size;
    float t = u / grid_size;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    uint32_t seed = (uint32_t)(edge_x * 73856093 ^ cell_y * 19349663);
    return evaluate_rock_profile(t, seed);
}

float rr_desert_wall_bump_h(int32_t cell_x, int32_t edge_y, float world_x, float grid_size)
{
    float u = world_x - (float)cell_x * grid_size;
    float t = u / grid_size;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    uint32_t seed = (uint32_t)(cell_x * 19349663 ^ edge_y * 73856093 + 0x5bd1e995);
    return evaluate_rock_profile(t, seed);
}

float rr_desert_wall_bump_corner(int32_t cell_x, int32_t cell_y, uint8_t tile_value, float angle, float grid_size)
{
    (void)grid_size;
    uint8_t left = (tile_value >> 1) & 1;
    uint8_t top = tile_value & 1;

    float start_angle = 0.0f;
    if (top == 0 && left == 1)
        start_angle = (float)M_PI * 0.5f;
    else if (top == 1 && left == 1)
        start_angle = (float)M_PI;
    else if (top == 1 && left == 0)
        start_angle = (float)M_PI * 1.5f;

    float d_angle = angle - start_angle;
    while (d_angle < 0.0f)
        d_angle += 2.0f * (float)M_PI;
    while (d_angle >= 2.0f * (float)M_PI)
        d_angle -= 2.0f * (float)M_PI;

    float t = d_angle / ((float)M_PI * 0.5f);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    uint32_t seed = (uint32_t)(cell_x * 83492791 ^ cell_y * 29749247 ^ ((uint32_t)tile_value * 104729));
    return evaluate_rock_profile(t, seed);
}

/* ════════════════════════════════════════════════════════════════════
 *  Trias oasis pools — deterministic so client render == server hitbox
 * ════════════════════════════════════════════════════════════════════ */
#include <Shared/StaticData.h>

static inline uint32_t trias_hash(uint32_t x)
{
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

const struct rr_trias_pool RR_TRIAS_POOLS[RR_TRIAS_POOL_COUNT] = {
    {63.5f, 75.5f, 1.50f, 781124U}, // size 3.0x3.0 (Max size 3x3)
    {54.5f, 62.5f, 1.50f, 354993U}, // size 3.0x3.0 (Max size 3x3)
    {40.5f, 42.5f, 1.45f, 579341U}, // size 2.9x2.9
    {19.5f, 10.5f, 1.40f, 452536U}, // size 2.8x2.8
    {11.5f, 43.5f, 1.35f, 782736U}, // size 2.7x2.7
    {12.5f, 49.5f, 1.30f, 716467U}, // size 2.6x2.6
    {22.5f, 53.5f, 1.25f, 896360U}, // size 2.5x2.5
    {20.5f, 40.5f, 1.20f, 938468U}, // size 2.4x2.4
    {51.5f, 26.5f, 1.15f, 485527U}, // size 2.3x2.3
    {53.5f, 51.5f, 1.10f, 581256U}, // size 2.2x2.2
    {73.5f, 60.5f, 1.00f, 626441U}, // size 2.0x2.0
    {64.5f, 63.5f, 0.95f, 602172U}, // size 1.9x1.9
    { 7.5f,  4.5f, 0.90f, 235604U}, // size 1.8x1.8
    {53.5f, 45.5f, 0.85f, 878536U}, // size 1.7x1.7
    {75.5f, 53.5f, 0.80f, 283880U}, // size 1.6x1.6
    {51.5f, 75.5f, 0.75f, 259273U}, // size 1.5x1.5 (Min size 1.5x1.5)
};

float rr_trias_pool_edge(uint32_t seed, float angle, float radius)
{
    float a = (float)(seed & 0xff) / 255.0f * 6.2831853f;
    float b = (float)((seed >> 4) & 0xff) / 255.0f * 6.2831853f;
    return radius * (1.0f + 0.08f * sinf(3.0f * angle + a) +
                     0.05f * sinf(5.0f * angle + b));
}

bool rr_trias_in_water(float x, float y, float grid_size)
{
    for (uint32_t i = 0; i < RR_TRIAS_POOL_COUNT; ++i)
    {
        const struct rr_trias_pool *p = &RR_TRIAS_POOLS[i];
        float px = p->center_x * grid_size;
        float py = p->center_y * grid_size;
        float r = p->radius * grid_size;
        float max_r = r * 1.25f;
        float dx = x - px;
        float dy = y - py;
        if (dx * dx + dy * dy > max_r * max_r)
            continue;
        float edge = rr_trias_pool_edge(p->seed, atan2f(dy, dx), r);
        if (dx * dx + dy * dy <= edge * edge)
            return true;
    }
    return false;
}

bool rr_trias_near_pool(float grid_x, float grid_y, float margin_cells)
{
    for (uint32_t i = 0; i < RR_TRIAS_POOL_COUNT; ++i)
    {
        const struct rr_trias_pool *p = &RR_TRIAS_POOLS[i];
        float dx = grid_x - p->center_x;
        float dy = grid_y - p->center_y;
        float threshold = p->radius + margin_cells;
        if (dx * dx + dy * dy <= threshold * threshold)
            return true;
    }
    return false;
}
