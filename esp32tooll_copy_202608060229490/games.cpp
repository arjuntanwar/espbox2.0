#include "games.h"
#include "utils.h"
#include "icons.h"
#include "menu.h"
#include "pins.h"
#include <U8g2lib.h>
#include <EEPROM.h>

extern U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2;

// =============================================
// EEPROM HIGH SCORE
// =============================================
#define EEPROM_HIGHSCORE_START 100
#define HIGHSCORE_MAGIC 0xABCD
#define HIGHSCORE_VERSION 1

struct HighscoreData {
  uint16_t magic;
  uint8_t version;
  int scores[MAX_GAMES];
  uint16_t checksum;
};

HighscoreData hsData;
bool hsInitialized = false;

// =============================================
// GAME NAMES
// =============================================
const char* gameNames[] = {
  "SNAKE",
  "TETRIS",
  "FLAPPY",
  "2048",
  "BREAKOUT",
  "FROGGER",
  "HELICOPTER",
  "PAC-MAN",
  "PONG",
  "MAZE",
  "SPACE"
};

// =============================================
// GAME STATE
// =============================================
GameState currentState = STATE_MENU;
int currentGame = 0;
int menuSelection = 0;
int menuScroll = 0;
#define VISIBLE_MENU_ITEMS 4

// =============================================
// HIGH SCORE SYSTEM
// =============================================
uint16_t calculateChecksum() {
  uint16_t checksum = 0;
  checksum += hsData.magic;
  checksum += hsData.version;
  for (int i = 0; i < MAX_GAMES; i++) {
    checksum += hsData.scores[i];
  }
  return checksum;
}

void initHighscores() {
  EEPROM.begin(512);
  
  EEPROM.get(EEPROM_HIGHSCORE_START, hsData);
  
  if (hsData.magic != HIGHSCORE_MAGIC || 
      hsData.version != HIGHSCORE_VERSION ||
      hsData.checksum != calculateChecksum()) {
    
    hsData.magic = HIGHSCORE_MAGIC;
    hsData.version = HIGHSCORE_VERSION;
    for (int i = 0; i < MAX_GAMES; i++) {
      hsData.scores[i] = 0;
    }
    hsData.checksum = calculateChecksum();
    EEPROM.put(EEPROM_HIGHSCORE_START, hsData);
    EEPROM.commit();
  }
  
  hsInitialized = true;
}

int getHighScore(int gameId) {
  if (gameId >= 0 && gameId < MAX_GAMES) {
    return hsData.scores[gameId];
  }
  return 0;
}

void saveHighScore(int gameId, int score) {
  if (gameId >= 0 && gameId < MAX_GAMES && score > hsData.scores[gameId]) {
    hsData.scores[gameId] = score;
    hsData.checksum = calculateChecksum();
    EEPROM.put(EEPROM_HIGHSCORE_START, hsData);
    EEPROM.commit();
  }
}

// =============================================
// SNAKE GAME
// =============================================
struct Point { int x, y; };
Point snakeBody[MAX_SNAKE_LENGTH];
int snakeLen = 3;
Point snakeFood;
int snakeDir = 0;
int snakeNextDir = 0;
int snakeScore = 0;
bool snakeOver = false;
bool snakeWon = false;
int snakeSpeed = 150;
unsigned long snakeLastMove = 0;

void initSnake() {
  snakeLen = 3;
  snakeBody[0].x = GRID_WIDTH/2;
  snakeBody[0].y = GRID_HEIGHT/2;
  snakeBody[1].x = GRID_WIDTH/2-1;
  snakeBody[1].y = GRID_HEIGHT/2;
  snakeBody[2].x = GRID_WIDTH/2-2;
  snakeBody[2].y = GRID_HEIGHT/2;
  snakeDir = 0;
  snakeNextDir = 0;
  snakeOver = false;
  snakeWon = false;
  snakeScore = 0;
  snakeSpeed = 200;
  snakeFood.x = random(0, GRID_WIDTH);
  snakeFood.y = random(0, GRID_HEIGHT);
  snakeLastMove = millis();
}

void updateSnake() {
  if (snakeOver || snakeWon) return;
  
  if (millis() - snakeLastMove > snakeSpeed) {
    snakeDir = snakeNextDir;
    Point head = snakeBody[0];
    
    switch(snakeDir) {
      case 0: head.x++; break;
      case 1: head.y++; break;
      case 2: head.x--; break;
      case 3: head.y--; break;
    }
    
    if (head.x < 0 || head.x >= GRID_WIDTH || head.y < 0 || head.y >= GRID_HEIGHT) {
      snakeOver = true;
      return;
    }
    
    if (head.x == snakeFood.x && head.y == snakeFood.y) {
      if (snakeLen < MAX_SNAKE_LENGTH) {
        snakeLen++;
        for (int i = snakeLen-1; i > 0; i--) snakeBody[i] = snakeBody[i-1];
        snakeBody[0] = head;
        if (snakeLen >= MAX_SNAKE_LENGTH) { snakeWon = true; return; }
        if (snakeSpeed > 80) snakeSpeed -= 5;
        snakeFood.x = random(0, GRID_WIDTH);
        snakeFood.y = random(0, GRID_HEIGHT);
      }
    } else {
      for (int i = snakeLen-1; i > 0; i--) snakeBody[i] = snakeBody[i-1];
      snakeBody[0] = head;
    }
    
    for (int i = 1; i < snakeLen; i++) {
      if (snakeBody[0].x == snakeBody[i].x && snakeBody[0].y == snakeBody[i].y) {
        snakeOver = true;
        return;
      }
    }
    snakeLastMove = millis();
  }
}

void drawSnake() {
  u8g2.clearBuffer();
  u8g2.drawFrame(0, 0, 128, 64);
  int cw = 128 / GRID_WIDTH, ch = 64 / GRID_HEIGHT;
  
  for (int i = 0; i < snakeLen; i++) {
    int x = snakeBody[i].x * cw, y = snakeBody[i].y * ch;
    if (i == 0) u8g2.drawBox(x+1, y+1, cw-2, ch-2);
    else u8g2.drawFrame(x+1, y+1, cw-2, ch-2);
  }
  
  u8g2.drawCircle(snakeFood.x * cw + cw/2, snakeFood.y * ch + ch/2, 3);
  u8g2.setCursor(90, 55); u8g2.print("Sc:"); u8g2.print(snakeScore);
  u8g2.setCursor(90, 63); u8g2.print("Sp:"); u8g2.print(200 - snakeSpeed);
  
  if (snakeOver) { u8g2.setCursor(30, 30); u8g2.print("GAME OVER"); }
  else if (snakeWon) { u8g2.setCursor(30, 30); u8g2.print("YOU WIN!"); }
  
  u8g2.sendBuffer();
}

void snakeHandleInput() {
  if (isButtonPressed(BTN_UP) && snakeNextDir != 1) snakeNextDir = 3;
  if (isButtonPressed(BTN_DOWN) && snakeNextDir != 3) snakeNextDir = 1;
  if (isButtonPressed(BTN_LEFT) && snakeNextDir != 0) snakeNextDir = 2;
  if (isButtonPressed(BTN_RIGHT) && snakeNextDir != 2) snakeNextDir = 0;
  if (isButtonPressed(BTN_SELECT) && (snakeOver || snakeWon)) initSnake();
}

// =============================================
// TETRIS GAME
// =============================================
// =============================================
// TETRIS GAME - FIXED
// =============================================
#define TW 10
#define TH 16
bool tetrisGrid[TW][TH];
int tetrisPiece[4][4];
int tetrisX = 3, tetrisY = -1;
int tetrisScore = 0;
bool tetrisOver = false;
int tetrisSpeed = 500;
int tetrisNextPiece = 0;
unsigned long tetrisLastDrop = 0;

const int tetro[7][4][4] = {
  // I piece
  {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
  // O piece
  {{0,0,0,0},{0,1,1,0},{0,1,1,0},{0,0,0,0}},
  // T piece
  {{0,0,0,0},{0,1,0,0},{1,1,1,0},{0,0,0,0}},
  // S piece
  {{0,0,0,0},{0,1,1,0},{1,1,0,0},{0,0,0,0}},
  // Z piece
  {{0,0,0,0},{1,1,0,0},{0,1,1,0},{0,0,0,0}},
  // J piece
  {{0,0,0,0},{1,0,0,0},{1,1,1,0},{0,0,0,0}},
  // L piece
  {{0,0,0,0},{0,0,1,0},{1,1,1,0},{0,0,0,0}}
};

// =============================================
// TETRIS COLLISION - MOVED BEFORE spawnPiece
// =============================================
bool tetrisCollision() {
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 4; col++) {
      if (tetrisPiece[row][col]) {
        int x = tetrisX + col;
        int y = tetrisY + row;
        
        // Wall collision
        if (x < 0 || x >= TW) return true;
        
        // Bottom collision
        if (y >= TH) return true;
        
        // Grid collision (only if y is valid)
        if (y >= 0 && tetrisGrid[x][y]) return true;
      }
    }
  }
  return false;
}

