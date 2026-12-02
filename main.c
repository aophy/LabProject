#include <msp430.h>
#include <stdint.h>
#include <stdlib.h>
#include "GrLib/grlib/grlib.h"
#include "LcdDriver/lcd_driver.h"
#include "game_logic.h"

#define NUM_GAMES       2

#define BOARD_X         16
#define BOARD_Y         24
#define CELL_SIZE       32

#define SCREEN_MENU     0
#define SCREEN_GAME     1

#define JOY_IDLE        0
#define JOY_UP          1
#define JOY_DOWN        2
#define JOY_LEFT        3
#define JOY_RIGHT       4
#define JOY_PRESS       5
#define JOY_LOW         1000
#define JOY_HIGH        3000

Graphics_Context g_sContext;

Game games[NUM_GAMES];

uint8_t activeGame = 0;
uint8_t currentScreen = SCREEN_MENU;
uint8_t menuSelection = MODE_PVP;

volatile uint8_t switchGameFlag = 0;
volatile uint8_t resetGameFlag = 0;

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
void drawX(uint8_t row, uint8_t col);
void drawO(uint8_t row, uint8_t col);
void drawWinningLine(Game *game);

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
void playTone(uint16_t frequency, uint16_t duration);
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

    // Display initial game board
    updateDisplay();

    while (1)
    {
        // Read joystick input
        joystickInput = readJoystick();

        // Check if S1 was pressed to switch games
        if (switchGameFlag)
        {
            switchGameFlag = 0;

            if (currentScreen == SCREEN_GAME)
            {
                switchGame();
            }

            // Debounce S1
            __delay_cycles(320000);

            P1IFG &= ~BIT1;
            P1IE |= BIT1;
        }

        // Check if S2 was pressed to reset the current game
        if (resetGameFlag)
        {
            resetGameFlag = 0;

            // Return to the main menu after the game has concluded
            if (currentScreen == SCREEN_GAME &&
                games[activeGame].gameStatus != GAME_RUNNING)
            {
                menuSelection = games[activeGame].gameMode;
                currentScreen = SCREEN_MENU;
                updateDisplay();
            }

            // Debounce S2 and re-enable its interrupt
            __delay_cycles(320000);

            P1IFG &= ~BIT2;
            P1IE |= BIT2;
        }

        // Handle input based on current screen
        if (currentScreen == SCREEN_MENU)
        {
            handleMenuInput(joystickInput);
        }
        else if (currentScreen == SCREEN_GAME)
        {
            // Check if it is the computer's turn
            if (games[activeGame].gameMode == MODE_PVC &&
                games[activeGame].currentPlayer == PLAYER_O &&
                games[activeGame].gameStatus == GAME_RUNNING)
            {
                computerMove(&games[activeGame]);

                // Display the computer's move
                updateDisplay();

                // Check result of the computer's move
                if (games[activeGame].gameStatus == O_WIN)
                {
                playWinSound();
                }
                else if (games[activeGame].gameStatus == GAME_DRAW)
                {
                playDrawSound();
                }
                else
                {
                playMoveSound();
                }
            }
            else
            {
                // Handle human input
                handleGameInput(joystickInput);
            }
        }
    }
}

// hardware configs
void configureClock(void)
{
    // DCO frequency = 16 MHz
    // MCLK = fDCO/1 = 16 MHz
    // SMCLK = fDCO/1 = 16 MHz

    // Activate memory wait state
    FRCTL0 = FRCTLPW | NWAITS_1;

    CSCTL0 = CSKEY;

    // Set DCOFSEL to 4
    CSCTL1 &= ~DCOFSEL_7;
    CSCTL1 |= DCOFSEL_4;

    // Set DCORSEL to 1
    CSCTL1 |= DCORSEL;

    // Change dividers to 1
    CSCTL3 &= ~(DIVS2 | DIVS1 | DIVS0);
    CSCTL3 &= ~(DIVM2 | DIVM1 | DIVM0);

    CSCTL0_H = 0;

    return;
}

void configureGPIO(void)
{
    // Configure joystick button as GPIO
    P3SEL0 &= ~BIT2;
    P3SEL1 &= ~BIT2;

    // Configure joystick button as input
    P3DIR &= ~BIT2;

    // Enable internal pull-up resistor
    P3REN |= BIT2;
    P3OUT |= BIT2;

    // Disable GPIO high-impedance mode
    PM5CTL0 &= ~LOCKLPM5;
}

