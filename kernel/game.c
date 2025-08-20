#include "framebf.h"
#include "utils.h"
#include "..\uart\uart0.h"

int gameOver = 0; // Game over flag

#define GAME_WIDTH 890
#define GAME_HEIGHT 680
#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 768

#define POWERUP_NONE 0
#define POWERUP_BIG_PADDLE 1
#define POWERUP_EXTRA_BALL 2
#define POWERUP_SLOW_BALL 3

#define PADDLE_DEFAULT_WIDTH 80
#define PADDLE_BIG_WIDTH 120

#define BALL_DEFAULT_SPEED 1
#define BALL_SLOW_SPEED 0.7


typedef struct {
    int x, y , dx, dy;
    unsigned int color;
    int active; // Whether the item is active (dropping)
    int type;
} Item;

typedef struct {
    int x, y, dx, dy;
    unsigned int color;
    int start;
    float speed;
} Ball;

typedef struct {
    int x, y, dx, dy;
    unsigned int color;
    int hp;
    int start;
    int width;
} GameObject;

GameObject player;
GameObject bricks[50]; // Example: 50 bricks

Item items[50]; // Items dropped by bricks
Ball balls[2]; // Balls in play

void initGame() {
    int gameOver = 0; // Game over flag

    player.x = GAME_WIDTH / 2; // Center of the screen
    player.y = GAME_HEIGHT - 60 ; // Near the bottom of the screen
    player.color = 0x000000FF; // White color for player

    balls[0].x = player.x + 40; // Center of the screen
    balls[0].y = player.y - 10; // Middle of the screen
    balls[0].color = 0x00FFFFFF; // White color for ball
    balls[0].start = 1; // Ball is initially stuck
    player.width = PADDLE_DEFAULT_WIDTH; // Set the initial paddle width
    balls[0].speed = BALL_DEFAULT_SPEED; // Set the initial ball speed

     // Initialize bricks
    for (int i = 0; i < 50; i++) {
        // U-shaped brick map
        if ((i < 10) || (i >= 20 && i < 30) || (i >= 40)) {
            bricks[i].x = 80 + (i % 10) * 80; // 10 bricks per row, adjusted for border
            bricks[i].y = 80 + (i / 10) * 20; // 5 rows of bricks, adjusted for border
            if (i < 25) { // First 25 bricks have 1 hp and are white
                bricks[i].color = 0xFFFFFF; // White color for bricks
                bricks[i].hp = 1; // 1 hp for white bricks
            } else { // Last 25 bricks have 2 hp and are green
                bricks[i].color = 0x00FF00; // Green color for bricks
                bricks[i].hp = 2; // 2 hp for green bricks
            }
        } else {
            bricks[i].x = -1; // Brick is not visible
        }
    }

    // // Initialize bricks
    // for (int i = 0; i < 50; i++) {
    //     bricks[i].x = 20 + (i % 10) * 100; // 10 bricks per row
    //     bricks[i].y = 20 + (i / 10) * 20; // 5 rows of bricks
    //     if (i < 25) { // First 25 bricks have 1 hp and are white
    //         bricks[i].color = 0xFFFFFF; // White color for bricks
    //         bricks[i].hp = 1; // 1 hp for white bricks
    //     } else { // Last 25 bricks have 2 hp and are green
    //         bricks[i].color = 0x00FF00; // Green color for bricks
    //         bricks[i].hp = 2; // 2 hp for green bricks
    //     }
    // }
    //     // Initialize items
    // for (int i = 0; i < 50; i++) {
    //     items[i].active = 0; // Items are initially inactive
    // }

        // Initialize balls
    balls[0].x = player.x; // Start at player's position
    balls[0].y = player.y - 10; // Just above the player
    balls[0].color = 0xFFFFFF; // White color for ball
    balls[0].dx = 5; // Ball's horizontal speed
    balls[0].dy = -5; // Ball's vertical speed
}

void handleInput() {
    char input = getUart();
    switch (input) {
        case 'a': 
            if (player.x > 60) { // Adjusted for border
                player.x -= 20;
            }
            break;
        case 'd': 
            if (player.x < 890) { // Adjusted for border
                player.x += 20;
            }
            break;
        case ' ': 
            balls[0].start = 0; // Ball is not stuck anymore
            balls[0].dx = 0; // Ball's horizontal speed
            balls[0].dy = -5; // Ball's vertical speed
            break;
        case '\n': return 0; // Return 0 when Enter is pressed
    }
    return 1; // Return 1 otherwise
}

void ballMoving() {
    for (int i = 0; i < 2; i++) {
        if (balls[i].dx != 0 || balls[i].dy != 0 || balls[0].start == 0) { // If the ball is active
            balls[i].x += balls[i].dx * balls[i].speed;
            balls[i].y += balls[i].dy * balls[i].speed;
            drawCircle(balls[i].x, balls[i].y, 5, balls[i].color, 1);
        }
    }
}

