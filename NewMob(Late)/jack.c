#include <Client/Assets/Mob/Jack.h>
#include <Client/Assets/Render.h>
#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define PAL_BODY_FILL          0xfffa8136
#define PAL_BODY_SHADE         0xffe56e24
#define PAL_BODY_STROKE        0xffba5c21
#define PAL_STEM_FILL          0xff63b325
#define PAL_STEM_DARK          0xff4f941c
#define PAL_STEM_STROKE        0xff3b6916
#define PAL_CARVE_DARK         0xff2d1408
#define PAL_CARVE_RIM          0xff78310e
#define PAL_CARVE_GLOW         0xffffe14a
#define PAL_BLADE_EDGE         0xffececec
#define PAL_BLADE_BODY         0xffd2d2d2
#define PAL_BLADE_STROKE       0xff9c9c9c
#define PAL_COLLAR_FILL        0xffdcdcdc
#define PAL_SHAFT_FILL         0xff444444
#define PAL_SHAFT_STROKE       0xff333333

// Bảng màu Áo Choàng Tím Tối Giản phía sau lưng
#define PAL_CLOAK_FILL         0xff583082
#define PAL_CLOAK_SHADE        0xff452369
#define PAL_CLOAK_STROKE       0xff2e1647
#define PAL_PATTERN_GOLD       0xffffe14a

// Bảng màu Mũ Rơm Bù Nhìn (Scarecrow Straw Hat)
#define PAL_STRAW_FILL         0xffe8b849
#define PAL_STRAW_SHADE        0xffcf9e32
#define PAL_STRAW_STROKE       0xff875e16

// ==============================================================================
// TỐI ƯU HÓA HIỆU NĂNG CAO (ZERO-LAG / BATCHED PATHS / PRE-BAKED TRANSFORMS):
// 1. Giảm số lần gọi ctx.save()/restore() (rr_renderer_context_state) từ 24 xuống 4.
// 2. Xóa bỏ hoàn toàn việc vẽ lặp (re-trace) cùng 1 đường Bézier 2 lần cho fill & stroke.
// 3. Gộp (Batch) toàn bộ Gai + Lá trên tay vào 1 begin_path duy nhất (tọa độ xoay sẵn).
// 4. Gộp toàn bộ Khuôn mặt (2 Mắt + Mũi + Miệng 16 đỉnh) vào 1 begin_path duy nhất.
// 5. Tích hợp sẵn ma trận của Lưỡi Hái & Khâu Lục Giác vào không gian Tay Phải.
// 6. Chỉ gọi hàm lượng giác sinf() đúng 2 lần/frame cho toàn bộ 6 chuyển động.
// ==============================================================================

// 1. ÁO CHOÀNG TÍM PHÍA SAU LƯNG (Không tạo context_state thừa, không trace lặp)
static void draw_purple_cloak_back(struct rr_renderer *renderer, float sway)
{
    float sw06 = sway * 0.6f;
    float sw05 = sway * 0.5f;
    float sw02 = sway * 0.2f;
    float sw08 = sway * 0.8f;

    // 1. Cổ áo choàng tím phía sau hai bên vai (1 path: fill + stroke luôn)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -50.0f, -14.0f);
    rr_renderer_line_to(renderer, -82.0f, -30.0f);
    rr_renderer_quadratic_curve_to(renderer, -78.0f, -2.0f, -64.0f, 12.0f);
    rr_renderer_line_to(renderer, 64.0f, 12.0f);
    rr_renderer_quadratic_curve_to(renderer, 78.0f, -2.0f, 82.0f, -30.0f);
    rr_renderer_line_to(renderer, 50.0f, -14.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_CLOAK_SHADE);
    rr_renderer_set_stroke(renderer, PAL_CLOAK_STROKE);
    rr_renderer_set_line_width(renderer, 7.2f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Tà áo choàng tím phía sau (Chỉ trace 1 lần duy nhất cho cả fill và stroke!)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -62.0f, 10.0f);
    rr_renderer_bezier_curve_to(renderer, -78.0f, 34.0f, -86.0f + sw06, 58.0f, -82.0f + sway, 78.0f);
    rr_renderer_quadratic_curve_to(renderer, -42.0f + sw05, 66.0f, sw02, 82.0f);
    rr_renderer_quadratic_curve_to(renderer, 42.0f + sw05, 66.0f, 82.0f + sway, 78.0f);
    rr_renderer_bezier_curve_to(renderer, 86.0f + sw06, 58.0f, 78.0f, 34.0f, 62.0f, 10.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_CLOAK_FILL);
    rr_renderer_set_line_width(renderer, 7.4f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3. Đường hoa văn chỉ vàng đơn giản chạy dọc gấu áo sau
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -72.0f + sw08, 66.0f);
    rr_renderer_quadratic_curve_to(renderer, -38.0f + sw05, 56.0f, sw02, 69.0f);
    rr_renderer_quadratic_curve_to(renderer, 38.0f + sw05, 56.0f, 72.0f + sw08, 66.0f);
    rr_renderer_set_stroke(renderer, PAL_PATTERN_GOLD);
    rr_renderer_set_line_width(renderer, 4.0f);
    rr_renderer_stroke(renderer);
}