// =============================================
// TETRIS SPAWN PIECE - NOW AFTER collision
// =============================================
void tetrisSpawnPiece() {
  memcpy(tetrisPiece, tetro[tetrisNextPiece], sizeof(tetrisPiece));
  tetrisNextPiece = random(0, 7);
  tetrisX = 3;
  tetrisY = -1;  // Start above screen
  
  // If piece can't spawn, game over
  if (tetrisCollision()) {
    tetrisOver = true;
  }
}

// =============================================
// TETRIS MERGE
// =============================================
void tetrisMerge() {
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 4; col++) {
      if (tetrisPiece[row][col]) {
        int x = tetrisX + col;
        int y = tetrisY + row;
        if (y >= 0 && y < TH) {
          tetrisGrid[x][y] = true;
        }
      }
    }
  }
  
  // Check and clear full lines
  for (int y = TH - 1; y >= 0; y--) {
    bool full = true;
    for (int x = 0; x < TW; x++) {
      if (!tetrisGrid[x][y]) {
        full = false;
        break;
      }
    }
    
    if (full) {
      // Move all rows above down
      for (int ny = y; ny > 0; ny--) {
        for (int x = 0; x < TW; x++) {
          tetrisGrid[x][ny] = tetrisGrid[x][ny-1];
        }
      }
      // Clear top row
      for (int x = 0; x < TW; x++) {
        tetrisGrid[x][0] = false;
      }
      tetrisScore += 100;
      y++; // Check same row again
    }
  }
  
  tetrisSpawnPiece();
}

// =============================================
// TETRIS ROTATE
// =============================================
void tetrisRotate() {
  int r[4][4] = {0};
  
  // 90° clockwise rotation
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 4; col++) {
      r[col][3 - row] = tetrisPiece[row][col];
    }
  }
  
  // Test rotation
  int oldX = tetrisX;
  int oldY = tetrisY;
  int oldPiece[4][4];
  memcpy(oldPiece, tetrisPiece, sizeof(tetrisPiece));
  memcpy(tetrisPiece, r, sizeof(tetrisPiece));
  
  // Wall kick - try shifting if rotation causes collision
  if (tetrisCollision()) {
    // Try shifting left
    tetrisX--;
    if (tetrisCollision()) {
      tetrisX += 2;  // Try shifting right
      if (tetrisCollision()) {
        tetrisX = oldX;  // Revert
        memcpy(tetrisPiece, oldPiece, sizeof(tetrisPiece));
      }
    }
  }
}

// =============================================
// TETRIS INIT
// =============================================
void initTetris() {
  // Clear grid
  for (int x = 0; x < TW; x++) {
    for (int y = 0; y < TH; y++) {
      tetrisGrid[x][y] = false;
    }
  }
  
  tetrisScore = 0;
  tetrisOver = false;
  tetrisNextPiece = random(0, 7);
  tetrisSpawnPiece();
  tetrisSpeed = 500;
  tetrisLastDrop = millis();
}

// =============================================
// TETRIS UPDATE
// =============================================
void updateTetris() {
  if (tetrisOver) return;
  
  if (millis() - tetrisLastDrop > tetrisSpeed) {
    tetrisY++;
    if (tetrisCollision()) {
      tetrisY--;
      tetrisMerge();
    }
    tetrisLastDrop = millis();
  }
}

// =============================================
// TETRIS DRAW
// =============================================
void drawTetris() {
  u8g2.clearBuffer();
  
  // Draw game border
  u8g2.drawFrame(14, 0, 82, 64);
  
  int cs = 4;  // Cell size
  
  // Draw grid blocks
  for (int x = 0; x < TW; x++) {
    for (int y = 0; y < TH; y++) {
      if (tetrisGrid[x][y]) {
        int screenX = 15 + x * cs;
        int screenY = y * cs + 1;
        u8g2.drawBox(screenX, screenY, cs-1, cs-1);
      }
    }
  }
  
  // Draw current piece
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 4; col++) {
      if (tetrisPiece[row][col]) {
        int x = tetrisX + col;
        int y = tetrisY + row;
        if (y >= 0) {
          int screenX = 15 + x * cs;
          int screenY = y * cs + 1;
          u8g2.drawFrame(screenX, screenY, cs-1, cs-1);
          u8g2.drawBox(screenX + 1, screenY + 1, cs-3, cs-3);
        }
      }
    }
  }
  
  // Draw score
  u8g2.setCursor(2, 10);
  u8g2.print("Sc:");
  u8g2.print(tetrisScore);
  
  // Draw next piece preview
  u8g2.drawFrame(100, 0, 26, 28);
  u8g2.setCursor(102, 8);
  u8g2.print("N");
  u8g2.setCursor(110, 8);
  u8g2.print("XT");
  
  // Draw next piece (centered in preview box)
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 4; col++) {
      if (tetro[tetrisNextPiece][row][col]) {
        int x = 104 + col * 5;
        int y = 14 + row * 5;
        u8g2.drawBox(x, y, 4, 4);
      }
    }
  }
  
  if (tetrisOver) {
    u8g2.setCursor(30, 30);
    u8g2.print("GAME OVER");
  }
  
  u8g2.sendBuffer();
}

// =============================================
// TETRIS INPUT HANDLER
// =============================================
void tetrisHandleInput() {
  if (tetrisOver) {
    if (isButtonPressed(BTN_SELECT)) initTetris();
    return;
  }
  
  // Move left
  if (isButtonPressed(BTN_LEFT)) {
    tetrisX--;
    if (tetrisCollision()) tetrisX++;
  }
  
  // Move right
  if (isButtonPressed(BTN_RIGHT)) {
    tetrisX++;
    if (tetrisCollision()) tetrisX--;
  }
  
  // Soft drop
  if (isButtonPressed(BTN_DOWN)) {
    tetrisY++;
    if (tetrisCollision()) {
      tetrisY--;
      tetrisMerge();
    }
    tetrisLastDrop = millis();
  }
  
  // Hard drop
  if (isButtonPressed(BTN_UP)) {
    while (!tetrisCollision()) tetrisY++;
    tetrisY--;
    tetrisMerge();
    tetrisLastDrop = millis();
  }
  
  // Rotate
  if (isButtonPressed(BTN_SELECT)) {
    tetrisRotate();
  }
}
// =============================================
// FLAPPY BIRD - FIXED SPEED
// =============================================
#define MAX_PIPES 3
struct FlappyPipe {
  int x;
  int gapY;
  bool passed;
};
FlappyPipe pipes[MAX_PIPES];
float flappyY = 32;
float flappyV = 0;
int flappyScore = 0;
bool flappyOver = false;
float flappyGravity = 0.15;
float flappyJump = -2.0;
float flappySpeed = 0.8;
unsigned long flappyLastPipe = 0;
int flappyPipeInterval = 2500;

void initFlappy() {
  flappyY = 32;
  flappyV = 0;
  flappyScore = 0;
  flappyOver = false;
  flappySpeed = 0.8;
  flappyLastPipe = millis();
  for (int i = 0; i < MAX_PIPES; i++) pipes[i].x = -1;
  pipes[0].x = 128;
  pipes[0].gapY = random(20, 40);
  pipes[0].passed = false;
}

