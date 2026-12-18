#include "raylib.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <string>

enum class SurfaceType {
    None,
    Arena,
    Tierra,
    Agua
};

enum class JumpPhase {
    None,
    Initial,
    Permanent,
    Final
};

struct Player {
    Vector2 position;
    Vector2 velocity;
    Vector2 size;
    float moveSpeed;
    float jumpForce;
    bool isGrounded;
    bool uploading;
    bool isFalling;
};

struct Platform {
    Rectangle rect;
    SurfaceType type = SurfaceType::Tierra;
};

struct SurfaceModifier {
    SurfaceType type = SurfaceType::None;
    float velocityDelta = 0.0f; // Suma o resta a velocidad
    float gravityDelta  = 0.0f; // Suma o resta a gravedad
};

struct dataJump {
    bool jump = true;
    bool saveJump = false;
    bool timerExpired = true;

    float timeInitionJump = 0.35f;   // Duración fase inicial (Arena)
    float timeFinishJump  = 0.25f;   // Duración fase final (Agua)
    float activeTimer     = 0.0f;    // Temporizador activo que se consume
    float airImpulseY     = 320.0f;  // Altura/umbral en aire para fase final
    JumpPhase currentPhase = JumpPhase::None;
};

struct ControlContext {
    SurfaceModifier modifier;
    bool recentPlatform = false;
    bool jumpTimeFinished = false;
    bool canExecuteJumpRules = false; // true si tiempo acabó Y volvió a tocar plataforma
};

float time_coyote = 1.0f;

// 1. Evalúa la última colisión usando la hitbox circular y retorna la estructura de modificadores
SurfaceModifier EvaluateLastCollision(
    const Player& p,
    const std::vector<Platform>& platforms,
    int& outPlatformIndex,
    bool& outHit,
    Vector2& outArrivePos
) {
    outHit = false;
    outPlatformIndex = -1;
    SurfaceModifier mod{};

    Rectangle playerRect = { p.position.x, p.position.y, p.size.x, p.size.y };

    for (int i = 0; i < (int)platforms.size(); i++) {
        const Rectangle& r = platforms[i].rect;
        Vector2 centerPos = { r.x + r.width * 0.5f, r.y + r.height * 0.5f };
        float radius = (r.width < r.height ? r.width : r.height) * 0.5f + 10.6f;

        if (CheckCollisionCircleRec(centerPos, radius, playerRect)) {
            outHit = true;
            outPlatformIndex = i;
            outArrivePos = p.position;
            mod.type = platforms[i].type;

            if (mod.type == SurfaceType::Arena) {
                mod.velocityDelta = -120.0f; // Reduce velocidad
                mod.gravityDelta  = -220.0f; // Reduce gravedad
            } else if (mod.type == SurfaceType::Tierra) {
                mod.velocityDelta = 0.0f;    // Normal
                mod.gravityDelta  = 0.0f;    // Normal
            } else if (mod.type == SurfaceType::Agua) {
                mod.velocityDelta = 90.0f;   // Prueba de impulso
                mod.gravityDelta  = -350.0f;
            }
        }
    }
    return mod;
}

// 2. Sistema de control: interpreta plataforma reciente + fin de jump y transacciona el contexto
ControlContext ControlJumpTransaction(
    const SurfaceModifier& lastMod,
    bool hitPlatform,
    int platformIndex,
    int& lastPlatformIndex,
    dataJump& data,
    float dt
) {
    if (data.activeTimer > 0.0f) {
        data.activeTimer -= dt;
        if (data.activeTimer <= 0.0f) {
            data.activeTimer = 0.0f;
            data.timerExpired = true;
            data.currentPhase = JumpPhase::None;
        }
    }

    bool recentPlatform = false;
    if (hitPlatform && platformIndex != lastPlatformIndex) {
        recentPlatform = true;
        lastPlatformIndex = platformIndex;
    }

    ControlContext ctx{};
    ctx.modifier = lastMod;
    ctx.recentPlatform = recentPlatform;
    ctx.jumpTimeFinished = data.timerExpired;
    ctx.canExecuteJumpRules = (data.timerExpired && recentPlatform);

    if (ctx.canExecuteJumpRules) {
        data.jump = true;
        data.timerExpired = false;

        if (lastMod.type == SurfaceType::Arena) {
            data.currentPhase = JumpPhase::Initial;
            data.activeTimer = data.timeInitionJump;
        } else if (lastMod.type == SurfaceType::Tierra) {
            data.currentPhase = JumpPhase::Permanent;
            data.activeTimer = 0.0f;
        } else if (lastMod.type == SurfaceType::Agua) {
            data.currentPhase = JumpPhase::Final;
            data.activeTimer = data.timeFinishJump;
        }
    }

    return ctx;
}

