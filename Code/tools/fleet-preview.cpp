// Render the actual procedural assets for art review, independent of gameplay.
#include "sprites.h"
#include "monsters.h"
#include <future>
#include <cstring>
#include <cstdio>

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
    return ok && seamless && animated;
}

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "--verify") == 0) return verifyAssets() ? 0 : 1;
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_HIDDEN);
    InitWindow(1200, 700, "Star Swarm - Fleet study");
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
