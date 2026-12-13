// Screenshot fixtures and profiling; normal play is a no-op through this API.
#include "selftest.h"
#include "game.h"
#include "rlgl.h"

// raylib 5.5's TakeScreenshot multiplies Windows framebuffer size by monitor
// scaling a second time. Read the actual render dimensions for visual checks.
static void captureFrame(const char* path) {
    Image frame{ rlReadScreenPixels(GetRenderWidth(), GetRenderHeight()),
                 GetRenderWidth(), GetRenderHeight(), 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8 };
    ExportImage(frame, path);
    UnloadImage(frame);
}

SelfTest::SelfTest(int argCount, char** args)
    : argc(argCount), argv(args),
      active(argc > 1 && std::string(argv[1]) == "--selftest"),
      profile(active && getenv("SS_PROFILE")),
      shotFrame(active && argc > 2 ? atoi(argv[2]) : 900) {}

void SelfTest::setup(Game& game) {
    if (active) {
        if (profile) {
            // Loading advances stars using wall time and may wrap them using RNG.
            // Rebuild presentation fixtures, then seed scene generation separately.
            SetRandomSeed(7u);
            game.initStars();
            game.buildTitleParticles();
        }
        if (profile || (argc > 3 && std::string(argv[3]) == "lighting")) SetRandomSeed(7u); // isolate scene generation from loader timing
        gfx.burstLights.disabled = getenv("SS_NO_LIGHTS") != nullptr;
        int st = (argc > 3 && isdigit((unsigned char)argv[3][0])) ? atoi(argv[3]) : 1;
        if (argc > 3 && std::string(argv[3]) == "boss") st = CYCLE;
        if (argc > 3 && std::string(argv[3]) == "lighting") st = CYCLE;
        if (argc > 3 && std::string(argv[3]) == "dialog") { game.stageDialog = true; game.dlgText = "35"; }
        else if (argc > 3 && (std::string(argv[3]) == "title" || std::string(argv[3]) == "medals")) {
            game.medalsOpen = std::string(argv[3]) == "medals";
        }
        else { game.debugRun = st != 1; game.newGame(st); }
        // Presentation fixtures for screenshot review, used only with --selftest.
        if (argc > 3 && std::string(argv[3]) == "summary") {
            game.bannerTimer = 0;
            game.sectorPanel = true; game.panelSector = 1; game.panelBoss = "VANGUARD";
            game.panelTime = 184; game.panelBossT = 28; game.panelAcc = 82;
            game.panelShips = 0; game.panelOutposts = 3; game.panelBonus = 5500;
        }
        if (argc > 3 && std::string(argv[3]) == "victory") game.mode = VICTORY;
        if (argc > 3 && std::string(argv[3]) == "gameover") { game.mode = GAMEOVER; game.playerAlive = false; }
        if (argc > 4) { game.boss.hp = std::min(game.boss.hp, (float)atof(argv[4])); }   // optional: cap boss HP
    }
}

void SelfTest::prepareFrame(Game& game, float& dt) {
    if (active) {
        dt = 1.0f / 60.0f;
        game.autoFire = !getenv("SS_NOFIRE");
        if (frame == 0 && getenv("SS_WEAPON")) { game.weapon = std::clamp(atoi(getenv("SS_WEAPON")), 0, W_COUNT - 1);
            game.wlevel = getenv("SS_LEVEL") ? std::clamp(atoi(getenv("SS_LEVEL")), 0, 3) : 0; }
        game.player.x = W / 2.0f + sinf(frame * 0.02f) * 200;
        if (getenv("SS_AIM_BOSS") && game.boss.active) game.player.x = game.boss.pos.x;
        if (getenv("SS_GOD")) game.invuln = 0.05f;   // selftest-only invulnerability
        if (getenv("SS_ESC") && frame == atoi(getenv("SS_ESC"))) { game.openEscMenu(); if (getenv("SS_ESCSEL")) game.escSel = atoi(getenv("SS_ESCSEL")); }
        if (getenv("SS_ESCDO") && frame == atoi(getenv("SS_ESCDO"))) game.escChoose(game.escSel);
    }
    if (active && argc > 3 && std::string(argv[3]) == "break" && frame == shotFrame - 6 && game.shield) game.breakShield({ game.player.x, game.player.y - SHIELD_RADIUS });
    if (active && argc > 3 && std::string(argv[3]) == "lighting" && frame == shotFrame - 6) {
        Vector2 at = Vector2Add(game.boss.pos, { -90, 65 });
        game.parts.push_back({ at, { 0, 0 }, 0.30f, 0.30f, 58, Color{ 255, 137, 54, 255 }, FLASH });
    }
    if (active && getenv("SS_LIGHT_STRESS") && frame % 12 == 0) {
        for (Vector2 at : { Vector2{ 180, 180 }, Vector2{ 420, 180 }, Vector2{ 180, 580 }, Vector2{ 420, 580 } })
            game.parts.push_back({ at, { 0, 0 }, 0.5f, 0.5f, 60, Color{ 255, 148, 62, 255 }, FLASH });
    }
}

void SelfTest::recordFrame(const Game& game, double startedAt) {
    if (profile && frame >= 30) { // exclude startup/warmup and screenshot readback
        frameMs.push_back((GetTime() - startedAt) * 1000);
        peakEnemies = std::max(peakEnemies, (size_t)std::count_if(game.enemies.begin(), game.enemies.end(),
            [](const Enemy& e) { return e.state != DEAD && e.state != WAITING; }));
        peakShots = std::max(peakShots, game.pBullets.size() + game.eBullets.size());
        peakParticles = std::max(peakParticles, game.parts.size());
    }
}

bool SelfTest::finishFrame() {
    if (active && getenv("SS_SEQ") && frame >= shotFrame - atoi(getenv("SS_SEQ"))) captureFrame(TextFormat("seq%03d.png", frame));
    if (active && ++frame == shotFrame) { captureFrame("selftest.png"); return true; }
    return false;
}

void SelfTest::writeReport() {
    if (profile && !frameMs.empty()) {
        double sum = 0; for (double ms : frameMs) sum += ms;
        std::sort(frameMs.begin(), frameMs.end());
        FILE* report = fopen("frame-profile.csv", "w");
        if (report) {
            fprintf(report, "frames,mean_ms,p95_ms,max_ms,peak_enemies,peak_shots,peak_particles\n%zu,%.3f,%.3f,%.3f,%zu,%zu,%zu\n",
                frameMs.size(), sum / frameMs.size(), frameMs[(frameMs.size() - 1) * 95 / 100], frameMs.back(),
                peakEnemies, peakShots, peakParticles);
            fclose(report);
        }
    }
}