void updateFlappy() {
  if (flappyOver) return;
  
  flappyV += flappyGravity;
  flappyY += flappyV;
  
  for (int i = 0; i < MAX_PIPES; i++) {
    if (pipes[i].x >= 0) {
      pipes[i].x -= flappySpeed;
      if (!pipes[i].passed && pipes[i].x + 8 < 30) {
        pipes[i].passed = true;
        flappyScore++;
        if (flappySpeed < 1.5) flappySpeed += 0.05;
      }
      if (pipes[i].x < -20) pipes[i].x = -1;
    }
  }
  
  if (millis() - flappyLastPipe > flappyPipeInterval) {
    for (int i = 0; i < MAX_PIPES; i++) {
      if (pipes[i].x < 0) {
        pipes[i].x = 128;
        pipes[i].gapY = random(20, 40);
        pipes[i].passed = false;
        break;
      }
    }
    flappyLastPipe = millis();
  }
  
  if (flappyY < 0 || flappyY > 60) flappyOver = true;
  
  for (int i = 0; i < MAX_PIPES; i++) {
    if (pipes[i].x >= 0 && pipes[i].x <= 35) {
      if (flappyY < pipes[i].gapY || flappyY > pipes[i].gapY + 20) {
        flappyOver = true;
      }
    }
  }
}

void drawFlappy() {
  u8g2.clearBuffer();
  u8g2.drawCircle(30, flappyY, 3);
  for (int i = 0; i < MAX_PIPES; i++) {
    if (pipes[i].x >= 0) {
      u8g2.drawBox(pipes[i].x, 0, 8, pipes[i].gapY);
      u8g2.drawBox(pipes[i].x, pipes[i].gapY + 20, 8, 64 - pipes[i].gapY - 20);
    }
  }
  u8g2.drawLine(0, 63, 128, 63);
  u8g2.setCursor(60, 5); u8g2.print("Sc:"); u8g2.print(flappyScore);
  if (flappyOver) { u8g2.setCursor(30, 30); u8g2.print("GAME OVER"); }
  u8g2.sendBuffer();
}

void flappyHandleInput() {
  if (isButtonPressed(BTN_RIGHT) && !flappyOver) flappyV = flappyJump;
  if (isButtonPressed(BTN_UP) && !flappyOver) flappyV = flappyJump;
  if (isButtonPressed(BTN_SELECT) && flappyOver) initFlappy();
}

// =============================================
// 2048 - FIXED
// =============================================
#define GRID_SIZE_2048 4
int grid2048[GRID_SIZE_2048][GRID_SIZE_2048];
int score2048 = 0;
bool game2048Over = false;
bool game2048Won = false;
bool moved2048 = false;

void addRandomTile2048() {
  int empty[16][2];
  int count = 0;
  for (int y = 0; y < GRID_SIZE_2048; y++) {
    for (int x = 0; x < GRID_SIZE_2048; x++) {
      if (grid2048[y][x] == 0) {
        empty[count][0] = x;
        empty[count][1] = y;
        count++;
      }
    }
  }
  if (count > 0) {
    int idx = random(0, count);
    grid2048[empty[idx][1]][empty[idx][0]] = (random(0, 10) < 9) ? 2 : 4;
  }
}

bool canMove2048() {
  for (int y = 0; y < GRID_SIZE_2048; y++) {
    for (int x = 0; x < GRID_SIZE_2048; x++) {
      if (grid2048[y][x] == 0) return true;
      if (x < GRID_SIZE_2048 - 1 && grid2048[y][x] == grid2048[y][x + 1]) return true;
      if (y < GRID_SIZE_2048 - 1 && grid2048[y][x] == grid2048[y + 1][x]) return true;
    }
  }
  return false;
}

bool mergeLine2048(int line[], int size) {
  bool moved = false;
  int writePos = 0;
  for (int i = 0; i < size; i++) {
    if (line[i] != 0) {
      if (writePos != i) { line[writePos] = line[i]; line[i] = 0; moved = true; }
      writePos++;
    }
  }
  for (int i = 0; i < size - 1; i++) {
    if (line[i] != 0 && line[i] == line[i + 1]) {
      line[i] *= 2;
      line[i + 1] = 0;
      score2048 += line[i];
      moved = true;
      if (line[i] == 2048) game2048Won = true;
    }
  }
  writePos = 0;
  for (int i = 0; i < size; i++) {
    if (line[i] != 0) {
      if (writePos != i) { line[writePos] = line[i]; line[i] = 0; moved = true; }
      writePos++;
    }
  }
  return moved;
}

void moveLeft2048() {
  bool moved = false;
  for (int y = 0; y < GRID_SIZE_2048; y++) {
    int line[GRID_SIZE_2048];
    for (int x = 0; x < GRID_SIZE_2048; x++) line[x] = grid2048[y][x];
    if (mergeLine2048(line, GRID_SIZE_2048)) {
      moved = true;
      for (int x = 0; x < GRID_SIZE_2048; x++) grid2048[y][x] = line[x];
    }
  }
  if (moved) { addRandomTile2048(); if (!canMove2048()) game2048Over = true; }
}

void moveRight2048() {
  bool moved = false;
  for (int y = 0; y < GRID_SIZE_2048; y++) {
    int line[GRID_SIZE_2048];
    for (int x = 0; x < GRID_SIZE_2048; x++) line[x] = grid2048[y][GRID_SIZE_2048 - 1 - x];
    if (mergeLine2048(line, GRID_SIZE_2048)) {
      moved = true;
      for (int x = 0; x < GRID_SIZE_2048; x++) grid2048[y][GRID_SIZE_2048 - 1 - x] = line[x];
    }
  }
  if (moved) { addRandomTile2048(); if (!canMove2048()) game2048Over = true; }
}

void moveUp2048() {
  bool moved = false;
  for (int x = 0; x < GRID_SIZE_2048; x++) {
    int line[GRID_SIZE_2048];
    for (int y = 0; y < GRID_SIZE_2048; y++) line[y] = grid2048[y][x];
    if (mergeLine2048(line, GRID_SIZE_2048)) {
      moved = true;
      for (int y = 0; y < GRID_SIZE_2048; y++) grid2048[y][x] = line[y];
    }
  }
  if (moved) { addRandomTile2048(); if (!canMove2048()) game2048Over = true; }
}

void moveDown2048() {
  bool moved = false;
  for (int x = 0; x < GRID_SIZE_2048; x++) {
    int line[GRID_SIZE_2048];
    for (int y = 0; y < GRID_SIZE_2048; y++) line[y] = grid2048[GRID_SIZE_2048 - 1 - y][x];
    if (mergeLine2048(line, GRID_SIZE_2048)) {
      moved = true;
      for (int y = 0; y < GRID_SIZE_2048; y++) grid2048[GRID_SIZE_2048 - 1 - y][x] = line[y];
    }
  }
  if (moved) { addRandomTile2048(); if (!canMove2048()) game2048Over = true; }
}

void init2048() {
  for (int y = 0; y < GRID_SIZE_2048; y++) {
    for (int x = 0; x < GRID_SIZE_2048; x++) grid2048[y][x] = 0;
  }
  score2048 = 0;
  game2048Over = false;
  game2048Won = false;
  addRandomTile2048();
  addRandomTile2048();
}

void update2048() {
  // Handled in input
}

void draw2048() {
  u8g2.clearBuffer();
  u8g2.setCursor(0, 10); u8g2.print("Sc:"); u8g2.print(score2048);
  int cs = 14, ox = 32, oy = 20;
  for (int y = 0; y < GRID_SIZE_2048; y++) {
    for (int x = 0; x < GRID_SIZE_2048; x++) {
      int v = grid2048[y][x];
      if (v == 0) u8g2.drawFrame(ox + x * cs, oy + y * cs, cs, cs);
      else {
        u8g2.drawBox(ox + x * cs, oy + y * cs, cs, cs);
        u8g2.setDrawColor(0);
        u8g2.setCursor(ox + x * cs + 2, oy + y * cs + 10);
        u8g2.print(v);
        u8g2.setDrawColor(1);
      }
    }
  }
  if (game2048Won) { u8g2.setCursor(30, 40); u8g2.print("YOU WIN!"); }
  if (game2048Over && !game2048Won) { u8g2.setCursor(30, 40); u8g2.print("GAME OVER"); }
  u8g2.sendBuffer();
}

void handle2048Input() {
  if (game2048Over) { if (isButtonPressed(BTN_SELECT)) init2048(); return; }
  if (isButtonPressed(BTN_LEFT)) moveLeft2048();
  if (isButtonPressed(BTN_RIGHT)) moveRight2048();
  if (isButtonPressed(BTN_UP)) moveUp2048();
  if (isButtonPressed(BTN_DOWN)) moveDown2048();
}

// =============================================
// BREAKOUT - FIXED SINGLE BALL
// =============================================
#define BRICK_ROWS 4
#define BRICK_COLS 8
bool bricks[BRICK_ROWS][BRICK_COLS];
int paddleX = 60;
float ballBX = 64, ballBY = 50;
float ballBVx = 1.0, ballBVy = -1.5;
int boScore = 0;
bool boOver = false;
int boLives = 3;
unsigned long boLastUpdate = 0;

