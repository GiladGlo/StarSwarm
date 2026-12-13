// Render the actual procedural assets for art review, independent of gameplay.
#include "sprites.h"
#include "monsters.h"
#include "meteor3d.h"
#include "burst_lighting.h"
#include <future>
#include <cstring>
#include <cstdio>
#include <cstdint>

template <class Generate>
static std::vector<unsigned char> cpuPixels(Generate generate) {
    Image img{};
    spr::g_imgOut = &img;
    generate();
    spr::g_imgOut = nullptr;
    auto data = static_cast<unsigned char*>(img.data);
    std::vector<unsigned char> result(data, data + img.width * img.height * 4);
    UnloadImage(img);
    return result;
}

static bool verifyAssets() {
    // Regression: asset-loader workers must produce the same banked ships as
    // sequential generation; a shared roll variable corrupts unrelated workers.
    std::vector<std::vector<unsigned char>> reference;
    for (int i = 0; i < 9; ++i)
        reference.push_back(cpuPixels([=] { spr::playerShip(128, -30 + i * 7.5f); }));
    std::vector<std::future<std::vector<unsigned char>>> workers;
    for (int i = 0; i < 9; ++i)
        workers.push_back(std::async(std::launch::async, [=] {
            return cpuPixels([=] { spr::playerShip(128, -30 + i * 7.5f); });
        }));
    bool ok = true;
    for (int i = 0; i < 9; ++i) if (workers[i].get() != reference[i]) ok = false;
    std::printf("Parallel bank generation: %s\n", ok ? "PASS" : "FAIL");
    auto first = cpuPixels([] { spr::voidManta(128, 0); });
    auto last = cpuPixels([] { spr::voidManta(128, 1); });
    int maxDifference = 0;
    double difference = 0;
    for (size_t i = 0; i < first.size(); ++i) {
        int d = std::abs((int)first[i] - (int)last[i]);
        maxDifference = std::max(maxDifference, d); difference += d;
    }
    bool seamless = maxDifference <= 2 && difference / first.size() < 0.01;
    std::printf("Manta loop seam: %s (max channel difference %d)\n", seamless ? "PASS" : "FAIL", maxDifference);
    auto folded = cpuPixels([] { spr::voidManta(128, 0.5f); });
    bool animated = first != folded;
    std::printf("Manta wing deformation: %s\n", animated ? "PASS" : "FAIL");
    struct Creature { const char* name; std::function<Texture2D(int, float)> generate; };
    const Creature creatures[] = {
        { "Nova Urchin", spr::novaUrchin },
        { "Nebula Jelly", [](int n, float p) { return spr::nebulaJelly(n, p, false); } },
        { "Damaged Jelly", [](int n, float p) { return spr::nebulaJelly(n, p, true); } },
        { "Comet Imp", spr::cometImp }, { "Asteroid Brute", spr::asteroidBrute },
        { "Cosmic Leviathan", [](int n, float p) { return spr::cosmicLeviathan(n, p); } },
        { "Leviathan Spawn", spr::leviathanSpawn }
    };
    for (const auto& creature : creatures) {
        auto start = cpuPixels([&] { creature.generate(96, 0); });
        auto end = cpuPixels([&] { creature.generate(96, 1); });
        auto middle = cpuPixels([&] { creature.generate(96, 0.375f); });
        int maximum = 0; double total = 0;
        bool visible = false;
        for (size_t i = 0; i < start.size(); ++i) {
            int delta = std::abs((int)start[i] - (int)end[i]);
            maximum = std::max(maximum, delta); total += delta;
            if (i % 4 == 3 && start[i] > 128) visible = true;
        }
        bool passes = maximum <= 2 && total / start.size() < 0.01 && start != middle && visible;
        std::printf("%s loop / motion / coverage: %s (max %d, mean %.5f)\n",
            creature.name, passes ? "PASS" : "FAIL", maximum, total / start.size());
        ok = ok && passes;
    }
    std::vector<unsigned char> darkMask, glowingMask;
    spr::Part hull{ [](Vector2 p) { return spr::sdCircle(p, { 0, 0 }, 0.5f); }, spr::rgb(60, 180, 230) };
    auto dark = cpuPixels([&] { spr::render(128, { hull }, spr::rgb(60, 180, 230), &darkMask); });
    hull.emis = 2;
    auto glowing = cpuPixels([&] { spr::render(128, { hull }, spr::rgb(60, 180, 230), &glowingMask); });
    bool stableCollision = darkMask == glowingMask && dark != glowing;
    std::printf("Hull collision independent of glow: %s\n", stableCollision ? "PASS" : "FAIL");
    ok = ok && stableCollision;
    return ok && seamless && animated;
}

