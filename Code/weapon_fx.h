#pragma once
// Weapon presentation only. Call inside the additive light pass; no gameplay RNG.
namespace visual {
inline void ellipseArc(Vector2 center, float rx, float ry, float tilt, float start, float span,
                       float width, Color color, int segments = 24) {
    float cs = cosf(tilt), sn = sinf(tilt);
    auto point = [&](float a) {
        float x = cosf(a) * rx, y = sinf(a) * ry;
        return Vector2{ center.x + x * cs - y * sn, center.y + x * sn + y * cs };
    };
    Vector2 previous = point(start);
    for (int i = 1; i <= segments; ++i) {
        Vector2 next = point(start + span * i / segments);
        DrawLineEx(previous, next, width, color); previous = next;
    }
}

// Deterministic layers only: wake length follows actual travel since launch.
inline void photon(Vector2 pos, Vector2 direction, float age, float time, int level, float speed) {
    float pulse = 0.96f + 0.04f * sinf(time * 27 + age * 9);
    float radius = (4.4f + level * 0.25f) * pulse;
    Vector2 normal{ -direction.y, direction.x };
    float travel = age * speed;
    float flow = fmodf(age * 30, 8.0f);
    for (int k = 0; k < 7; ++k) {
        float distance = 12 + k * 8.5f + flow;
        if (distance >= travel) continue; // never draw a wake behind the launch point
        float fade = (1 - k / 8.0f) * (0.86f + 0.14f * sinf(time * 31 + k * 2.3f));
        float length = std::min(travel - distance, 6.5f - k * 0.55f);
        float drift = sinf(age * 17 - k * 1.9f) * (0.6f + k * 0.16f);
        Vector2 head = Vector2Add(Vector2Subtract(pos, Vector2Scale(direction, distance)), Vector2Scale(normal, drift));
        Color warm = ColorLerp(Color{ 255, 220, 64, 255 }, Color{ 255, 57, 24, 255 }, k / 6.0f);
        drawGlow(head, 2.6f - k * 0.15f, Color{ warm.r, warm.g, warm.b, (unsigned char)(65 * fade) });
        energyWake(head, direction, length, (1.15f - k * 0.09f) * pulse,
            Color{ warm.r, warm.g, warm.b, (unsigned char)(205 * fade) });
        if (k < 3) DrawLineEx(head, Vector2Subtract(head, Vector2Scale(direction, length * 0.45f)),
            0.55f, Color{ 255, 244, 165, (unsigned char)(140 * fade) });
    }

    // Red outer light, golden inner light and a dominant round white-hot center.
    drawGlow(pos, 21 * pulse + level, Color{ 255, 45, 22, 95 });
    drawGlow(pos, 11 * pulse + level * 0.3f, Color{ 255, 204, 45, 175 });
    float phase = age * 4.5f + time * 0.5f + pos.x * 0.007f;
    for (int k = 0; k < 12; ++k) {
        float angle = phase + k * PI / 6;
        Vector2 ray{ cosf(angle), sinf(angle) };
        Vector2 inward = Vector2Scale(ray, -1);
        float flicker = 0.90f + 0.10f * sinf(time * 21 + k * 2.7f);
        float reach = radius * (k % 3 == 0 ? 3.8f : 2.5f) * flicker;
        Vector2 root = Vector2Add(pos, Vector2Scale(ray, radius * 0.45f));
        energyWake(root, inward, reach, 1.05f + level * 0.06f, Color{ 255, 48, 24, 115 });
        energyWake(root, inward, reach * 0.70f, 0.48f + level * 0.035f, Color{ 255, 220, 61, 205 });
    }
    DrawCircleV(pos, radius, Color{ 255, 162, 36, 235 });
    DrawCircleV(pos, radius * 0.76f, Color{ 255, 231, 112, 250 });
    DrawCircleV(pos, radius * 0.53f, Color{ 255, 253, 229, 255 });
}
inline void ionOrb(Vector2 pos, float age, float time, int level) {
    float radius = 8.0f + level * 1.0f;
    drawGlow(pos, 25.0f + level, Color{ 127, 62, 223, 125 });
    drawGlow(pos, 11, Color{ 178, 112, 244, 185 });
    DrawCircleV(pos, 4.2f, Color{ 145, 89, 222, 235 });
    DrawCircleV({ pos.x - 0.9f, pos.y - 0.8f }, 2.0f, Color{ 239, 216, 255, 245 });
    int orbits = level >= 2 ? 3 : 2;
    for (int i = 0; i < orbits; ++i) {
        float tilt = i * PI / orbits + sinf(time * 1.4f + age) * 0.28f;
        float phase = age * (4.0f + i * 0.6f) + i * 2.1f;
        Color col = i & 1 ? Color{ 115, 192, 255, 155 } : Color{ 207, 137, 255, 185 };
        ellipseArc(pos, radius, radius * 0.45f, tilt, phase, PI * 1.65f, 0.8f + level * 0.1f, col);
        float x = cosf(phase) * radius, y = sinf(phase) * radius * 0.45f;
        Vector2 node{ pos.x + x * cosf(tilt) - y * sinf(tilt), pos.y + x * sinf(tilt) + y * cosf(tilt) };
        drawGlow(node, 2.5f, Color{ col.r, col.g, col.b, 125 });
        DrawCircleV(node, 0.85f, Color{ 228, 219, 255, 230 });
    }
}

inline void impactCorona(Vector2 pos, float progress, float radius, int level, Color color, bool electric) {
    float fade = 1 - spr::sat(progress);
    float r = radius * (0.25f + progress * 0.75f);
    Color edge{ color.r, color.g, color.b, (unsigned char)(160 * fade * fade) };
    ellipseArc(pos, r, r * (electric ? 0.75f : 0.40f), progress * (electric ? 1.5f : 0.4f),
        0, 2 * PI, 0.8f + fade * 0.7f, edge, 32);
    for (int k = 0; k < 4 + level; ++k) {
        float a = k * 2 * PI / (4 + level) + progress * 1.8f;
        Vector2 dir{ cosf(a), sinf(a) };
        Vector2 inner = Vector2Add(pos, Vector2Scale(dir, r * 0.6f));
        Vector2 outer = Vector2Add(pos, Vector2Scale(dir, r * (electric ? 1.15f : 1.0f)));
        DrawLineEx(inner, outer, 0.8f, edge);
    }
    drawGlow(pos, radius * 0.35f * fade, Color{ color.r, color.g, color.b, (unsigned char)(180 * fade) });
}

inline void pulseBeam(Vector2 muzzle, float top, float contact, float width, float heat, int level, float time) {
    float length = std::max(0.0f, muzzle.y - top);
    if (length <= 0) return;
    DrawLineEx(muzzle, { muzzle.x, top }, width * 2.8f, Color{ 38, 149, 239, 28 });
    DrawLineEx(muzzle, { muzzle.x, top }, width, Color{ 48, 183, 235, 145 });
    DrawLineEx(muzzle, { muzzle.x, top }, width * 0.24f, Color{ 199, 247, 255, 225 });
    for (int strand = 0; strand < 2; ++strand) {
        Vector2 previous{ muzzle.x + sinf(-time * 24 + strand * PI) * width * 0.42f, muzzle.y };
        for (float d = 16; d < length + 16; d += 16) {
            float distance = std::min(d, length);
            float phase = distance * 0.075f - time * 24 + strand * PI;
            Vector2 next{ muzzle.x + sinf(phase) * width * 0.42f, muzzle.y - distance };
            DrawLineEx(previous, next, 0.8f + level * 0.12f,
                strand ? Color{ 107, 221, 255, 165 } : Color{ 116, 251, 236, 145 });
            previous = next;
        }
    }
    float spacing = 155 - level * 12.0f;
    for (float d = fmodf(time * 650, spacing); d < length; d += spacing) {
        float end = std::min(length, d + 13 + level);
        DrawLineEx({ muzzle.x, muzzle.y - d }, { muzzle.x, muzzle.y - end }, width * 0.38f,
            Color{ 215, 251, 255, (unsigned char)(110 + level * 20) });
    }
    Color collar = ColorLerp(Color{ 70, 220, 255, 185 }, Color{ 255, 148, 84, 185 }, heat * heat);
    drawGlow(muzzle, width * 2.1f, collar);
    ellipseArc(muzzle, width * 1.3f, width * 0.5f, 0, time * 4, PI * 1.6f, 0.8f, Color{ 146, 232, 255, 170 });
    if (contact > 0) {
        Vector2 at{ muzzle.x, contact };
        drawGlow(at, width * 2.5f, Color{ 94, 219, 255, 170 });
        ellipseArc(at, width * (1.2f + level * 0.12f), width * 0.8f, time * 2,
            time * 6, PI * 1.55f, 1, Color{ 169, 240, 255, 190 });
        for (int k = 0; k < 3 + level; ++k) {
            float a = time * 4 + k * 2 * PI / (3 + level);
            float r = width * (1.7f + 0.2f * sinf(time * 21 + k));
            Vector2 dir{ cosf(a), sinf(a) };
            DrawLineEx(Vector2Add(at, Vector2Scale(dir, r * 0.55f)), Vector2Add(at, Vector2Scale(dir, r)),
                0.75f, Color{ 117, 226, 250, 150 });
        }
    }
}
}
