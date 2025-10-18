# DX Ball Game - OpenGL/GLUT Implementation
<img width="797" height="619" alt="dxball3" src="https://github.com/user-attachments/assets/60879d3d-4b69-4f86-8c83-19f109d82cef" />

## 📋 Project Details

**Course:** CSE 426 - Computer Graphics Lab  
**Term:** Spring 2025  
**Project:** DX Ball Game Implementation  
**Technology Stack:** C++, OpenGL, GLUT  

---

## 🎮 Game Overview

DX Ball is a classic arcade-style brick-breaking game where players control a paddle to deflect a ball and destroy colored bricks arranged at the top of the screen. The objective is to clear all bricks while preventing the ball from falling below the paddle. The game features progressive difficulty with increasing ball speed and various power-ups that modify gameplay.

### Game Features

#### Core Gameplay
- **Paddle Control:** Responsive paddle movement using mouse or keyboard
- **Ball Physics:** Realistic ball bouncing with angle-based deflection
- **Brick Layout:** 8 rows × 10 columns (80 total bricks)
- **Lives System:** 3 lives to complete the level
- **Progressive Difficulty:** Ball speed increases gradually over time
- **Scoring System:** Points awarded for breaking bricks and collecting power-ups

#### Power-ups (5 Types)
1. **Extra Life** (Green) - Adds one life to player's count
2. **Faster Ball** (Red) - Increases ball speed
3. **Wider Paddle** (Blue) - Expands paddle width for easier control
4. **Slower Ball** (Cyan) - Decreases ball speed for better control
5. **Shrink Paddle** (Orange) - Reduces paddle width (challenge)

#### Additional Features
- **Multi-colored Bricks:** 5 distinct colors (Red, Green, Blue, Yellow, Orange)
- **Durable Bricks:** Top 2 rows require 2 hits to destroy
- **Paddle Spin Mechanics:** Ball angle varies based on paddle hit location
- **Real-time HUD:** Displays lives, score, time, and remaining bricks
- **Menu System:** Start, pause, game over, and win screens
- **Smooth Animation:** 60 FPS rendering for fluid gameplay

---

## 🎯 Game Logic

### 1. Game States
The game operates in five distinct states:

```
MENU → PLAYING ⇄ PAUSED → GAME_OVER/WIN → MENU
```

- **MENU:** Initial screen with game instructions
- **PLAYING:** Active gameplay state
- **PAUSED:** Game frozen, preserving state
- **GAME_OVER:** Player lost all lives
- **WIN:** All bricks destroyed

### 2. Physics Engine

#### Ball Movement
```
Position Update:
ball.x += ball.dx
ball.y += ball.dy

Speed Calculation:
magnitude = √(dx² + dy²)

Gradual Speed Increase:
Every frame: speed += 0.001 (capped at 8.0)
```

#### Collision Detection

**Wall Collisions:**
```
Left/Right Wall: if (x ± radius touches boundary) → reverse dx
Top Wall: if (y + radius >= HEIGHT) → reverse dy
Bottom: if (y - radius <= 0) → lose life, reset ball
```

**Paddle Collision:**
```
Conditions:
- Ball bottom touches paddle top
- Ball x-position within paddle bounds

Response:
1. Reverse vertical direction (dy = -dy)
2. Calculate hit position: hitPos = (ball.x - paddle.x) / paddle.width
3. Apply angle: angle = (hitPos - 0.5) × 60° (-30° to +30°)
4. Update velocity vectors based on angle
```

**Brick Collision:**
```
Detection:
- Check ball bounding box overlap with brick
- Calculate overlap on all four sides

Response:
1. Find minimum overlap (determines collision side)
2. Reverse appropriate velocity component (dx or dy)
3. Decrement brick hit counter
4. Award points: 5 points per hit, 10 for destruction
5. Spawn power-up (30% probability)
6. Remove brick if hits = 0
```

### 3. Power-up System

**Spawning:**
```
Trigger: Brick destruction
Probability: 30% per brick
Drop Speed: -2.0 units/frame (falling downward)
```

**Collection:**
```
Detection: Power-up bounding circle intersects paddle rectangle
Effect: Immediate application of power-up type
Bonus: +50 points per collection
```

**Power-up Effects:**
```c++
EXTRA_LIFE:     lives++
FASTER_BALL:    ball.speed += 1.0 (max 8.0)
WIDER_PADDLE:   paddle.width += 20 (max 200)
SLOWER_BALL:    ball.speed -= 1.0 (min 2.0)
SHRINK_PADDLE:  paddle.width -= 20 (min 50)
```

### 4. Game Progression

**Initialization:**
1. Create 80 bricks in 8×10 grid
2. Top 2 rows (16 bricks) require 2 hits
3. Remaining 6 rows require 1 hit
4. Assign colors cyclically (5 colors)

**Win Condition:**
```
if (activeBricks == 0) → gameState = WIN
```

**Lose Condition:**
```
if (ball falls below paddle AND lives == 0) → gameState = GAME_OVER
```

---

## 🛠️ Implementation Steps

#### Game Loop Structure
```c++
void timer(int value) {
    if (gameState == PLAYING) {
        updateGame();      // Update positions and logic
    }
    glutPostRedisplay();   // Trigger redraw
    glutTimerFunc(16, timer, 0);  // ~60 FPS
}

void updateGame() {
    // Update ball position
    ball.x += ball.dx;
    ball.y += ball.dy;
    
    // Check collisions
    checkCollisions();
    
    // Update power-ups
    updatePowerUps();
    
    // Update game time
    gameTime += deltaTime;
}
```