void configureADC(void)
{
    // Configure X-axis
    P9SEL1 |= BIT2;
    P9SEL0 |= BIT2;

    // Configure Y-axis
    P8SEL1 |= BIT7;
    P8SEL0 |= BIT7;

    // Disable conversions during configuration
    ADC12CTL0 &= ~ADC12ENC;

    // Turn on ADC and configure sample-and-hold
    ADC12CTL0 = ADC12ON | ADC12SHT0_3 | ADC12MSC;

    // Select sampling timer and sequence of channels
    ADC12CTL1 = ADC12SHP | ADC12CONSEQ_1;

    // Select 12-bit resolution
    ADC12CTL2 = ADC12RES_2;

    // Start conversions at ADC12MEM0
    ADC12CTL3 = 0;

    // X-axis: A10
    ADC12MCTL0 = ADC12INCH_10;

    // Y-axis: A4, end of sequence
    ADC12MCTL1 = ADC12INCH_4 | ADC12EOS;

    // Enable conversions
    ADC12CTL0 |= ADC12ENC;
}

void configureLCD(void)
{
    // Initialize the display
    Crystalfontz128x128_Init();

    // Set the screen orientation
    Crystalfontz128x128_SetOrientation(0);

    // Initialize the graphics context
    Graphics_initContext(&g_sContext,
                         &g_sCrystalfontz128x128);

    // Set background and foreground colors
    Graphics_setBackgroundColor(&g_sContext,
                                GRAPHICS_COLOR_BLACK);

    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_WHITE);

    // Set the default font
    GrContextFontSet(&g_sContext, &g_sFontFixed6x8);

    // Clear the screen
    Graphics_clearDisplay(&g_sContext);
}

void configureBuzzer(void)
{
    // Configure P2.7 as Timer B0.6 output
    P2DIR |= BIT7;
    P2SEL0 |= BIT7;
    P2SEL1 &= ~BIT7;

    // Configure Timer B0 using SMCLK
    TB0CTL = TBSSEL_2 | MC_0 | TBCLR;

    // Configure initial frequency and duty cycle
    TB0CCR0 = 16000 - 1;
    TB0CCR6 = 8000;

    // Keep buzzer off initially
    TB0CCTL6 = OUTMOD_0;
}

void configureButtons(void)
{
    // LaunchPad S1: P1.1 - Switch between games
    P1SEL0 &= ~BIT1;
    P1SEL1 &= ~BIT1;
    P1DIR &= ~BIT1;
    P1REN |= BIT1;
    P1OUT |= BIT1;
    P1IES |= BIT1;
    P1IFG &= ~BIT1;
    P1IE |= BIT1;

    // LaunchPad S2: P1.2 - Return to menu after a completed game
    P1SEL0 &= ~BIT2;
    P1SEL1 &= ~BIT2;
    P1DIR &= ~BIT2;
    P1REN |= BIT2;
    P1OUT |= BIT2;
    P1IES |= BIT2;
    P1IFG &= ~BIT2;
    P1IE |= BIT2;
}

// display functions
void drawMenu(void)
{
    Graphics_Rectangle pvpBox = {9, 45, 119, 70};
    Graphics_Rectangle aiBox = {9, 75, 119, 100};

    // Clear the screen
    Graphics_clearDisplay(&g_sContext);

    // Display title
    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_WHITE);

    Graphics_drawStringCentered(&g_sContext,
        "TIC-TAC-TOE", AUTO_STRING_LENGTH,
        64, 12, OPAQUE_TEXT);

    Graphics_drawLineH(&g_sContext, 15, 113, 23);

    Graphics_drawStringCentered(&g_sContext,
        "SELECT GAME MODE", AUTO_STRING_LENGTH,
        64, 33, OPAQUE_TEXT);

    // Draw Player vs Player option
    if (menuSelection == MODE_PVP)
    {
        Graphics_setForegroundColor(&g_sContext,
                                    GRAPHICS_COLOR_YELLOW);
    }
    else
    {
        Graphics_setForegroundColor(&g_sContext,
                                    GRAPHICS_COLOR_WHITE);
    }

    Graphics_drawRectangle(&g_sContext, &pvpBox);

    Graphics_drawStringCentered(&g_sContext,
        "PLAYER VS PLAYER", AUTO_STRING_LENGTH,
        64, 57, OPAQUE_TEXT);

    // Draw Player vs AI option
    if (menuSelection == MODE_PVC)
    {
        Graphics_setForegroundColor(&g_sContext,
                                    GRAPHICS_COLOR_YELLOW);
    }
    else
    {
        Graphics_setForegroundColor(&g_sContext,
                                    GRAPHICS_COLOR_WHITE);
    }

    Graphics_drawRectangle(&g_sContext, &aiBox);

    Graphics_drawStringCentered(&g_sContext,
        "PLAYER VS CPU", AUTO_STRING_LENGTH,
        64, 87, OPAQUE_TEXT);

    // Display instructions
    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_WHITE);

    Graphics_drawStringCentered(&g_sContext,
        "MOVE TO SELECT", AUTO_STRING_LENGTH,
        64, 110, OPAQUE_TEXT);

    Graphics_drawStringCentered(&g_sContext,
        "PRESS TO START", AUTO_STRING_LENGTH,
        64, 121, OPAQUE_TEXT);
}

