#ifdef __APPLE__
#include <GLUT/glut.h>
#else
#include <GL/glut.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <string.h>

// Window dimensions
#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600

// Game states
enum GameState { MENU, PLAYING, PAUSED, GAME_OVER, WIN };
GameState gameState = MENU;

// Paddle
struct Paddle {
    float x, y;
    float width, height;
    float speed;
} paddle;

// Ball
struct Ball {
    float x, y;
    float radius;
    float dx, dy;
    float speed;
    bool active;
} ball;

// Brick
struct Brick {
    float x, y;
    float width, height;
    bool active;
    int color; // 0=red, 1=green, 2=blue, 3=yellow, 4=orange
    int hits; // hits needed to destroy
} bricks[8][10];

// Power-ups
enum PowerUpType { EXTRA_LIFE, FASTER_BALL, WIDER_PADDLE, SLOWER_BALL, SHRINK_PADDLE };
struct PowerUp {
    float x, y;
    float size;
    float dy;
    bool active;
    PowerUpType type;
} powerUps[10];
int powerUpCount = 0;

// Game variables
int lives = 3;
int score = 0;
int totalBricks = 0;
int activeBricks = 0;
float gameTime = 0;
float lastTime = 0;
bool gamePaused = false;

// Mouse position
int mouseX = WINDOW_WIDTH / 2;

// Function declarations
void init();
void display();
void reshape(int w, int h);
void keyboard(unsigned char key, int x, int y);
void mouse(int button, int state, int x, int y);
void mouseMotion(int x, int y);
void timer(int value);
void drawText(const char* text, float x, float y, void* font);
void drawRect(float x, float y, float width, float height);
void drawCircle(float x, float y, float radius);
void initBricks();
void resetBall();
void updateGame();
void checkCollisions();
void drawMenu();
void drawGame();
void drawPaused();
void drawGameOver();
void spawnPowerUp(float x, float y);
void updatePowerUps();
void applyPowerUp(PowerUpType type);

void init() {
    glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);
    
    // Initialize paddle
    paddle.width = 100;
    paddle.height = 15;
    paddle.x = WINDOW_WIDTH / 2 - paddle.width / 2;
    paddle.y = 30;
    paddle.speed = 8.0f;
    
    // Initialize ball
    ball.radius = 8;
    ball.speed = 3.0f;
    resetBall();
    
    // Initialize bricks
    initBricks();
    
    // Seed random
    srand(time(NULL));
    
    lastTime = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
}

void initBricks() {
    totalBricks = 0;
    activeBricks = 0;
    
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 10; j++) {
            bricks[i][j].width = 70;
            bricks[i][j].height = 20;
            bricks[i][j].x = j * 80 + 10;
            bricks[i][j].y = WINDOW_HEIGHT - (i * 30 + 50);
            bricks[i][j].active = true;
            bricks[i][j].color = i % 5;
            bricks[i][j].hits = (i < 2) ? 2 : 1; // Top 2 rows need 2 hits
            totalBricks++;
            activeBricks++;
        }
    }
}

void resetBall() {
    ball.x = paddle.x + paddle.width / 2;
    ball.y = paddle.y + paddle.height + ball.radius + 5;
    float angle = -60 + (rand() % 60); // -60 to 0 degrees
    angle = angle * 3.14159f / 180.0f;
    ball.dx = ball.speed * sin(angle);
    ball.dy = ball.speed * cos(angle);
    ball.active = true;
}

void drawText(const char* text, float x, float y, void* font) {
    glRasterPos2f(x, y);
    while (*text) {
        glutBitmapCharacter(font, *text);
        text++;
    }
}

void drawRect(float x, float y, float width, float height) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
}

void drawCircle(float x, float y, float radius) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= 30; i++) {
        float angle = i * 2.0f * 3.14159f / 30;
        glVertex2f(x + cos(angle) * radius, y + sin(angle) * radius);
    }
    glEnd();
}