### Rendering System

#### Drawing Primitives
```c++
// Rectangle (for paddle and bricks)
void drawRect(float x, float y, float w, float h) {
    glBegin(GL_QUADS);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
}

// Circle (for ball and power-ups)
void drawCircle(float x, float y, float radius) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= 30; i++) {
        float angle = i * 2.0f * PI / 30;
        glVertex2f(x + cos(angle) * radius, 
                   y + sin(angle) * radius);
    }
    glEnd();
}

// Text (for HUD and menus)
void drawText(const char* text, float x, float y, void* font) {
    glRasterPos2f(x, y);
    while (*text) {
        glutBitmapCharacter(font, *text);
        text++;
    }
}
```

## 🎮 Controls

| Input | Action |
|-------|--------|
| **Mouse Movement** | Move paddle horizontally |
| **Left Arrow** | Move paddle left |
| **Right Arrow** | Move paddle right |
| **SPACE** | Start game / Restart after game over |
| **P** | Pause / Resume game |
| **ESC** | Exit game |

---

## 📊 Scoring System

| Action | Points |
|--------|--------|
| Hit brick (not destroyed) | +5 |
| Destroy brick | +10 |
| Collect power-up | +50 |

---
<img width="797" height="619" alt="dxball3" src="https://github.com/user-attachments/assets/511eab8b-ba09-4628-aca9-2acaf9bf34d1" />
<img width="765" height="567" alt="dxball1" src="https://github.com/user-attachments/assets/c75d6c15-a211-45cb-8a36-75b213037cf2" />
<img width="795" height="563" alt="dxball2" src="https://github.com/user-attachments/assets/3bd0fa00-7768-4b5f-9c04-8dcb2b28fb22" />

## 🎯 Project Requirements Checklist

### Basic Requirements (30 Points)
- [x] **Base game functionality (20 points)**
  - [x] Playable game with paddle and ball
  - [x] Brick destruction mechanics
  - [x] Lives system (3 lives)
  - [x] Ball speed increases over time
  - [x] Display time, points, and lives
  
- [x] **Menu system (5 points)**
  - [x] Menu page with start/exit
  - [x] Navigation between screens
  
- [x] **Pause/Exit functionality (5 points)**
  - [x] Pause game anytime
  - [x] Exit game anytime

### Power-ups (Required: 3, Implemented: 5)
- [x] Extra life
- [x] Faster ball speed
- [x] Wider paddle
- [x] Slower ball speed
- [x] Shrinking paddle

### Bonus Features (Up to 15 Points)
- [x] Multiple brick colors
- [x] Durable bricks (multi-hit)
- [x] Advanced paddle mechanics (spin effect)
- [x] Power-up drop system with visual indicators
- [x] Smooth animations and visual polish
- [x] Score tracking system
- [x] Win/Game Over screens with statistics

---

## 📚 Technical Concepts Used

### Computer Graphics Concepts
- **2D Transformations:** Translation for object movement
- **Geometric Primitives:** Points, lines, circles, rectangles
- **Rasterization:** Converting geometric shapes to pixels
- **Double Buffering:** Smooth animation without flicker
- **Color Theory:** RGB color model for visual variety
- **Coordinate Systems:** 2D Cartesian coordinates

### Programming Concepts
- **Object-Oriented Design:** Structures for game entities
- **Game Loop Pattern:** Update-render cycle
- **State Machine:** Game state management
- **Collision Detection:** AABB and circle-rectangle intersection
- **Vector Mathematics:** Velocity, direction, magnitude calculations
- **Event-Driven Programming:** Input handling callbacks

### OpenGL/GLUT Functions Used
```c++
// Initialization
glutInit(), glutInitDisplayMode(), glutCreateWindow()
glClearColor(), glMatrixMode(), gluOrtho2D()

// Rendering
glClear(), glBegin(), glEnd(), glVertex2f()
glColor3f(), glColor4f(), glutSwapBuffers()

// Primitives
GL_POINTS, GL_LINES, GL_QUADS, GL_TRIANGLE_FAN

// Input Handling
glutKeyboardFunc(), glutSpecialFunc()
glutMotionFunc(), glutPassiveMotionFunc()

// Animation
glutTimerFunc(), glutPostRedisplay()

// Text Rendering
glRasterPos2f(), glutBitmapCharacter()
GLUT_BITMAP_HELVETICA_18, GLUT_BITMAP_TIMES_ROMAN_24
```

---

## 🐛 Known Issues and Limitations

1. **No persistent storage:** Scores reset on game restart
2. **Single level:** Game ends after clearing all bricks
3. **No sound:** Audio not implemented
4. **Fixed resolution:** Window size is hardcoded
---

## 👥 Credits and Acknowledgments

**Developed for:** CSE 426 - Computer Graphics Lab  
**Technology:** OpenGL, GLUT, C++  
**Developed By:** 
- Nazmul Yeakin Iqra - 21201128
- Naimul Islam - 21201142
---

![opengl](https://github.com/user-attachments/assets/baf1d676-ca9e-490c-a676-d1b4663f93d9)


**Last Updated:** October 2025  
**Version:** 1.0  
**Status:** ✅ Complete and Functional
