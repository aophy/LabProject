#include "game_logic.h"

/* Center, corners, then edges: deterministic tie-breaking for Minimax. */
static const uint8_t moveOrder[9][2] =
{
    {1, 1},
    {0, 0}, {0, 2}, {2, 0}, {2, 2},
    {0, 1}, {1, 0}, {1, 2}, {2, 1}
};

static int8_t minimax(Game *game, uint8_t depth, uint8_t maximizing);

void initializeGame(Game *game, uint8_t mode)
{
    uint8_t row;
    uint8_t col;

    for (row = 0; row < BOARD_SIZE; row++)
    {
        for (col = 0; col < BOARD_SIZE; col++)
        {
            game->board[row][col] = EMPTY;
        }
    }

    game->cursorRow = 1;
    game->cursorCol = 1;
    game->currentPlayer = PLAYER_X;
    game->gameMode = mode;
    game->gameStatus = GAME_RUNNING;
}

void resetGame(Game *game, uint8_t mode)
{
    initializeGame(game, mode);
}

uint8_t isBoardFull(Game *game)
{
    uint8_t row;
    uint8_t col;

    for (row = 0; row < BOARD_SIZE; row++)
    {
        for (col = 0; col < BOARD_SIZE; col++)
        {
            if (game->board[row][col] == EMPTY)
                return 0;
        }
    }

    return 1;
}

/* Returns GAME_RUNNING, X_WIN, O_WIN, or GAME_DRAW. */
uint8_t checkWinner(Game *game)
{
    uint8_t i;
    char symbol;

    for (i = 0; i < BOARD_SIZE; i++)
    {
        symbol = game->board[i][0];

        if (symbol != EMPTY &&
            symbol == game->board[i][1] &&
            symbol == game->board[i][2])
            return (symbol == PLAYER_X) ? X_WIN : O_WIN;
    }

    for (i = 0; i < BOARD_SIZE; i++)
    {
        symbol = game->board[0][i];

        if (symbol != EMPTY &&
            symbol == game->board[1][i] &&
            symbol == game->board[2][i])
            return (symbol == PLAYER_X) ? X_WIN : O_WIN;
    }

    symbol = game->board[0][0];

    if (symbol != EMPTY &&
        symbol == game->board[1][1] &&
        symbol == game->board[2][2])
        return (symbol == PLAYER_X) ? X_WIN : O_WIN;

    symbol = game->board[0][2];

    if (symbol != EMPTY &&
        symbol == game->board[1][1] &&
        symbol == game->board[2][0])
        return (symbol == PLAYER_X) ? X_WIN : O_WIN;

    if (isBoardFull(game))
        return GAME_DRAW;

    return GAME_RUNNING;
}

void changePlayer(Game *game)
{
    game->currentPlayer =
        (game->currentPlayer == PLAYER_X) ? PLAYER_O : PLAYER_X;
}

/*
 * Uses the cursor location. Returns 1 if accepted, 0 if invalid.
 * The turn advances only after a legal move and only if the game continues.
 */
uint8_t placeMove(Game *game)
{
    if (game->gameStatus != GAME_RUNNING)
        return 0;

    if (game->cursorRow >= BOARD_SIZE || game->cursorCol >= BOARD_SIZE)
        return 0;

    if (game->board[game->cursorRow][game->cursorCol] != EMPTY)
        return 0;

    game->board[game->cursorRow][game->cursorCol] = game->currentPlayer;
    game->gameStatus = checkWinner(game);

    if (game->gameStatus == GAME_RUNNING)
        changePlayer(game);

    return 1;
}

/*
 * Minimax score:
 * O win = positive, X win = negative, draw = zero.
 * Faster O wins and slower X wins are preferred.
 */
static int8_t minimax(Game *game, uint8_t depth, uint8_t maximizing)
{
    uint8_t result;
    uint8_t i;
    uint8_t row;
    uint8_t col;
    int8_t score;
    int8_t bestScore;

    result = checkWinner(game);

    if (result == O_WIN)
        return (int8_t)(10 - depth);

    if (result == X_WIN)
        return (int8_t)(depth - 10);

    if (result == GAME_DRAW)
        return 0;

    if (maximizing)
    {
        bestScore = -20;

        for (i = 0; i < 9; i++)
        {
            row = moveOrder[i][0];
            col = moveOrder[i][1];

            if (game->board[row][col] == EMPTY)
            {
                game->board[row][col] = PLAYER_O;
                score = minimax(game, depth + 1, 0);
                game->board[row][col] = EMPTY;

                if (score > bestScore)
                    bestScore = score;
            }
        }
    }
    else
    {
        bestScore = 20;

        for (i = 0; i < 9; i++)
        {
            row = moveOrder[i][0];
            col = moveOrder[i][1];

            if (game->board[row][col] == EMPTY)
            {
                game->board[row][col] = PLAYER_X;
                score = minimax(game, depth + 1, 1);
                game->board[row][col] = EMPTY;

                if (score < bestScore)
                    bestScore = score;
            }
        }
    }

    return bestScore;
}

/* Computer is O in PVC mode. Chooses an optimal Minimax move. */
void computerMove(Game *game)
{
    uint8_t i;
    uint8_t row;
    uint8_t col;
    uint8_t bestRow = 0;
    uint8_t bestCol = 0;
    int8_t score;
    int8_t bestScore = -20;

    if (game->gameMode != MODE_PVC ||
        game->gameStatus != GAME_RUNNING ||
        game->currentPlayer != PLAYER_O)
        return;

    for (i = 0; i < 9; i++)
    {
        row = moveOrder[i][0];
        col = moveOrder[i][1];

        if (game->board[row][col] == EMPTY)
        {
            game->board[row][col] = PLAYER_O;
            score = minimax(game, 1, 0);
            game->board[row][col] = EMPTY;

            if (score > bestScore)
            {
                bestScore = score;
                bestRow = row;
                bestCol = col;
            }
        }
    }

    game->cursorRow = bestRow;
    game->cursorCol = bestCol;
    placeMove(game);
}