void drawMenu() {
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText("DX BALL", WINDOW_WIDTH / 2 - 50, WINDOW_HEIGHT / 2 + 100, GLUT_BITMAP_TIMES_ROMAN_24);
    
    glColor3f(0.8f, 0.8f, 0.8f);
    drawText("Press SPACE to Start", WINDOW_WIDTH / 2 - 80, WINDOW_HEIGHT / 2, GLUT_BITMAP_HELVETICA_18);
    drawText("Press ESC to Exit", WINDOW_WIDTH / 2 - 70, WINDOW_HEIGHT / 2 - 40, GLUT_BITMAP_HELVETICA_18);
    
    glColor3f(0.6f, 0.6f, 0.6f);
    drawText("Controls:", 50, 150, GLUT_BITMAP_HELVETICA_12);
    drawText("Move Mouse or Arrow Keys - Move Paddle", 50, 130, GLUT_BITMAP_HELVETICA_12);
    drawText("P - Pause Game", 50, 110, GLUT_BITMAP_HELVETICA_12);
    drawText("Power-ups: Extra Life, Speed Change, Paddle Size", 50, 90, GLUT_BITMAP_HELVETICA_12);
}

void drawGame() {
    char buffer[100];
    
    // Draw bricks
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 10; j++) {
            if (bricks[i][j].active) {
                // Set color based on brick color and hits
                float brightness = (bricks[i][j].hits == 2) ? 1.0f : 0.7f;
                switch (bricks[i][j].color) {
                    case 0: glColor3f(1.0f * brightness, 0.2f * brightness, 0.2f * brightness); break;
                    case 1: glColor3f(0.2f * brightness, 1.0f * brightness, 0.2f * brightness); break;
                    case 2: glColor3f(0.2f * brightness, 0.4f * brightness, 1.0f * brightness); break;
                    case 3: glColor3f(1.0f * brightness, 1.0f * brightness, 0.2f * brightness); break;
                    case 4: glColor3f(1.0f * brightness, 0.6f * brightness, 0.2f * brightness); break;
                }
                drawRect(bricks[i][j].x, bricks[i][j].y, bricks[i][j].width, bricks[i][j].height);
                
                // Draw border
                glColor3f(0.0f, 0.0f, 0.0f);
                glLineWidth(2.0f);
                glBegin(GL_LINE_LOOP);
                glVertex2f(bricks[i][j].x, bricks[i][j].y);
                glVertex2f(bricks[i][j].x + bricks[i][j].width, bricks[i][j].y);
                glVertex2f(bricks[i][j].x + bricks[i][j].width, bricks[i][j].y + bricks[i][j].height);
                glVertex2f(bricks[i][j].x, bricks[i][j].y + bricks[i][j].height);
                glEnd();
            }
        }
    }
    
    // Draw paddle
    glColor3f(0.9f, 0.9f, 0.9f);
    drawRect(paddle.x, paddle.y, paddle.width, paddle.height);
    glColor3f(0.3f, 0.3f, 0.3f);
    glLineWidth(2.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(paddle.x, paddle.y);
    glVertex2f(paddle.x + paddle.width, paddle.y);
    glVertex2f(paddle.x + paddle.width, paddle.y + paddle.height);
    glVertex2f(paddle.x, paddle.y + paddle.height);
    glEnd();
    
    // Draw ball
    glColor3f(1.0f, 0.3f, 0.3f);
    drawCircle(ball.x, ball.y, ball.radius);
    glColor3f(1.0f, 0.6f, 0.6f);
    drawCircle(ball.x, ball.y, ball.radius * 0.5f);
    
    // Draw power-ups
    for (int i = 0; i < powerUpCount; i++) {
        if (powerUps[i].active) {
            switch (powerUps[i].type) {
                case EXTRA_LIFE: glColor3f(0.2f, 1.0f, 0.2f); break;
                case FASTER_BALL: glColor3f(1.0f, 0.2f, 0.2f); break;
                case WIDER_PADDLE: glColor3f(0.2f, 0.4f, 1.0f); break;
                case SLOWER_BALL: glColor3f(0.2f, 1.0f, 1.0f); break;
                case SHRINK_PADDLE: glColor3f(1.0f, 0.5f, 0.0f); break;
            }
            drawCircle(powerUps[i].x, powerUps[i].y, powerUps[i].size);
        }
    }
    
    // Draw HUD
    glColor3f(1.0f, 1.0f, 1.0f);
    sprintf(buffer, "Lives: %d", lives);
    drawText(buffer, 10, WINDOW_HEIGHT - 20, GLUT_BITMAP_HELVETICA_18);
    
    sprintf(buffer, "Score: %d", score);
    drawText(buffer, 150, WINDOW_HEIGHT - 20, GLUT_BITMAP_HELVETICA_18);
    
    sprintf(buffer, "Time: %.1f", gameTime);
    drawText(buffer, 350, WINDOW_HEIGHT - 20, GLUT_BITMAP_HELVETICA_18);
    
    sprintf(buffer, "Bricks: %d/%d", activeBricks, totalBricks);
    drawText(buffer, 550, WINDOW_HEIGHT - 20, GLUT_BITMAP_HELVETICA_18);
}