// 2. TAY TRÁI DÂY LEO NHIỀU NHÁNH (Đã nướng sẵn tọa độ 2 lá + 4 gai vào 1 batch path)
static void draw_coiled_thorny_vine_arm(struct rr_renderer *renderer, float dir, float sway)
{
    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_translate(renderer, dir * 64.0f, 6.0f);
    rr_renderer_rotate(renderer, dir * sway);

    // 1. Nhánh dây leo phụ dưới
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 12.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 22.0f, 32.0f, dir * 52.0f, 46.0f, dir * 66.0f, 28.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 74.0f, 18.0f, dir * 64.0f, 6.0f, dir * 54.0f, 15.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 11.2f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_DARK);
    rr_renderer_set_line_width(renderer, 5.4f);
    rr_renderer_stroke(renderer);

    // 2. Nhánh tua dây leo trên
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, dir * 12.0f, -4.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 24.0f, -28.0f, dir * 52.0f, -26.0f, dir * 48.0f, -8.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 45.0f, 2.0f, dir * 32.0f, -2.0f, dir * 38.0f, -12.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 9.5f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 4.4f);
    rr_renderer_stroke(renderer);

    // 3. Thân dây leo chính dày khỏe cuộn vòng
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -dir * 4.0f, 2.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 26.0f, -16.0f, dir * 62.0f, 6.0f, dir * 48.0f, 32.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 38.0f, 48.0f, dir * 16.0f, 40.0f, dir * 24.0f, 22.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 29.0f, 12.0f, dir * 40.0f, 16.0f, dir * 35.0f, 26.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 14.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_stroke(renderer);

    // 4. GỘP (BATCH) 2 Lá + 4 Gai nhọn vào 1 lệnh vẽ duy nhất (0 save/restore!)
    rr_renderer_begin_path(renderer);
    // Lá 1
    rr_renderer_move_to(renderer, dir * 16.0f, -8.0f);
    rr_renderer_quadratic_curve_to(renderer, dir * 14.44f, 5.75f, dir * 25.94f, 9.99f);
    rr_renderer_quadratic_curve_to(renderer, dir * 29.50f, -1.01f, dir * 16.0f, -8.0f);
    rr_renderer_close_path(renderer);
    // Lá 2
    rr_renderer_move_to(renderer, dir * 48.0f, 30.0f);
    rr_renderer_quadratic_curve_to(renderer, dir * 60.63f, 31.27f, dir * 64.40f, 20.67f);
    rr_renderer_quadratic_curve_to(renderer, dir * 54.26f, 17.53f, dir * 48.0f, 30.0f);
    rr_renderer_close_path(renderer);
    // Gai 1
    rr_renderer_move_to(renderer, dir * 25.58f, -9.20f);
    rr_renderer_line_to(renderer, dir * 16.51f, -15.95f);
    rr_renderer_line_to(renderer, dir * 18.42f, -4.80f);
    rr_renderer_close_path(renderer);
    // Gai 2
    rr_renderer_move_to(renderer, dir * 49.07f, 8.86f);
    rr_renderer_line_to(renderer, dir * 53.16f, -1.68f);
    rr_renderer_line_to(renderer, dir * 42.93f, 3.14f);
    rr_renderer_close_path(renderer);
    // Gai 3
    rr_renderer_move_to(renderer, dir * 33.53f, 41.40f);
    rr_renderer_line_to(renderer, dir * 44.49f, 44.18f);
    rr_renderer_line_to(renderer, dir * 38.47f, 34.60f);
    rr_renderer_close_path(renderer);
    // Gai 4
    rr_renderer_move_to(renderer, dir * 57.88f, 36.20f);
    rr_renderer_line_to(renderer, dir * 68.50f, 32.31f);
    rr_renderer_line_to(renderer, dir * 58.12f, 27.80f);
    rr_renderer_close_path(renderer);

    rr_renderer_set_fill(renderer, PAL_STEM_FILL);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 3.8f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cstate);
}

