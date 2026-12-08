#include <Client/Assets/Mob/HalloweenBat.h>
#include <Client/Assets/Mob/PumpkinCandyBucket.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// 1. Bat wing with shoulder joint rotation pivot at (0, 0)
void rr_halloween_bat_wing_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state st;
    rr_renderer_context_state_init(renderer, &st);
    rr_renderer_translate(renderer, -26.0f, 0.0f);
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Thumb claw at wing joint peak
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 56.0f, -30.0f);
    rr_renderer_line_to(renderer, 64.0f, -42.0f);
    rr_renderer_line_to(renderer, 66.0f, -28.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, 0xff222222);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 2.5f);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_stroke(renderer);

    // Wing membrane extending outwards to x = 104, y = -8
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 22.0f, -10.0f);
    rr_renderer_quadratic_curve_to(renderer, 42.0f, -34.0f, 60.0f, -32.0f);
    rr_renderer_quadratic_curve_to(renderer, 82.0f, -26.0f, 104.0f, -8.0f);
    rr_renderer_quadratic_curve_to(renderer, 84.0f, -2.0f, 74.0f, 18.0f);
    rr_renderer_quadratic_curve_to(renderer, 58.0f, 6.0f, 46.0f, 22.0f);
    rr_renderer_quadratic_curve_to(renderer, 34.0f, 10.0f, 22.0f, 18.0f);
    rr_renderer_close_path(renderer);

    rr_renderer_set_fill(renderer, 0xff292929);
    rr_renderer_fill(renderer);
    rr_renderer_set_line_width(renderer, 6.5f);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_stroke(renderer);

    // Two inner finger bones
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 60.0f, -32.0f);
    rr_renderer_quadratic_curve_to(renderer, 70.0f, -8.0f, 74.0f, 18.0f);
    rr_renderer_move_to(renderer, 60.0f, -32.0f);
    rr_renderer_quadratic_curve_to(renderer, 52.0f, -6.0f, 46.0f, 22.0f);
    rr_renderer_set_line_width(renderer, 4.8f);
    rr_renderer_set_stroke(renderer, 0xff222222);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &st);
}

// 2. Bat Body: Pumpkin Candy Bucket (scale 0.48, variant 1)
void rr_halloween_bat_body_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state bucket_s;
    rr_renderer_context_state_init(renderer, &bucket_s);
    rr_renderer_scale(renderer, 0.48f);
    rr_pumpkin_candy_bucket_draw(renderer, 0.0f, 1);
    rr_renderer_context_state_free(renderer, &bucket_s);
}

static void draw_bat_internal(struct rr_renderer *renderer, float raw_time)
{
    float flap = sinf(raw_time * 6.0f) * 0.22f;
    float bob = sinf(raw_time * 6.0f) * 1.5f;

    struct rr_renderer_context_state bob_s;
    rr_renderer_context_state_init(renderer, &bob_s);
    rr_renderer_translate(renderer, 0.0f, bob);

    // 1. Two wide leathery bat wings attached to pumpkin candy bucket body
    for (int side = -1; side <= 1; side += 2)
    {
        float s = (float)side;
        struct rr_renderer_context_state wing_s;
        rr_renderer_context_state_init(renderer, &wing_s);
        rr_renderer_translate(renderer, s * 26.0f, 0.0f);
        rr_renderer_scale2(renderer, s, 1.0f);
        rr_renderer_rotate(renderer, flap);
        rr_halloween_bat_wing_draw(renderer);
        rr_renderer_context_state_free(renderer, &wing_s);
    }

    // 2. Bat Body
    rr_halloween_bat_body_draw(renderer);

    rr_renderer_context_state_free(renderer, &bob_s);
}

// In-game live draw: rotated -M_PI/2 so the pumpkin face points forward (+x)
void rr_halloween_bat_draw(struct rr_renderer *renderer, float raw_time)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_rotate(renderer, -(float)M_PI / 2.0f);
    draw_bat_internal(renderer, raw_time);
    rr_renderer_context_state_free(renderer, &state);
}

// Static card / spritesheet draw: rotated -M_PI/4 to match original HTML card preview
void rr_halloween_bat_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.4f);
    rr_renderer_rotate(renderer, -(float)M_PI / 4.0f);
    draw_bat_internal(renderer, 0.8f);
    rr_renderer_context_state_free(renderer, &state);
}