void drawPaused() {
    drawGame();
    
    // Draw semi-transparent overlay
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, 0.7f);
    drawRect(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT);
    glDisable(GL_BLEND);
    
    glColor3f(1.0f, 1.0f, 1.0f);
    drawText("PAUSED", WINDOW_WIDTH / 2 - 40, WINDOW_HEIGHT / 2 + 20, GLUT_BITMAP_TIMES_ROMAN_24);
    drawText("Press P to Resume", WINDOW_WIDTH / 2 - 70, WINDOW_HEIGHT / 2 - 20, GLUT_BITMAP_HELVETICA_18);
    drawText("Press ESC to Exit", WINDOW_WIDTH / 2 - 65, WINDOW_HEIGHT / 2 - 50, GLUT_BITMAP_HELVETICA_18);
}


void drawGameOver() {
    char buffer[100];
    
    glColor3f(1.0f, 0.3f, 0.3f);
    drawText("GAME OVER", WINDOW_WIDTH / 2 - 70, WINDOW_HEIGHT / 2 + 50, GLUT_BITMAP_TIMES_ROMAN_24);
    
    glColor3f(1.0f, 1.0f, 1.0f);
    sprintf(buffer, "Final Score: %d", score);
    drawText(buffer, WINDOW_WIDTH / 2 - 60, WINDOW_HEIGHT / 2, GLUT_BITMAP_HELVETICA_18);
    
    sprintf(buffer, "Time: %.1f seconds", gameTime);
    drawText(buffer, WINDOW_WIDTH / 2 - 70, WINDOW_HEIGHT / 2 - 30, GLUT_BITMAP_HELVETICA_18);
    
    glColor3f(0.8f, 0.8f, 0.8f);
    drawText("Press SPACE to Restart", WINDOW_WIDTH / 2 - 85, WINDOW_HEIGHT / 2 - 80, GLUT_BITMAP_HELVETICA_18);
    drawText("Press ESC to Exit", WINDOW_WIDTH / 2 - 65, WINDOW_HEIGHT / 2 - 110, GLUT_BITMAP_HELVETICA_18);
}

void drawWin() {
    char buffer[100];
    
    glColor3f(0.2f, 1.0f, 0.2f);
    drawText("YOU WIN!", WINDOW_WIDTH / 2 - 60, WINDOW_HEIGHT / 2 + 50, GLUT_BITMAP_TIMES_ROMAN_24);
    
    glColor3f(1.0f, 1.0f, 1.0f);
    sprintf(buffer, "Final Score: %d", score);
    drawText(buffer, WINDOW_WIDTH / 2 - 60, WINDOW_HEIGHT / 2, GLUT_BITMAP_HELVETICA_18);
    
    sprintf(buffer, "Time: %.1f seconds", gameTime);
    drawText(buffer, WINDOW_WIDTH / 2 - 70, WINDOW_HEIGHT / 2 - 30, GLUT_BITMAP_HELVETICA_18);
    
    glColor3f(0.8f, 0.8f, 0.8f);
    drawText("Press SPACE to Play Again", WINDOW_WIDTH / 2 - 95, WINDOW_HEIGHT / 2 - 80, GLUT_BITMAP_HELVETICA_18);
    drawText("Press ESC to Exit", WINDOW_WIDTH / 2 - 65, WINDOW_HEIGHT / 2 - 110, GLUT_BITMAP_HELVETICA_18);
}


