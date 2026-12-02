#ifndef GAME_LOGIC_H
#define GAME_LOGIC_H

#include <stdint.h>

#define BOARD_SIZE      3
#define EMPTY           ' '
#define PLAYER_X        'X'
#define PLAYER_O        'O'

#define MODE_PVP        0
#define MODE_PVC        1

#define GAME_RUNNING    0
#define X_WIN           1
#define O_WIN           2
#define GAME_DRAW       3

typedef struct
{
    char board[BOARD_SIZE][BOARD_SIZE];
    uint8_t cursorRow;
    uint8_t cursorCol;
    char currentPlayer;
    uint8_t gameMode;
    uint8_t gameStatus;
} Game;

void initializeGame(Game *game, uint8_t mode);
void resetGame(Game *game, uint8_t mode);
uint8_t isBoardFull(Game *game);
uint8_t placeMove(Game *game);
void changePlayer(Game *game);
uint8_t checkWinner(Game *game);
void computerMove(Game *game);

#endif