// 3. TAY PHẢI DÂY LEO KÉP + LƯỠI HÁI TỬ THẦN (Đã nướng ma trận Scythe vào không gian tay)
static void draw_vine_scythe_arm(struct rr_renderer *renderer, float dir, float sway)
{
    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_translate(renderer, dir * 66.0f, 8.0f);
    rr_renderer_rotate(renderer, dir * sway);

    // 1. Nhánh dây leo phụ quấn chéo phía dưới
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, 12.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 18.0f, 30.0f, dir * 34.0f, 8.0f, dir * 44.0f, 22.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 52.0f, 36.0f, dir * 68.0f, 34.0f, dir * 60.0f, 18.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 11.2f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_DARK);
    rr_renderer_set_line_width(renderer, 5.4f);
    rr_renderer_stroke(renderer);

    // 2. Tua dây leo xoắn ốc mọc vươn lên từ khuỷu tay trên
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, dir * 14.0f, -4.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 20.0f, -26.0f, dir * 42.0f, -24.0f, dir * 38.0f, -10.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 36.0f, -2.0f, dir * 26.0f, -6.0f, dir * 31.0f, -14.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 9.2f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 4.2f);
    rr_renderer_stroke(renderer);

    // 3. Cánh tay dây leo chính dày khỏe vươn ra nắm cán tại (dir * 42, 20)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -dir * 4.0f, 2.0f);
    rr_renderer_bezier_curve_to(renderer, dir * 20.0f, -14.0f, dir * 36.0f, 2.0f, dir * 42.0f, 20.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 14.0f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_stroke(renderer);

    // 4. GỘP 1 Lá + 2 Gai trên tay phải vào 1 lệnh vẽ duy nhất
    rr_renderer_begin_path(renderer);
    // Lá tay phải
    rr_renderer_move_to(renderer, dir * 14.0f, 16.0f);
    rr_renderer_quadratic_curve_to(renderer, dir * 27.10f, 13.45f, dir * 32.06f, 24.19f);
    rr_renderer_quadratic_curve_to(renderer, dir * 21.76f, 28.45f, dir * 14.0f, 16.0f);
    rr_renderer_close_path(renderer);
    // Gai 1
    rr_renderer_move_to(renderer, dir * 14.42f, -2.80f);
    rr_renderer_line_to(renderer, dir * 12.51f, -13.95f);
    rr_renderer_line_to(renderer, dir * 21.58f, -7.20f);
    rr_renderer_close_path(renderer);
    // Gai 2
    rr_renderer_move_to(renderer, dir * 30.66f, 3.46f);
    rr_renderer_line_to(renderer, dir * 40.35f, -2.36f);
    rr_renderer_line_to(renderer, dir * 37.34f, 8.54f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STEM_FILL);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 3.8f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 5. LƯỠI HÁI TỬ THẦN (Tọa độ đã nướng sẵn trong không gian tay, 0 save/restore!)
    // 5a. Thanh cán đen dài gấp đôi + tay cầm phụ (Gộp chung path!)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -dir * 13.22f, -98.02f);
    rr_renderer_line_to(renderer, dir * 86.63f, 115.55f);
    rr_renderer_move_to(renderer, dir * 49.94f, 36.85f);
    rr_renderer_line_to(renderer, dir * 31.34f, 46.33f);
    rr_renderer_set_stroke(renderer, PAL_SHAFT_STROKE);
    rr_renderer_set_line_width(renderer, 13.5f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_SHAFT_FILL);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_stroke(renderer);

    // 5b. Sống lưng thép lưỡi hái (Vẽ lót dưới) + Lưỡi cắt sắc (1 lần trace cho cả fill & stroke)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -dir * 3.20f, -98.83f);
    rr_renderer_bezier_curve_to(renderer, dir * 42.05f, -118.24f, dir * 95.36f, -115.75f, dir * 137.40f, -96.97f);
    rr_renderer_bezier_curve_to(renderer, dir * 100.01f, -101.35f, dir * 55.83f, -98.39f, dir * 20.05f, -82.73f);
    rr_renderer_line_to(renderer, dir * 17.55f, -74.14f);
    rr_renderer_line_to(renderer, dir * 10.22f, -80.94f);
    rr_renderer_line_to(renderer, dir * 5.57f, -72.98f);
    rr_renderer_line_to(renderer, -dir * 1.95f, -80.76f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BLADE_EDGE);
    rr_renderer_set_stroke(renderer, PAL_BLADE_STROKE);
    rr_renderer_set_line_width(renderer, 5.2f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Dải sống lưng thép đậm
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -dir * 3.20f, -98.83f);
    rr_renderer_bezier_curve_to(renderer, dir * 42.05f, -118.24f, dir * 95.36f, -115.75f, dir * 137.40f, -96.97f);
    rr_renderer_bezier_curve_to(renderer, dir * 94.82f, -107.52f, dir * 45.99f, -107.78f, -dir * 3.20f, -98.83f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BLADE_BODY);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 5c. Khâu nối khiên lục giác (Đã nướng góc xoay -0.43 rad)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -dir * 14.17f, -103.44f);
    rr_renderer_line_to(renderer, dir * 1.40f, -100.68f);
    rr_renderer_line_to(renderer, dir * 8.07f, -86.14f);
    rr_renderer_line_to(renderer, -dir * 0.41f, -73.45f);
    rr_renderer_line_to(renderer, -dir * 15.56f, -75.30f);
    rr_renderer_line_to(renderer, -dir * 22.23f, -89.84f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_COLLAR_FILL);
    rr_renderer_set_line_width(renderer, 5.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // Biểu tượng thoi nhỏ giữa khiên
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -dir * 10.41f, -95.26f);
    rr_renderer_line_to(renderer, -dir * 2.50f, -91.19f);
    rr_renderer_line_to(renderer, -dir * 4.58f, -82.54f);
    rr_renderer_line_to(renderer, -dir * 12.49f, -86.61f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BLADE_STROKE);
    rr_renderer_fill(renderer);

    // 6. Ba vòng dây leo quấn chặt quanh thân cán lưỡi hái (Tọa độ trực tiếp, 0 save/restore)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, dir * 33.0f, 12.0f);
    rr_renderer_quadratic_curve_to(renderer, dir * 42.0f, 16.0f, dir * 51.0f, 20.0f);
    rr_renderer_move_to(renderer, dir * 33.0f, 22.0f);
    rr_renderer_quadratic_curve_to(renderer, dir * 42.0f, 26.0f, dir * 51.0f, 30.0f);
    rr_renderer_move_to(renderer, dir * 34.0f, 32.0f);
    rr_renderer_quadratic_curve_to(renderer, dir * 42.0f, 36.0f, dir * 50.0f, 40.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 8.8f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 4.4f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cstate);
}

