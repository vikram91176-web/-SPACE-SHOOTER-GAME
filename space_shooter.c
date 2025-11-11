#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#endif

#define WIDTH 70
#define HEIGHT 30
#define MAX_ENEMIES 8
#define MAX_BULLETS 15
#define MAX_PARTICLES 50
#define MAX_STARS 40

typedef struct {
    float x, y;
    int active;
    int brightness;
} Star;

typedef struct {
    float x, y;
    int active;
    float vx, vy;
    int life;
    char symbol;
    int color;
} Particle;

typedef struct {
    float x, y;
    int active;
    int trail;
} Bullet;

typedef struct {
    float x, y;
    int active;
    int animFrame;
    float speed;
    int type;
    float angle;
} Enemy;

typedef struct {
    float x, y;
    int animFrame;
    int invincible;
} Player;

Player player;
Enemy enemies[MAX_ENEMIES];
Bullet bullets[MAX_BULLETS];
Particle particles[MAX_PARTICLES];
Star stars[MAX_STARS];
int score = 0;
int gameOver = 0;
int frame = 0;
char inputBuffer = 0;

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void setColor(int color) {
#ifdef _WIN32
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
#else
    const char* colors[] = {
        "\033[0m",   // 0: Reset
        "\033[30m",  // 1: Black
        "\033[34m",  // 2: Blue
        "\033[32m",  // 3: Green
        "\033[36m",  // 4: Cyan
        "\033[31m",  // 5: Red
        "\033[35m",  // 6: Magenta
        "\033[33m",  // 7: Yellow
        "\033[37m",  // 8: White
        "\033[90m",  // 9: Bright Black
        "\033[94m",  // 10: Bright Blue
        "\033[92m",  // 11: Bright Green
        "\033[96m",  // 12: Bright Cyan
        "\033[91m",  // 13: Bright Red
        "\033[95m",  // 14: Bright Magenta
        "\033[93m"   // 15: Bright Yellow
    };
    if(color >= 0 && color <= 15) {
        printf("%s", colors[color]);
    }
#endif
}

int kbhit() {
#ifdef _WIN32
    return _kbhit();
#else
    struct termios oldt, newt;
    int ch, oldf;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    if(ch != EOF) {
        inputBuffer = ch;
        return 1;
    }
    return 0;
#endif
}

void initGame() {
    player.x = WIDTH / 2;
    player.y = HEIGHT - 4;
    player.animFrame = 0;
    player.invincible = 30;
    score = 0;
    gameOver = 0;
    frame = 0;
    
    for(int i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].active = 0;
    }
    for(int i = 0; i < MAX_BULLETS; i++) {
        bullets[i].active = 0;
    }
    for(int i = 0; i < MAX_PARTICLES; i++) {
        particles[i].active = 0;
    }
    for(int i = 0; i < MAX_STARS; i++) {
        stars[i].x = rand() % WIDTH;
        stars[i].y = rand() % HEIGHT;
        stars[i].active = 1;
        stars[i].brightness = rand() % 3;
    }
}

void spawnEnemy() {
    for(int i = 0; i < MAX_ENEMIES; i++) {
        if(!enemies[i].active) {
            enemies[i].x = rand() % (WIDTH - 8) + 4;
            enemies[i].y = 2;
            enemies[i].active = 1;
            enemies[i].animFrame = 0;
            enemies[i].speed = 0.12f + (rand() % 15) / 100.0f;
            enemies[i].type = rand() % 3;
            enemies[i].angle = 0;
            break;
        }
    }
}

void shootBullet() {
    for(int i = 0; i < MAX_BULLETS; i++) {
        if(!bullets[i].active) {
            bullets[i].x = player.x;
            bullets[i].y = player.y - 1;
            bullets[i].active = 1;
            bullets[i].trail = 5;
            break;
        }
    }
}