// 3. Método jump: solo ejecuta condiciones si la variable parametrizada da acceso
void jumpSystem(Player& P, float d, dataJump& data, const ControlContext& ctx, float& outGravityMod) {
    outGravityMod = 0.0f;

    if (P.isFalling) {
        time_coyote -= 1.455f * d;
        if (time_coyote <= 0.0f) {
            data.jump = false;
            time_coyote = 1.0f;
        }
        if ((IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP))) {
            if (!P.isGrounded && P.position.y >= 323.556f) data.saveJump = true;
        }
    } else {
        if (!P.isGrounded) P.isFalling = true;
    }

    bool jumpPressed = IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP);
    if (jumpPressed && (P.isGrounded || data.saveJump)) {
        P.velocity.y = -P.jumpForce;
        P.isGrounded = false;
        P.isFalling = true;
        P.uploading = true;
        data.saveJump = false;
    }

    // Compuerta de acceso controlada por el método de control
    if (ctx.canExecuteJumpRules || data.currentPhase != JumpPhase::None) {
        // Condición 1: ARENA (Fase inicial temporizada -> más lento al inicio)
        if (ctx.modifier.type == SurfaceType::Arena && data.currentPhase == JumpPhase::Initial) {
            if (data.activeTimer > 0.0f) {
                P.velocity.x += ctx.modifier.velocityDelta * d;
                outGravityMod += ctx.modifier.gravityDelta;
            } else {
                data.timerExpired = true;
                data.currentPhase = JumpPhase::None;
            }
        }

        // Condición 2: TIERRA (Permanente -> normal constante)
        if (ctx.modifier.type == SurfaceType::Tierra && data.currentPhase == JumpPhase::Permanent) {
            P.velocity.x += ctx.modifier.velocityDelta;
            outGravityMod += ctx.modifier.gravityDelta;
        }

        // Condición 3: AGUA (Fase final en aire -> impulso al final del salto)
        if (ctx.modifier.type == SurfaceType::Agua && data.currentPhase == JumpPhase::Final) {
            bool nearEndOfJump = (P.velocity.y > -80.0f) || (P.position.y >= data.airImpulseY);
            if (nearEndOfJump && data.activeTimer > 0.0f) {
                P.velocity.y += ctx.modifier.velocityDelta;
                outGravityMod += ctx.modifier.gravityDelta;
                data.activeTimer -= d;
                if (data.activeTimer <= 0.0f) {
                    data.activeTimer = 0.0f;
                    data.timerExpired = true;
                    data.currentPhase = JumpPhase::None;
                }
            }
        }
    } else {
        P.uploading = false;
    }
}

int main() {
    const int screenWidth = 800;
    const int screenHeight = 450;
    InitWindow(screenWidth, screenHeight, "Personaje, posicion y salto basico - Raylib");
    SetTargetFPS(60);

    const float groundY = 380.0f;
    const float gravity = 1200.0f;
    Vector2 positionArrive = { 0.0f, 0.0f };
    int lastPlatformIndex = -1;

    Player player = {
        .position   = { 200.0f, groundY - 60.0f },
        .velocity   = { 0.0f, 0.0f },
        .size       = { 40.0f, 60.0f },
        .moveSpeed  = 260.0f,
        .jumpForce  = 520.0f,
        .isGrounded = true,
        .uploading  = false,
        .isFalling  = false
    };
    dataJump jumpData;

    std::vector<Platform> platforms = {
        {{100, 350, 100, 20}, SurfaceType::Arena},
        {{290, 290, 150, 20}, SurfaceType::Tierra},
        {{500, 370, 90,  20}, SurfaceType::Agua},
        {{680, 280, 130, 20}, SurfaceType::Arena},
        {{900, 340, 110, 20}, SurfaceType::Tierra}
    };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        int hitIndex = -1;
        bool hitPlatform = false;
        SurfaceModifier lastMod = EvaluateLastCollision(player, platforms, hitIndex, hitPlatform, positionArrive);

        ControlContext ctx = ControlJumpTransaction(
            lastMod, hitPlatform, hitIndex, lastPlatformIndex, jumpData, dt
        );

        player.velocity.x = 0.0f;
        if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) player.velocity.x += player.moveSpeed;
        if (IsKeyDown(KEY_LEFT)  || IsKeyDown(KEY_A)) player.velocity.x -= player.moveSpeed;

        float gravityMod = 0.0f;
        jumpSystem(player, dt, jumpData, ctx, gravityMod);

        player.position.x += player.velocity.x * dt;

        float effectiveGravity = gravity + gravityMod + (!player.uploading ? 0.0f : -100.5465f);
        player.velocity.y += effectiveGravity * dt;
        player.position.y += player.velocity.y * dt;

        float bottomY = player.position.y + player.size.y;
        if (bottomY >= groundY) {
            player.position.y = groundY - player.size.y;
            player.velocity.y = 0.0f;
            player.isGrounded = true;
            player.isFalling = false;
            time_coyote = 1.0f;
        } else {
            player.isGrounded = false;
        }

        BeginDrawing();
            ClearBackground(RAYWHITE);

            DrawRectangle(0, (int)groundY, screenWidth, screenHeight - (int)groundY, LIGHTGRAY);
            DrawRectangleV(player.position, player.size, BLUE);

            for (const auto& plat : platforms) {
                Color c = RED;
                if (plat.type == SurfaceType::Arena) c = GOLD;
                else if (plat.type == SurfaceType::Agua) c = SKYBLUE;
                DrawRectangleRec(plat.rect, c);
            }

            char infoText[180];
            std::snprintf(
                infoText,
                sizeof(infoText),
                "Pos: (%.1f, %.1f) | VelY: %.1f | ctx:%s | timer:%.2f",
                player.position.x,
                player.position.y,
                player.velocity.y,
                ctx.canExecuteJumpRules ? "TRUE" : "false",
                jumpData.activeTimer
            );
            DrawText(infoText, 20, 20, 20, DARKGRAY);
            DrawText("A/D o Flechas: Mover | Espacio/W: Saltar | Oro=Arena, Rojo=Tierra, Azul=Agua", 20, 48, 18, GRAY);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