// 4. THÂN QUẢ BÍ NGÔ 3 MÚI (0 save/restore, chỉ trace thân 1 lần, gộp 2 múi vào 1 path)
static void draw_pumpkin_hull(struct rr_renderer *renderer)
{
    // 1. Bóng đổ đáy quả bí (Đường cong gọn trong lòng bí, không bị tràn ra ngoài như arc tròn)
    // Và vẽ luôn Silhouette quả bí 3 múi trong 1 lần trace duy nhất!
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 0.0f, -48.0f);
    rr_renderer_bezier_curve_to(renderer, 18.0f, -56.0f, 52.0f, -54.0f, 68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, 83.0f, -2.0f, 80.0f, 32.0f, 58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, 41.0f, 58.0f, 19.0f, 54.0f, 0.0f, 50.0f);
    rr_renderer_bezier_curve_to(renderer, -19.0f, 54.0f, -41.0f, 58.0f, -58.0f, 48.0f);
    rr_renderer_bezier_curve_to(renderer, -80.0f, 32.0f, -83.0f, -2.0f, -68.0f, -28.0f);
    rr_renderer_bezier_curve_to(renderer, -52.0f, -54.0f, -18.0f, -56.0f, 0.0f, -48.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_BODY_FILL);
    rr_renderer_set_stroke(renderer, PAL_BODY_STROKE);
    rr_renderer_set_line_width(renderer, 7.4f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Vệt bóng đổ cong dưới đáy quả bí (nằm gọn bên trong viền)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -56.0f, 36.0f);
    rr_renderer_bezier_curve_to(renderer, -36.0f, 50.0f, 36.0f, 50.0f, 56.0f, 36.0f);
    rr_renderer_set_stroke(renderer, PAL_BODY_SHADE);
    rr_renderer_set_line_width(renderer, 7.5f);
    rr_renderer_stroke(renderer);

    // 3. Gộp cả 2 đường múi dọc trái & phải vào 1 lệnh stroke duy nhất
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -24.0f, -47.0f);
    rr_renderer_bezier_curve_to(renderer, -40.0f, -18.0f, -40.0f, 20.0f, -26.0f, 44.0f);
    rr_renderer_move_to(renderer, 24.0f, -47.0f);
    rr_renderer_bezier_curve_to(renderer, 40.0f, -18.0f, 40.0f, 20.0f, 26.0f, 44.0f);
    rr_renderer_set_stroke(renderer, PAL_BODY_STROKE);
    rr_renderer_set_line_width(renderer, 6.8f);
    rr_renderer_stroke(renderer);
}