void createExplosion(float x, float y, int intensity) {
    for(int i = 0; i < intensity; i++) {
        for(int j = 0; j < MAX_PARTICLES; j++) {
            if(!particles[j].active) {
                particles[j].x = x;
                particles[j].y = y;
                float angle = (rand() % 360) * 3.14159f / 180.0f;
                float speed = (rand() % 10 + 5) / 10.0f;
                particles[j].vx = cos(angle) * speed;
                particles[j].vy = sin(angle) * speed;
                particles[j].life = 15 + rand() % 15;
                particles[j].active = 1;
                particles[j].symbol = "*o.+'\"^"[rand() % 7];
                particles[j].color = 7 + rand() % 9;
                break;
            }
        }
    }
}

void updateGame() {
    frame++;
    
    if(player.invincible > 0) player.invincible--;
    
    // Update player animation (smoother)
    if(frame % 5 == 0) {
        player.animFrame = (player.animFrame + 1) % 8;
    }
    
    // Update stars (parallax effect)
    for(int i = 0; i < MAX_STARS; i++) {
        if(stars[i].active) {
            stars[i].y += 0.1f + stars[i].brightness * 0.05f;
            if(stars[i].y >= HEIGHT) {
                stars[i].y = 0;
                stars[i].x = rand() % WIDTH;
                stars[i].brightness = rand() % 3;
            }
        }
    }
    
    // Spawn enemies more frequently
    if(frame % 35 == 0) {
        spawnEnemy();
    }
    
    // Update bullets
    for(int i = 0; i < MAX_BULLETS; i++) {
        if(bullets[i].active) {
            bullets[i].y -= 1.5f;
            if(bullets[i].trail > 0) bullets[i].trail--;
            if(bullets[i].y < 1) {
                bullets[i].active = 0;
            }
        }
    }
    
    // Update enemies with varied movement patterns
    for(int i = 0; i < MAX_ENEMIES; i++) {
        if(enemies[i].active) {
            enemies[i].y += enemies[i].speed;
            enemies[i].animFrame = (enemies[i].animFrame + 1) % 6;
            enemies[i].angle += 0.1f;
            
            // Different movement patterns
            if(enemies[i].type == 1) {
                enemies[i].x += sin(enemies[i].angle) * 0.3f;
            } else if(enemies[i].type == 2) {
                enemies[i].x += cos(enemies[i].angle * 2) * 0.2f;
            }
            
            if(enemies[i].y >= HEIGHT - 3) {
                enemies[i].active = 0;
                gameOver = 1;
            }
            
            // Collision with player
            if(!player.invincible && fabs(enemies[i].x - player.x) < 3 && fabs(enemies[i].y - player.y) < 1.5) {
                gameOver = 1;
                createExplosion(player.x, player.y, 15);
            }
        }
    }
    
    // Bullet-enemy collisions
    for(int i = 0; i < MAX_BULLETS; i++) {
        if(bullets[i].active) {
            for(int j = 0; j < MAX_ENEMIES; j++) {
                if(enemies[j].active) {
                    if(fabs(bullets[i].x - enemies[j].x) < 2.5 && fabs(bullets[i].y - enemies[j].y) < 1.5) {
                        bullets[i].active = 0;
                        enemies[j].active = 0;
                        score += 15;
                        createExplosion(enemies[j].x, enemies[j].y, 12);
                    }
                }
            }
        }
    }
    
    // Update particles
    for(int i = 0; i < MAX_PARTICLES; i++) {
        if(particles[i].active) {
            particles[i].x += particles[i].vx;
            particles[i].y += particles[i].vy;
            particles[i].vy += 0.05f; // Gravity
            particles[i].life--;
            if(particles[i].life <= 0 || particles[i].y >= HEIGHT) {
                particles[i].active = 0;
            }
        }
    }
}