void drawBoard(Game *game)
{
    Graphics_Rectangle border = {16, 24, 112, 120};

    uint8_t row;
    uint8_t col;

    // Clear the screen
    Graphics_clearDisplay(&g_sContext);

    // Set grid color
    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_WHITE);

    // Draw outer border
    Graphics_drawRectangle(&g_sContext, &border);

    // Draw vertical lines
    Graphics_drawLineV(&g_sContext, 48, 24, 120);
    Graphics_drawLineV(&g_sContext, 80, 24, 120);

    // Draw horizontal lines
    Graphics_drawLineH(&g_sContext, 16, 112, 56);
    Graphics_drawLineH(&g_sContext, 16, 112, 88);

    // Draw existing X and O symbols
    for (row = 0; row < BOARD_SIZE; row++)
    {
        for (col = 0; col < BOARD_SIZE; col++)
        {
            if (game->board[row][col] == PLAYER_X)
            {
                drawX(row, col);
            }
            else if (game->board[row][col] == PLAYER_O)
            {
                drawO(row, col);
            }
        }
    }
}

void drawCursor(Game *game)
{
    Graphics_Rectangle cursor;

    int x;
    int y;

    // Calculate selected square coordinates
    x = BOARD_X + game->cursorCol * CELL_SIZE;
    y = BOARD_Y + game->cursorRow * CELL_SIZE;

    // Set cursor dimensions
    cursor.xMin = x + 3;
    cursor.yMin = y + 3;
    cursor.xMax = x + 29;
    cursor.yMax = y + 29;

    // Set cursor color
    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_YELLOW);

    // Draw cursor
    Graphics_drawRectangle(&g_sContext, &cursor);
}

void drawStatus(Game *game)
{
    // Display game number and mode
    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_WHITE);

    if (activeGame == 0)
    {
        Graphics_drawStringCentered(&g_sContext,
            game->gameMode == MODE_PVP ?
            "GAME 1 - PVP" : "GAME 1 - CPU",
            AUTO_STRING_LENGTH, 64, 6, OPAQUE_TEXT);
    }
    else
    {
        Graphics_drawStringCentered(&g_sContext,
            game->gameMode == MODE_PVP ?
            "GAME 2 - PVP" : "GAME 2 - CPU",
            AUTO_STRING_LENGTH, 64, 6, OPAQUE_TEXT);
    }

    // Display game result or current turn
    switch (game->gameStatus)
    {
        case X_WIN:

            Graphics_setForegroundColor(&g_sContext,
                                        GRAPHICS_COLOR_GREEN);

            Graphics_drawStringCentered(&g_sContext,
                "X WINS!", AUTO_STRING_LENGTH,
                64, 17, OPAQUE_TEXT);

            break;

        case O_WIN:

            Graphics_setForegroundColor(&g_sContext,
                                        GRAPHICS_COLOR_GREEN);

            Graphics_drawStringCentered(&g_sContext,
                "O WINS!", AUTO_STRING_LENGTH,
                64, 17, OPAQUE_TEXT);

            break;

        case GAME_DRAW:

            Graphics_setForegroundColor(&g_sContext,
                                        GRAPHICS_COLOR_YELLOW);

            Graphics_drawStringCentered(&g_sContext,
                "DRAW!", AUTO_STRING_LENGTH,
                64, 17, OPAQUE_TEXT);

            break;

        case GAME_RUNNING:

            if (game->currentPlayer == PLAYER_X)
            {
                Graphics_setForegroundColor(&g_sContext,
                                            GRAPHICS_COLOR_RED);

                Graphics_drawStringCentered(&g_sContext,
                    "X'S TURN", AUTO_STRING_LENGTH,
                    64, 17, OPAQUE_TEXT);
            }
            else
            {
                Graphics_setForegroundColor(&g_sContext,
                                            GRAPHICS_COLOR_BLUE);

                Graphics_drawStringCentered(&g_sContext,
                    "O'S TURN", AUTO_STRING_LENGTH,
                    64, 17, OPAQUE_TEXT);
            }

            break;
    }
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

        if (games[activeGame].gameStatus == GAME_RUNNING)
        {
            drawCursor(&games[activeGame]);
        }
        else
        {
            drawWinningLine(&games[activeGame]);
        }

        drawStatus(&games[activeGame]);
    }
}

