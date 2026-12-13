#pragma once
// Lightweight, resolution-independent presentation. No random calls: rendering
// must never change the gameplay RNG (including seeded bot runs).
namespace visual {
inline constexpr Color ice{ 116, 223, 244, 255 };
inline constexpr Color muted{ 132, 157, 180, 255 };

// The caller owns blend mode. Direction is normalized; tails point away from travel.
inline void energyWake(Vector2 pos, Vector2 direction, float length, float width, Color color) {
    Vector2 normal{ -direction.y, direction.x };
    Vector2 left = Vector2Subtract(pos, Vector2Scale(normal, width));
    Vector2 right = Vector2Add(pos, Vector2Scale(normal, width));
    Vector2 tail = Vector2Subtract(pos, Vector2Scale(direction, length));
    DrawTriangle(left, tail, right, color);
}

inline void shieldMesh(Vector2 pos, float radius, float time, float opacity) {
    // Project a tangent-plane honeycomb onto a hemisphere. Cell spacing compresses
    // toward the rim and every vertex stays inside the shield, including at startup.
    auto project = [=](Vector2 q) {
        float factor = radius / sqrtf(radius * radius + Vector2LengthSqr(q));
        return Vector2Add(pos, Vector2Scale(q, factor));
    };
    const float cell = radius * 0.30f;
    float scroll = fmodf(time * radius * 0.08f, cell * 1.732f);
    for (int col = -4; col <= 4; ++col) for (int row = -4; row <= 4; ++row) {
        Vector2 center{ col * cell * 1.5f, row * cell * 1.732f + (col & 1) * cell * 0.866f - scroll };
        for (int edge = 0; edge < 3; ++edge) {
            float a = edge * PI / 3, b = (edge + 1) * PI / 3;
            Vector2 p0 = project(Vector2Add(center, { cosf(a) * cell, sinf(a) * cell }));
            Vector2 p1 = project(Vector2Add(center, { cosf(b) * cell, sinf(b) * cell }));
            float rim = Vector2Distance(p0, pos) / radius;
            float scan = 0.5f + 0.5f * sinf(time * 2.2f - rim * 9);
            unsigned char alpha = (unsigned char)(opacity * (12 + 54 * rim * rim * rim + 9 * scan));
            DrawLineEx(p0, p1, 0.65f, Color{ 92, 195, 237, alpha });
        }
    }
}

inline void panel(Rectangle r, Color accent = ice, float opacity = 1) {
    auto fade = [=](Color c) { c.a = (unsigned char)(c.a * spr::sat(opacity)); return c; };
    DrawRectangleRounded({ r.x + 3, r.y + 5, r.width, r.height }, 0.08f, 8, fade(Color{ 0, 0, 8, 95 }));
    DrawRectangleRounded(r, 0.08f, 8, fade(Color{ 7, 16, 29, 238 }));
    DrawRectangleRoundedLinesEx(r, 0.08f, 8, 1, fade(Color{ 65, 101, 126, 150 }));
    DrawLineEx({ r.x + 14, r.y + 1 }, { r.x + r.width - 14, r.y + 1 }, 1, fade(Color{ accent.r, accent.g, accent.b, 130 }));
}

inline void meter(Rectangle r, float value, Color accent, int segments = 0) {
    float filled = (r.width - 2) * spr::sat(value);
    DrawRectangleRec(r, Color{ 16, 29, 42, 245 });
    if (filled > 0) {
        DrawRectangleRec({ r.x + 1, r.y + 1, filled, r.height - 2 }, accent);
        DrawRectangleRec({ r.x + 1, r.y + 1, filled, 1 }, Color{ 230, 247, 255, 90 });
    }
    for (int i = 1; i < segments; ++i) {
        float x = r.x + r.width * i / segments;
        DrawLineEx({ x, r.y + 1 }, { x, r.y + r.height - 1 }, 1, Color{ 5, 13, 24, 160 });
    }
    DrawRectangleLinesEx(r, 1, Color{ 67, 101, 122, 160 });
}

inline void backgroundNebula(float time, const Theme& theme, float band) {
    // One shared transform keeps the playfield and tall-screen extensions aligned.
    // Overscan covers the corners throughout the gentle two-degree rotation.
    float margin = 24 + (H + band * 2) * 0.04f;
    float width = W + margin * 2, height = H + (band + margin) * 2;
    float scroll = fmodf(time * 2.0f, (float)H);
    float u = gfx.nebula.width / (float)W, v = gfx.nebula.height / (float)H;
    Rectangle source{ -margin * u, (-band - margin - scroll) * v, width * u, height * v };
    Color tint = theme.neb;
    tint.a = (unsigned char)(tint.a * 0.50f);
    DrawTexturePro(gfx.nebula, source, { W / 2.0f, H / 2.0f, width, height },
        { width / 2, height / 2 }, 2.0f * sinf(time * 0.025f), tint);
}

inline void atmosphere(float time, const Theme& theme, float visibility) {
    BeginBlendMode(BLEND_ADDITIVE);
    // Wide, almost imperceptibly moving light volumes behind the combat plane.
    Color cool{ 45, 118, 176, (unsigned char)(14 * visibility) };
    Color warm{ theme.neb.r, (unsigned char)(theme.neb.g / 2), theme.neb.b, (unsigned char)(8 * visibility) };
    drawGlow({ 75 + 35 * sinf(time * 0.035f), 230 }, 330, cool);
    drawGlow({ 530, 520 + 40 * cosf(time * 0.026f) }, 310, warm);
    // Far dust: stable hashes, slow parallax, and subdued alpha keep shots legible.
    for (int i = 0; i < 72; ++i) {
        float seed = (float)i;
        float depth = spr::hash2(seed + 9, 31);
        float x = spr::hash2(seed, 17) * W;
        float y = fmodf(spr::hash2(seed, 63) * H + time * (2 + depth * 7), (float)H);
        DrawCircleV({ x, y }, 0.45f + depth * 0.45f,
                    Color{ 130, 175, 205, (unsigned char)((22 + depth * 30) * visibility) });
    }
    EndBlendMode();
    // Peripheral falloff focuses attention without darkening the central arena.
    DrawRectangleGradientH(0, 0, 65, H, Color{ 0, 3, 12, 115 }, BLANK);
    DrawRectangleGradientH(W - 65, 0, 65, H, BLANK, Color{ 0, 3, 12, 115 });
}

inline void shockwave(Vector2 pos, float radius, float progress, Color col) {
    float fade = 1 - progress, r = std::max(0.1f, radius * progress);
    DrawRing(pos, r, r + 1 + 2 * fade, 0, 360, 64,
             Color{ col.r, col.g, col.b, (unsigned char)(175 * fade * fade) });
    DrawRing(pos, r * 0.88f, r * 0.88f + 0.8f, 0, 360, 64,
             Color{ 215, 237, 255, (unsigned char)(90 * fade * fade) });
    if (progress < 0.25f) {
        float a = (1 - progress * 4) * 120;
        DrawLineEx({ pos.x - radius * 0.65f, pos.y }, { pos.x + radius * 0.65f, pos.y },
                   1.2f, Color{ col.r, col.g, col.b, (unsigned char)a });
    }
}
}