void drawGame() {
    char screen[HEIGHT][WIDTH];
    int colors[HEIGHT][WIDTH];
    
    // Clear buffers
    for(int i = 0; i < HEIGHT; i++) {
        for(int j = 0; j < WIDTH; j++) {
            screen[i][j] = ' ';
            colors[i][j] = 0;
        }
    }
    
    // Draw animated stars
    for(int i = 0; i < MAX_STARS; i++) {
        if(stars[i].active) {
            int sx = (int)stars[i].x;
            int sy = (int)stars[i].y;
            if(sx >= 0 && sx < WIDTH && sy >= 0 && sy < HEIGHT) {
                char starChars[] = {'.', '*', 'o'};
                screen[sy][sx] = starChars[stars[i].brightness];
                colors[sy][sx] = 8 + stars[i].brightness;
            }
        }
    }
    
    // Draw borders with color
    for(int i = 0; i < WIDTH; i++) {
        screen[0][i] = '=';
        screen[HEIGHT-1][i] = '=';
        colors[0][i] = 12;
        colors[HEIGHT-1][i] = 12;
    }
    for(int i = 0; i < HEIGHT; i++) {
        screen[i][0] = '|';
        screen[i][WIDTH-1] = '|';
        colors[i][0] = 12;
        colors[i][WIDTH-1] = 12;
    }
    
    // Draw player with detailed sprite
    int px = (int)player.x;
    int py = (int)player.y;
    if(px >= 2 && px < WIDTH-2 && py >= 1 && py < HEIGHT-1) {
        int flash = player.invincible % 4 < 2 ? 11 : 14;
        int color = player.invincible > 0 ? flash : 11;
        
        if(player.animFrame < 4) {
            // Frame 1
            screen[py][px] = '^';
            colors[py][px] = color;
            screen[py][px-1] = '/';
            colors[py][px-1] = color;
            screen[py][px+1] = '\\';
            colors[py][px+1] = color;
            screen[py+1][px] = 'H';
            colors[py+1][px] = color;
            screen[py+1][px-1] = '<';
            colors[py+1][px-1] = 13;
            screen[py+1][px+1] = '>';
            colors[py+1][px+1] = 13;
        } else {
            // Frame 2
            screen[py][px] = 'A';
            colors[py][px] = color;
            screen[py][px-1] = '(';
            colors[py][px-1] = color;
            screen[py][px+1] = ')';
            colors[py][px+1] = color;
            screen[py+1][px] = 'V';
            colors[py+1][px] = color;
            screen[py+1][px-1] = '[';
            colors[py+1][px-1] = 13;
            screen[py+1][px+1] = ']';
            colors[py+1][px+1] = 13;
        }
    }
    
    // Draw enemies with varied designs
    for(int i = 0; i < MAX_ENEMIES; i++) {
        if(enemies[i].active) {
            int ex = (int)enemies[i].x;
            int ey = (int)enemies[i].y;
            if(ex >= 2 && ex < WIDTH-2 && ey >= 1 && ey < HEIGHT-2) {
                int frame = enemies[i].animFrame % 6;
                int type = enemies[i].type;
                
                if(type == 0) {
                    // Type 1: Standard
                    screen[ey][ex] = frame < 3 ? 'W' : 'M';
                    screen[ey][ex-1] = '{';
                    screen[ey][ex+1] = '}';
                    screen[ey+1][ex] = 'v';
                    colors[ey][ex] = 13;
                    colors[ey][ex-1] = 5;
                    colors[ey][ex+1] = 5;
                    colors[ey+1][ex] = 13;
                } else if(type == 1) {
                    // Type 2: Fighter
                    screen[ey][ex] = frame < 3 ? '@' : 'O';
                    screen[ey][ex-1] = '<';
                    screen[ey][ex+1] = '>';
                    screen[ey+1][ex] = '!';
                    colors[ey][ex] = 14;
                    colors[ey][ex-1] = 6;
                    colors[ey][ex+1] = 6;
                    colors[ey+1][ex] = 14;
                } else {
                    // Type 3: Heavy
                    screen[ey][ex] = frame < 3 ? '#' : 'H';
                    screen[ey][ex-1] = '[';
                    screen[ey][ex+1] = ']';
                    screen[ey+1][ex] = 'Y';
                    colors[ey][ex] = 5;
                    colors[ey][ex-1] = 13;
                    colors[ey][ex+1] = 13;
                    colors[ey+1][ex] = 5;
                }
            }
        }
    }
    
    // Draw bullets with trails
    for(int i = 0; i < MAX_BULLETS; i++) {
        if(bullets[i].active) {
            int bx = (int)bullets[i].x;
            int by = (int)bullets[i].y;
            if(bx >= 1 && bx < WIDTH-1 && by >= 1 && by < HEIGHT-1) {
                screen[by][bx] = '|';
                colors[by][bx] = 15;
                if(bullets[i].trail > 0 && by + 1 < HEIGHT - 1) {
                    screen[by+1][bx] = ':';
                    colors[by+1][bx] = 7;
                }
            }
        }
    }
    
    // Draw particles with colors
    for(int i = 0; i < MAX_PARTICLES; i++) {
        if(particles[i].active) {
            int px = (int)particles[i].x;
            int py = (int)particles[i].y;
            if(px >= 1 && px < WIDTH-1 && py >= 1 && py < HEIGHT-1) {
                screen[py][px] = particles[i].symbol;
                colors[py][px] = particles[i].color;
            }
        }
    }
    
    // Render screen with colors
    clearScreen();
    
    for(int i = 0; i < HEIGHT; i++) {
        for(int j = 0; j < WIDTH; j++) {
            setColor(colors[i][j]);
            printf("%c", screen[i][j]);
        }
        printf("\n");
    }
    
    setColor(15);
    printf("\n╔═══════════════════════════════════════════════════════════════════╗\n");
    printf("║  SCORE: %-6d │ Controls: A/D-Move │ SPACE-Shoot │ Q-Quit  ║\n", score);
    printf("╚═══════════════════════════════════════════════════════════════════╝\n");
    
    if(gameOver) {
        setColor(13);
        printf("\n╔═══════════════════════════════════════════════════════════════════╗\n");
        printf("║                    *** GAME OVER! ***                             ║\n");
        printf("║                   Final Score: %-6d                            ║\n", score);
        printf("║           Press R to Restart or Q to Quit                        ║\n");
        printf("╚═══════════════════════════════════════════════════════════════════╝\n");
    }
    
    setColor(0);
}