void drawX(uint8_t row, uint8_t col)
{
    int x;
    int y;

    x = BOARD_X + col * CELL_SIZE;
    y = BOARD_Y + row * CELL_SIZE;

    // Set X color
    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_RED);

    // Draw first diagonal
    Graphics_drawLine(&g_sContext,
                      x + 8, y + 8,
                      x + 24, y + 24);

    // Draw second diagonal
    Graphics_drawLine(&g_sContext,
                      x + 24, y + 8,
                      x + 8, y + 24);
}

void drawO(uint8_t row, uint8_t col)
{
    int x;
    int y;

    x = BOARD_X + col * CELL_SIZE + 16;
    y = BOARD_Y + row * CELL_SIZE + 16;

    // Set O color
    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_BLUE);

    // Draw circle
    Graphics_drawCircle(&g_sContext, x, y, 9);
}

void drawWinningLine(Game *game)
{
    uint8_t i;
    char winner;

    // Determine winning player
    if (game->gameStatus == X_WIN)
        winner = PLAYER_X;
    else if (game->gameStatus == O_WIN)
        winner = PLAYER_O;
    else
        return;

    Graphics_setForegroundColor(&g_sContext,
                                GRAPHICS_COLOR_GREEN);

    // Check rows
    for (i = 0; i < BOARD_SIZE; i++)
    {
        if (game->board[i][0] == winner &&
            game->board[i][1] == winner &&
            game->board[i][2] == winner)
        {
            Graphics_drawLine(&g_sContext,
                32, 40 + i * CELL_SIZE,
                96, 40 + i * CELL_SIZE);
        }
    }

    // Check columns
    for (i = 0; i < BOARD_SIZE; i++)
    {
        if (game->board[0][i] == winner &&
            game->board[1][i] == winner &&
            game->board[2][i] == winner)
        {
            Graphics_drawLine(&g_sContext,
                32 + i * CELL_SIZE, 40,
                32 + i * CELL_SIZE, 104);
        }
    }

    // Check first diagonal
    if (game->board[0][0] == winner &&
        game->board[1][1] == winner &&
        game->board[2][2] == winner)
    {
        Graphics_drawLine(&g_sContext,
                          32, 40, 96, 104);
    }

    // Check second diagonal
    if (game->board[0][2] == winner &&
        game->board[1][1] == winner &&
        game->board[2][0] == winner)
    {
        Graphics_drawLine(&g_sContext,
                          96, 40, 32, 104);
    }
}

// joystick functions
uint8_t readJoystick(void)
{
    uint16_t x;
    uint16_t y;

    uint8_t direction = JOY_IDLE;

    static uint8_t joystickReady = 1;
    static uint8_t buttonReady = 1;

    // Check joystick button
    if (!(P3IN & BIT2))
    {
        if (buttonReady)
        {
            // Debounce button
            __delay_cycles(320000);

            if (!(P3IN & BIT2))
            {
                buttonReady = 0;
                return JOY_PRESS;
            }
        }

        return JOY_IDLE;
    }
    else if (!buttonReady)
    {
        // Debounce button release
        __delay_cycles(320000);

        if (P3IN & BIT2)
            buttonReady = 1;

        return JOY_IDLE;
    }

    // Start ADC conversion
    ADC12CTL0 |= ADC12SC;

    // Wait for conversion to complete
    while (ADC12CTL1 & ADC12BUSY);

    // Read X and Y coordinates
    x = ADC12MEM0;
    y = ADC12MEM1;

    // Determine joystick direction
    if (x < JOY_LOW)
    {
        direction = JOY_LEFT;
    }
    else if (x > JOY_HIGH)
    {
        direction = JOY_RIGHT;
    }
    else if (y < JOY_LOW)
    {
        direction = JOY_DOWN;
    }
    else if (y > JOY_HIGH)
    {
        direction = JOY_UP;
    }

    // Allow another movement when centered
    if (direction == JOY_IDLE)
    {
        joystickReady = 1;
        return JOY_IDLE;
    }

    // Prevent repeated movement
    if (joystickReady == 0)
    {
        return JOY_IDLE;
    }

    joystickReady = 0;

    return direction;
}

