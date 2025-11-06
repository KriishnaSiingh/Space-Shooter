#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <thread>
#include <chrono>
#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <termios.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdio.h>
#endif
using namespace std;
const int WIDTH = 40;
const int HEIGHT = 20;
const int MAX_ENEMIES = 5;
const int MAX_BULLETS = 10;
struct Player 
{
    int x, y;
    char icon = '^';
};
struct Bullet {
    int x, y;
    bool active = false;
    char icon = '|';
};

// Enemy
struct Enemy {
    int x, y;
    bool active = false;
    char icon = 'V';
};

// Cross-platform input
char getch_noblock() {
#ifdef _WIN32
    if (_kbhit()) return _getch();
    else return 0;
#else
    struct termios oldt, newt;
    char ch = 0;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    struct timeval tv = {0, 0};
    fd_set rdfs;
    FD_ZERO(&rdfs);
    FD_SET(STDIN_FILENO, &rdfs);
    if (select(STDIN_FILENO + 1, &rdfs, NULL, NULL, &tv) > 0)
        read(STDIN_FILENO, &ch, 1);
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return ch;
#endif
}

// Clear screen
void clear_screen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Hide cursor
void hide_cursor() {
    cout << "\033[?25l";
}

// Show cursor
void show_cursor() {
    cout << "\033[?25h";
}

int main() {
    srand(time(0));
    hide_cursor();

    Player player = {WIDTH / 2, HEIGHT - 2};
    vector<Bullet> bullets;
    vector<Enemy> enemies;
    int score = 0;
    bool game_over = false;

    // Pre-allocate
    for (int i = 0; i < MAX_BULLETS; ++i) bullets.push_back({0, 0, false});
    for (int i = 0; i < MAX_ENEMIES; ++i) enemies.push_back({0, 0, false});

    int enemy_spawn_timer = 0;
    const int SPAWN_INTERVAL = 30; // frames

    cout << "SPACE SHOOTER - Use ← → to move, SPACE to shoot, Q to quit\n";
    this_thread::sleep_for(chrono::seconds(2));
    clear_screen();

    while (!game_over) {
        char input = getch_noblock();

        // Input handling
        if (input == 'q' || input == 'Q') break;
        if (input == ' ') {
            for (auto& b : bullets) {
                if (!b.active) {
                    b.x = player.x;
                    b.y = player.y - 1;
                    b.active = true;
                    break;
                }
            }
        }
        if (input == 75 || input == 'a' || input == 'A') player.x = max(1, player.x - 1); // left
        if (input == 77 || input == 'd' || input == 'D') player.x = min(WIDTH - 2, player.x + 1); // right

        // Spawn enemies
        if (++enemy_spawn_timer >= SPAWN_INTERVAL) {
            for (auto& e : enemies) {
                if (!e.active) {
                    e.x = 1 + rand() % (WIDTH - 2);
                    e.y = 1;
                    e.active = true;
                    enemy_spawn_timer = 0;
                    break;
                }
            }
        }

        // Update bullets
        for (auto& b : bullets) {
            if (b.active) {
                b.y--;
                if (b.y <= 0) b.active = false;
            }
        }

        // Update enemies
        for (auto& e : enemies) {
            if (e.active) {
                e.y++;
                if (e.y >= HEIGHT - 1) {
                    e.active = false;
                }
                // Collision with player
                if (e.active && e.y == player.y && abs(e.x - player.x) <= 1) {
                    game_over = true;
                }
            }
        }

        // Bullet-enemy collision
        for (auto& b : bullets) {
            if (!b.active) continue;
            for (auto& e : enemies) {
                if (e.active && b.x == e.x && b.y == e.y) {
                    b.active = false;
                    e.active = false;
                    score += 10;
                    break;
                }
            }
        }

        // Render
        clear_screen();
        vector<string> screen(HEIGHT, string(WIDTH, ' '));

        // Draw player
        screen[player.y][player.x] = player.icon;

        // Draw bullets
        for (const auto& b : bullets) {
            if (b.active && b.y >= 0 && b.y < HEIGHT)
                screen[b.y][b.x] = b.icon;
        }

        // Draw enemies
        for (const auto& e : enemies) {
            if (e.active && e.y >= 0 && e.y < HEIGHT)
                screen[e.y][e.x] = e.icon;
        }

        // Draw borders
        for (int x = 0; x < WIDTH; ++x) {
            screen[0][x] = '-';
            screen[HEIGHT-1][x] = '-';
        }
        for (int y = 0; y < HEIGHT; ++y) {
            screen[y][0] = '|';
            screen[y][WIDTH-1] = '|';
        }
        screen[0][0] = screen[0][WIDTH-1] = screen[HEIGHT-1][0] = screen[HEIGHT-1][WIDTH-1] = '+';

        // Print screen
        for (const auto& row : screen) {
            cout << row << "\n";
        }

        cout << "Score: " << score << "   (Q to quit)\n";

        this_thread::sleep_for(chrono::milliseconds(100));
    }

    show_cursor();
    clear_screen();
    cout << "GAME OVER!\n";
    cout << "Final Score: " << score << "\n";
    cout << "Thanks for playing!\n";

    return 0;
}