void initBreakout() {
  for (int r = 0; r < BRICK_ROWS; r++) {
    for (int c = 0; c < BRICK_COLS; c++) bricks[r][c] = true;
  }
  paddleX = 60;
  ballBX = 64; ballBY = 50;
  ballBVx = 1.0; ballBVy = -1.5;
  boScore = 0;
  boLives = 3;
  boOver = false;
  boLastUpdate = millis();
}

void updateBreakout() {
  if (boOver) return;
  if (millis() - boLastUpdate < 30) return;
  boLastUpdate = millis();
  
  ballBX += ballBVx;
  ballBY += ballBVy;
  
  if (ballBX < 2 || ballBX > 126) ballBVx = -ballBVx;
  if (ballBY < 2) ballBVy = -ballBVy;
  
  if (ballBY > 62) { 
    boLives--; 
    if (boLives <= 0) { 
      boOver = true; 
    } else { 
      ballBX = 64; 
      ballBY = 50; 
      ballBVx = (random(0,2) == 0) ? 1.0 : -1.0;
      ballBVy = -1.5; 
    } 
  }
  
  // Paddle collision
  if (ballBY >= 54 && ballBY <= 56 && ballBX >= paddleX && ballBX <= paddleX + 20) {
    ballBVy = -ballBVy;
    int hitPos = ballBX - paddleX;
    ballBVx = (hitPos - 10) / 5.0;
    if (abs(ballBVx) < 0.5) ballBVx = (random(0,2) == 0) ? 0.5 : -0.5;
    if (abs(ballBVx) > 2.0) ballBVx = (ballBVx > 0) ? 2.0 : -2.0;
  }
  
  // Brick collision
  for (int r = 0; r < BRICK_ROWS; r++) {
    for (int c = 0; c < BRICK_COLS; c++) {
      if (bricks[r][c]) {
        int bx = 10 + c * 14, by = 10 + r * 8;
        if (ballBX >= bx && ballBX <= bx + 12 && ballBY >= by && ballBY <= by + 6) {
          bricks[r][c] = false;
          ballBVy = -ballBVy;
          boScore += 10;
        }
      }
    }
  }
  
  // Check win
  bool allGone = true;
  for (int r = 0; r < BRICK_ROWS; r++) {
    for (int c = 0; c < BRICK_COLS; c++) {
      if (bricks[r][c]) allGone = false;
    }
  }
  if (allGone) boOver = true;
}

void drawBreakout() {
  u8g2.clearBuffer();
  u8g2.drawFrame(0, 0, 128, 64);
  for (int r = 0; r < BRICK_ROWS; r++) {
    for (int c = 0; c < BRICK_COLS; c++) {
      if (bricks[r][c]) {
        int x = 10 + c * 14, y = 10 + r * 8;
        u8g2.drawBox(x, y, 12, 6);
      }
    }
  }
  u8g2.drawBox(paddleX, 56, 20, 4);
  u8g2.drawCircle(ballBX, ballBY, 3);
  u8g2.setCursor(2, 10); u8g2.print("Sc:"); u8g2.print(boScore);
  u8g2.setCursor(80, 10); u8g2.print("L:"); u8g2.print(boLives);
  if (boOver) { 
    u8g2.setCursor(25, 30); 
    u8g2.print(boLives > 0 ? "YOU WIN!" : "GAME OVER"); 
  }
  u8g2.sendBuffer();
}

void breakoutHandleInput() {
  if (isButtonPressed(BTN_LEFT)) paddleX = max(0, paddleX - 6);
  if (isButtonPressed(BTN_RIGHT)) paddleX = min(108, paddleX + 6);
  if (isButtonPressed(BTN_SELECT) && boOver) initBreakout();
}

// =============================================
// FROGGER - FIXED
// =============================================
#define FROG_SIZE 4
#define ROAD_LANES 3
#define RIVER_LANES 3
#define MAX_CARS 8
#define MAX_LOGS 6
#define LANE_HEIGHT 8
#define SAFE_ZONE_HEIGHT 6

struct Frog {
  int x, y;
  bool onLog;
  int logIndex;
};
Frog frog;
struct Car { int x, y; int speed; bool active; bool direction; };
Car cars[MAX_CARS];
struct Log { int x, y; int width; int speed; bool active; };
Log logs[MAX_LOGS];
int froggerScore = 0;
int froggerLives = 3;
bool froggerOver = false;
unsigned long froggerLastUpdate = 0;
unsigned long froggerLastSpawn = 0;

void initFrogger() {
  frog.x = SCREEN_WIDTH / 2 - FROG_SIZE / 2;
  frog.y = SCREEN_HEIGHT - SAFE_ZONE_HEIGHT - 2;
  frog.onLog = false;
  frog.logIndex = -1;
  froggerScore = 0;
  froggerLives = 3;
  froggerOver = false;
  for (int i = 0; i < MAX_CARS; i++) cars[i].active = false;
  for (int i = 0; i < MAX_LOGS; i++) logs[i].active = false;
  froggerLastUpdate = millis();
  froggerLastSpawn = millis();
}

void updateFrogger() {
  if (froggerOver) return;
  
  // Move cars and logs
  for (int i = 0; i < MAX_CARS; i++) {
    if (cars[i].active) {
      cars[i].x += cars[i].direction ? cars[i].speed : -cars[i].speed;
      if (cars[i].x > 128 || cars[i].x < -10) cars[i].active = false;
    }
  }
  for (int i = 0; i < MAX_LOGS; i++) {
    if (logs[i].active) {
      logs[i].x += logs[i].speed;
      if (logs[i].x > 128 || logs[i].x < -logs[i].width) logs[i].active = false;
    }
  }
  
  // Spawn cars and logs
  if (millis() - froggerLastSpawn > 1500) {
    for (int i = 0; i < MAX_CARS; i++) {
      if (!cars[i].active) {
        cars[i].active = true;
        cars[i].y = SCREEN_HEIGHT - SAFE_ZONE_HEIGHT - random(1, ROAD_LANES) * LANE_HEIGHT;
        cars[i].direction = random(0, 2);
        cars[i].speed = random(1, 3);
        cars[i].x = cars[i].direction ? -10 : 128;
        break;
      }
    }
    for (int i = 0; i < MAX_LOGS; i++) {
      if (!logs[i].active) {
        logs[i].active = true;
        logs[i].y = SAFE_ZONE_HEIGHT + random(0, RIVER_LANES) * LANE_HEIGHT;
        logs[i].width = random(20, 40);
        logs[i].speed = random(1, 2);
        logs[i].x = -logs[i].width;
        break;
      }
    }
    froggerLastSpawn = millis();
  }
  
  // Check car collision
  for (int i = 0; i < MAX_CARS; i++) {
    if (cars[i].active) {
      if (frog.x + FROG_SIZE > cars[i].x && frog.x < cars[i].x + 8 &&
          frog.y + FROG_SIZE > cars[i].y && frog.y < cars[i].y + 6) {
        froggerLives--;
        if (froggerLives <= 0) froggerOver = true;
        else { frog.x = SCREEN_WIDTH/2 - FROG_SIZE/2; frog.y = SCREEN_HEIGHT - SAFE_ZONE_HEIGHT - 2; }
        return;
      }
    }
  }
  
  // Check water collision
  if (frog.y < SAFE_ZONE_HEIGHT + RIVER_LANES * LANE_HEIGHT && frog.y >= SAFE_ZONE_HEIGHT) {
    bool onLog = false;
    for (int i = 0; i < MAX_LOGS; i++) {
      if (logs[i].active && frog.x + FROG_SIZE > logs[i].x && frog.x < logs[i].x + logs[i].width &&
          frog.y + FROG_SIZE > logs[i].y && frog.y < logs[i].y + 6) {
        onLog = true;
        frog.x += logs[i].speed;
        break;
      }
    }
    if (!onLog) {
      froggerLives--;
      if (froggerLives <= 0) froggerOver = true;
      else { frog.x = SCREEN_WIDTH/2 - FROG_SIZE/2; frog.y = SCREEN_HEIGHT - SAFE_ZONE_HEIGHT - 2; }
      return;
    }
  }
  
  // Check win - reached top
  if (frog.y <= SAFE_ZONE_HEIGHT) {
    froggerScore += 100;
    frog.x = SCREEN_WIDTH/2 - FROG_SIZE/2;
    frog.y = SCREEN_HEIGHT - SAFE_ZONE_HEIGHT - 2;
  }
  
  // Keep frog on screen
  if (frog.x < 0) frog.x = 0;
  if (frog.x > SCREEN_WIDTH - FROG_SIZE) frog.x = SCREEN_WIDTH - FROG_SIZE;
  if (frog.y < 0) frog.y = 0;
  if (frog.y > SCREEN_HEIGHT - FROG_SIZE) frog.y = SCREEN_HEIGHT - FROG_SIZE;
}

