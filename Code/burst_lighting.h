#pragma once
#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include <algorithm>
#include <cmath>
#include <string>

// Bounded, short-lived surface illumination over the baked sprite lighting.
// A convex surface inferred from UVs provides a cheap directional response;
// detailed armor shadows and material highlights remain in the generated art.
namespace lighting {
#ifdef __ANDROID__
inline constexpr const char* HEADER = "#version 300 es\nprecision highp float;\n";
#else
inline constexpr const char* HEADER = "#version 330\n";
#endif
inline const char* BODY = R"(
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec2 viewport;
uniform int lightCount;
uniform vec4 lightData[4];
uniform vec3 lightColor[4];
void main() {
    vec4 base = texture(texture0, fragTexCoord) * colDiffuse * fragColor;
    vec2 pixel = vec2(gl_FragCoord.x, viewport.y - gl_FragCoord.y);
    // UV derivatives follow banked/rotated/stretched sprites without per-object uniforms.
    vec2 axisX = normalize(vec2(dFdx(fragTexCoord.x), -dFdy(fragTexCoord.x)) + vec2(1e-8));
    vec2 axisY = normalize(vec2(dFdx(fragTexCoord.y), -dFdy(fragTexCoord.y)) + vec2(1e-8));
    vec2 q = (fragTexCoord - 0.5) * 1.5;
    vec3 normal = normalize(vec3(axisX * q.x + axisY * q.y, 0.8));
    vec3 illumination = vec3(0.0);
    for (int i = 0; i < 4; ++i) {
        if (i < lightCount) {
            vec2 delta = lightData[i].xy - pixel;
            float radius = lightData[i].z;
            float falloff = max(0.0, 1.0 - length(delta) / radius);
            vec3 direction = normalize(vec3(delta, radius * 0.40));
            float facing = max(dot(normal, direction), 0.0);
            illumination += lightColor[i] * lightData[i].w * falloff * falloff * (0.12 + facing * 0.88);
        }
    }
    // Preserve the baked surface detail, bright reactor colors, and silhouette alpha.
    vec3 response = clamp(illumination * (0.30 + base.rgb * 0.55), 0.0, 0.55);
    response *= smoothstep(0.08, 0.65, base.a);
    finalColor = vec4(base.rgb + (1.0 - base.rgb) * response, base.a);
}
)";

struct BurstLights {
    struct Source { Vector2 pos; float radius = 1, strength = 0; Color color = WHITE; };
    Source sources[4]{};
    int count = 0;
    bool active = false, disabled = false;
    Shader shader{};
    int viewportLoc = -1, countLoc = -1, dataLoc = -1, colorLoc = -1;
    void load() {
        std::string code = std::string(HEADER) + BODY;
        shader = LoadShaderFromMemory(nullptr, code.c_str());
        if (shader.id == rlGetShaderIdDefault()) shader = {};
        if (!shader.id) { TraceLog(LOG_WARNING, "Burst lighting unavailable; using baked sprite lighting"); return; }
        viewportLoc = GetShaderLocation(shader, "viewport");
        countLoc = GetShaderLocation(shader, "lightCount");
        dataLoc = GetShaderLocation(shader, "lightData[0]");
        colorLoc = GetShaderLocation(shader, "lightColor[0]");
        TraceLog(LOG_INFO, "BURST_LIGHTING: surface shader ready");
    }
    void unload() { if (shader.id) UnloadShader(shader); shader = {}; }
    void clear() { count = 0; active = false; }
    void add(Vector2 pos, float radius, float strength, Color color) {
        if (radius <= 0 || strength <= 0) return;
        Source next{ pos, std::clamp(radius, 24.0f, 240.0f), std::clamp(strength, 0.0f, 1.0f), color };
        auto score = [](const Source& s) { return s.radius * s.strength; };
        for (int i = 0; i < count; ++i) if (Vector2Distance(sources[i].pos, pos) < 20) {
            if (score(next) > score(sources[i])) sources[i] = next;
            return;
        }
        if (count < 4) sources[count++] = next;
        else {
            int weakest = 0;
            for (int i = 1; i < count; ++i) if (score(sources[i]) < score(sources[weakest])) weakest = i;
            if (score(next) > score(sources[weakest])) sources[weakest] = next;
        }
    }
    void prepare(Camera2D camera) {
        if (!shader.id || !count || disabled) return;
        float viewport[2]{ (float)GetRenderWidth(), (float)GetRenderHeight() };
        Vector2 dpi{ viewport[0] / GetScreenWidth(), viewport[1] / GetScreenHeight() };
        float data[16]{}, colors[12]{};
        for (int i = 0; i < count; ++i) {
            const Source& s = sources[i];
            Vector2 pixel = Vector2Multiply(GetWorldToScreen2D(s.pos, camera), dpi);
            data[i * 4] = pixel.x; data[i * 4 + 1] = pixel.y;
            data[i * 4 + 2] = s.radius * camera.zoom * (dpi.x + dpi.y) * 0.5f;
            data[i * 4 + 3] = s.strength;
            colors[i * 3] = s.color.r / 255.f; colors[i * 3 + 1] = s.color.g / 255.f; colors[i * 3 + 2] = s.color.b / 255.f;
        }
        SetShaderValue(shader, viewportLoc, viewport, SHADER_UNIFORM_VEC2);
        SetShaderValue(shader, countLoc, &count, SHADER_UNIFORM_INT);
        SetShaderValueV(shader, dataLoc, data, SHADER_UNIFORM_VEC4, 4);
        SetShaderValueV(shader, colorLoc, colors, SHADER_UNIFORM_VEC3, 4);
    }
    bool begin() const {
        if (!active || !shader.id || !count || disabled) return false;
        BeginShaderMode(shader); return true;
    }
    bool affects(Vector2 center, float radius) const {
        if (!active || disabled || !shader.id) return false;
        for (int i = 0; i < count; ++i) {
            float reach = sources[i].radius + radius;
            if (Vector2LengthSqr(Vector2Subtract(sources[i].pos, center)) < reach * reach) return true;
        }
        return false;
    }
};
}
