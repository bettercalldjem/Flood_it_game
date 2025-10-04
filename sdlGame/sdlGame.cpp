#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <string>
#include <SDL3/SDL.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <windows.h>
#include <locale.h>

const int allowed_sizes[] = { 2, 4, 6, 8, 12, 24 };
const int allowed_sizes_count = 6;

int MAP_SIZE = 8;
int MAX_MOVES = 25;
int COLORS = 8;  

SDL_Window* window = NULL;
SDL_Renderer* renderer = NULL;
SDL_Texture* block[8] = { NULL }; 
int map[30][30];
TTF_Font* font = NULL;

int current_moves = 0;
Uint64 start_time = 0;
bool game_over = false;
bool win = false;

int window_width = 600;
int window_height = 640;

void Cleanup() {
    for (int i = 0; i < 8; i++) {
        if (block[i]) {
            SDL_DestroyTexture(block[i]);
            block[i] = NULL;
        }
    }
    if (font) {
        TTF_CloseFont(font);
        font = NULL;
    }
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = NULL;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = NULL;
    }
    TTF_Quit();
    SDL_Quit();
}

void GenMap() {
    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            map[i][j] = rand() % COLORS;
        }
    }
}

int InitImages() {
    setlocale(LC_ALL, "russian");
    for (int i = 0; i < COLORS; i++) {
        char path[64];
#if defined(_MSC_VER)
        sprintf_s(path, sizeof(path), "Block%d.bmp", i);
#else
        snprintf(path, sizeof(path), "Block%d.bmp", i);
#endif

        SDL_Surface* temp_surface = SDL_LoadBMP(path);
        if (!temp_surface) {
            printf("Can't load image: %s. Error: %s\n", path, SDL_GetError());
            return -1;
        }

        block[i] = SDL_CreateTextureFromSurface(renderer, temp_surface);
        SDL_DestroySurface(temp_surface);

        if (!block[i]) {
            printf("Can't create texture for image: %s. Error: %s\n", path, SDL_GetError());
            return -1;
        }
    }
    return 0;
}

void floodFill(int x, int y, int old_color, int new_color) {
    if (x < 0 || x >= MAP_SIZE || y < 0 || y >= MAP_SIZE) return;
    if (map[x][y] != old_color) return;

    map[x][y] = new_color;

    floodFill(x + 1, y, old_color, new_color);
    floodFill(x - 1, y, old_color, new_color);
    floodFill(x, y + 1, old_color, new_color);
    floodFill(x, y - 1, old_color, new_color);
}

void CheckWin() {
    int first = map[0][0];
    bool all_same = true;
    for (int i = 0; i < MAP_SIZE && all_same; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            if (map[i][j] != first) {
                all_same = false;
                break;
            }
        }
    }
    if (all_same) {
        game_over = true;
        win = true;
    }
}

void MakeMove(int new_color) {
    if (game_over) return;
    if (new_color == map[0][0]) return;

    int old_color = map[0][0];
    floodFill(0, 0, old_color, new_color);
    current_moves++;

    CheckWin();

    if (!win && current_moves >= MAX_MOVES) {
        game_over = true;
        win = false;
    }
}

void DrawUI() {
    Uint64 elapsed = 0;
    if (start_time != 0) elapsed = (SDL_GetTicks() - start_time) / 1000;

    char buffer[256];
    if (game_over) {
        snprintf(buffer, sizeof(buffer), "Moves: %d/%d | Time: %llu sec | %s",
            current_moves, MAX_MOVES, (unsigned long long)elapsed, (win ? "YOU WIN!" : "GAME OVER!"));
    }
    else {
        snprintf(buffer, sizeof(buffer), "Moves: %d/%d | Time: %llu sec",
            current_moves, MAX_MOVES, (unsigned long long)elapsed);
    }

    SDL_Color color = { 255, 255, 255, 255 };
    SDL_Surface* text_surface = TTF_RenderText_Solid(font, buffer, (size_t)0, color);
    if (!text_surface) return;

    SDL_Texture* text_texture = SDL_CreateTextureFromSurface(renderer, text_surface);
    if (!text_texture) {
        SDL_DestroySurface(text_surface);
        return;
    }

    SDL_FRect text_rect = { 10.0f, (float)window_height - 30.0f, (float)text_surface->w, (float)text_surface->h };
    SDL_RenderTexture(renderer, text_texture, NULL, &text_rect);

    SDL_DestroyTexture(text_texture);
    SDL_DestroySurface(text_surface);
}

