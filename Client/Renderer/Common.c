// Copyright (C) 2024 Paul Johnson
// Copyright (C) 2024-2025 Maxim Nesterov

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as
// published by the Free Software Foundation, either version 3 of the
// License, or (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Affero General Public License for more details.

// You should have received a copy of the GNU Affero General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <stdarg.h>
#include <string.h>

#include <Shared/Utilities.h>

static void
rr_renderer_spritesheet_draw(struct rr_renderer_spritesheet *spritesheet)
{
    struct rr_renderer *renderer = &spritesheet->renderer;
    struct rr_renderer_context_state state;
    for (uint32_t i = 0; i < spritesheet->size; ++i)
    {
        struct rr_sprite_bounds *bounds = &spritesheet->sprites[i];
        rr_renderer_set_transform(renderer, 1, 0, bounds->x, 0, 1, bounds->y);
        rr_renderer_context_state_init(renderer, &state);
        bounds->render(renderer);
        rr_renderer_context_state_free(renderer, &state);
    }
}

static void rr_renderer_spritesheet_redraw(void *captures)
{
    struct rr_renderer_spritesheet *spritesheet = captures;
    rr_renderer_spritesheet_draw(spritesheet);
}

// Chooses the texture layout for a spritesheet.
//
// The historical layout put every sprite in one row, which allocates
// sum(width) x max(height). When one part is much taller than the rest (for
// example the elasmosaurus flippers next to its long body) that wastes a lot
// of texture memory. This tries a small set of shelf widths and keeps the
// layout with the smallest area. The result is never wider and never larger
// than the single-row layout, so it can only save memory.
//
// Sprite order inside the texture does not matter because
// rr_renderer_spritesheet_draw positions every sprite from its own bounds.
static void rr_spritesheet_layout(struct rr_sprite_bounds *sprites,
                                  uint32_t size, float *out_width,
                                  float *out_height)
{
    uint8_t order[32];
    float total_width = 0.0f;
    float max_height = 0.0f;
    float area = 0.0f;
    for (uint32_t i = 0; i < size; ++i)
    {
        order[i] = (uint8_t)i;
        total_width += sprites[i].w;
        if (max_height < sprites[i].h)
            max_height = sprites[i].h;
        area += sprites[i].w * sprites[i].h;
    }
    float best_width = total_width;
    float best_height = max_height;
    float best_area = total_width * max_height;
    // Tallest first, so every shelf is as short as its tallest sprite.
    for (uint32_t i = 1; i < size; ++i)
    {
        uint8_t current = order[i];
        uint32_t j = i;
        while (j > 0 && sprites[order[j - 1]].h < sprites[current].h)
        {
            order[j] = order[j - 1];
            --j;
        }
        order[j] = current;
    }
    static float const factors[] = {0.6f, 0.7f, 0.8f, 0.9f, 1.0f, 1.1f,
                                    1.2f, 1.35f, 1.5f, 1.75f, 2.0f, 2.5f};
    float const root = sqrtf(area);
    for (uint32_t f = 0; f < sizeof(factors) / sizeof(factors[0]); ++f)
    {
        float target = root * factors[f];
        if (target > total_width)
            target = total_width;
        float x = 0.0f;
        float y = 0.0f;
        float row_width = 0.0f;
        float row_height = 0.0f;
        for (uint32_t i = 0; i < size; ++i)
        {
            struct rr_sprite_bounds *sprite = &sprites[order[i]];
            if (x > 0.0f && x + sprite->w > target)
            {
                y += row_height;
                x = 0.0f;
                row_height = 0.0f;
            }
            x += sprite->w;
            if (row_width < x)
                row_width = x;
            if (row_height < sprite->h)
                row_height = sprite->h;
        }
        float width = row_width;
        float height = y + row_height;
        if (width * height < best_area)
        {
            best_area = width * height;
            best_width = width;
            best_height = height;
        }
    }
    // Replaying the shelves with best_width reproduces exactly the winning
    // layout: every row of that layout is at most best_width wide, and every
    // sprite that was pushed to a new row still does not fit.
    float x = 0.0f;
    float y = 0.0f;
    float row_height = 0.0f;
    for (uint32_t i = 0; i < size; ++i)
    {
        struct rr_sprite_bounds *sprite = &sprites[order[i]];
        if (x > 0.0f && x + sprite->w > best_width)
        {
            y += row_height;
            x = 0.0f;
            row_height = 0.0f;
        }
        sprite->x = x + sprite->w / 2;
        sprite->y = y + sprite->h / 2;
        x += sprite->w;
        if (row_height < sprite->h)
            row_height = sprite->h;
    }
    *out_width = best_width;
    *out_height = best_height;
}