void handleMenuInput(uint8_t input)
{
    // Select Player vs Player
    if (input == JOY_UP)
    {
        if (menuSelection != MODE_PVP)
        {
            menuSelection = MODE_PVP;
            drawMenu();
        }
    }

    // Select Player vs AI
    else if (input == JOY_DOWN)
    {
        if (menuSelection != MODE_PVC)
        {
            menuSelection = MODE_PVC;
            drawMenu();
        }
    }

    // Enter selected game
    else if (input == JOY_PRESS)
    {
        if (menuSelection == MODE_PVP)
        {
            activeGame = 0;
        }
        else
        {
            activeGame = 1;
        }

        // Start a fresh game in the selected mode
        initializeGame(&games[activeGame], menuSelection);

        currentScreen = SCREEN_GAME;

        updateDisplay();
    }
}

void handleGameInput(uint8_t input)
{
    Game *game = &games[activeGame];

    uint8_t previousRow = game->cursorRow;
    uint8_t previousCol = game->cursorCol;

    // Handle joystick movement
    if (input == JOY_UP ||
        input == JOY_DOWN ||
        input == JOY_LEFT ||
        input == JOY_RIGHT)
    {
        moveCursor(game, input);

        // Update display only if cursor moved
        if (previousRow != game->cursorRow ||
            previousCol != game->cursorCol)
        {
            updateDisplay();
        }
    }

    // Handle joystick button press
    else if (input == JOY_PRESS)
    {
        // Attempt to place current player's symbol
        if (placeMove(game))
        {
            // Refresh display
            updateDisplay();

            // Check result of the move
            if (game->gameStatus == X_WIN ||
                game->gameStatus == O_WIN)
            {
                playWinSound();
            }
            else if (game->gameStatus == GAME_DRAW)
            {
                playDrawSound();
            }
            else
            {
                playMoveSound();
            }
        }
        else
        {
            // Invalid move
            playErrorSound();
        }
    }
}

void moveCursor(Game *game, uint8_t direction)
{
    switch (direction)
    {
        case JOY_UP:

            if (game->cursorRow > 0)
                game->cursorRow--;

            break;

        case JOY_DOWN:

            if (game->cursorRow < BOARD_SIZE - 1)
                game->cursorRow++;

            break;

        case JOY_LEFT:

            if (game->cursorCol > 0)
                game->cursorCol--;

            break;

        case JOY_RIGHT:

            if (game->cursorCol < BOARD_SIZE - 1)
                game->cursorCol++;

            break;

        default:
            break;
    }
}

void switchGame(void)
{
    // Toggle between Game 1 and Game 2
    activeGame = 1 - activeGame;

    // Display the newly selected game
    updateDisplay();
}

// buzzer functions
void playTone(uint16_t frequency, uint16_t duration)
{
    uint16_t period;
    uint16_t i;

    // Calculate PWM period using 16 MHz SMCLK
    period = (uint16_t)(16000000UL / frequency);

    // Stop and clear timer
    TB0CTL = TBSSEL_2 | MC_0 | TBCLR;

    // Configure frequency and 50% duty cycle
    TB0CCR0 = period - 1;
    TB0CCR6 = period / 2;

    // Enable reset/set PWM output
    TB0CCTL6 = OUTMOD_7;

    // Start timer in up mode
    TB0CTL = TBSSEL_2 | MC_1 | TBCLR;

    // Maintain sound for specified duration
    for (i = 0; i < duration; i++)
    {
        __delay_cycles(16000);
    }

    // Stop timer and turn off buzzer
    TB0CTL = TBSSEL_2 | MC_0 | TBCLR;
    TB0CCTL6 = OUTMOD_0;
}

void playMoveSound(void)
{
    // Short beep for successful move
    playTone(1500, 60);
}

void playErrorSound(void)
{
    // Low-pitched beep for invalid move
    playTone(400, 150);
}

void playWinSound(void)
{
    // Ascending victory melody
    playTone(1000, 100);
    __delay_cycles(800000);

    playTone(1500, 100);
    __delay_cycles(800000);

    playTone(2000, 200);
}

void playDrawSound(void)
{
    // Two beeps for a draw
    playTone(600, 100);
    __delay_cycles(800000);

    playTone(600, 100);
}

// Button interrupt service routine
#pragma vector=PORT1_VECTOR
__interrupt void PORT1_ISR(void)
{
    // S1 (P1.1): Switch between games
    if (P1IFG & BIT1)
    {
        switchGameFlag = 1;
        P1IE &= ~BIT1;
        P1IFG &= ~BIT1;
    }

    // S2 (P1.2): Return to menu after a completed game
    if (P1IFG & BIT2)
    {
        resetGameFlag = 1;
        P1IE &= ~BIT2;
        P1IFG &= ~BIT2;
    }
}