void display() {
    glClear(GL_COLOR_BUFFER_BIT);
    
    switch (gameState) {
        case MENU:
            drawMenu();
            break;
        case PLAYING:
            drawGame();
            break;
        case PAUSED:
            drawPaused();
            break;
        case GAME_OVER:
            drawGameOver();
            break;
        case WIN:
            drawWin();
            break;
    }
    
    glutSwapBuffers();
}

void spawnPowerUp(float x, float y) {
    if (powerUpCount < 10 && rand() % 100 < 30) { // 30% chance
        powerUps[powerUpCount].x = x;
        powerUps[powerUpCount].y = y;
        powerUps[powerUpCount].size = 10;
        powerUps[powerUpCount].dy = -2.0f;
        powerUps[powerUpCount].active = true;
        
        int randType = rand() % 5;
        powerUps[powerUpCount].type = (PowerUpType)randType;
        
        powerUpCount++;
    }
}

void applyPowerUp(PowerUpType type) {
    switch (type) {
        case EXTRA_LIFE:
            lives++;
            break;
        case FASTER_BALL:
            ball.speed += 1.0f;
            if (ball.speed > 8.0f) ball.speed = 8.0f;
            break;
        case WIDER_PADDLE:
            paddle.width += 20;
            if (paddle.width > 200) paddle.width = 200;
            break;
        case SLOWER_BALL:
            ball.speed -= 1.0f;
            if (ball.speed < 2.0f) ball.speed = 2.0f;
            break;
        case SHRINK_PADDLE:
            paddle.width -= 20;
            if (paddle.width < 50) paddle.width = 50;
            break;
    }
}

void updatePowerUps() {
    for (int i = 0; i < powerUpCount; i++) {
        if (powerUps[i].active) {
            powerUps[i].y += powerUps[i].dy;
            
            // Check collision with paddle
            if (powerUps[i].y - powerUps[i].size <= paddle.y + paddle.height &&
                powerUps[i].y + powerUps[i].size >= paddle.y &&
                powerUps[i].x + powerUps[i].size >= paddle.x &&
                powerUps[i].x - powerUps[i].size <= paddle.x + paddle.width) {
                applyPowerUp(powerUps[i].type);
                powerUps[i].active = false;
                score += 50;
            }
            
            // Remove if off screen
            if (powerUps[i].y < 0) {
                powerUps[i].active = false;
            }
        }
    }
}

void checkCollisions() {
    // Ball-wall collisions
    if (ball.x - ball.radius <= 0 || ball.x + ball.radius >= WINDOW_WIDTH) {
        ball.dx = -ball.dx;
    }
    if (ball.y + ball.radius >= WINDOW_HEIGHT) {
        ball.dy = -ball.dy;
    }
    
    // Ball falls below paddle
    if (ball.y - ball.radius <= 0) {
        lives--;
        if (lives <= 0) {
            gameState = GAME_OVER;
        } else {
            resetBall();
        }
        return;
    }
    
    // Ball-paddle collision
    if (ball.y - ball.radius <= paddle.y + paddle.height &&
        ball.y + ball.radius >= paddle.y &&
        ball.x >= paddle.x &&
        ball.x <= paddle.x + paddle.width) {
        if (ball.dy < 0) {
            ball.dy = -ball.dy;
            // Add spin based on where it hit the paddle
            float hitPos = (ball.x - paddle.x) / paddle.width; // 0 to 1
            float angle = (hitPos - 0.5f) * 60.0f; // -30 to 30 degrees
            angle = angle * 3.14159f / 180.0f;
            float speed = sqrt(ball.dx * ball.dx + ball.dy * ball.dy);
            ball.dx = speed * sin(angle);
            ball.dy = speed * cos(angle);
            if (ball.dy < 0) ball.dy = -ball.dy;
        }
    }
    
    // Ball-brick collisions
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 10; j++) {
            if (bricks[i][j].active) {
                if (ball.x + ball.radius >= bricks[i][j].x &&
                    ball.x - ball.radius <= bricks[i][j].x + bricks[i][j].width &&
                    ball.y + ball.radius >= bricks[i][j].y &&
                    ball.y - ball.radius <= bricks[i][j].y + bricks[i][j].height) {
                    
                    // Determine collision side
                    float overlapLeft = ball.x + ball.radius - bricks[i][j].x;
                    float overlapRight = bricks[i][j].x + bricks[i][j].width - (ball.x - ball.radius);
                    float overlapTop = bricks[i][j].y + bricks[i][j].height - (ball.y - ball.radius);
                    float overlapBottom = ball.y + ball.radius - bricks[i][j].y;
                    
                    float minOverlap = overlapLeft;
                    if (overlapRight < minOverlap) minOverlap = overlapRight;
                    if (overlapTop < minOverlap) minOverlap = overlapTop;
                    if (overlapBottom < minOverlap) minOverlap = overlapBottom;
                    
                    if (minOverlap == overlapLeft || minOverlap == overlapRight) {
                        ball.dx = -ball.dx;
                    } else {
                        ball.dy = -ball.dy;
                    }
                    
                    bricks[i][j].hits--;
                    if (bricks[i][j].hits <= 0) {
                        bricks[i][j].active = false;
                        activeBricks--;
                        score += 10;
                        
                        // Spawn power-up
                        spawnPowerUp(bricks[i][j].x + bricks[i][j].width / 2,
                                    bricks[i][j].y + bricks[i][j].height / 2);
                        
                        if (activeBricks == 0) {
                            gameState = WIN;
                        }
                    } else {
                        score += 5;
                    }
                    
                    return;
                }
            }
        }
    }
}