void drawFrogger() {
  u8g2.clearBuffer();
  u8g2.drawLine(0, SAFE_ZONE_HEIGHT, 128, SAFE_ZONE_HEIGHT);
  u8g2.drawLine(0, SCREEN_HEIGHT - SAFE_ZONE_HEIGHT, 128, SCREEN_HEIGHT - SAFE_ZONE_HEIGHT);
  
  for (int i = 0; i < MAX_CARS; i++) {
    if (cars[i].active) u8g2.drawBox(cars[i].x, cars[i].y, 8, 6);
  }
  for (int i = 0; i < MAX_LOGS; i++) {
    if (logs[i].active) u8g2.drawBox(logs[i].x, logs[i].y, logs[i].width, 6);
  }
  
  u8g2.drawBox(frog.x, frog.y, FROG_SIZE, FROG_SIZE);
  u8g2.setCursor(0, 0); u8g2.print("Sc:"); u8g2.print(froggerScore);
  u8g2.setCursor(80, 0); u8g2.print("L:"); u8g2.print(froggerLives);
  if (froggerOver) { u8g2.setCursor(30, 30); u8g2.print("GAME OVER"); }
  u8g2.sendBuffer();
}

void froggerHandleInput() {
  if (froggerOver) { if (isButtonPressed(BTN_SELECT)) initFrogger(); return; }
  if (isButtonPressed(BTN_UP)) frog.y -= LANE_HEIGHT;
  if (isButtonPressed(BTN_DOWN)) frog.y += LANE_HEIGHT;
  if (isButtonPressed(BTN_LEFT)) frog.x -= FROG_SIZE;
  if (isButtonPressed(BTN_RIGHT)) frog.x += FROG_SIZE;
}

// =============================================
// HELICOPTER - FIXED
// =============================================
#define HELI_SIZE 4
#define CAVE_SEGMENTS 32
#define HELI_X 15

struct Helicopter { float y; float velocity; };
Helicopter heli;
struct CaveSegment { int topHeight; int bottomHeight; int gapHeight; };
CaveSegment cave[CAVE_SEGMENTS];
int heliScore = 0;
bool heliOver = false;
float heliSpeed = 1.0;
float heliGravity = 0.1;
float heliLift = -1.5;
int caveOffset = 0;
unsigned long heliLastUpdate = 0;

void initHelicopter() {
  heli.y = 32;
  heli.velocity = 0;
  heliScore = 0;
  heliOver = false;
  heliSpeed = 1.0;
  caveOffset = 0;
  heliLastUpdate = millis();
  for (int i = 0; i < CAVE_SEGMENTS; i++) {
    cave[i].gapHeight = 28 + random(-5, 6);
    cave[i].gapHeight = constrain(cave[i].gapHeight, 18, 40);
    cave[i].topHeight = 15 + random(-3, 4);
    cave[i].topHeight = constrain(cave[i].topHeight, 5, 64 - cave[i].gapHeight - 5);
    cave[i].bottomHeight = 64 - cave[i].topHeight - cave[i].gapHeight;
  }
}

void updateHelicopter() {
  if (heliOver) return;
  if (millis() - heliLastUpdate < 30) return;
  heliLastUpdate = millis();
  
  heli.velocity += heliGravity;
  heli.y += heli.velocity;
  
  if (heli.y < 0) { heli.y = 0; heli.velocity = 0; }
  if (heli.y > 60) heliOver = true;
  
  caveOffset += heliSpeed;
  if (caveOffset >= 4) {
    caveOffset = 0;
    for (int i = 0; i < CAVE_SEGMENTS - 1; i++) cave[i] = cave[i + 1];
    int last = CAVE_SEGMENTS - 1;
    cave[last].gapHeight = cave[last - 1].gapHeight + random(-3, 4);
    cave[last].gapHeight = constrain(cave[last].gapHeight, 18, 40);
    cave[last].topHeight = cave[last - 1].topHeight + random(-2, 3);
    cave[last].topHeight = constrain(cave[last].topHeight, 5, 64 - cave[last].gapHeight - 5);
    cave[last].bottomHeight = 64 - cave[last].topHeight - cave[last].gapHeight;
  }
  
  int idx = HELI_X / 4;
  if (idx >= CAVE_SEGMENTS) idx = CAVE_SEGMENTS - 1;
  if (heli.y < cave[idx].topHeight || heli.y + HELI_SIZE > cave[idx].topHeight + cave[idx].gapHeight) {
    heliOver = true;
  }
  
  heliScore++;
  if (heliScore % 500 == 0 && heliSpeed < 2.5) heliSpeed += 0.1;
}

void drawHelicopter() {
  u8g2.clearBuffer();
  for (int i = 0; i < CAVE_SEGMENTS; i++) {
    int x = i * 4 - caveOffset;
    if (x >= -4 && x < 128) {
      u8g2.drawBox(x, 0, 4, cave[i].topHeight);
      u8g2.drawBox(x, cave[i].topHeight + cave[i].gapHeight, 4, cave[i].bottomHeight);
    }
  }
  u8g2.drawBox(HELI_X, heli.y, HELI_SIZE, HELI_SIZE);
  u8g2.drawLine(HELI_X - 1, heli.y - 1, HELI_X + HELI_SIZE + 1, heli.y - 1);
  u8g2.setCursor(90, 5); u8g2.print(heliScore / 10);
  if (heliOver) { u8g2.setCursor(30, 30); u8g2.print("GAME OVER"); }
  u8g2.sendBuffer();
}

void helicopterHandleInput() {
  if (isButtonPressed(BTN_UP) || isButtonPressed(BTN_RIGHT)) {
    if (!heliOver) heli.velocity = heliLift;
  }
  if (isButtonPressed(BTN_SELECT) && heliOver) initHelicopter();
}

// =============================================
// PAC-MAN - FIXED
// =============================================
#define PAC_MAZE_WIDTH 16
#define PAC_MAZE_HEIGHT 8
#define PAC_CELL_SIZE 8
#define PAC_MAX_GHOSTS 2
#define PAC_TOTAL_DOTS 66

struct PacMan { int x, y; int direction; int nextDirection; };
PacMan pacman;
struct Ghost { int x, y; int direction; bool active; };
Ghost ghosts[PAC_MAX_GHOSTS];
uint8_t pacMaze[PAC_MAZE_HEIGHT][PAC_MAZE_WIDTH];
int pacScore = 0;
int pacDotsEaten = 0;
bool pacOver = false;
bool pacWon = false;
unsigned long pacLastMove = 0;
unsigned long pacLastGhostMove = 0;
int pacMoveDelay = 250;

