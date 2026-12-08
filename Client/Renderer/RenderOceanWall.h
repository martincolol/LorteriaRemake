#ifndef RR_RENDER_OCEAN_WALL_H
#define RR_RENDER_OCEAN_WALL_H

#include <stdint.h>
#include <stdbool.h>
#include <Client/Renderer/Renderer.h>
#include <Shared/StaticData.h>

#ifdef __cplusplus
extern "C" {
#endif

// Render Mesozoic Sea prehistoric barrier reef & submerged limestone walls
void render_ocean_reef_wall(struct rr_renderer *r,
                            struct rr_maze_grid *grid,
                            uint32_t maze_dim,
                            float grid_size,
                            double leftX, double topY,
                            double rightX, double bottomY,
                            uint8_t detail_level,
                            uint8_t hide_decor);

// Render Mesozoic Sea prehistoric ocean floor background
void render_ocean_prehistoric_background(struct rr_renderer *r,
                                         double leftX, double topY,
                                         double rightX, double bottomY,
                                         uint8_t detail_level,
                                         uint8_t hide_decor,
                                         uint8_t hide_background);

// -------------------------------------------------------------
// BẢNG MÀU CHUẨN ĐẠI DƯƠNG TIỀN SỬ (MESOZOIC SEA PALETTE)
// Tuân thủ 100% tài liệu quy chuẩn mob_style_and_assets_plan.md & walkthrough.md:
// - Tone-sur-tone: Tuyệt đối KHÔNG dùng viền đen tuyền #000000
// - Bo góc tròn mượt mà phong cách vector .io
// -------------------------------------------------------------

// Vách đá san hô cổ sinh & thềm đá vôi ngầm (Submerged Barrier Reef & Limestone Shelf)
#define COLOR_OCEAN_WALL_FILL           0xff143c4a // Vách đá san hô cổ sinh sẫm đồng nhất #143C4A (RGB: 20, 60, 74)
#define COLOR_OCEAN_WALL_STROKE         0xff0f2e3a // Viền sẫm tone-sur-tone #0F2E3A (~38% darker, KHÔNG DÙNG #000000!)
#define COLOR_OCEAN_WALL_PLATEAU        0xff236279 // Khối đá ngọc thạch tiền sử méo mó #236279 (RGB: 35, 98, 121)
#define COLOR_OCEAN_WALL_HIGHLIGHT      0xff2e7d9b // Sống đá ngọc bích biển sáng #2E7D9B
#define COLOR_OCEAN_SHADOW              0x4006151c // Bóng đổ đại dương thẳm (Deep oceanic shadow)

// Đa tầng địa chất vách tường nhiều màu (Rich Geological Strata Layers - Giải quyết tường 1 màu)
#define COLOR_OCEAN_STRATA_IRON         0xffa34932 // Dải trầm tích san hô đỏ & oxit sắt #A34932
#define COLOR_OCEAN_STRATA_CHALK        0xff4fb0cc // Dải đá phấn vôi trắng ngọc bích sáng rực rỡ #4FB0CC
#define COLOR_OCEAN_STRATA_BASALT       0xff0c222c // Vỉa đá bazan đáy ngầm cổ sinh sẫm #0C222C
#define COLOR_OCEAN_STRATA_GOLD         0xffc49c58 // Dải cát kết hổ phách sinh vật #C49C58
#define COLOR_OCEAN_STRATA_LIGHT        0xff2d748f // Dải vân đá vôi hóa thạch sáng #2D748F
#define COLOR_OCEAN_STRATA_ACCENT       0xff3c8ca8 // Dải vân biển ngọc lam #3C8CA8
#define COLOR_OCEAN_STRATA_DARK         0xff143d4d // Khe nứt rạn san hô sâu #143D4D
#define COLOR_OCEAN_CORAL_CRUST_FILL    0xff24657d // Mảng vỏ san hô vôi hóa #24657D
#define COLOR_OCEAN_CORAL_CRUST_BORDER  0xff164657 // Viền vỏ san hô #164657

// Hóa thạch cúc đá (Ammonite), vỏ sò xòe (Scallop) & vỏ ốc Sea Snail
#define COLOR_OCEAN_FOSSIL_FILL         0xffc4d6cf // Hóa thạch cúc đá xà cừ ngà #C4D6CF
#define COLOR_OCEAN_FOSSIL_BORDER       0xff7b9289 // Viền hóa thạch cúc đá #7B9289
#define COLOR_OCEAN_SCALLOP_FILL        0xffe4ede7 // Vỏ sò xòe quạt xà cừ #E4EDE7
#define COLOR_OCEAN_SCALLOP_BORDER      0xff869e92 // Viền vỏ sò xòe #869E92
#define COLOR_OCEAN_BELEMNITE_FILL      0xffd9a45e // Tiễn thạch hổ phách biển #D9A45E
#define COLOR_OCEAN_BELEMNITE_BORDER    0xff8c602b // Viền tiễn thạch #8C602B

// Thực vật & san hô đỉnh vách rạn tiền sử (Bản to mập mạp, cành dày không xơ xác)
#define COLOR_OCEAN_KELP_FILL           0xff228263 // Tảo bẹ đại dương lục bảo #228263
#define COLOR_OCEAN_KELP_BORDER         0xff155641 // Viền tảo bẹ #155641
#define COLOR_OCEAN_KELP_LIGHT          0xff2da37c // Đọt tảo bẹ sáng #2DA37C
#define COLOR_OCEAN_CRINOID_FILL        0xff7c70b8 // Huệ biển Crinoid tím oải hương #7C70B8
#define COLOR_OCEAN_CRINOID_BORDER      0xff4e457d // Viền huệ biển #4E457D
#define COLOR_OCEAN_SEAFAN_FILL         0xffe86b46 // San hô cành đào cam mập mạp #E86B46
#define COLOR_OCEAN_SEAFAN_BORDER       0xff9e371a // Viền san hô cành #9E371A
#define COLOR_OCEAN_DOME_CORAL_FILL     0xff3ea7a2 // Khối san hô não ngọc lam #3EA7A2
#define COLOR_OCEAN_DOME_CORAL_BORDER   0xff24706c // Viền san hô não #24706C

// Bảng màu nền đáy biển tiền sử (Prehistoric Ocean Floor Background)
#define COLOR_OCEAN_BG_BASE             0xff0e3745 // Nền bùn cát đáy biển sâu #0E3745 (RGB: 14, 55, 69)
#define COLOR_OCEAN_BG_TRENCH           0xff0a2934 // Rãnh vực thẳm xanh thẫm #0A2934
#define COLOR_OCEAN_BG_SILT             0xff144658 // Dải cát biển phù sa sáng #144658
#define COLOR_OCEAN_BG_TURQUOISE        0xff1a566b // Dòng hải lưu ngọc lam #1A566B
#define COLOR_OCEAN_BG_CAUSTIC          0x1838bdf8 // Vệt nắng xuyên nước (Caustic light ribbons)

// Vật thể rải đáy biển (Seafloor Scatter Decor)
#define COLOR_OCEAN_BG_PEBBLE_FILL      0xff122c37 // Đá cuội bazan đáy biển #122C37
#define COLOR_OCEAN_BG_PEBBLE_BORDER    0xff0b1c23 // Viền đá cuội #0B1C23
#define COLOR_OCEAN_BG_STAR_FILL        0xffc8644e // Sao biển đuôi rắn tiền sử cam đỏ #C8644E
#define COLOR_OCEAN_BG_STAR_BORDER      0xff883824 // Viền sao biển #883824
#define COLOR_OCEAN_BG_URCHIN_FILL      0xff3b7d6e // Nhím biển tiền sử xanh rêu #3B7D6E
#define COLOR_OCEAN_BG_URCHIN_BORDER    0xff225045 // Viền nhím biển #225045

#ifdef __cplusplus
}
#endif

#endif // RR_RENDER_OCEAN_WALL_H
