
#include <msp430.h>
#include <stdint.h>
#include <stdlib.h>

#define BOARD_SIZE      3
#define NUM_GAMES       2

#define EMPTY           ' '
#define PLAYER_X        'X'
#define PLAYER_O        'O'

#define MODE_PVP        0
#define MODE_PVC        1

#define GAME_RUNNING    0
#define X_WIN           1
#define O_WIN           2
#define GAME_DRAW       3

#define SCREEN_MENU     0
#define SCREEN_GAME     1

#define JOY_IDLE        0
#define JOY_UP          1
#define JOY_DOWN        2
#define JOY_LEFT        3
#define JOY_RIGHT       4
#define JOY_PRESS       5

// game structure
typedef struct
{
    char board[BOARD_SIZE][BOARD_SIZE];

    uint8_t cursorRow;
    uint8_t cursorCol;

    char currentPlayer;

    uint8_t gameMode;
    uint8_t gameStatus;

} Game;

Game games[NUM_GAMES];

uint8_t activeGame = 0;
uint8_t currentScreen = SCREEN_MENU;
uint8_t menuSelection = MODE_PVP;

volatile uint8_t switchGameFlag = 0;
volatile uint8_t menuFlag = 0;

// hardware configs
void configureGPIO(void);
void configureClock(void);
void configureADC(void);
void configureLCD(void);
void configureBuzzer(void);
void configureButtons(void);

// display functions
void drawMenu(void);
void drawBoard(Game *game);
void drawCursor(Game *game);
void drawStatus(Game *game);
void updateDisplay(void);

// joystick functions
uint8_t readJoystick(void);
void handleMenuInput(uint8_t input);
void handleGameInput(uint8_t input);

// game functions
void initializeGame(Game *game, uint8_t mode);
void moveCursor(Game *game, uint8_t direction);
uint8_t placeMove(Game *game);
uint8_t checkWinner(Game *game);
void changePlayer(Game *game);
void computerMove(Game *game);
void switchGame(void);

// buzzer functions
void playMoveSound(void);
void playErrorSound(void);
void playWinSound(void);
void playDrawSound(void);

// main function
int main(void)
{
    uint8_t joystickInput;

    // Stop watchdog timer
    WDTCTL = WDTPW | WDTHOLD;

    // Configure hardware
    configureClock();
    configureGPIO();
    configureADC();
    configureLCD();
    configureBuzzer();
    configureButtons();

    // Initialize both games
    initializeGame(&games[0], MODE_PVP);
    initializeGame(&games[1], MODE_PVC);

    // Enable global interrupts
    __enable_interrupt();

    // Display main menu
    drawMenu();

    while (1)
    {
        // Read joystick input
        joystickInput = readJoystick();

        // Check if the switch game button was pressed
        if (switchGameFlag)
        {
            switchGameFlag = 0;

            if (currentScreen == SCREEN_GAME)
                switchGame();
        }

        // Check if the menu button was pressed
        if (menuFlag)
        {
            menuFlag = 0;
            currentScreen = SCREEN_MENU;
            drawMenu();
        }

        // Handle input based on current screen
        if (currentScreen == SCREEN_MENU)
        {
            handleMenuInput(joystickInput);
        }
        else if (currentScreen == SCREEN_GAME)
        {
            handleGameInput(joystickInput);

            // Check if it is the computer's turn
            if (games[activeGame].gameMode == MODE_PVC &&
                games[activeGame].currentPlayer == PLAYER_O &&
                games[activeGame].gameStatus == GAME_RUNNING)
            {
                computerMove(&games[activeGame]);
            }
        }
    }
}

// hardware configs
void configureClock(void)
{
    // TODO: Configure system clocks
}

void configureGPIO(void)
{
    // TODO: Configure GPIO pins

    PM5CTL0 &= ~LOCKLPM5;
}

void configureADC(void)
{
    // TODO: Configure ADC for joystick X and Y axes
}

void configureLCD(void)
{
    // TODO: Initialize pixel display
}

void configureBuzzer(void)
{
    // TODO: Configure timer and PWM for buzzer
}

void configureButtons(void)
{
    // TODO: Configure buttons and interrupts
}

// display functions
void drawMenu(void)
{
    // TODO: Display game mode selection
}

void drawBoard(Game *game)
{
    // TODO: Draw grid and existing X and O symbols
}

void drawCursor(Game *game)
{
    // TODO: Highlight currently selected square
}

void drawStatus(Game *game)
{
    // TODO: Display game number, turn and result
}

void updateDisplay(void)
{
    if (currentScreen == SCREEN_MENU)
    {
        drawMenu();
    }
    else
    {
        drawBoard(&games[activeGame]);
        drawCursor(&games[activeGame]);
        drawStatus(&games[activeGame]);
    }
}

// joystick functions
uint8_t readJoystick(void)
{
    // TODO: Read ADC values and joystick button
    // TODO: Detect direction and debounce input

    return JOY_IDLE;
}

void handleMenuInput(uint8_t input)
{
    // TODO: Navigate menu and select game mode
}

void handleGameInput(uint8_t input)
{
    // TODO: Move cursor or place X/O
    // TODO: Handle completed games and restart
}

// game functions
void initializeGame(Game *game, uint8_t mode)
{
    uint8_t row;
    uint8_t col;

    // Clear the game board
    for (row = 0; row < BOARD_SIZE; row++)
    {
        for (col = 0; col < BOARD_SIZE; col++)
        {
            game->board[row][col] = EMPTY;
        }
    }

    // Set starting cursor position
    game->cursorRow = 1;
    game->cursorCol = 1;

    // Player X always starts
    game->currentPlayer = PLAYER_X;

    // Set game mode and status
    game->gameMode = mode;
    game->gameStatus = GAME_RUNNING;
}

void moveCursor(Game *game, uint8_t direction)
{
    // TODO: Update cursor row and column
    // TODO: Prevent cursor from leaving board
}

uint8_t placeMove(Game *game)
{
    // TODO: Check if selected square is empty
    // TODO: Place current player's symbol

    return 0;
}

uint8_t checkWinner(Game *game)
{
    // TODO: Check all three rows
    // TODO: Check all three columns
    // TODO: Check both diagonals
    // TODO: Check for draw

    return GAME_RUNNING;
}

void changePlayer(Game *game)
{
    if (game->currentPlayer == PLAYER_X)
    {
        game->currentPlayer = PLAYER_O;
    }
    else
    {
        game->currentPlayer = PLAYER_X;
    }
}

void computerMove(Game *game)
{
    // TODO: Check for winning move
    // TODO: Block player's winning move
    // TODO: Select an available square
}

void switchGame(void)
{
    // Toggle between Game 1 and Game 2
    activeGame = 1 - activeGame;

    // Display the newly selected game
    updateDisplay();
}

// buzzer functions
void playMoveSound(void)
{
    // TODO: Short beep for successful move
}

void playErrorSound(void)
{
    // TODO: Low-pitched beep for invalid move
}

void playWinSound(void)
{
    // TODO: Victory melody
}

void playDrawSound(void)
{
    // TODO: Sound for a draw
}

// ISR
// TODO: Button interrupt service routines
// S1: Set switchGameFlag
// S2: Set menuFlag