const uint8_t pacMazeLayout[PAC_MAZE_HEIGHT][PAC_MAZE_WIDTH] = {
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
  {0,1,0,1,0,0,1,0,0,1,0,0,1,0,1,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
  {0,1,1,1,4,1,1,3,1,1,1,1,1,1,1,0},
  {0,1,0,1,0,0,1,0,0,1,0,0,1,0,1,0},
  {0,1,1,1,1,1,1,1,1,1,1,1,1,1,1,0},
  {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}
};

bool pacIsValidMove(int x, int y) {
  if (x < 0 || x >= PAC_MAZE_WIDTH || y < 0 || y >= PAC_MAZE_HEIGHT) return false;
  return pacMaze[y][x] != 0;
}

void initPacman() {
  // Copy maze layout
  for (int y = 0; y < PAC_MAZE_HEIGHT; y++) {
    for (int x = 0; x < PAC_MAZE_WIDTH; x++) {
      pacMaze[y][x] = pacMazeLayout[y][x];
    }
  }
  
  // Find Pac-Man start
  for (int y = 0; y < PAC_MAZE_HEIGHT; y++) {
    for (int x = 0; x < PAC_MAZE_WIDTH; x++) {
      if (pacMaze[y][x] == 3) {
        pacman.x = x; pacman.y = y;
        pacman.direction = 0; pacman.nextDirection = 0;
        pacMaze[y][x] = 2;
      }
    }
  }
  
  // Find ghost start
  for (int y = 0; y < PAC_MAZE_HEIGHT; y++) {
    for (int x = 0; x < PAC_MAZE_WIDTH; x++) {
      if (pacMaze[y][x] == 4) {
        for (int i = 0; i < PAC_MAX_GHOSTS; i++) {
          if (!ghosts[i].active) {
            ghosts[i].x = x; ghosts[i].y = y;
            ghosts[i].direction = random(0, 4);
            ghosts[i].active = true;
            pacMaze[y][x] = 2;
            break;
          }
        }
      }
    }
  }
  
  pacScore = 0;
  pacDotsEaten = 0;
  pacOver = false;
  pacWon = false;
  pacLastMove = 0;
  pacLastGhostMove = 0;
  pacMoveDelay = 250;
}

void updatePacman() {
  if (pacOver) return;
  
  unsigned long now = millis();
  
  // Update Pac-Man
  if (now - pacLastMove > pacMoveDelay) {
    pacLastMove = now;
    
    // Try next direction
    int nx = pacman.x, ny = pacman.y;
    switch(pacman.nextDirection) {
      case 0: nx++; break;
      case 1: ny++; break;
      case 2: nx--; break;
      case 3: ny--; break;
    }
    if (pacIsValidMove(nx, ny)) pacman.direction = pacman.nextDirection;
    
    // Move in current direction
    nx = pacman.x; ny = pacman.y;
    switch(pacman.direction) {
      case 0: nx++; break;
      case 1: ny++; break;
      case 2: nx--; break;
      case 3: ny--; break;
    }
    if (pacIsValidMove(nx, ny)) {
      pacman.x = nx; pacman.y = ny;
      if (pacMaze[ny][nx] == 1) {
        pacMaze[ny][nx] = 2;
        pacScore += 10;
        pacDotsEaten++;
        if (pacDotsEaten >= PAC_TOTAL_DOTS) { pacWon = true; pacOver = true; }
      }
    }
  }
  
  // Update ghosts (slower)
  if (now - pacLastGhostMove > pacMoveDelay + 100) {
    pacLastGhostMove = now;
    for (int i = 0; i < PAC_MAX_GHOSTS; i++) {
      if (!ghosts[i].active) continue;
      
      int bestDir = ghosts[i].direction;
      int dx = pacman.x - ghosts[i].x;
      int dy = pacman.y - ghosts[i].y;
      
      if (random(0, 4) == 0) {
        bestDir = random(0, 4);
      } else {
        if (abs(dx) > abs(dy)) bestDir = (dx > 0) ? 0 : 2;
        else bestDir = (dy > 0) ? 1 : 3;
      }
      
      int nx = ghosts[i].x, ny = ghosts[i].y;
      switch(bestDir) {
        case 0: nx++; break;
        case 1: ny++; break;
        case 2: nx--; break;
        case 3: ny--; break;
      }
      
      if (pacIsValidMove(nx, ny)) {
        ghosts[i].x = nx; ghosts[i].y = ny;
        ghosts[i].direction = bestDir;
      } else {
        for (int d = 0; d < 4; d++) {
          nx = ghosts[i].x; ny = ghosts[i].y;
          switch(d) {
            case 0: nx++; break;
            case 1: ny++; break;
            case 2: nx--; break;
            case 3: ny--; break;
          }
          if (pacIsValidMove(nx, ny)) {
            ghosts[i].x = nx; ghosts[i].y = ny;
            ghosts[i].direction = d;
            break;
          }
        }
      }
    }
  }
  
  // Check collision
  for (int i = 0; i < PAC_MAX_GHOSTS; i++) {
    if (ghosts[i].active && ghosts[i].x == pacman.x && ghosts[i].y == pacman.y) {
      pacOver = true;
    }
  }
}

void drawPacman() {
  u8g2.clearBuffer();
  
  // Draw maze
  for (int y = 0; y < PAC_MAZE_HEIGHT; y++) {
    for (int x = 0; x < PAC_MAZE_WIDTH; x++) {
      int sx = x * PAC_CELL_SIZE, sy = y * PAC_CELL_SIZE;
      if (pacMaze[y][x] == 0) {
        u8g2.drawBox(sx, sy, PAC_CELL_SIZE, PAC_CELL_SIZE);
      } else if (pacMaze[y][x] == 1) {
        u8g2.drawCircle(sx + PAC_CELL_SIZE/2, sy + PAC_CELL_SIZE/2, 1);
      }
    }
  }
  
  // Draw ghosts
  for (int i = 0; i < PAC_MAX_GHOSTS; i++) {
    if (ghosts[i].active) {
      int sx = ghosts[i].x * PAC_CELL_SIZE + PAC_CELL_SIZE/2;
      int sy = ghosts[i].y * PAC_CELL_SIZE + PAC_CELL_SIZE/2;
      u8g2.drawCircle(sx, sy - 1, 3);
      u8g2.drawBox(sx - 3, sy, 6, 3);
      u8g2.drawPixel(sx - 1, sy - 2);
      u8g2.drawPixel(sx + 1, sy - 2);
    }
  }
  
  // Draw Pac-Man
  int sx = pacman.x * PAC_CELL_SIZE + PAC_CELL_SIZE/2;
  int sy = pacman.y * PAC_CELL_SIZE + PAC_CELL_SIZE/2;
  u8g2.drawCircle(sx, sy, 3);
  // Mouth
  switch(pacman.direction) {
    case 0: u8g2.drawLine(sx, sy, sx + 2, sy - 1); u8g2.drawLine(sx, sy, sx + 2, sy + 1); break;
    case 1: u8g2.drawLine(sx, sy, sx - 1, sy + 2); u8g2.drawLine(sx, sy, sx + 1, sy + 2); break;
    case 2: u8g2.drawLine(sx, sy, sx - 2, sy - 1); u8g2.drawLine(sx, sy, sx - 2, sy + 1); break;
    case 3: u8g2.drawLine(sx, sy, sx - 1, sy - 2); u8g2.drawLine(sx, sy, sx + 1, sy - 2); break;
  }
  
  u8g2.setCursor(0, 62); u8g2.print("Sc:"); u8g2.print(pacScore);
  u8g2.setCursor(70, 62); u8g2.print("D:"); u8g2.print(PAC_TOTAL_DOTS - pacDotsEaten);
  if (pacWon) { u8g2.setCursor(30, 30); u8g2.print("YOU WIN!"); }
  if (pacOver && !pacWon) { u8g2.setCursor(30, 30); u8g2.print("GAME OVER"); }
  u8g2.sendBuffer();
}

void pacmanHandleInput() {
  if (pacOver) { if (isButtonPressed(BTN_SELECT)) initPacman(); return; }
  if (isButtonPressed(BTN_UP)) pacman.nextDirection = 3;
  if (isButtonPressed(BTN_DOWN)) pacman.nextDirection = 1;
  if (isButtonPressed(BTN_LEFT)) pacman.nextDirection = 2;
  if (isButtonPressed(BTN_RIGHT)) pacman.nextDirection = 0;
}

// =============================================
// PONG
// =============================================
int pongP1Y = 25, pongP2Y = 25;
float pongBallX = 64, pongBallY = 32;
float pongBallVx = 2, pongBallVy = 2;
int pongScore1 = 0, pongScore2 = 0;
bool pongActive = true;
unsigned long pongLastUpdate = 0;

void initPong() {
  pongP1Y = 25; pongP2Y = 25;
  pongBallX = 64; pongBallY = 32;
  pongBallVx = 2; pongBallVy = 2;
  pongScore1 = 0; pongScore2 = 0;
  pongActive = true;
  pongLastUpdate = millis();
}

void updatePong() {
  if (!pongActive) return;
  if (millis() - pongLastUpdate < 16) return;
  pongLastUpdate = millis();
  
  pongBallX += pongBallVx;
  pongBallY += pongBallVy;
  
  if (pongBallY <= 0 || pongBallY >= 63) pongBallVy = -pongBallVy;
  
  if (pongBallX <= 10 && pongBallY >= pongP1Y && pongBallY <= pongP1Y + 15) {
    pongBallVx = -pongBallVx;
    pongBallX = 12;
  }
  if (pongBallX >= 118 && pongBallY >= pongP2Y && pongBallY <= pongP2Y + 15) {
    pongBallVx = -pongBallVx;
    pongBallX = 116;
  }
  
  if (pongBallX < 0) { pongScore2++; pongBallX = 64; pongBallY = 32; pongBallVx = 2; }
  if (pongBallX > 128) { pongScore1++; pongBallX = 64; pongBallY = 32; pongBallVx = -2; }
  
  // AI
  if (pongBallY > pongP2Y + 7) pongP2Y += 2;
  else if (pongBallY < pongP2Y + 7) pongP2Y -= 2;
  
  if (pongP1Y < 0) pongP1Y = 0;
  if (pongP1Y > 49) pongP1Y = 49;
  if (pongP2Y < 0) pongP2Y = 0;
  if (pongP2Y > 49) pongP2Y = 49;
  
  if (pongScore1 >= 5 || pongScore2 >= 5) pongActive = false;
}

void drawPong() {
  u8g2.clearBuffer();
  for (int i = 0; i < 64; i += 8) u8g2.drawLine(64, i, 64, i + 4);
  u8g2.drawBox(5, pongP1Y, 5, 15);
  u8g2.drawBox(118, pongP2Y, 5, 15);
  u8g2.drawBox(pongBallX - 2, pongBallY - 2, 4, 4);
  u8g2.setCursor(30, 55); u8g2.print(pongScore1);
  u8g2.setCursor(90, 55); u8g2.print(pongScore2);
  if (!pongActive) { u8g2.setCursor(30, 30); u8g2.print(pongScore1 >= 5 ? "YOU WIN!" : "AI WINS!"); }
  u8g2.sendBuffer();
}

void pongHandleInput() {
  if (isButtonPressed(BTN_UP)) pongP1Y -= 4;
  if (isButtonPressed(BTN_DOWN)) pongP1Y += 4;
  if (isButtonPressed(BTN_SELECT) && !pongActive) initPong();
}

// =============================================
// MAZE
// =============================================
#define MW 16
#define MH 8
bool mazeWalls[MW][MH];
Point mazePlayer, mazeExit;
bool mazeOver = false;
int mazeMoves = 0;

void initMaze() {
  for (int x = 0; x < MW; x++) {
    for (int y = 0; y < MH; y++) {
      mazeWalls[x][y] = random(0, 10) < 3;
    }
  }
  mazePlayer.x = 0;
  mazePlayer.y = 0;
  mazeWalls[0][0] = false;
  mazeExit.x = MW - 1;
  mazeExit.y = MH - 1;
  mazeWalls[MW - 1][MH - 1] = false;
  mazeOver = false;
  mazeMoves = 0;
}

void drawMaze() {
  u8g2.clearBuffer();
  int cw = 128 / MW, ch = 64 / MH;
  for (int x = 0; x < MW; x++) {
    for (int y = 0; y < MH; y++) {
      if (mazeWalls[x][y]) u8g2.drawBox(x * cw, y * ch, cw - 1, ch - 1);
    }
  }
  u8g2.drawFrame(mazeExit.x * cw, mazeExit.y * ch, cw - 1, ch - 1);
  u8g2.drawCircle(mazePlayer.x * cw + cw/2, mazePlayer.y * ch + ch/2, 3);
  u8g2.setCursor(0, 55); u8g2.print("Moves:"); u8g2.print(mazeMoves);
  if (mazeOver) { u8g2.setCursor(30, 30); u8g2.print("YOU WIN!"); }
  u8g2.sendBuffer();
}

void mazeHandleInput() {
  if (mazeOver) { if (isButtonPressed(BTN_SELECT)) initMaze(); return; }
  Point np = mazePlayer;
  if (isButtonPressed(BTN_RIGHT)) np.x++;
  else if (isButtonPressed(BTN_LEFT)) np.x--;
  else if (isButtonPressed(BTN_UP)) np.y++;
  else if (isButtonPressed(BTN_DOWN)) np.y--;
  else return;
  
  if (np.x >= 0 && np.x < MW && np.y >= 0 && np.y < MH && !mazeWalls[np.x][np.y]) {
    mazePlayer = np;
    mazeMoves++;
    if (mazePlayer.x == mazeExit.x && mazePlayer.y == mazeExit.y) mazeOver = true;
  }
}

// =============================================
// SPACE INVADERS
// =============================================
#define SI_ROWS 5
#define SI_COLS 8
bool invaders[SI_ROWS][SI_COLS];
int invX = 0, invY = 0, invDir = 1, invSpeed = 600;
int playerX = 60;
float bulletX = -1, bulletY = -1;
int siScore = 0;
bool siOver = false;
unsigned long siLastMove = 0;

void initSpaceInvaders() {
  for (int r = 0; r < SI_ROWS; r++) {
    for (int c = 0; c < SI_COLS; c++) invaders[r][c] = true;
  }
  invX = 0; invY = 0; invDir = 1;
  siScore = 0;
  siOver = false;
  playerX = 60;
  bulletX = -1; bulletY = -1;
  siLastMove = millis();
  invSpeed = 600;
}

void updateSpaceInvaders() {
  if (siOver) return;
  
  if (millis() - siLastMove > invSpeed) {
    siLastMove = millis();
    invX += invDir;
    if (invX + SI_COLS * 8 > 120 || invX < 0) {
      invDir = -invDir;
      invY += 4;
    }
    if (invSpeed > 200) invSpeed -= 5;
  }
  
  if (bulletY > 0) bulletY -= 3;
  else bulletX = -1;
  
  if (bulletX >= 0) {
    for (int r = 0; r < SI_ROWS; r++) {
      for (int c = 0; c < SI_COLS; c++) {
        if (invaders[r][c]) {
          int ix = invX + c * 8, iy = invY + r * 8;
          if (abs(bulletX - ix) < 6 && abs(bulletY - iy) < 6) {
            invaders[r][c] = false;
            bulletX = -1;
            siScore += 10;
          }
        }
      }
    }
  }
  
  if (invY + SI_ROWS * 8 > 56) siOver = true;
}

void drawSpaceInvaders() {
  u8g2.clearBuffer();
  u8g2.drawFrame(0, 0, 128, 64);
  for (int r = 0; r < SI_ROWS; r++) {
    for (int c = 0; c < SI_COLS; c++) {
      if (invaders[r][c]) {
        int x = invX + c * 8, y = invY + r * 8;
        if (x >= 0 && x < 120 && y >= 0 && y < 60) u8g2.drawBox(x, y, 6, 6);
      }
    }
  }
  u8g2.drawBox(playerX, 58, 12, 4);
  u8g2.drawBox(playerX + 4, 54, 4, 4);
  if (bulletX >= 0) u8g2.drawBox(bulletX, bulletY, 2, 4);
  u8g2.setCursor(2, 10); u8g2.print("Sc:"); u8g2.print(siScore);
  if (siOver) { u8g2.setCursor(30, 30); u8g2.print("GAME OVER"); }
  u8g2.sendBuffer();
}

void spaceHandleInput() {
  if (isButtonPressed(BTN_RIGHT)) playerX = min(115, playerX + 6);
  if (isButtonPressed(BTN_LEFT)) playerX = max(0, playerX - 6);
  if (isButtonPressed(BTN_SELECT) && bulletX < 0 && !siOver) {
    bulletX = playerX + 4;
    bulletY = 54;
  }
  if (isButtonPressed(BTN_SELECT) && siOver) initSpaceInvaders();
}

// =============================================
// MENU DRAWING
// =============================================
void drawScrollingMenuGame(const char** items, int count, int selected, int maxVisible, const char* title) {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  
  u8g2.drawBox(0, 0, 128, 12);
  u8g2.setDrawColor(0);
  u8g2.drawXBMP(2, 1, 10, 10, icon_games);
  u8g2.setCursor(15, 9);
  u8g2.print(title);
  u8g2.setDrawColor(1);
  u8g2.drawLine(0, 12, 128, 12);
  
  int startIdx = selected - 2;
  if (startIdx < 0) startIdx = 0;
  int endIdx = startIdx + maxVisible;
  if (endIdx > count) { endIdx = count; startIdx = endIdx - maxVisible; if (startIdx < 0) startIdx = 0; }
  
  if (startIdx > 0) u8g2.drawStr(120, 16, "^");
  if (endIdx < count) u8g2.drawStr(120, 60, "v");
  
  for (int i = 0; i < maxVisible && (startIdx + i) < count; i++) {
    int idx = startIdx + i;
    int y = 18 + i * 10;
    
    if (idx == selected) {
      u8g2.setDrawColor(0);
      u8g2.drawBox(0, y - 1, 128, 10);
      u8g2.setDrawColor(1);
      u8g2.setCursor(3, y + 1);
      u8g2.print(">");
      u8g2.setCursor(12, y + 1);
    } else {
      u8g2.setCursor(3, y + 1);
      u8g2.print(" ");
      u8g2.setCursor(12, y + 1);
    }
    
    u8g2.print(items[idx]);
    
    int hs = getHighScore(idx);
    if (hs > 0) {
      u8g2.setCursor(100, y + 1);
      u8g2.print(hs);
    }
  }
  
  u8g2.sendBuffer();
}

void drawGameMenu() {
  drawScrollingMenuGame(gameNames, MAX_GAMES, menuSelection, VISIBLE_MENU_ITEMS, "GAMES");
}

void drawGameOver() {
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  CenteredStr(15, "GAME OVER");
  
  int score = 0;
  switch (currentGame) {
    case GAME_SNAKE: score = snakeScore; break;
    case GAME_TETRIS: score = tetrisScore; break;
    case GAME_FLAPPY: score = flappyScore; break;
    case GAME_2048: score = score2048; break;
    case GAME_BREAKOUT: score = boScore; break;
    case GAME_FROGGER: score = froggerScore; break;
    case GAME_HELICOPTER: score = heliScore / 10; break;
    case GAME_PACMAN: score = pacScore; break;
    case GAME_PONG: score = pongScore1; break;
    case GAME_MAZE: score = mazeMoves; break;
    case GAME_SPACE: score = siScore; break;
  }
  
  char buf[20];
  sprintf(buf, "Score: %d", score);
  CenteredStr(30, buf);
  
  int hs = getHighScore(currentGame);
  sprintf(buf, "Best: %d", hs);
  CenteredStr(42, buf);
  
  CenteredStr(55, "SEL:Restart  BACK:Menu");
  u8g2.sendBuffer();
}

// =============================================
// MAIN GAME FUNCTIONS
// =============================================
void gamesSetup() {
  randomSeed(millis());
  initHighscores();
  currentState = STATE_MENU;
  currentGame = 0;
  menuSelection = 0;
  menuScroll = 0;
  
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tr);
  u8g2.drawXBMP(56, 5, 16, 16, icon_games);
  CenteredStr(25, "Game Center");
  CenteredStr(40, "SELECT: Play");
  CenteredStr(55, "UP/DN: Navigate");
  u8g2.sendBuffer();
  delay(1000);
}