void rr_renderer_spritesheet_init(struct rr_renderer_spritesheet *spritesheet,
                                  void (*setup)(struct rr_renderer *), ...)
{
    struct rr_renderer *renderer = &spritesheet->renderer;
    rr_renderer_init(renderer);
    if (setup != NULL)
        setup(renderer);
    va_list args;
    va_start(args, setup);
    spritesheet->size = 0;
    while (spritesheet->size < 32)
    {
        float width = va_arg(args, int);
        if (width == 0)
            break;
        float height = va_arg(args, int);
        struct rr_sprite_bounds *bounds =
            &spritesheet->sprites[spritesheet->size++];
        bounds->w = width;
        bounds->h = height;
        bounds->render = va_arg(args, void *);
    }
    va_end(args);
    float sheet_width;
    float sheet_height;
    rr_spritesheet_layout(spritesheet->sprites, spritesheet->size, &sheet_width,
                          &sheet_height);
    rr_renderer_set_dimensions(renderer, sheet_width, sheet_height);
    renderer->on_context_restore = rr_renderer_spritesheet_redraw;
    renderer->on_context_restore_captures = spritesheet;
    rr_renderer_spritesheet_draw(spritesheet);
}

void render_sprite_from_cache(struct rr_renderer *renderer,
                              struct rr_renderer_spritesheet *spritesheet,
                              uint32_t pos)
{
    struct rr_sprite_bounds *bounds = &spritesheet->sprites[pos];
    rr_renderer_draw_clipped_image(renderer, &spritesheet->renderer, bounds->x,
                                   bounds->y, bounds->w, bounds->h, 0, 0);
}

uint32_t rr_renderer_font_generation = 0;

void rr_renderer_context_state_init(struct rr_renderer *this,
                                    struct rr_renderer_context_state *state)
{
    memcpy(state, &this->state, sizeof *state);
    ++this->save_depth;
    rr_renderer_save(this);
}

void rr_renderer_context_state_free(struct rr_renderer *this,
                                    struct rr_renderer_context_state *state)
{
    memcpy(&this->state, state, sizeof *state);
    --this->save_depth;
    rr_renderer_restore(this);
}

int32_t rr_renderer_get_save_depth(struct rr_renderer *this)
{
    return this->save_depth;
}

void rr_renderer_reset_save_depth(struct rr_renderer *this)
{
    this->save_depth = 0;
}

void rr_renderer_set_transform(struct rr_renderer *this, float a, float b,
                               float c, float d, float e, float f)
{
    this->state.transform_matrix[0] = a;
    this->state.transform_matrix[1] = b;
    this->state.transform_matrix[2] = c;
    this->state.transform_matrix[3] = d;
    this->state.transform_matrix[4] = e;
    this->state.transform_matrix[5] = f;
    rr_renderer_update_transform(this);
}

void rr_renderer_translate(struct rr_renderer *this, float x, float y)
{
    this->state.transform_matrix[2] += x * this->state.transform_matrix[0] +
                                       y * this->state.transform_matrix[3];
    this->state.transform_matrix[5] += x * this->state.transform_matrix[1] +
                                       y * this->state.transform_matrix[4];
    rr_renderer_update_transform(this);
}

