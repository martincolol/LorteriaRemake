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

#include <emscripten.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <Shared/Utilities.h>

uint8_t g_poor_eqm = 0;

struct renderer_args
{
    uint8_t type;
    uint16_t context_id;
    uint16_t context_id_2;
    float args[6];
    char const *text_arg;
};

static struct renderer_args instruction_tape[INSTRUCTION_QUEUE_MAX_SIZE] = {0};
static uint32_t instruction_size = 0;
static uint32_t rollovers = 0;
static uint32_t last_frame_op_count = 0;

#define TEXT_POOL_SIZE (512 * 1024)
static char text_pool[TEXT_POOL_SIZE] = {0};
static uint32_t text_pool_head = 0;
static char text_pool_empty[1] = {0};

static char *text_pool_alloc(char const *c)
{
    uint32_t len = (uint32_t)strlen(c) + 1;
    if (len > TEXT_POOL_SIZE - text_pool_head)
        return text_pool_empty;
    char *text = &text_pool[text_pool_head];
    memcpy(text, c, len);
    text_pool_head += len;
    return text;
}

#define TEXT_CACHE_CAPACITY 256
struct text_cache_entry
{
    char text[64];
    float width;
    uint8_t occupied;
};
static struct text_cache_entry text_cache[TEXT_CACHE_CAPACITY];

static uint32_t text_cache_hash(char const *c)
{
    uint32_t h = 5381;
    int ch;
    while ((ch = (unsigned char)*c++))
        h = ((h << 5) + h) + (uint32_t)ch;
    return h & (TEXT_CACHE_CAPACITY - 1);
}

static float text_cache_lookup(char const *c, uint32_t hash)
{
    uint32_t i = hash;
    for (uint32_t probe = 0; probe < TEXT_CACHE_CAPACITY; ++probe)
    {
        struct text_cache_entry *e = &text_cache[(i + probe) & (TEXT_CACHE_CAPACITY - 1)];
        if (!e->occupied)
            return -1.f;
        if (!strcmp(e->text, c))
            return e->width;
    }
    return -1.f;
}

static void text_cache_store(char const *c, uint32_t hash, float width)
{
    uint32_t i = hash;
    for (uint32_t probe = 0; probe < TEXT_CACHE_CAPACITY; ++probe)
    {
        struct text_cache_entry *e = &text_cache[(i + probe) & (TEXT_CACHE_CAPACITY - 1)];
        if (!e->occupied)
        {
            strncpy(e->text, c, 63);
            e->text[63] = 0;
            e->width = width;
            e->occupied = 1;
            return;
        }
        if (!strcmp(e->text, c))
        {
            e->width = width;
            e->occupied = 1;
            return;
        }
    }
}

static void update_if_transformed(struct rr_renderer *this)
{
    if (this->matrix_moddified)
    {
        this->matrix_moddified = 0;
        instruction_tape[instruction_size].type = 9;
        instruction_tape[instruction_size].context_id = this->context_id;
        instruction_tape[instruction_size].args[0] =
            this->state.transform_matrix[0];
        instruction_tape[instruction_size].args[1] =
            this->state.transform_matrix[1];
        instruction_tape[instruction_size].args[2] =
            this->state.transform_matrix[2];
        instruction_tape[instruction_size].args[3] =
            this->state.transform_matrix[3];
        instruction_tape[instruction_size].args[4] =
            this->state.transform_matrix[4];
        instruction_tape[instruction_size].args[5] =
            this->state.transform_matrix[5];
        if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
            rr_renderer_execute_instructions();
    }
}

void rr_renderer_init(struct rr_renderer *this)
{
    memset(this, 0, sizeof(*this));
    this->state.transform_matrix[0] = 1;
    this->state.transform_matrix[4] = 1;
    this->context_id = EM_ASM_INT({ return Module.addCtx($0); }, this);
}