void handleInput() {
    if(kbhit()) {
        char c;
#ifdef _WIN32
        c = getchar();
#else
        c = inputBuffer;
        inputBuffer = 0;
#endif
        
        if(c == 'q' || c == 'Q') {
            setColor(0);
            clearScreen();
            exit(0);
        }
        
        if(gameOver && (c == 'r' || c == 'R')) {
            initGame();
            return;
        }
        
        if(!gameOver) {
            if(c == 'a' || c == 'A') {
                if(player.x > 3) player.x -= 2.0f;
            }
            if(c == 'd' || c == 'D') {
                if(player.x < WIDTH - 4) player.x += 2.0f;
            }
            if(c == ' ') {
                shootBullet();
            }
        }
    }
}

int main() {
    srand(time(NULL));
    
    clearScreen();
    setColor(14);
    printf("\n\n");
    printf("  ╔═══════════════════════════════════════════════════════════════╗\n");
    printf("  ║                                                               ║\n");
    printf("  ║           ★  GALAXY DEFENDER 2D  ★                           ║\n");
    printf("  ║                                                               ║\n");
    printf("  ║                    SPACE SHOOTER                              ║\n");
    printf("  ║                                                               ║\n");
    printf("  ╚═══════════════════════════════════════════════════════════════╝\n\n");
    setColor(11);
    printf("  Controls:\n");
    printf("  ┌──────────────────────────────────────┐\n");
    printf("  │  A / D  →  Move Left / Right         │\n");
    printf("  │  SPACE  →  Fire Weapon               │\n");
    printf("  │  Q      →  Quit Game                 │\n");
    printf("  └──────────────────────────────────────┘\n\n");
    setColor(7);
    printf("  Press ENTER to start the battle...\n");
    getchar();
    
    initGame();
    
    while(1) {
        handleInput();
        if(!gameOver) {
            updateGame();
        }
        drawGame();
        
#ifdef _WIN32
        Sleep(40);
#else
        usleep(40000);
#endif
    }
    
    return 0;
} 
