#ifndef GAMES_H
#define GAMES_H

#include "config.h"
#include <U8g2lib.h>

// =============================================
// GAME CONFIGURATION
// =============================================
#define MAX_GAMES 11
#define MAX_SNAKE_LENGTH 0

// Screen dimensions
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

#define GRID_SIZE 4
#define GRID_WIDTH (SCREEN_WIDTH / GRID_SIZE)
#define GRID_HEIGHT (SCREEN_HEIGHT / GRID_SIZE)

// =============================================
// GAME IDS
// =============================================
enum GameID {
  GAME_SNAKE = 0,
  GAME_TETRIS = 1,
  GAME_FLAPPY = 2,
  GAME_2048 = 3,
  GAME_BREAKOUT = 4,
  GAME_FROGGER = 5,
  GAME_HELICOPTER = 6,
  GAME_PACMAN = 7,
  GAME_PONG = 8,
  GAME_MAZE = 9,
  GAME_SPACE = 10
};

// =============================================
// GAME STATE
// =============================================
enum GameState {
  STATE_MENU,
  STATE_PLAYING,
  STATE_GAME_OVER,
  STATE_GAME_WON
};

// =============================================
// FUNCTION DECLARATIONS
// =============================================
void gamesSetup();
void gamesLoop();

#endif