void rr_renderer_set_dimensions(struct rr_renderer *this, float w, float h)
{
    this->width = w;
    this->height = h;
    EM_ASM(
        {
            Module.ctxs[$0].canvas.width = $1;
            Module.ctxs[$0].canvas.height = $2;
        },
        this->context_id, w, h);
}

void rr_renderer_set_fill(struct rr_renderer *this, uint32_t c)
{
    float a = this->state.filter.amount;
    uint32_t fc = this->state.filter.color;
    uint8_t red = rr_fclamp(
        (((c >> 16) & 255) * (1 - a) + ((fc >> 16) & 255) * a), 0, 255);
    uint8_t green =
        rr_fclamp((((c >> 8) & 255) * (1 - a) + ((fc >> 8) & 255) * a), 0, 255);
    uint8_t blue =
        rr_fclamp((((c >> 0) & 255) * (1 - a) + ((fc >> 0) & 255) * a), 0, 255);
    instruction_tape[instruction_size].type = 0;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = red;
    instruction_tape[instruction_size].args[1] = green;
    instruction_tape[instruction_size].args[2] = blue;
    instruction_tape[instruction_size].args[3] =
        (float)(c >> 24) * 1.0f / 255.0f;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_stroke(struct rr_renderer *this, uint32_t c)
{
    float a = this->state.filter.amount;
    uint32_t fc = this->state.filter.color;
    uint8_t red = rr_fclamp(
        (((c >> 16) & 255) * (1 - a) + ((fc >> 16) & 255) * a), 0, 255);
    uint8_t green =
        rr_fclamp((((c >> 8) & 255) * (1 - a) + ((fc >> 8) & 255) * a), 0, 255);
    uint8_t blue =
        rr_fclamp((((c >> 0) & 255) * (1 - a) + ((fc >> 0) & 255) * a), 0, 255);
    instruction_tape[instruction_size].type = 1;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = red;
    instruction_tape[instruction_size].args[1] = green;
    instruction_tape[instruction_size].args[2] = blue;
    instruction_tape[instruction_size].args[3] =
        (float)(c >> 24) * 1.0f / 255.0f;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_line_width(struct rr_renderer *this, float w)
{
    instruction_tape[instruction_size].type = 2;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = w;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_text_size(struct rr_renderer *this, float s)
{
    instruction_tape[instruction_size].type = 3;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = s;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_global_alpha(struct rr_renderer *this, float a)
{
    instruction_tape[instruction_size].type = 4;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = a;
    this->state.global_alpha = a;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_line_cap(struct rr_renderer *this, uint8_t l)
{
    instruction_tape[instruction_size].type = 5;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = l;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_line_join(struct rr_renderer *this, uint8_t l)
{
    instruction_tape[instruction_size].type = 6;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = l;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_text_align(struct rr_renderer *this, uint8_t l)
{
    instruction_tape[instruction_size].type = 7;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = l;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_text_baseline(struct rr_renderer *this, uint8_t l)
{
    instruction_tape[instruction_size].type = 8;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = l;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_update_transform(struct rr_renderer *this)
{
    this->matrix_moddified = 1;
}

void rr_renderer_save(struct rr_renderer *this)
{
    instruction_tape[instruction_size].type = 10;
    instruction_tape[instruction_size].context_id = this->context_id;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_restore(struct rr_renderer *this)
{
    this->matrix_moddified = 1;
    instruction_tape[instruction_size].type = 11;
    instruction_tape[instruction_size].context_id = this->context_id;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_begin_path(struct rr_renderer *this)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 12;
    instruction_tape[instruction_size].context_id = this->context_id;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_close_path(struct rr_renderer *this)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 29;
    instruction_tape[instruction_size].context_id = this->context_id;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_move_to(struct rr_renderer *this, float x, float y)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 13;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_line_to(struct rr_renderer *this, float x, float y)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 14;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_quadratic_curve_to(struct rr_renderer *this, float x1,
                                    float y1, float x, float y)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 15;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x1;
    instruction_tape[instruction_size].args[1] = y1;
    instruction_tape[instruction_size].args[2] = x;
    instruction_tape[instruction_size].args[3] = y;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_bezier_curve_to(struct rr_renderer *this, float x1, float y1,
                                 float x2, float y2, float x, float y)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 16;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x1;
    instruction_tape[instruction_size].args[1] = y1;
    instruction_tape[instruction_size].args[2] = x2;
    instruction_tape[instruction_size].args[3] = y2;
    instruction_tape[instruction_size].args[4] = x;
    instruction_tape[instruction_size].args[5] = y;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}
void rr_renderer_partial_arc(struct rr_renderer *this, float x, float y,
                             float r, float sa, float ea, uint8_t ccw)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 17;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    instruction_tape[instruction_size].args[2] = r;
    instruction_tape[instruction_size].args[3] = sa;
    instruction_tape[instruction_size].args[4] = ea;
    instruction_tape[instruction_size].args[5] = ccw;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_ellipse(struct rr_renderer *this, float x, float y, float rx,
                         float ry)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 18;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    instruction_tape[instruction_size].args[2] = rx;
    instruction_tape[instruction_size].args[3] = ry;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_rect(struct rr_renderer *this, float x, float y, float w,
                      float h)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 19;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    instruction_tape[instruction_size].args[2] = w;
    instruction_tape[instruction_size].args[3] = h;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_draw_clipped_image(struct rr_renderer *this,
                                    struct rr_renderer *image, float sx,
                                    float sy, float sw, float sh, float dx,
                                    float dy)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 20;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].context_id_2 = image->context_id;
    instruction_tape[instruction_size].args[0] = sx - sw / 2;
    instruction_tape[instruction_size].args[1] = sy - sh / 2;
    instruction_tape[instruction_size].args[2] = sw;
    instruction_tape[instruction_size].args[3] = sh;
    instruction_tape[instruction_size].args[4] = dx - sw / 2;
    instruction_tape[instruction_size].args[5] = dy - sh / 2;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_draw_translated_image(struct rr_renderer *this,
                                       struct rr_renderer *image, float x,
                                       float y)
{
    rr_renderer_draw_clipped_image(this, image, image->width / 2,
                                   image->height / 2, image->width,
                                   image->height, x, y);
}

void rr_renderer_draw_image(struct rr_renderer *this, struct rr_renderer *image)
{
    rr_renderer_draw_translated_image(this, image, 0, 0);
}

// note: should only be called at the game instantiation.
void rr_renderer_draw_svg(struct rr_renderer *this, char *svg, float x, float y)
{
    update_if_transformed(this);
    EM_ASM(
        {
            let string = UTF8ToString($1);
            const DOMURL = window.URL || window.webkitURL || window;
            const img = new Image();
            const svgBlob = new Blob([string],
                                     {
                                         type:
                                             'image/svg+xml;charset=utf-8'
                                     });
            const url = DOMURL.createObjectURL(svgBlob);
            img.src = url;
            img.onload = function() { Module.ctxs[$0].drawImage(img, 0, 0); };
        },
        this->context_id, svg, x, y);
}

void rr_renderer_fill_rect(struct rr_renderer *this, float x, float y, float w,
                           float h)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 21;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    instruction_tape[instruction_size].args[2] = w;
    instruction_tape[instruction_size].args[3] = h;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_stroke_rect(struct rr_renderer *this, float x, float y,
                             float w, float h)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 22;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    instruction_tape[instruction_size].args[2] = w;
    instruction_tape[instruction_size].args[3] = h;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_fill(struct rr_renderer *this)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 23;
    instruction_tape[instruction_size].context_id = this->context_id;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_stroke(struct rr_renderer *this)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 24;
    instruction_tape[instruction_size].context_id = this->context_id;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_clip(struct rr_renderer *this)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 25;
    instruction_tape[instruction_size].context_id = this->context_id;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_clip2(struct rr_renderer *this)
{
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 26;
    instruction_tape[instruction_size].context_id = this->context_id;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_fill_text(struct rr_renderer *this, char const *c, float x,
                           float y)
{
    if (g_poor_eqm)
        c = "poor eqm";
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 27;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    instruction_tape[instruction_size].text_arg = text_pool_alloc(c);
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}
void rr_renderer_stroke_text(struct rr_renderer *this, char const *c, float x,
                             float y)
{
    if (g_poor_eqm)
        c = "poor eqm";
    update_if_transformed(this);
    instruction_tape[instruction_size].type = 28;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = x;
    instruction_tape[instruction_size].args[1] = y;
    instruction_tape[instruction_size].text_arg = text_pool_alloc(c);
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

void rr_renderer_set_global_composite_operation(struct rr_renderer *this,
                                                uint8_t o)
{
    instruction_tape[instruction_size].type = 30;
    instruction_tape[instruction_size].context_id = this->context_id;
    instruction_tape[instruction_size].args[0] = o;
    if (++instruction_size == INSTRUCTION_QUEUE_MAX_SIZE)
        rr_renderer_execute_instructions();
}

// Font Ubuntu (Google Fonts) tai bat dong bo. Neu do chieu rong chu truoc khi
// font tai xong thi trinh duyet dung font fallback -> chieu rong sai va bi
// cache vinh vien -> chu trong tooltip/changelog bi lech. Chi cache khi font da
// san sang; luc font vua san sang thi xoa cache + tang generation de UI do lai.
static uint8_t g_text_font_ready = 0;

static void text_font_ready_check(void)
{
    if (g_text_font_ready)
        return;
    // clang-format off
    int ready = EM_ASM_INT(
        {
            if (typeof document === 'undefined' || !document.fonts)
                return 1;
            if (!Module.__rrFontLoadRequested)
            {
                Module.__rrFontLoadRequested = true;
                try { document.fonts.load('700 16px Ubuntu'); } catch (e) {}
            }
            if (performance.now() > 15000)
                return 1; // font khong tai duoc (offline) -> dung fallback
            try { return document.fonts.check('700 16px Ubuntu') ? 1 : 0; }
            catch (e) { return 1; }
        });
    // clang-format on
    if (ready)
    {
        g_text_font_ready = 1;
        memset(text_cache, 0, sizeof text_cache);
        ++rr_renderer_font_generation;
    }
}

float rr_renderer_get_text_size(char const *c)
{
    if (g_poor_eqm)
        c = "poor eqm";
    text_font_ready_check();
    uint32_t hash = text_cache_hash(c);
    float cached = text_cache_lookup(c, hash);
    if (cached >= 0.f)
        return cached;
    // clang-format off
    float w = EM_ASM_DOUBLE(
        {
            let string = UTF8ToString($0);
            Module.ctxs[0].font = '1px Ubuntu';
            if (Module.lastState && Module.lastState[0] != null)
            {
                Module.lastState[0].font = '1px Ubuntu';
                Module.lastState[0].font_px = 1;
            }
            return Module.ctxs[0].measureText(string).width;
        },
        c);
    // clang-format on
    // Chuoi dai hon 63 ky tu bi cat khi luu -> khong bao gio khop lai, bo qua
    if (g_text_font_ready && strlen(c) < 63)
        text_cache_store(c, hash, w);
    return w;
}

void rr_renderer_execute_instructions()
{
    ++rollovers;
    last_frame_op_count += instruction_size;
    EM_ASM(
        {
            const lastState = Module.lastState || (Module.lastState = []);
            const lastStack = Module.lastStateStack || (Module.lastStateStack = []);
            function getState(id)
            {
                let ls = lastState[id];
                if (ls == null)
                    ls = lastState[id] =
                        ({fill: null, stroke: null, lineWidth: -1, font: null,
                          globalAlpha: -1, lineCap: null, lineJoin: null,
                          textAlign: null, textBaseline: null, gco: null,
                          fill_r: -1, fill_g: -1, fill_b: -1, fill_a: -1,
                          stroke_r: -1, stroke_g: -1, stroke_b: -1, stroke_a: -1,
                          font_px: -1});
                return ls;
            }
            function cloneState(ls)
            {
                if (!ls)
                    return null;
                return ({fill: ls.fill, stroke: ls.stroke,
                         lineWidth: ls.lineWidth, font: ls.font,
                         globalAlpha: ls.globalAlpha, lineCap: ls.lineCap,
                         lineJoin: ls.lineJoin, textAlign: ls.textAlign,
                         textBaseline: ls.textBaseline, gco: ls.gco,
                         tf: ls.tf ? ls.tf.slice() : null,
                         fill_r: ls.fill_r, fill_g: ls.fill_g,
                         fill_b: ls.fill_b, fill_a: ls.fill_a,
                         stroke_r: ls.stroke_r, stroke_g: ls.stroke_g,
                         stroke_b: ls.stroke_b, stroke_a: ls.stroke_a,
                         font_px: ls.font_px});
            }
            let instr = $0;
            for (let n = 0; n < $1; ++n)
            {
                const ctx_id = HEAPU16[instr + 2 >> 1];
                const ctx_id_2 = HEAPU16[instr + 4 >> 1];
                const args_base = (instr + 8) >> 2;
                const char_arg = HEAPU32[instr + 32 >> 2];
                let str;
                switch (HEAPU8[instr])
                {
                case 0:
                {
                    const ls = getState(ctx_id);
                    if (ls.fill_r !== HEAPF32[args_base + 0] || ls.fill_g !== HEAPF32[args_base + 1] ||
                        ls.fill_b !== HEAPF32[args_base + 2] || ls.fill_a !== HEAPF32[args_base + 3])
                    {
                        ls.fill_r = HEAPF32[args_base + 0];
                        ls.fill_g = HEAPF32[args_base + 1];
                        ls.fill_b = HEAPF32[args_base + 2];
                        ls.fill_a = HEAPF32[args_base + 3];
                        const s = "rgba(" + HEAPF32[args_base + 0] + ',' + HEAPF32[args_base + 1] + ',' +
                                  HEAPF32[args_base + 2] + ',' + HEAPF32[args_base + 3] + ')';
                        Module.ctxs[ctx_id].fillStyle = s;
                        ls.fill = s;
                    }
                    break;
                }
                case 1:
                {
                    const ls = getState(ctx_id);
                    if (ls.stroke_r !== HEAPF32[args_base + 0] || ls.stroke_g !== HEAPF32[args_base + 1] ||
                        ls.stroke_b !== HEAPF32[args_base + 2] || ls.stroke_a !== HEAPF32[args_base + 3])
                    {
                        ls.stroke_r = HEAPF32[args_base + 0];
                        ls.stroke_g = HEAPF32[args_base + 1];
                        ls.stroke_b = HEAPF32[args_base + 2];
                        ls.stroke_a = HEAPF32[args_base + 3];
                        const s = "rgba(" + HEAPF32[args_base + 0] + ',' + HEAPF32[args_base + 1] + ',' +
                                  HEAPF32[args_base + 2] + ',' + HEAPF32[args_base + 3] + ')';
                        Module.ctxs[ctx_id].strokeStyle = s;
                        ls.stroke = s;
                    }
                    break;
                }
                case 2:
                {
                    const ls = getState(ctx_id);
                    if (ls.lineWidth !== HEAPF32[args_base + 0])
                    {
                        Module.ctxs[ctx_id].lineWidth = HEAPF32[args_base + 0];
                        ls.lineWidth = HEAPF32[args_base + 0];
                    }
                    break;
                }
                case 3:
                {
                    const ls = getState(ctx_id);
                    if (ls.font_px !== HEAPF32[args_base + 0])
                    {
                        ls.font_px = HEAPF32[args_base + 0];
                        const s = HEAPF32[args_base + 0] + "px Ubuntu";
                        Module.ctxs[ctx_id].font = s;
                        ls.font = s;
                    }
                    break;
                }
                case 4:
                {
                    const ls = getState(ctx_id);
                    if (ls.globalAlpha !== HEAPF32[args_base + 0])
                    {
                        Module.ctxs[ctx_id].globalAlpha = HEAPF32[args_base + 0];
                        ls.globalAlpha = HEAPF32[args_base + 0];
                    }
                    break;
                }
                case 5:
                {
                    let s;
                    if (HEAPF32[args_base + 0] == 0)
                        s = 'butt';
                    else if (HEAPF32[args_base + 0] == 1)
                        s = 'round';
                    else if (HEAPF32[args_base + 0] == 2)
                        s = 'square';
                    if (s !== undefined)
                    {
                        const ls = getState(ctx_id);
                        if (ls.lineCap !== s)
                        {
                            Module.ctxs[ctx_id].lineCap = s;
                            ls.lineCap = s;
                        }
                    }
                    break;
                }
                case 6:
                {
                    let s;
                    if (HEAPF32[args_base + 0] == 0)
                        s = 'bevel';
                    else if (HEAPF32[args_base + 0] == 1)
                        s = 'round';
                    else if (HEAPF32[args_base + 0] == 2)
                        s = 'miter';
                    if (s !== undefined)
                    {
                        const ls = getState(ctx_id);
                        if (ls.lineJoin !== s)
                        {
                            Module.ctxs[ctx_id].lineJoin = s;
                            ls.lineJoin = s;
                        }
                    }
                    break;
                }
                case 7:
                {
                    let s;
                    if (HEAPF32[args_base + 0] == 0)
                        s = 'left';
                    else if (HEAPF32[args_base + 0] == 1)
                        s = 'center';
                    else if (HEAPF32[args_base + 0] == 2)
                        s = 'right';
                    if (s !== undefined)
                    {
                        const ls = getState(ctx_id);
                        if (ls.textAlign !== s)
                        {
                            Module.ctxs[ctx_id].textAlign = s;
                            ls.textAlign = s;
                        }
                    }
                    break;
                }
                case 8:
                {
                    let s;
                    if (HEAPF32[args_base + 0] == 0)
                        s = 'top';
                    else if (HEAPF32[args_base + 0] == 1)
                        s = 'middle';
                    else if (HEAPF32[args_base + 0] == 2)
                        s = 'bottom';
                    if (s !== undefined)
                    {
                        const ls = getState(ctx_id);
                        if (ls.textBaseline !== s)
                        {
                            Module.ctxs[ctx_id].textBaseline = s;
                            ls.textBaseline = s;
                        }
                    }
                    break;
                }
                case 9:
                {
                    const ls = getState(ctx_id);
                    const tf = ls.tf || (ls.tf = [NaN, NaN, NaN, NaN, NaN, NaN]);
                    if (tf[0] !== HEAPF32[args_base + 0] || tf[1] !== HEAPF32[args_base + 1] ||
                        tf[2] !== HEAPF32[args_base + 2] || tf[3] !== HEAPF32[args_base + 3] ||
                        tf[4] !== HEAPF32[args_base + 4] || tf[5] !== HEAPF32[args_base + 5])
                    {
                        Module.ctxs[ctx_id].setTransform(HEAPF32[args_base + 0], HEAPF32[args_base + 1],
                                                         HEAPF32[args_base + 3], HEAPF32[args_base + 4],
                                                         HEAPF32[args_base + 2], HEAPF32[args_base + 5]);
                        tf[0] = HEAPF32[args_base + 0];
                        tf[1] = HEAPF32[args_base + 1];
                        tf[2] = HEAPF32[args_base + 2];
                        tf[3] = HEAPF32[args_base + 3];
                        tf[4] = HEAPF32[args_base + 4];
                        tf[5] = HEAPF32[args_base + 5];
                    }
                    break;
                }
                case 10:
                {
                    const st = lastStack[ctx_id] || (lastStack[ctx_id] = []);
                    st.push(cloneState(getState(ctx_id)));
                    Module.ctxs[ctx_id].save();
                    break;
                }
                case 11:
                {
                    const st = lastStack[ctx_id];
                    lastState[ctx_id] =
                        (st != null && st.length) ? st.pop() : null;
                    Module.ctxs[ctx_id].restore();
                    break;
                }
                case 12:
                    Module.ctxs[ctx_id].beginPath();
                    break;
                case 13:
                    Module.ctxs[ctx_id].moveTo(HEAPF32[args_base + 0], HEAPF32[args_base + 1]);
                    break;
                case 14:
                    Module.ctxs[ctx_id].lineTo(HEAPF32[args_base + 0], HEAPF32[args_base + 1]);
                    break;
                case 15:
                    Module.ctxs[ctx_id].quadraticCurveTo(HEAPF32[args_base + 0], HEAPF32[args_base + 1],
                                                         HEAPF32[args_base + 2], HEAPF32[args_base + 3]);
                    break;
                case 16:
                    Module.ctxs[ctx_id].bezierCurveTo(
                        HEAPF32[args_base + 0], HEAPF32[args_base + 1], HEAPF32[args_base + 2], HEAPF32[args_base + 3], HEAPF32[args_base + 4], HEAPF32[args_base + 5]);
                    break;
                case 17:
                    Module.ctxs[ctx_id].arc(HEAPF32[args_base + 0], HEAPF32[args_base + 1], HEAPF32[args_base + 2], HEAPF32[args_base + 3],
                                            HEAPF32[args_base + 4], HEAPF32[args_base + 5]);
                    break;
                case 18:
                    Module.ctxs[ctx_id].ellipse(HEAPF32[args_base + 0], HEAPF32[args_base + 1], HEAPF32[args_base + 2],
                                                HEAPF32[args_base + 3], 0, 6.283185307179586,
                                                0);
                    break;
                case 19:
                    Module.ctxs[ctx_id].rect(HEAPF32[args_base + 0], HEAPF32[args_base + 1], HEAPF32[args_base + 2],
                                             HEAPF32[args_base + 3]);
                    break;
                case 20:
                    Module.ctxs[ctx_id].drawImage(
                        Module.ctxs[ctx_id_2].canvas, HEAPF32[args_base + 0], HEAPF32[args_base + 1], HEAPF32[args_base + 2],
                        HEAPF32[args_base + 3], HEAPF32[args_base + 4], HEAPF32[args_base + 5], HEAPF32[args_base + 2], HEAPF32[args_base + 3]);
                    break;
                case 21:
                    Module.ctxs[ctx_id].fillRect(HEAPF32[args_base + 0], HEAPF32[args_base + 1], HEAPF32[args_base + 2],
                                                 HEAPF32[args_base + 3]);
                    break;
                case 22:
                    Module.ctxs[ctx_id].strokeRect(HEAPF32[args_base + 0], HEAPF32[args_base + 1], HEAPF32[args_base + 2],
                                                   HEAPF32[args_base + 3]);
                    break;
                case 23:
                    Module.ctxs[ctx_id].fill();
                    break;
                case 24:
                    Module.ctxs[ctx_id].stroke();
                    break;
                case 25:
                    Module.ctxs[ctx_id].clip();
                    break;
                case 26:
                    Module.ctxs[ctx_id].clip("evenodd");
                    break;
                case 27:
                    str = UTF8ToString(char_arg);
                    Module.ctxs[ctx_id].fillText(str, HEAPF32[args_base + 0], HEAPF32[args_base + 1]);
                    break;
                case 28:
                    str = UTF8ToString(char_arg);
                    Module.ctxs[ctx_id].strokeText(str, HEAPF32[args_base + 0], HEAPF32[args_base + 1]);
                    break;
                case 29:
                    Module.ctxs[ctx_id].closePath();
                    break;
                case 30:
                {
                    let s;
                    if (HEAPF32[args_base + 0] == 0)
                        s = 'source-over';
                    else if (HEAPF32[args_base + 0] == 1)
                        s = 'destination-out';
                    if (s !== undefined)
                    {
                        const ls = getState(ctx_id);
                        if (ls.gco !== s)
                        {
                            Module.ctxs[ctx_id].globalCompositeOperation = s;
                            ls.gco = s;
                        }
                    }
                    break;
                }
                default:
                    break;
                }
                instr += $2;
            }
        },
        &instruction_tape[0], instruction_size, sizeof(struct renderer_args));
    instruction_size = 0;
    text_pool_head = 0;
}

uint32_t rr_renderer_get_op_size()
{
    return instruction_size + rollovers * INSTRUCTION_QUEUE_MAX_SIZE;
}

uint32_t rr_renderer_get_last_frame_op_count()
{
    return last_frame_op_count;
}

void rr_renderer_reset_last_frame_op_count() { last_frame_op_count = 0; }

uint32_t rr_renderer_get_js_heap_used_mb(void)
{
    return EM_ASM_INT({
        return typeof performance !== 'undefined' && performance.memory
            ? (performance.memory.usedJSHeapSize / 1048576) | 0
            : -1;
    });
}

uint32_t rr_renderer_get_js_heap_total_mb(void)
{
    return EM_ASM_INT({
        return typeof performance !== 'undefined' && performance.memory
            ? (performance.memory.totalJSHeapSize / 1048576) | 0
            : -1;
    });
}

uint32_t rr_renderer_get_canvas_mb(void)
{
    return EM_ASM_INT({
        let total = 0;
        for (let i = 0; i < Module.ctxs.length; ++i)
            if (Module.ctxs[i] && Module.ctxs[i].canvas)
                total += Module.ctxs[i].canvas.width *
                         Module.ctxs[i].canvas.height * 4;
        return (total / 1048576) | 0;
    });
}

uint32_t rr_renderer_get_wasm_mb(void)
{
    return EM_ASM_INT({ return (HEAP8.buffer.byteLength / 1048576) | 0; });
}

uint32_t rr_renderer_get_ram_mb_tenths(void)
{
    return EM_ASM_INT({
        let total = 0;
        if (typeof performance !== 'undefined' && performance.memory)
            total += performance.memory.totalJSHeapSize;
        total += HEAP8.buffer.byteLength;
        for (let i = 0; i < Module.ctxs.length; ++i)
            if (Module.ctxs[i] && Module.ctxs[i].canvas)
                total += Module.ctxs[i].canvas.width *
                         Module.ctxs[i].canvas.height * 4;
        return (total * 10 / 1048576) | 0;
    });
}

double rr_renderer_get_tab_ram_gb(void)
{
    return EM_ASM_DOUBLE({
        let total = 0;
        total += 140 * 1048576;
        if (typeof performance !== 'undefined' && performance.memory && performance.memory.totalJSHeapSize) {
            total += performance.memory.totalJSHeapSize;
        }
        if (typeof HEAP8 !== 'undefined' && HEAP8.buffer) {
            total += HEAP8.buffer.byteLength;
        }
        if (typeof Module !== 'undefined' && Module.ctxs) {
            for (let i = 0; i < Module.ctxs.length; ++i) {
                if (Module.ctxs[i] && Module.ctxs[i].canvas) {
                    let c = Module.ctxs[i].canvas;
                    total += c.width * c.height * 4 * 2;
                }
            }
        }
        return total / (1024 * 1024 * 1024);
    });
}

void rr_renderer_reset_instruction_queue() { instruction_size = rollovers = 0; }