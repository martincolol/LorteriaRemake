import math
from PIL import Image, ImageDraw

# Create canvas
W, H = 1024, 768
img = Image.new("RGBA", (W, H), (218, 178, 128, 255)) # Warm base ground
draw = ImageDraw.Draw(img)

# Colors
COLOR_WALL = (168, 102, 60, 255)
COLOR_WALL_BORDER = (112, 62, 32, 255)
COLOR_VINE_STEM = (36, 78, 15, 255) # Dark green
COLOR_VINE_TENDRIL = (75, 155, 35, 255) # Bright green
COLOR_LEAF_FILL = (57, 123, 25, 255) # #397B19
COLOR_LEAF_BORDER = (44, 98, 18, 255) # #2C6212
COLOR_THORN_FILL = (45, 24, 6, 255) # #2D1806
COLOR_THORN_BORDER = (21, 10, 2, 255)

# Draw wall cliff plateau on top half
wall_poly = [(0, 0), (1024, 0), (1024, 420), (0, 420)]
draw.polygon(wall_poly, fill=COLOR_WALL)

def draw_thorn(px, py, nx, ny, tx, ty, t_len, t_base):
    tip_x = px + nx * t_len - tx * (t_len * 0.25)
    tip_y = py + ny * t_len - ty * (t_len * 0.25)
    b1_x = px - tx * t_base
    b1_y = py - ty * t_base
    b2_x = px + tx * t_base
    b2_y = py + ty * t_base
    pts = [(b1_x, b1_y), (tip_x, tip_y), (b2_x, b2_y)]
    draw.polygon(pts, fill=COLOR_THORN_FILL, outline=COLOR_THORN_BORDER)

def draw_pointed_leaf(bx, by, tx, ty, width, stroke_w=5):
    dx = tx - bx
    dy = ty - by
    L = math.hypot(dx, dy)
    if L < 1: return
    ux, uy = dx / L, dy / L
    px, py = -uy, ux
    
    # 4 points leaf
    p0 = (bx, by)
    p1 = (bx + ux * (L * 0.5) + px * (width * 0.5), by + uy * (L * 0.5) + py * (width * 0.5))
    p2 = (tx, ty)
    p3 = (bx + ux * (L * 0.5) - px * (width * 0.5), by + uy * (L * 0.5) - py * (width * 0.5))
    
    draw.polygon([p0, p1, p2, p3], fill=COLOR_LEAF_FILL, outline=COLOR_LEAF_BORDER)
    # Midrib vein
    draw.line([(bx + ux * (L * 0.1), by + uy * (L * 0.1)), (bx + ux * (L * 0.8), by + uy * (L * 0.8))], fill=COLOR_LEAF_BORDER, width=int(stroke_w * 0.8))

def draw_leaf_cluster_5x(x, y, ang, sz):
    # 3 leaves cluster
    c, s = math.cos(ang), math.sin(ang)
    # Center leaf
    draw_pointed_leaf(x, y, x + c * (sz * 1.3), y + s * (sz * 1.3), sz * 0.7, stroke_w=5)
    # Left leaf
    cL, sL = math.cos(ang - 0.55), math.sin(ang - 0.55)
    draw_pointed_leaf(x, y, x + cL * (sz * 1.0), y + sL * (sz * 1.0), sz * 0.55, stroke_w=4)
    # Right leaf
    cR, sR = math.cos(ang + 0.55), math.sin(ang + 0.55)
    draw_pointed_leaf(x, y, x + cR * (sz * 1.0), y + sR * (sz * 1.0), sz * 0.55, stroke_w=4)

# 1. Test 5x Wall Edge Vine along y = 420
y_edge = 420
# Stem
edge_pts = []
for k in range(0, 1025, 20):
    py = y_edge + 12.0 * math.sin(k * 0.015)
    edge_pts.append((k, py))

# Draw thick stem 18px
for i in range(len(edge_pts)-1):
    draw.line([edge_pts[i], edge_pts[i+1]], fill=COLOR_VINE_STEM, width=20)
for i in range(len(edge_pts)-1):
    draw.line([edge_pts[i], edge_pts[i+1]], fill=COLOR_VINE_TENDRIL, width=9)

# 5x Thorns along edge
for x_t in range(60, 1000, 140):
    py = y_edge + 12.0 * math.sin(x_t * 0.015)
    draw_thorn(x_t, py, 0, 1, 1, 0, t_len=38, t_base=15)
    draw_thorn(x_t + 70, py, 0, -1, 1, 0, t_len=34, t_base=13)

# 5x Leaf clusters along edge
for x_l in range(120, 1000, 220):
    py = y_edge + 12.0 * math.sin(x_l * 0.015)
    draw_leaf_cluster_5x(x_l, py, -math.pi * 0.5 + 0.3, sz=75)

