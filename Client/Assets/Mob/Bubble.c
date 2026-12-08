#include <Client/Assets/Mob/Bubble.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

void rr_bubble_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // Exact render of petal bubble scaled to 3x fern size (radius 72.0f)
    rr_renderer_scale(renderer, 72.0f / 928.0f);
    rr_renderer_translate(renderer, -1028, -1028);

    // Main translucent bubble body
    rr_renderer_set_fill(renderer, 0x80bce3ea);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 1028, 1028, 828);
    rr_renderer_fill(renderer);

    // Outer membrane border
    rr_renderer_set_stroke(renderer, 0x99bfe4e2);
    rr_renderer_set_line_width(renderer, 200);
    rr_renderer_begin_path(renderer);
    rr_renderer_arc(renderer, 1028, 1028, 928);
    rr_renderer_stroke(renderer);

    // Light reflection / gloss highlight
    rr_renderer_translate(renderer, 603.593f, 728.503f);
    rr_renderer_rotate(renderer, 0.726f);
    rr_renderer_set_fill(renderer, 0xcce7edf0);
    rr_renderer_begin_path(renderer);
    rr_renderer_ellipse(renderer, 0, 0, 187, 314);
    rr_renderer_fill(renderer);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_bubble_static_draw(struct rr_renderer *renderer)
{
    rr_bubble_draw(renderer);
}