void rr_renderer_rotate(struct rr_renderer *this, float a)
{
    float cos_a = cosf(a);
    float sin_a = sinf(a);
    float original0 = this->state.transform_matrix[0];
    float original1 = this->state.transform_matrix[1];
    float original3 = this->state.transform_matrix[3];
    float original4 = this->state.transform_matrix[4];
    this->state.transform_matrix[0] = original0 * cos_a + original1 * -sin_a;
    this->state.transform_matrix[1] = original0 * sin_a + original1 * cos_a;
    this->state.transform_matrix[3] = original3 * cos_a + original4 * -sin_a;
    this->state.transform_matrix[4] = original3 * sin_a + original4 * cos_a;
    rr_renderer_update_transform(this);
}

void rr_renderer_scale2(struct rr_renderer *this, float x, float y)
{
    this->state.transform_matrix[0] *= x;
    this->state.transform_matrix[1] *= x;
    this->state.transform_matrix[3] *= y;
    this->state.transform_matrix[4] *= y;
    rr_renderer_update_transform(this);
}
void rr_renderer_scale(struct rr_renderer *this, float s)
{
    rr_renderer_scale2(this, s, s);
}

void rr_renderer_arc(struct rr_renderer *this, float x, float y, float r)
{
    rr_renderer_partial_arc(this, x, y, r, 0, 2 * M_PI, 0);
}

void rr_renderer_reverse_arc(struct rr_renderer *this, float x, float y,
                             float r)
{
    rr_renderer_partial_arc(this, x, y, r, 2 * M_PI, 0, 1);
}

void rr_renderer_round_rect(struct rr_renderer *this, float x, float y, float w,
                            float h, float r)
{
    rr_renderer_begin_path(this);
    rr_renderer_move_to(this, x + r, y);
    rr_renderer_line_to(this, x + w - r, y);
    rr_renderer_quadratic_curve_to(this, x + w, y, x + w, y + r);
    rr_renderer_line_to(this, x + w, y + h - r);
    rr_renderer_quadratic_curve_to(this, x + w, y + h, x + w - r, y + h);
    rr_renderer_line_to(this, x + r, y + h);
    rr_renderer_quadratic_curve_to(this, x, y + h, x, y + h - r);
    rr_renderer_line_to(this, x, y + r);
    rr_renderer_quadratic_curve_to(this, x, y, x + r, y);
}

void rr_renderer_add_color_filter(struct rr_renderer *this, uint32_t color,
                                  float amount)
{
    if (this->state.filter.amount == 0 || (this->state.filter.color << 8) == 0)
    {
        this->state.filter.color = color;
        this->state.filter.amount =
            1 - (1 - this->state.filter.amount) * (1 - amount);
        return;
    }
    float alpha = this->state.filter.amount;
    uint32_t c1 = this->state.filter.color;
    float new_amount = 1 - (1 - alpha) * (1 - amount);
    uint8_t old_red = (c1 >> 16) & 255;
    uint8_t c_red = (color >> 16) & 255;
    uint8_t new_red = rr_fclamp(
        (old_red * alpha * (1 - amount) + c_red * amount) / (new_amount), 0,
        255);
    uint8_t old_green = (c1 >> 8) & 255;
    uint8_t c_green = (color >> 8) & 255;
    uint8_t new_green = rr_fclamp(
        (old_green * alpha * (1 - amount) + c_green * amount) / (new_amount), 0,
        255);
    uint8_t old_blue = (c1)&255;
    uint8_t c_blue = (color)&255;
    uint8_t new_blue = rr_fclamp(
        (old_blue * alpha * (1 - amount) + c_blue * amount) / (new_amount), 0,
        255);
    this->state.filter.color =
        (255 << 24) | (new_red << 16) | (new_green << 8) | new_blue;
    this->state.filter.amount = new_amount;
}

void rr_renderer_reset_color_filter(struct rr_renderer *this)
{
    this->state.filter.color = 0x00000000;
    this->state.filter.amount = 0;
}