// 5. MŨ RƠM BÙ NHÌN HALLOWEEN (Không trace lặp chóp & vành, gộp 4 sợi rơm vào 1 path)
static void draw_scarecrow_straw_hat(struct rr_renderer *renderer, float hat_tilt)
{
    struct rr_renderer_context_state cstate;
    rr_renderer_context_state_init(renderer, &cstate);
    rr_renderer_translate(renderer, 0.0f, -45.0f);
    rr_renderer_rotate(renderer, hat_tilt);

    // 1. Nhánh dây leo & lá bí xanh ló ra dưới vành mũ
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -26.0f, 4.0f);
    rr_renderer_bezier_curve_to(renderer, -46.0f, 16.0f, -64.0f, 6.0f, -56.0f, -6.0f);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 8.5f);
    rr_renderer_stroke(renderer);
    rr_renderer_set_stroke(renderer, PAL_STEM_FILL);
    rr_renderer_set_line_width(renderer, 4.0f);
    rr_renderer_stroke(renderer);

    // Lá bí dưới vành mũ (tọa độ nướng sẵn, 0 save/restore)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, 26.0f, 3.0f);
    rr_renderer_quadratic_curve_to(renderer, 39.72f, -1.12f, 46.17f, 9.81f);
    rr_renderer_quadratic_curve_to(renderer, 35.62f, 15.46f, 26.0f, 3.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STEM_FILL);
    rr_renderer_set_stroke(renderer, PAL_STEM_STROKE);
    rr_renderer_set_line_width(renderer, 4.2f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 2. Chóp Mũ Rơm (1 lần trace duy nhất cho cả fill + stroke)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -38.0f, -4.0f);
    rr_renderer_line_to(renderer, -26.0f, -40.0f);
    rr_renderer_line_to(renderer, -32.0f, -48.0f);
    rr_renderer_line_to(renderer, -17.0f, -44.0f);
    rr_renderer_line_to(renderer, -11.0f, -53.0f);
    rr_renderer_line_to(renderer, 0.0f, -46.0f);
    rr_renderer_line_to(renderer, 11.0f, -54.0f);
    rr_renderer_line_to(renderer, 19.0f, -44.0f);
    rr_renderer_line_to(renderer, 32.0f, -47.0f);
    rr_renderer_line_to(renderer, 26.0f, -36.0f);
    rr_renderer_line_to(renderer, 38.0f, -4.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STRAW_FILL);
    rr_renderer_set_stroke(renderer, PAL_STRAW_STROKE);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 3. Đai mũ màu tím đồng bộ với áo choàng sau lưng
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -36.0f, -12.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, -4.0f, 36.0f, -12.0f);
    rr_renderer_line_to(renderer, 38.0f, -2.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, 6.0f, -38.0f, -2.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_CLOAK_FILL);
    rr_renderer_set_stroke(renderer, PAL_CLOAK_STROKE);
    rr_renderer_set_line_width(renderer, 5.2f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 4. Vành Mũ Rơm Rộng (1 lần trace duy nhất cho cả fill + stroke)
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -40.0f, -6.0f);
    rr_renderer_quadratic_curve_to(renderer, -62.0f, -8.0f, -76.0f, 0.0f);
    rr_renderer_line_to(renderer, -67.0f, 5.0f);
    rr_renderer_line_to(renderer, -78.0f, 11.0f);
    rr_renderer_quadratic_curve_to(renderer, -55.0f, 16.0f, -32.0f, 10.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, 4.0f, 32.0f, 10.0f);
    rr_renderer_quadratic_curve_to(renderer, 55.0f, 16.0f, 78.0f, 11.0f);
    rr_renderer_line_to(renderer, 67.0f, 5.0f);
    rr_renderer_line_to(renderer, 76.0f, 0.0f);
    rr_renderer_quadratic_curve_to(renderer, 62.0f, -8.0f, 40.0f, -6.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, 2.0f, -40.0f, -6.0f);
    rr_renderer_close_path(renderer);
    rr_renderer_set_fill(renderer, PAL_STRAW_FILL);
    rr_renderer_set_stroke(renderer, PAL_STRAW_STROKE);
    rr_renderer_set_line_width(renderer, 7.0f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);

    // 5. GỘP cả 4 đường gân sợi rơm (3 dọc trên chóp + 1 ngang trên vành) vào 1 stroke duy nhất!
    rr_renderer_begin_path(renderer);
    rr_renderer_move_to(renderer, -15.0f, -40.0f);
    rr_renderer_line_to(renderer, -20.0f, -15.0f);
    rr_renderer_move_to(renderer, 0.0f, -42.0f);
    rr_renderer_line_to(renderer, 0.0f, -14.0f);
    rr_renderer_move_to(renderer, 15.0f, -40.0f);
    rr_renderer_line_to(renderer, 20.0f, -15.0f);
    rr_renderer_move_to(renderer, -58.0f, 4.0f);
    rr_renderer_quadratic_curve_to(renderer, 0.0f, -2.5f, 58.0f, 4.0f);
    rr_renderer_set_stroke(renderer, PAL_STRAW_SHADE);
    rr_renderer_set_line_width(renderer, 4.0f);
    rr_renderer_stroke(renderer);

    rr_renderer_context_state_free(renderer, &cstate);
}