# Hanging drop vine 5x
for drop_x in [300, 750]:
    drop_pts = [
        (drop_x, y_edge),
        (drop_x - 35, y_edge + 70),
        (drop_x - 10, y_edge + 140)
    ]
    # quadratic curve approx
    pts_curve = []
    for step in range(20):
        t = step / 19.0
        one_t = 1.0 - t
        px = one_t*one_t*drop_pts[0][0] + 2*one_t*t*drop_pts[1][0] + t*t*drop_pts[2][0]
        py = one_t*one_t*drop_pts[0][1] + 2*one_t*t*drop_pts[1][1] + t*t*drop_pts[2][1]
        pts_curve.append((px, py))
    for i in range(len(pts_curve)-1):
        draw.line([pts_curve[i], pts_curve[i+1]], fill=COLOR_VINE_STEM, width=14)
        draw.line([pts_curve[i], pts_curve[i+1]], fill=COLOR_VINE_TENDRIL, width=6)
    # Thorns on hanging drop
    draw_thorn(drop_pts[1][0], drop_pts[1][1], -1, 0, 0, 1, t_len=32, t_base=12)
    # Leaf cluster at end of drop
    draw_leaf_cluster_5x(drop_pts[2][0], drop_pts[2][1], math.pi * 0.5, sz=70)

# 2. Test 5x Plateau Creeping Vine Clump at (512, 200)
cx, cy = 512, 200
for b in range(3):
    ang = b * (2 * math.pi / 3) + 0.3
    blen = 210.0 # 5x bigger!
    curl = 0.35 if b % 2 == 0 else -0.35
    cp_x = -math.sin(ang)
    cp_y = math.cos(ang)
    mx = cx + math.cos(ang) * (blen * 0.5) + cp_x * (blen * curl)
    my = cy + math.sin(ang) * (blen * 0.5) + cp_y * (blen * curl)
    ex = cx + math.cos(ang + curl * 0.45) * blen
    ey = cy + math.sin(ang + curl * 0.45) * blen
    
    # Stem
    curve_pts = []
    for step in range(25):
        t = step / 24.0
        one_t = 1.0 - t
        px = one_t*one_t*cx + 2*one_t*t*mx + t*t*ex
        py = one_t*one_t*cy + 2*one_t*t*my + t*t*ey
        curve_pts.append((px, py))
    for i in range(len(curve_pts)-1):
        draw.line([curve_pts[i], curve_pts[i+1]], fill=COLOR_VINE_STEM, width=18)
    for i in range(len(curve_pts)-1):
        draw.line([curve_pts[i], curve_pts[i+1]], fill=COLOR_VINE_TENDRIL, width=8)
        
    # Thorns
    for t_val in [0.25, 0.58, 0.82]:
        one_t = 1.0 - t_val
        px = one_t*one_t*cx + 2*one_t*t*mx + t_val*t_val*ex
        py = one_t*one_t*cy + 2*one_t*t*my + t_val*t_val*ey
        dx = 2*one_t*(mx - cx) + 2*t_val*(ex - mx)
        dy = 2*one_t*(my - cy) + 2*t_val*(ey - my)
        l = math.hypot(dx, dy)
        tx_dir, ty_dir = dx/l, dy/l
        nx_dir, ny_dir = -ty_dir, tx_dir
        draw_thorn(px, py, nx_dir, ny_dir, tx_dir, ty_dir, t_len=40, t_base=15)
        
    # Leaves (2 pairs)
    for t_val in [0.42, 0.78]:
        one_t = 1.0 - t_val
        px = one_t*one_t*cx + 2*one_t*t*mx + t_val*t_val*ex
        py = one_t*one_t*cy + 2*one_t*t*my + t_val*t_val*ey
        dx = 2*one_t*(mx - cx) + 2*t_val*(ex - mx)
        dy = 2*one_t*(my - cy) + 2*t_val*(ey - my)
        tang = math.atan2(dy, dx)
        al = tang - 0.85
        ar = tang + 0.85
        llen = 78.0
        lw = 52.0
        draw_pointed_leaf(px, py, px + math.cos(al)*llen, py + math.sin(al)*llen, lw, stroke_w=6)
        draw_pointed_leaf(px, py, px + math.cos(ar)*llen, py + math.sin(ar)*llen, lw, stroke_w=6)
        
    # Tip leaf
    dx = 2*(ex - mx)
    dy = 2*(ey - my)
    tang = math.atan2(dy, dx)
    draw_pointed_leaf(ex, ey, ex + math.cos(tang)*70.0, ey + math.sin(tang)*70.0, 48.0, stroke_w=6)

img.save("C:/Users/admin/.gemini/antigravity/brain/e1bc1621-8e23-4a47-a2e0-be22ff1e3fff/test_5x_vines_preview.png")
print("Saved 5x vines preview!")
