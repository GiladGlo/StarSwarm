#pragma once
// Lightweight, resolution-independent presentation. No random calls: rendering
// must never change the gameplay RNG (including seeded bot runs).
namespace visual {
inline constexpr Color ice{ 116, 223, 244, 255 };
inline constexpr Color muted{ 132, 157, 180, 255 };

inline void panel(Rectangle r, Color accent = ice) {
    DrawRectangleRounded({ r.x + 3, r.y + 5, r.width, r.height }, 0.12f, 8, Color{ 0, 0, 8, 95 });
    DrawRectangleRounded(r, 0.12f, 8, Color{ 7, 16, 29, 238 });
    DrawRectangleRoundedLinesEx(r, 0.12f, 8, 1, Color{ 65, 101, 126, 150 });
    DrawLineEx({ r.x + 14, r.y + 1 }, { r.x + r.width - 14, r.y + 1 }, 1, Color{ accent.r, accent.g, accent.b, 130 });
    DrawRectangleV({ r.x + 14, r.y + r.height - 3 }, { 24, 1 }, accent);
}

inline void atmosphere(float time, const Theme& theme, float visibility) {
    BeginBlendMode(BLEND_ADDITIVE);
    // Wide, almost imperceptibly moving light volumes behind the combat plane.
    Color cool{ 45, 118, 176, (unsigned char)(22 * visibility) };
    Color warm{ theme.neb.r, (unsigned char)(theme.neb.g / 2), theme.neb.b, (unsigned char)(12 * visibility) };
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