// 6. KHUÔN MẶT JACK-O'-LANTERN (GỘP 2 Mắt + Mũi + Miệng vào ĐÚNG 1 PATH DUY NHẤT, 0 save/restore!)
static void draw_fierce_jack_face(struct rr_renderer *renderer, float flicker, float blink, uint8_t glowing)
{
    float mx = 1.0f + 0.04f * flicker;
    float my = 1.0f + 0.16f * flicker;

    rr_renderer_begin_path(renderer);

    // 1. Mắt trái (Tọa độ xoay sẵn -0.14 rad + co giãn blink trực tiếp)
    rr_renderer_move_to(renderer, -11.29f, -11.0f + 4.13f * blink);
    rr_renderer_line_to(renderer, -24.83f, -11.0f - 13.15f * blink);
    rr_renderer_line_to(renderer, -38.30f, -11.0f + 5.91f * blink);
    rr_renderer_quadratic_curve_to(renderer, -23.74f, -11.0f + 8.91f * blink, -11.29f, -11.0f + 4.13f * blink);
    rr_renderer_close_path(renderer);

    // 2. Mắt phải (Tọa độ xoay sẵn +0.14 rad + co giãn blink trực tiếp)
    rr_renderer_move_to(renderer, 11.29f, -11.0f + 4.13f * blink);
    rr_renderer_line_to(renderer, 24.83f, -11.0f - 13.15f * blink);
    rr_renderer_line_to(renderer, 38.30f, -11.0f + 5.91f * blink);
    rr_renderer_quadratic_curve_to(renderer, 23.74f, -11.0f + 8.91f * blink, 11.29f, -11.0f + 4.13f * blink);
    rr_renderer_close_path(renderer);

    // 3. Mũi tam giác ở (0, 3)
    rr_renderer_move_to(renderer, 0.0f, -3.0f);
    rr_renderer_line_to(renderer, 7.0f, 8.0f);
    rr_renderer_line_to(renderer, -7.0f, 8.0f);
    rr_renderer_close_path(renderer);

    // 4. Miệng cười răng cưa rực lửa nhấp nháy quanh tâm (0, 24)
    rr_renderer_move_to(renderer, -38.0f * mx, 24.0f - 12.0f * my);
    rr_renderer_line_to(renderer, -24.0f * mx, 24.0f - 5.0f * my);
    rr_renderer_line_to(renderer, -18.0f * mx, 24.0f - 11.0f * my);
    rr_renderer_line_to(renderer, -9.0f * mx,  24.0f - 4.0f * my);
    rr_renderer_line_to(renderer, 0.0f,        24.0f - 10.0f * my);
    rr_renderer_line_to(renderer, 9.0f * mx,   24.0f - 4.0f * my);
    rr_renderer_line_to(renderer, 18.0f * mx,  24.0f - 11.0f * my);
    rr_renderer_line_to(renderer, 24.0f * mx,  24.0f - 5.0f * my);
    rr_renderer_line_to(renderer, 38.0f * mx,  24.0f - 12.0f * my);
    rr_renderer_quadratic_curve_to(renderer, 30.0f * mx, 24.0f + 10.0f * my, 18.0f * mx, 24.0f + 11.0f * my);
    rr_renderer_line_to(renderer, 12.0f * mx,  24.0f + 3.0f * my);
    rr_renderer_line_to(renderer, 5.0f * mx,   24.0f + 12.0f * my);
    rr_renderer_line_to(renderer, -5.0f * mx,  24.0f + 12.0f * my);
    rr_renderer_line_to(renderer, -12.0f * mx, 24.0f + 3.0f * my);
    rr_renderer_line_to(renderer, -18.0f * mx, 24.0f + 11.0f * my);
    rr_renderer_quadratic_curve_to(renderer, -30.0f * mx, 24.0f + 10.0f * my, -38.0f * mx, 24.0f - 12.0f * my);
    rr_renderer_close_path(renderer);

    // Chỉ cần 1 lần fill + 1 lần stroke cho toàn bộ khuôn mặt!
    rr_renderer_set_fill(renderer, glowing ? PAL_CARVE_GLOW : PAL_CARVE_DARK);
    rr_renderer_set_stroke(renderer, PAL_CARVE_RIM);
    rr_renderer_set_line_width(renderer, glowing ? 4.2f : 3.6f);
    rr_renderer_fill(renderer);
    rr_renderer_stroke(renderer);
}