void bounceBall() {
    for (int i = 0; i < 2; i++) {
        if (balls[i].x < 60 || balls[i].x > 890) // Adjusted for border
            balls[i].dx = -balls[i].dx;

        if (balls[i].y < 60) // Adjusted for border
            balls[i].dy = -balls[i].dy;

        if (balls[i].y > 680) // Adjusted for border
            gameOver = 1; // Set game over flag to true

        if (balls[i].x >= player.x && balls[i].x <= player.x + 80 && balls[i].y >= player.y && balls[i].y <= player.y + 20) {
            balls[i].dy = -balls[i].dy;
        }
    }
}

void drawAndCollideWithBricks() {
    for (int i = 0; i < 50; i++) {
        if (bricks[i].x != -1) {
            drawRectARGB32(bricks[i].x, bricks[i].y, bricks[i].x + 50, bricks[i].y + 20, bricks[i].color, 1);
            collideWithBrick(i);
        }
    }
}

void collideWithBrick(int i) {
    for (int j = 0; j < 2; j++) {
        if (balls[j].dx != 0 || balls[j].dy != 0) { // If the ball is active
            int closestX = clamp(balls[j].x, bricks[i].x, bricks[i].x + 80);
            int closestY = clamp(balls[j].y, bricks[i].y, bricks[i].y + 20);
            int dx = balls[j].x - closestX;
            int dy = balls[j].y - closestY;
            int distance = sqrt(dx * dx + dy * dy);

            if (distance <= 5) {
                bricks[i].hp--;
                if (bricks[i].hp == 1) {
                    bricks[i].color = 0xFFFFFF;
                }
                if (bricks[i].hp == 0) {
                    bricks[i].x = -1;
                    dropItem(i);
                }

                // Determine which edge of the brick the ball hit
                if (abs(dx) > abs(dy)) {
                    // Ball hit left or right side of the brick
                    balls[j].dx = -balls[j].dx;
                } else {
                    // Ball hit top or bottom of the brick
                    balls[j].dy = -balls[j].dy;
                }
            }
        }
    }
}

void dropItem(int i) {
    if (random() % 100 < 70) {
        items[i].x = bricks[i].x + 5;
        items[i].y = bricks[i].y;
        items[i].color = 0x00FF00;
        items[i].active = 1;
        uart_puts("Item dropped\n");
    }
}

void moveAndDrawItems() {
    for (int i = 0; i < 50; i++) {
        if (items[i].active) {
            items[i].y += 5;
            drawCircle(items[i].x, items[i].y, 5, items[i].color,1);
            checkItemCollision(i);
        }
    }
}

void checkItemCollision(int i) {
    if (items[i].y >= player.y && items[i].y <= player.y + 20 && items[i].x >= player.x && items[i].x <= player.x + player.width) { // Check if the item is collected
        items[i].active = 0;
        switch (items[i].type) {
            case POWERUP_BIG_PADDLE:
                player.width = PADDLE_BIG_WIDTH; // Increase the size of the paddle
                uart_puts("Goccha! Big paddle time !!!\n");
                break;
            case POWERUP_EXTRA_BALL:
                splitBall();
                break;
            case POWERUP_SLOW_BALL:
            balls[0].speed = BALL_SLOW_SPEED; // Increase the speed of the ball
                break;
                // Slow down the ball
                break;
        }
    }
}

void splitBall() {
    balls[1].x = balls[0].x;
    balls[1].y = balls[0].y;
    balls[1].color = balls[0].color;
    balls[1].dx = -balls[0].dx;
    balls[1].dy = balls[0].dy;
}

void gameLoop() {
    initGame();
    while (!gameOver) { // Check the game over flag
        handleInput();
        clearScreen();
        drawRectARGB32(60, 60, 890, 680, 0xFFFFFF, 0); // Draw the border
        drawRectARGB32(player.x, player.y, player.x + player.width, player.y + 10, player.color, 1); // Draw the player
        ballMoving();
        bounceBall();
        drawAndCollideWithBricks();
        moveAndDrawItems();
        wait_msec(30);
    }

    // Game over loop
    while (gameOver) {
        clearScreen();
        drawString(400, 384, "Game Over", 0xFF0000, 2);
        uart_puts("Press 'r' to replay, 'm' to change map, or 'q' to quit the game.\n");
        char c = uart_getc();
        switch (c) {
            case 'r': // Replay
                initGame();
                break;
            case 'm': // Change map
                // changeMap();
                initGame();
                break;
            case 'q': // Quit game
                clearScreen();
                gameOver = 0;
                break;
        }
    }
}

int clamp(int val, int min, int max) {
    if (val < min) return min;
    if (val > max) return max;
    return val;
}

int sqrt(int x) {
    int result = 0;
    int bit = 1 << 30; // The second-to-top bit is set: 1 << 30 for 32 bits
    // "bit" starts at the highest power of four <= the argument.
    while (bit > x) bit >>= 2;
    while (bit != 0) {
        if (x >= result + bit) {
            x -= result + bit;
            result = (result >> 1) + bit;
        } else {
            result >>= 1;
        }
        bit >>= 2;
    }
    return result;
}

int random() {
    static unsigned long x = 123456789, y = 362436069, z = 521288629, w = 88675123;
    unsigned long t = x ^ (x << 11);
    x = y; y = z; z = w;
    return w = w ^ (w >> 19) ^ (t ^ (t >> 8));
}

int abs(int x) {
    return x < 0 ? -x : x;
}