void gamesLoop() {
  switch (currentState) {
    case STATE_MENU:
      drawGameMenu();
      
      if (isButtonPressed(BTN_UP)) {
        menuSelection = (menuSelection - 1 + MAX_GAMES) % MAX_GAMES;
        if (menuSelection == MAX_GAMES - 1) menuScroll = MAX_GAMES - VISIBLE_MENU_ITEMS;
        else if (menuSelection < menuScroll) menuScroll = menuSelection;
      }
      
      if (isButtonPressed(BTN_DOWN)) {
        menuSelection = (menuSelection + 1) % MAX_GAMES;
        if (menuSelection == 0) menuScroll = 0;
        else if (menuSelection >= menuScroll + VISIBLE_MENU_ITEMS) {
          menuScroll = menuSelection - VISIBLE_MENU_ITEMS + 1;
        }
      }
      
      if (isButtonPressed(BTN_SELECT)) {
        currentGame = menuSelection;
        switch (currentGame) {
          case GAME_SNAKE: initSnake(); break;
          case GAME_TETRIS: initTetris(); break;
          case GAME_FLAPPY: initFlappy(); break;
          case GAME_2048: init2048(); break;
          case GAME_BREAKOUT: initBreakout(); break;
          case GAME_FROGGER: initFrogger(); break;
          case GAME_HELICOPTER: initHelicopter(); break;
          case GAME_PACMAN: initPacman(); break;
          case GAME_PONG: initPong(); break;
          case GAME_MAZE: initMaze(); break;
          case GAME_SPACE: initSpaceInvaders(); break;
        }
        currentState = STATE_PLAYING;
      }
      
      if (isButtonPressed(BTN_BACK)) { exitModule(); return; }
      break;
      
    case STATE_PLAYING: {
      // Handle input for current game
      switch (currentGame) {
        case GAME_SNAKE: snakeHandleInput(); break;
        case GAME_TETRIS: tetrisHandleInput(); break;
        case GAME_FLAPPY: flappyHandleInput(); break;
        case GAME_2048: handle2048Input(); break;
        case GAME_BREAKOUT: breakoutHandleInput(); break;
        case GAME_FROGGER: froggerHandleInput(); break;
        case GAME_HELICOPTER: helicopterHandleInput(); break;
        case GAME_PACMAN: pacmanHandleInput(); break;
        case GAME_PONG: pongHandleInput(); break;
        case GAME_MAZE: mazeHandleInput(); break;
        case GAME_SPACE: spaceHandleInput(); break;
      }
      
      // Update and draw current game
      switch (currentGame) {
        case GAME_SNAKE: updateSnake(); drawSnake(); break;
        case GAME_TETRIS: updateTetris(); drawTetris(); break;
        case GAME_FLAPPY: updateFlappy(); drawFlappy(); break;
        case GAME_2048: update2048(); draw2048(); break;
        case GAME_BREAKOUT: updateBreakout(); drawBreakout(); break;
        case GAME_FROGGER: updateFrogger(); drawFrogger(); break;
        case GAME_HELICOPTER: updateHelicopter(); drawHelicopter(); break;
        case GAME_PACMAN: updatePacman(); drawPacman(); break;
        case GAME_PONG: updatePong(); drawPong(); break;
        case GAME_MAZE: drawMaze(); break;
        case GAME_SPACE: updateSpaceInvaders(); drawSpaceInvaders(); break;
      }
      
      // Check game over conditions
      bool gameEnded = false;
      int finalScore = 0;
      
      switch (currentGame) {
        case GAME_SNAKE: if (snakeOver || snakeWon) { gameEnded = true; finalScore = snakeScore; } break;
        case GAME_TETRIS: if (tetrisOver) { gameEnded = true; finalScore = tetrisScore; } break;
        case GAME_FLAPPY: if (flappyOver) { gameEnded = true; finalScore = flappyScore; } break;
        case GAME_2048: if (game2048Over || game2048Won) { gameEnded = true; finalScore = score2048; } break;
        case GAME_BREAKOUT: if (boOver) { gameEnded = true; finalScore = boScore; } break;
        case GAME_FROGGER: if (froggerOver) { gameEnded = true; finalScore = froggerScore; } break;
        case GAME_HELICOPTER: if (heliOver) { gameEnded = true; finalScore = heliScore / 10; } break;
        case GAME_PACMAN: if (pacOver) { gameEnded = true; finalScore = pacScore; } break;
        case GAME_PONG: if (!pongActive) { gameEnded = true; finalScore = pongScore1; } break;
        case GAME_MAZE: if (mazeOver) { gameEnded = true; finalScore = mazeMoves; } break;
        case GAME_SPACE: if (siOver) { gameEnded = true; finalScore = siScore; } break;
      }
      
      if (gameEnded) {
        saveHighScore(currentGame, finalScore);
        currentState = STATE_GAME_OVER;
      }
      
      if (isButtonPressed(BTN_BACK)) {
        currentState = STATE_MENU;
      }
      break;
    }
      
    case STATE_GAME_OVER:
      drawGameOver();
      if (isButtonPressed(BTN_SELECT)) {
        switch (currentGame) {
          case GAME_SNAKE: initSnake(); break;
          case GAME_TETRIS: initTetris(); break;
          case GAME_FLAPPY: initFlappy(); break;
          case GAME_2048: init2048(); break;
          case GAME_BREAKOUT: initBreakout(); break;
          case GAME_FROGGER: initFrogger(); break;
          case GAME_HELICOPTER: initHelicopter(); break;
          case GAME_PACMAN: initPacman(); break;
          case GAME_PONG: initPong(); break;
          case GAME_MAZE: initMaze(); break;
          case GAME_SPACE: initSpaceInvaders(); break;
        }
        currentState = STATE_PLAYING;
      }
      if (isButtonPressed(BTN_BACK)) {
        currentState = STATE_MENU;
      }
      break;
      
    default: break;
  }
  
  delay(10);
}