void DrawMap() {
    SDL_FRect dest_rect;

    float cell_w = (float)window_width / MAP_SIZE;
    float cell_h = (float)(window_height - 40) / MAP_SIZE;

    for (int i = 0; i < MAP_SIZE; i++) {
        for (int j = 0; j < MAP_SIZE; j++) {
            dest_rect.x = (float)(j * cell_w);
            dest_rect.y = (float)(i * cell_h);
            dest_rect.w = cell_w;
            dest_rect.h = cell_h;

            SDL_RenderTexture(renderer, block[map[i][j]], NULL, &dest_rect);
        }
    }
}

int main(int argc, char* argv[]) {
    setlocale(LC_ALL, "russian");

    printf("Выберите размер поля (2, 4, 6, 8, 12, 24): ");
    int input_size;
    if (scanf("%d", &input_size) == 1) {
        bool ok = false;
        for (int i = 0; i < allowed_sizes_count; i++) {
            if (allowed_sizes[i] == input_size) {
                MAP_SIZE = input_size;
                ok = true;
                break;
            }
        }
        if (!ok) {
            printf("Неверный размер. Будет использовано значение по умолчанию: %d\n", MAP_SIZE);
        }
    }
    else {
        printf("Некорректный ввод. Будет использовано значение по умолчанию: %d\n", MAP_SIZE);
    }

    printf("Введите количество ходов: ");
    int input_moves;
    if (scanf("%d", &input_moves) == 1 && input_moves > 0) {
        MAX_MOVES = input_moves;
    }
    else {
        printf("Некорректный ввод. Будет использовано значение по умолчанию: %d\n", MAX_MOVES);
    }

    printf("Введите количество цветов (от 3 до 8): ");
    int input_colors;
    if (scanf("%d", &input_colors) == 1 && input_colors >= 3 && input_colors <= 8) {
        COLORS = input_colors;
    }
    else {
        printf("Некорректный ввод. Будет использовано значение по умолчанию: %d\n", COLORS);
    }

    srand((unsigned int)time(NULL));

    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! %s\n", SDL_GetError());
        return 1;
    }

    if (!TTF_Init()) {
        printf("SDL_ttf could not initialize! %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    font = TTF_OpenFont("DejaVuSans.ttf", 18.0f);
    if (!font) {
        printf("Failed to load font: %s\n", SDL_GetError());
        Cleanup();
        return 1;
    }

    window = SDL_CreateWindow("Flood-It SDL3", window_width, window_height, SDL_WINDOW_RESIZABLE);
    if (!window) {
        printf("Window could not be created! %s\n", SDL_GetError());
        Cleanup();
        return 1;
    }

    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        printf("Renderer could not be created! %s\n", SDL_GetError());
        Cleanup();
        return 1;
    }

    if (InitImages() < 0) {
        printf("Failed to load images.\n");
        Cleanup();
        return 1;
    }

    GenMap();
    start_time = SDL_GetTicks();

    SDL_Event e;
    bool quit = false;

    while (!quit) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_EVENT_QUIT) {
                quit = true;
            }
            if (e.type == SDL_EVENT_WINDOW_RESIZED) {
                window_width = e.window.data1;
                window_height = e.window.data2;
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && !game_over) {
                float cell_w = (float)window_width / MAP_SIZE;
                float cell_h = (float)(window_height - 40) / MAP_SIZE;

                int x = (int)(e.button.x / cell_w);
                int y = (int)(e.button.y / cell_h);
                if (x >= 0 && x < MAP_SIZE && y >= 0 && y < MAP_SIZE) {
                    int color = map[y][x];
                    MakeMove(color);
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);

        DrawMap();
        DrawUI();

        SDL_RenderPresent(renderer);
    }

    Cleanup();
    return 0;
}