static bool verifyLighting() {
    lighting::BurstLights lights;
    lights.add({ 0, 0 }, 100, 0.5f, WHITE);
    lights.add({ 5, 0 }, 200, 1, WHITE);
    bool merged = lights.count == 1 && lights.sources[0].radius == 200;
    for (int i = 0; i < 10; ++i) lights.add({ 1000.0f + i * 100, 0 }, 400, 2, WHITE);
    bool bounded = lights.count == 4;
    for (int i = 0; i < lights.count; ++i)
        bounded = bounded && lights.sources[i].radius <= 240 && lights.sources[i].strength <= 1;
    std::printf("Burst grouping / four-light budget: %s\n", merged && bounded ? "PASS" : "FAIL");
    lights.clear(); lights.load();
    if (!lights.shader.id) return false;
    lights.add({ 260, 310 }, 240, 1, Color{ 255, 140, 60, 255 });
    lights.prepare(Camera2D{ { 0, 0 }, { 0, 0 }, 0, 1 });
    Texture2D ship = spr::playerShip(256);
    RenderTexture2D canvas = LoadRenderTexture(1200, 700);
    auto capture = [&](bool lit) {
        BeginTextureMode(canvas); ClearBackground(BLANK);
        lights.active = lit;
        bool active = lights.begin();
        for (float x : { 300.0f, 900.0f })
            DrawTexturePro(ship, { 0, 0, 256, 256 }, { x, 350, 256, 256 }, { 128, 128 }, 0, WHITE);
        if (active) EndShaderMode();
        EndTextureMode();
        Image img = LoadImageFromTexture(canvas.texture); ImageFlipVertical(&img);
        return img;
    };
    Image dark = capture(false), lit = capture(true);
    Color* a = LoadImageColors(dark); Color* b = LoadImageColors(lit);
    int nearChanges = 0, farChanges = 0, alphaChanges = 0;
    double redGain = 0, blueGain = 0;
    for (int y = 0; y < 700; ++y) for (int x = 0; x < 1200; ++x) {
        int p = y * 1200 + x;
        if (a[p].a != b[p].a) ++alphaChanges;
        bool changed = a[p].r != b[p].r || a[p].g != b[p].g || a[p].b != b[p].b;
        if (x < 600 && changed) {
            ++nearChanges; redGain += (int)b[p].r - a[p].r; blueGain += (int)b[p].b - a[p].b;
        }
        if (x >= 600 && changed) ++farChanges;
    }
    bool responsive = nearChanges > 100 && redGain > blueGain && farChanges == 0 && alphaChanges == 0;
    std::printf("Directional warm light / range / alpha: %s (near=%d far=%d alpha=%d red gain=%.0f blue gain=%.0f)\n",
        responsive ? "PASS" : "FAIL", nearChanges, farChanges, alphaChanges, redGain, blueGain);
    UnloadImageColors(a); UnloadImageColors(b); UnloadImage(dark); UnloadImage(lit);
    UnloadRenderTexture(canvas); UnloadTexture(ship); lights.unload();
    return merged && bounded && responsive;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--verify") == 0) return verifyAssets() ? 0 : 1;
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(1200, 700, "Star Swarm - Fleet study");
    if (argc > 1 && std::strcmp(argv[1], "--verify-lighting") == 0) {
        bool valid = verifyLighting(); CloseWindow(); return valid ? 0 : 1;
    }
    if (argc > 1 && (std::strcmp(argv[1], "--industrial") == 0 || std::strcmp(argv[1], "--verify-industrial") == 0)) {
        bool verify = std::strcmp(argv[1], "--verify-industrial") == 0, valid = true;
        Texture2D bosses[10], rocks[7];
        for (int i = 0; i < 10; ++i) {
            std::vector<unsigned char> mask;
            bosses[i] = spr::bossShip(i, 256, &mask);
            uint64_t signature = 14695981039346656037ULL;
            int covered = 0;
            for (auto pixel : mask) { signature = (signature ^ pixel) * 1099511628211ULL; if (pixel) ++covered; }
            bool present = mask.size() == 256 * 256 && covered > 1000;
            valid = valid && present;
            std::printf("Boss %d mask: %s %016llx (%d pixels)\n", i, present ? "PASS" : "FAIL",
                (unsigned long long)signature, covered);
        }
        for (int i = 0; i < 7; ++i) {
            rocks[i] = m3d::atlas(i);
            Image atlas = LoadImageFromTexture(rocks[i]);
            Color* pixels = LoadImageColors(atlas);
            int minCoverage = m3d::CELL * m3d::CELL;
            bool moving = false;
            for (int f = 0; f < m3d::FRAMES; ++f) {
                int covered = 0;
                Rectangle rect = m3d::frameRect(f);
                for (int y = 0; y < m3d::CELL; ++y) for (int x = 0; x < m3d::CELL; ++x) {
                    Color c = pixels[((int)rect.y + y) * atlas.width + (int)rect.x + x];
                    if (c.a > 128) ++covered;
                    if (f == 16) {
                        Color first = pixels[y * atlas.width + x];
                        if (c.r != first.r || c.g != first.g || c.b != first.b || c.a != first.a) moving = true;
                    }
                }
                minCoverage = std::min(minCoverage, covered);
            }
            bool present = minCoverage > 1000 && moving;
            valid = valid && present;
            std::printf("Meteor %d all-frame coverage / tumble: %s (min %d pixels)\n", i, present ? "PASS" : "FAIL", minCoverage);
            UnloadImageColors(pixels); UnloadImage(atlas);
        }
        Texture2D outpost = spr::miningOutpost(384);
        if (!verify) {
            RenderTexture2D canvas = LoadRenderTexture(1200, 900);
            BeginTextureMode(canvas);
            ClearBackground(Color{ 5, 11, 22, 255 });
            DrawText("STAR SWARM  /  CAPITAL SHIPS & MINING", 30, 22, 26, Color{ 128, 222, 240, 255 });
            for (int i = 0; i < 10; ++i) {
                float x = 120.0f + (i % 5) * 240, y = 170.0f + (i / 5) * 250;
                DrawTexturePro(bosses[i], { 0, 0, 256, 256 }, { x, y, 222, 222 }, { 111, 111 }, 0, WHITE);
                const char* name = spr::bossDesigns()[i].name;
                DrawText(name, (int)x - MeasureText(name, 16) / 2, (int)y + 112, 16, LIGHTGRAY);
            }
            DrawLine(30, 565, 1170, 565, Color{ 51, 76, 98, 255 });
            for (int i = 0; i < 7; ++i) {
                float x = 84.0f + i * 172;
                m3d::draw(rocks[i], 40, { x, 665 }, 150, 0, WHITE, false);
                m3d::draw(rocks[i], 130, { x, 800 }, 110, 0, WHITE, false);
                DrawText(i == 6 ? "VOLATILE" : TextFormat("ROCK %d", i + 1), (int)x - 40, 737, 16, LIGHTGRAY);
            }
            // The last row's center rock carries the actual mining overlay.
            DrawTexturePro(outpost, { 0, 0, 384, 384 }, { 600, 800, 110, 110 }, { 55, 55 }, 0, WHITE);
            EndTextureMode();
            Image sheet = LoadImageFromTexture(canvas.texture); ImageFlipVertical(&sheet);
            valid = ExportImage(sheet, argc > 2 ? argv[2] : "industrial-study.png") && valid;
            UnloadImage(sheet); UnloadRenderTexture(canvas);
        }
        for (auto texture : bosses) UnloadTexture(texture);
        for (auto texture : rocks) UnloadTexture(texture);
        UnloadTexture(outpost);
        CloseWindow();
        return valid ? 0 : 1;
    }
    if (argc > 1 && std::strcmp(argv[1], "--creatures") == 0) {
        Texture2D creatures[] = { spr::novaUrchin(384, 0.125f), spr::voidManta(384, 0.125f),
            spr::nebulaJelly(384, 0.125f, false), spr::nebulaJelly(384, 0.125f, true),
            spr::cometImp(384, 0.125f), spr::asteroidBrute(384, 0.125f),
            spr::cosmicLeviathan(384, 0.125f), spr::leviathanSpawn(384, 0.125f) };
        const char* names[] = { "NOVA URCHIN", "VOID MANTA", "NEBULA JELLY", "DAMAGED JELLY",
            "COMET IMP", "ASTEROID BRUTE", "COSMIC LEVIATHAN", "LEVIATHAN SPAWN" };
        RenderTexture2D canvas = LoadRenderTexture(1200, 700);
        BeginTextureMode(canvas);
        ClearBackground(Color{ 5, 11, 22, 255 });
        DrawText("STAR SWARM  /  CREATURE STUDY", 30, 24, 26, Color{ 128, 222, 240, 255 });
        for (int i = 0; i < 8; ++i) {
            float x = 150.0f + (i % 4) * 300, y = 195.0f + (i / 4) * 310;
            DrawTexturePro(creatures[i], { 0, 0, 384, 384 }, { x, y, 240, 240 }, { 120, 120 }, 0, WHITE);
            DrawText(names[i], (int)x - MeasureText(names[i], 16) / 2, (int)y + 125, 16, LIGHTGRAY);
            // Also show the silhouette at a representative small gameplay size.
            DrawTexturePro(creatures[i], { 0, 0, 384, 384 }, { x, y + 168, 42, 42 }, { 21, 21 }, 0, WHITE);
        }
        EndTextureMode();
        Image sheet = LoadImageFromTexture(canvas.texture);
        ImageFlipVertical(&sheet);
        bool exported = ExportImage(sheet, argc > 2 ? argv[2] : "creature-study.png");
        UnloadImage(sheet);
        UnloadRenderTexture(canvas);
        for (auto texture : creatures) UnloadTexture(texture);
        CloseWindow();
        return exported ? 0 : 1;
    }
    Texture2D ships[3], manta[4];
    for (int i = 0; i < 3; ++i) ships[i] = spr::playerShip(512, (i - 1) * 25.0f);
    for (int i = 0; i < 4; ++i) manta[i] = spr::voidManta(512, i * 0.25f);
    RenderTexture2D canvas = LoadRenderTexture(1200, 700);
    BeginTextureMode(canvas);
    ClearBackground(Color{ 5, 11, 22, 255 });
    DrawText("STAR SWARM  /  FLEET STUDY", 36, 25, 26, Color{ 128, 222, 240, 255 });
    DrawText("PLAYER INTERCEPTOR", 36, 76, 19, Color{ 217, 230, 239, 255 });
    DrawText("BANK LEFT", 186, 329, 16, GRAY);
    DrawText("LEVEL", 566, 329, 16, GRAY);
    DrawText("BANK RIGHT", 926, 329, 16, GRAY);
    for (int i = 0; i < 3; ++i)
        DrawTexturePro(ships[i], { 0, 0, 512, 512 }, { 230.0f + i * 370, 215, 220, 220 }, { 110, 110 }, 0, WHITE);
    DrawLine(36, 374, 1164, 374, Color{ 51, 76, 98, 255 });
    DrawText("VOID MANTA  /  WING CYCLE", 36, 400, 19, Color{ 217, 230, 239, 255 });
    for (int i = 0; i < 4; ++i)
        DrawTexturePro(manta[i], { 0, 0, 512, 512 }, { 165.0f + i * 290, 552, 240, 240 }, { 120, 120 }, 0, WHITE);
    EndTextureMode();
    Image sheet = LoadImageFromTexture(canvas.texture);
    ImageFlipVertical(&sheet);
    bool ok = ExportImage(sheet, argc > 1 ? argv[1] : "fleet-study.png");
    UnloadImage(sheet);
    UnloadRenderTexture(canvas);
    for (auto t : ships) UnloadTexture(t);
    for (auto t : manta) UnloadTexture(t);
    CloseWindow();
    return ok ? 0 : 1;
}