void rr_jack_draw(struct rr_renderer *renderer, float raw_time, uint8_t face_variant)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);

    // Thiết lập line_cap & line_join ĐÚNG 1 LẦN cho toàn bộ Mob Jack
    rr_renderer_set_line_cap(renderer, 1);
    rr_renderer_set_line_join(renderer, 1);

    // Chỉ gọi hàm sinf() đúng 2 lần cho mọi chuyển động mượt mà
    float s_slow = sinf(raw_time * 3.4f);
    float s_fast = sinf(raw_time * 5.2f);

    float cloak_sway = s_slow * 2.5f;
    float arm_sway   = s_slow * 0.12f;
    float hat_tilt   = -0.05f + s_slow * 0.025f;
    // Nháy mắt tự nhiên khi cả 2 pha giao thoa ở đỉnh (> 0.94)
    float blink_wave = 0.5f * (s_slow - s_fast);
    float blink      = (blink_wave > 0.92f) ? fmaxf(0.15f, (1.0f - blink_wave) * 12.0f) : 1.0f;

    // 1. Áo choàng màu tím nằm hoàn toàn PHÍA SAU quả bí ngô
    draw_purple_cloak_back(renderer, cloak_sway);

    // 2. Tay trái: Cụm dây leo gai nhiều nhánh xoắn & lá non
    draw_coiled_thorny_vine_arm(renderer, -1.0f, arm_sway);

    // 3. Thân quả bí ngô 3 múi rực rỡ
    draw_pumpkin_hull(renderer);

    // 4. Khuôn mặt ma mị rực sáng lửa nến Halloween (Batched 1-path)
    draw_fierce_jack_face(renderer, s_fast, blink, 1);

    // 5. Mũ Rơm Bù Nhìn Halloween đội trên đỉnh đầu quả bí ngô
    draw_scarecrow_straw_hat(renderer, hat_tilt);

    // 6. Tay phải: Cụm dây leo kép cầm Lưỡi Hái Tử Thần
    draw_vine_scythe_arm(renderer, 1.0f, -arm_sway);

    rr_renderer_context_state_free(renderer, &state);
}

void rr_jack_static_draw(struct rr_renderer *renderer)
{
    struct rr_renderer_context_state state;
    rr_renderer_context_state_init(renderer, &state);
    rr_renderer_translate(renderer, 150.0f, 150.0f);
    rr_renderer_scale(renderer, 1.20f);
    rr_jack_draw(renderer, 0.0f, 0);
    rr_renderer_context_state_free(renderer, &state);
}