void updateGame() {
    if (gameState != PLAYING) return;
    
    // Update ball position
    ball.x += ball.dx;
    ball.y += ball.dy;
    
    // Gradually increase ball speed
    float speedIncrease = 0.001f;
    float magnitude = sqrt(ball.dx * ball.dx + ball.dy * ball.dy);
    if (magnitude < 8.0f) {
        ball.dx += ball.dx / magnitude * speedIncrease;
        ball.dy += ball.dy / magnitude * speedIncrease;
    }
    
    // Update power-ups
    updatePowerUps();
    
    // Check collisions
    checkCollisions();
    
    // Update game time
    float currentTime = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    gameTime += currentTime - lastTime;
    lastTime = currentTime;
}

void keyboard(unsigned char key, int x, int y) {
    switch (key) {
        case 27: // ESC
            exit(0);
            break;
        case ' ':
            if (gameState == MENU || gameState == GAME_OVER || gameState == WIN) {
                lives = 3;
                score = 0;
                gameTime = 0;
                powerUpCount = 0;
                paddle.width = 100;
                ball.speed = 3.0f;
                initBricks();
                resetBall();
                gameState = PLAYING;
                lastTime = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
            }
            break;
        case 'p':
        case 'P':
            if (gameState == PLAYING) {
                gameState = PAUSED;
            } else if (gameState == PAUSED) {
                gameState = PLAYING;
                lastTime = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
            }
            break;
    }
    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    if (gameState == PLAYING) {
        switch (key) {
            case GLUT_KEY_LEFT:
                paddle.x -= paddle.speed;
                if (paddle.x < 0) paddle.x = 0;
                break;
            case GLUT_KEY_RIGHT:
                paddle.x += paddle.speed;
                if (paddle.x + paddle.width > WINDOW_WIDTH) 
                    paddle.x = WINDOW_WIDTH - paddle.width;
                break;
        }
    }
    glutPostRedisplay();
}

void mouseMotion(int x, int y) {
    if (gameState == PLAYING) {
        paddle.x = x - paddle.width / 2;
        if (paddle.x < 0) paddle.x = 0;
        if (paddle.x + paddle.width > WINDOW_WIDTH) 
            paddle.x = WINDOW_WIDTH - paddle.width;
    }
    glutPostRedisplay();
}

void passiveMouseMotion(int x, int y) {
    mouseMotion(x, y);
}

void timer(int value) {
    updateGame();
    glutPostRedisplay();
    glutTimerFunc(16, timer, 0); // ~60 FPS
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("DX Ball - CSE 426 Project");
    
    init();
    
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutMotionFunc(mouseMotion);
    glutPassiveMotionFunc(passiveMouseMotion);
    glutTimerFunc(0, timer, 0);
    
    glutMainLoop();
    return 0;
}
