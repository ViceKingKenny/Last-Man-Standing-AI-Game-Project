#include "raylib.h"
#include "raymath.h"

// Bullet
typedef struct Bullet {
    Vector2 position;
    Vector2 velocity;
    float radius;
    int damage;
    bool active;
} Bullet;

// Enemy
typedef struct Enemy {
    Vector2 position;
    int type; // 0 = soldier, 1 = drone
    int health;
    bool active;
    float hitTimer;
} Enemy;

typedef struct Medkit {
    Vector2 position;
    bool active;
    float fallSpeed;
} Medkit;

#define MAX_BULLETS 100
#define MAX_ENEMIES 20

int main(void)
{
    int wavesSurvived = 0;
    int currentWave = 0;
    bool waveInProgress = true;
    float waveDelayTimer = 0.0f;
    float waveDelayDuration = 5.0f;
    bool waveWaiting = false;
    bool gameOver = false;
    
    // Player
    Vector2 player = {400, 300};
    float speed = 5.0f;
    float jumpSpeed = -10.0f;
    float gravity = 0.5f;
    float velocityY = 0;
    bool isJumping = false;
    int playerHeight = 40;
    int playerHealth = 5;
    float playerHitTimer = 0.0f;

    // Shooting
    float shootTimer = 0.0f;
    float hitEffectTimer = 0.0f;
    float baseCooldown = 0.43f; // fire rate
    float shootCooldown = baseCooldown;

    // Arrays
    Bullet bullets[MAX_BULLETS] = {0};
    Enemy enemies[MAX_ENEMIES] = {0};
    Medkit medkit = {0};
    float medkitTimer = 0.0f;
    float medkitSpawnTime = 20.0f;

    const int screenWidth = 800;
    const int screenHeight = 450;

    InitWindow(screenWidth, screenHeight, "Military Game");
    InitAudioDevice();

    // Sounds
    Sound hitSound = LoadSound("enemyHit.mp3");
    Sound shootSound = LoadSound("pistolShot.mp3");
    Sound droneDeathSound = LoadSound("droneExplode.mp3");
    Sound enemyDeathSound = LoadSound("enemyKill.mp3");
    Sound stabSound = LoadSound("playerStabbed.mp3");
    Sound explodeSound = LoadSound("playerExploded.mp3");
    Sound healSound = LoadSound("playerHealed.mp3");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {


        // ================= UPDATE =================
        Vector2 mouse = GetMousePosition();
        Vector2 gunStart = { player.x + 10, player.y - playerHeight + 10 };
        Vector2 direction = Vector2Normalize(Vector2Subtract(mouse, gunStart));
        Vector2 gunEnd = Vector2Add(gunStart, Vector2Scale(direction, 20));
        
        if (!gameOver)
        {
        shootTimer += GetFrameTime();
        
        medkitTimer += GetFrameTime();

        if (medkitTimer >= medkitSpawnTime && !medkit.active)
        {
            medkit.active = true;
            medkit.position = (Vector2){ GetRandomValue(50, 750), -20 };
            medkit.fallSpeed = 1.5f;
            medkitTimer = 0;
        }

        if (playerHitTimer > 0)
            playerHitTimer -= GetFrameTime();
        if (hitEffectTimer > 0)
            hitEffectTimer -= GetFrameTime();

        // Movement
        if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) player.x -= speed;
        if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) player.x += speed;
        if (player.x < 0) player.x = 0;
        if (player.x > screenWidth - 20) player.x = screenWidth - 20;

        // Jump
        if ((IsKeyPressed(KEY_W) || IsKeyPressed(KEY_UP)) && !isJumping)
        {
            velocityY = jumpSpeed;
            isJumping = true;
        }

        // Crouch
        if (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN))
            playerHeight = 25;
        else
            playerHeight = 40;

        // Gravity
        velocityY += gravity;
        player.y += velocityY;

        if (player.y >= 300)
        {
            player.y = 300;
            velocityY = 0;
            isJumping = false;
        }



        // Shooting
        if (IsMouseButtonDown(MOUSE_LEFT_BUTTON) && shootTimer >= shootCooldown)
        {
            shootTimer = 0;
            PlaySound(shootSound);

            for (int i = 0; i < MAX_BULLETS; i++)
            {
                if (!bullets[i].active)
                {
                    bullets[i].active = true;
                    bullets[i].position = gunEnd;
                    bullets[i].velocity = Vector2Scale(direction, 10);
                    bullets[i].radius = 4;
                    bullets[i].damage = 10;
                    break;
                }
            }
        }

        // Update bullets
        for (int i = 0; i < MAX_BULLETS; i++)
        {
            if (bullets[i].active)
            {
                bullets[i].position = Vector2Add(bullets[i].position, bullets[i].velocity);

                if (bullets[i].position.x < 0 || bullets[i].position.x > screenWidth ||
                    bullets[i].position.y < 0 || bullets[i].position.y > screenHeight)
                {
                    bullets[i].active = false;
                }
            }
        }
        
        // ================= WAVE SYSTEM =================

        // Check if all enemies are dead
        bool anyEnemiesAlive = false;
        for (int i = 0; i < MAX_ENEMIES; i++)
        {
            if (enemies[i].active)
            {
                anyEnemiesAlive = true;
                break;
            }
        }

        // If no enemies → start next wave
        if (!anyEnemiesAlive && waveInProgress)
        {
            waveInProgress = false;
            waveWaiting = true;
            waveDelayTimer = waveDelayDuration;
        }

        if (waveWaiting)
        {
            waveDelayTimer -= GetFrameTime();

            if (waveDelayTimer <= 0)
            {
                waveWaiting = false;
                waveInProgress = false; // allow spawning
            }
        }
        else if (!waveInProgress)
        {
            // Clear enemies
            for (int i = 0; i < MAX_ENEMIES; i++)
                enemies[i].active = false;

            int enemyIndex = 0;

            // ================= SOLDIERS =================
            int soldierCount = 4 + currentWave;

            int leftCount = soldierCount / 2;
            int rightCount = soldierCount - leftCount;

            float spacing = 30.0f;

            // LEFT SIDE
            for (int i = 0; i < leftCount && enemyIndex < MAX_ENEMIES; i++)
            {
                enemies[enemyIndex].active = true;
                enemies[enemyIndex].type = 0;
                enemies[enemyIndex].health = 20;

                enemies[enemyIndex].position = (Vector2){
                    -50 - (i * spacing), 300
                };

                enemyIndex++;
            }

            // RIGHT SIDE
            for (int i = 0; i < rightCount && enemyIndex < MAX_ENEMIES; i++)
            {
                enemies[enemyIndex].active = true;
                enemies[enemyIndex].type = 0;
                enemies[enemyIndex].health = 20;

                enemies[enemyIndex].position = (Vector2){
                    850 + (i * spacing), 300
                };

                enemyIndex++;
        }

            // ================= DRONES =================
            if (currentWave >= 4)
            {
                int droneCount = 2 + (currentWave - 4);

                int leftDrones = droneCount / 2;
                int rightDrones = droneCount - leftDrones;

                float spacing = 30.0f;

                // LEFT drones
                for (int i = 0; i < leftDrones && enemyIndex < MAX_ENEMIES; i++)
                {
                    enemies[enemyIndex].active = true;
                    enemies[enemyIndex].type = 1;
                    enemies[enemyIndex].health = 10;

                    enemies[enemyIndex].position = (Vector2){
                        -50 - (i * spacing), 100
                    };

                    enemyIndex++;
                }

                // RIGHT drones
                for (int i = 0; i < rightDrones && enemyIndex < MAX_ENEMIES; i++)
                {
                    enemies[enemyIndex].active = true;
                    enemies[enemyIndex].type = 1;
                    enemies[enemyIndex].health = 10;

                    enemies[enemyIndex].position = (Vector2){
                        850 + (i * spacing), 100
                    };

                    enemyIndex++;
                }
            }

            currentWave++;
            wavesSurvived++;
            // Increase fire rate every 5 waves
            int fireRateLevel = currentWave / 5;
            shootCooldown = baseCooldown - (fireRateLevel * 0.05f);

            // Clamp so it doesn't become insane
            if (shootCooldown < 0.1f)
                shootCooldown = 0.1f;
            
            waveInProgress = true;
        }

        // Enemy movement
        for (int i = 0; i < MAX_ENEMIES; i++)
        {
            if (enemies[i].active)
            {
                if (enemies[i].hitTimer > 0)
                    enemies[i].hitTimer -= GetFrameTime();
                
                float speedScale = 1.0f;

                // Increase difficulty after wave 6
                if (currentWave > 6)
                {
                    speedScale += (currentWave - 6) * 0.05f; // gradual increase
                    if (speedScale > 2.0f) speedScale = 2.0f; // cap difficulty
                }

                if (enemies[i].type == 0)
                {
                    if (enemies[i].position.x > player.x)
                        enemies[i].position.x -= 1.0f * speedScale;
                    else
                        enemies[i].position.x += 1.0f * speedScale;
                }
                else
                {
                    Vector2 dir = Vector2Normalize(Vector2Subtract(player, enemies[i].position));
                    enemies[i].position = Vector2Add(enemies[i].position, Vector2Scale(dir, 1.5f * speedScale));
                }
                
                // Distance to player
                float distToPlayer = Vector2Distance(enemies[i].position, player);

                // Soldier damage (close range)
                if (enemies[i].type == 0 && distToPlayer < 20)
                {
                    if (playerHitTimer <= 0)
                    {
                        playerHealth -= 1;
                        playerHitTimer = 0.5f;
                        PlaySound(stabSound);
                    }
                }

                // Drone damage (slightly bigger radius)
                if (enemies[i].type == 1 && distToPlayer < 25)
                {
                    if (playerHitTimer <= 0)
                    {
                        playerHealth -= 2;
                        playerHitTimer = 0.5f;
                        PlaySound(explodeSound);

                        // 💥 REMOVE DRONE (IMPORTANT PART)
                        enemies[i].active = false;
                        PlaySound(droneDeathSound);
                    }
                }
            }
        }
        
        // Medkit
        if (medkit.active)
        {
            // Fall down
            medkit.position.y += medkit.fallSpeed;

            // Stop on ground
            if (medkit.position.y >= 280)
                medkit.position.y = 280;

            // Player pickup
            Vector2 playerCenter = {
                player.x + 10,
                player.y - playerHeight / 2
            };

            if (Vector2Distance(playerCenter, medkit.position) < 20)
            {
                int healAmount = GetRandomValue(1, 2);
                playerHealth += healAmount;

                if (playerHealth > 5)
                    playerHealth = 5;

                medkit.active = false;
                PlaySound(healSound);
            }
        }

        // Bullet collision
        for (int i = 0; i < MAX_BULLETS; i++)
        {
            if (bullets[i].active)
            {
                for (int j = 0; j < MAX_ENEMIES; j++)
                {
                    if (enemies[j].active)
                    {
                        if (enemies[j].type == 0)
                        {
                            float ex = enemies[j].position.x;
                            float ey = enemies[j].position.y;

                            Rectangle bodyRect = { ex, ey - 40, 20, 40 };
                            Rectangle headRect = { ex + 5, ey - 50, 10, 10 };
                                // Head Shot
                            if (CheckCollisionPointRec(bullets[i].position, headRect))
                            {
                                enemies[j].active = false;
                                PlaySound(enemyDeathSound);
                                enemies[j].hitTimer = 0.25f;
                                bullets[i].active = false;
                                hitEffectTimer = 0.25f;
                                PlaySound(hitSound);
                                break;
                            }
                                // Body Shot
                            if (CheckCollisionPointRec(bullets[i].position, bodyRect))
                            {
                                enemies[j].health -= bullets[i].damage;
                                enemies[j].hitTimer = 0.25f;
                                bullets[i].active = false;
                                hitEffectTimer = 0.25f;
                                if (enemies[j].health <= 0)
                                {
                                    enemies[j].active = false;
                                    PlaySound(enemyDeathSound);
                                }
                                else
                                {
                                    PlaySound(hitSound);
                                }

                                break;
                            }
                        }
                        else
                        {
                                // Drone
                            if (Vector2Distance(bullets[i].position, enemies[j].position) < 10)
                            {
                                enemies[j].health -= bullets[i].damage;
                                enemies[j].hitTimer = 0.25f;
                                bullets[i].active = false;

                                if (enemies[j].health <= 0)
                                {
                                    enemies[j].active = false;
                                    PlaySound(droneDeathSound);
                                    }

                                break;
                            }
                        }
                    }
                }
            }
        }
        
        if (playerHealth <= 0)
        {
            playerHealth = 0;
            gameOver = true;
        }
        }
        // ================= DRAW =================
        BeginDrawing();
        
        ClearBackground((Color){20, 20, 40, 255});
        
        DrawRectangle(0, 300, 800, 150, (Color){40, 40, 40, 255});
        
        for (int i = 0; i < 10; i++)
        {
            int x = i * 80;
            int height = 150 + (i % 3) * 50;

            DrawRectangle(x, 300 - height, 60, height, DARKGRAY);

            for (int y = 0; y < height; y += 30)
            {
                for (int w = 0; w < 60; w += 20)
                {
                    DrawRectangle(x + w + 5, 300 - height + y + 5, 10, 10, BLACK);
                }
            }
        }
        
        DrawCircle(755, 60, 20, LIGHTGRAY);
        
        Color militaryGreen = (playerHitTimer > 0) ? RED : (Color){20, 60, 20, 255};
        DrawRectangle(player.x, player.y - playerHeight, 20, playerHeight, militaryGreen);

        Color skin = {255, 224, 189, 255};
        DrawRectangle(player.x + 5, player.y - playerHeight - 10, 10, 10, skin);
        Color helmetBlue = (Color){120, 180, 255, 255};
        DrawRectangle(player.x + 5, player.y - playerHeight - 15, 10, 5, helmetBlue);

        Color pantsGreen = (Color){50, 100, 50, 255};

        DrawRectangle(player.x, player.y, 8, 10, pantsGreen);
        DrawRectangle(player.x + 12, player.y, 8, 10, pantsGreen);

        DrawLineEx(gunStart, gunEnd, 5, militaryGreen);
        DrawLineEx(gunEnd, Vector2Add(gunEnd, Vector2Scale(direction, 10)), 4, GRAY);

        for (int i = 0; i < MAX_BULLETS; i++)
            if (bullets[i].active)
                DrawCircleV(bullets[i].position, bullets[i].radius, GOLD);
            
        if (medkit.active)
        {
            // Box
            DrawRectangle(medkit.position.x - 10, medkit.position.y - 10, 20, 20, RED);

            // Cross
            DrawRectangle(medkit.position.x - 3, medkit.position.y - 8, 6, 16, WHITE);
            DrawRectangle(medkit.position.x - 8, medkit.position.y - 3, 16, 6, WHITE);
        }    

        for (int i = 0; i < MAX_ENEMIES; i++)
        {
            if (enemies[i].active)
            {
                float ex = enemies[i].position.x;
                float ey = enemies[i].position.y;

                if (enemies[i].type == 0)
                {
                    int enemyHeight = 40;
                    Color tan = (enemies[i].hitTimer > 0) ? RED : BEIGE;
                    Color skin = (Color){255, 224, 189, 255};

                    DrawRectangle(ex, ey - enemyHeight, 20, enemyHeight, tan);
                    DrawRectangle(ex + 5, ey - enemyHeight - 10, 10, 10, skin);
                    DrawRectangle(ex + 5, ey - enemyHeight - 15, 10, 5, RED);

                    DrawRectangle(ex, ey, 8, 10, BROWN);
                    DrawRectangle(ex + 12, ey, 8, 10, BROWN);

                    float dir = (player.x < ex) ? -1.0f : 1.0f;

                    Vector2 armStart = { ex + 10, ey - enemyHeight + 10 };
                    Vector2 armEnd = { armStart.x + (15 * dir), armStart.y - 10 };

                    DrawLineEx(armStart, armEnd, 5, tan);

                    Vector2 knifeEnd = { armEnd.x + (8 * dir), armEnd.y + 8 };
                    DrawLineEx(armEnd, knifeEnd, 2, LIGHTGRAY);
                }
                else
                {
                    Color droneColor = (enemies[i].hitTimer > 0) ? RED : BEIGE;
                    DrawCircle(ex, ey, 10, droneColor);
                    DrawCircle(ex, ey, 3, RED);
                }
            }
        }
        DrawCircle(mouse.x, mouse.y, 5, RED);
        
        DrawText(TextFormat("HP: %d", playerHealth), 20, 20, 20, WHITE);
        DrawText(TextFormat("Wave: %d", currentWave), 20, 50, 20, WHITE);
        
        if (waveWaiting)
        {
            DrawText(TextFormat("Next Wave In: %.1f", waveDelayTimer), 300, 20, 20, YELLOW);
        }
        
        if (gameOver)
        {
            DrawRectangle(0, 0, screenWidth, screenHeight, (Color){0, 0, 0, 180});

            DrawText("GAME OVER", 280, 150, 40, RED);
            DrawText(TextFormat("You Survived %d Waves", wavesSurvived), 220, 220, 30, WHITE);
        }
        
        
        EndDrawing();
    }

    // ✅ FIX: moved OUTSIDE loop
    UnloadSound(hitSound);
    CloseAudioDevice();

    CloseWindow();
    return 0;
}