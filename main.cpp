#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <vector>

#define STBI_HEADER_FILE_ONLY
#include "stb_image.h"

int MAP_WIDTH;
int MAP_HEIGHT;
const int SPRITESHEET_TILES_X = 5;
const int SPRITESHEET_TILES_Y = 1;

// Tipos de tile
const int TILE_GRASS = 0;
const int TILE_DOG = 1;
const int TILE_GOAL = 2;
const int TILE_SHOVEL = 3;
const int TILE_HOLE = 4;

const int BALL_TILES_X = 8;
const int BALL_TILES_Y = 8;

std::vector<std::vector<int>> tilemap;

int cursorX;
int cursorY;
int TILE_WIDTH = 0;
int TILE_HEIGHT = 0;

// Posição bola
int ballTileIdx = 0;

double lastTime;
double lastDogMoveTime = 0;
const double DOG_MOVE_INTERVAL = 1.0; // Mover cachorros a cada 1 segundo
bool gameWon;
bool gameOver;
bool hasShovel = false;

void updateDogs() {
    struct Pos { int x, y; };
    std::vector<Pos> dogPositions;

    // Encontra todos os cachorros primeiro para evitar mover o mesmo cachorro múltiplas vezes
    for (int y = 0; y < MAP_HEIGHT; ++y) {
        for (int x = 0; x < MAP_WIDTH; ++x) {
            if (tilemap[y][x] == TILE_DOG) {
                dogPositions.push_back({x, y});
            }
        }
    }

    for (const Pos& pos : dogPositions) {
        // Decide direção: 0 (cima), 1 (baixo), 2 (esquerda), 3 (direita)
        int dir = rand() % 4;
        int nextX = pos.x;
        int nextY = pos.y;

        if (dir == 0) nextY--;
        else if (dir == 1) nextY++;
        else if (dir == 2) nextX--;
        else if (dir == 3) nextX++;

        // Verifica se está dentro dos limites
        if (nextX >= 0 && nextX < MAP_WIDTH && nextY >= 0 && nextY < MAP_HEIGHT) {
            // Verifica se o tile de destino é grama
            if (tilemap[nextY][nextX] == TILE_GRASS) {
                // Move o cachorro no mapa
                tilemap[pos.y][pos.x] = TILE_GRASS;
                tilemap[nextY][nextX] = TILE_DOG;

                // Se o cachorro se mover para cima da bola, game over
                if (nextX == cursorX && nextY == cursorY) {
                    gameOver = true;
                    std::cout << "Game Over! O cachorro pegou você!" << std::endl;
                }
            }
        }
    }
}

void resetGame() {
    std::ifstream configFile("config.txt");
    int startX = -1, startY = -1;
    if (configFile.is_open()) {
        int w, h;
        configFile >> w >> h;
        MAP_WIDTH = w;
        MAP_HEIGHT = h;

        tilemap.resize(MAP_HEIGHT);
        for (int y = 0; y < MAP_HEIGHT; ++y) {
            tilemap[y].resize(MAP_WIDTH);
            for (int x = 0; x < MAP_WIDTH; ++x) {
                if (!(configFile >> tilemap[y][x])) {
                    tilemap[y][x] = TILE_GRASS; // Default grama
                }
                if (tilemap[y][x] == -1) {
                    startX = x;
                    startY = y;
                    tilemap[y][x] = TILE_GRASS; // Inicial vira grama
                }
            }
        }
        configFile.close();
    } else {
        MAP_WIDTH = 15;
        MAP_HEIGHT = 15;
        tilemap.assign(MAP_HEIGHT, std::vector(MAP_WIDTH, 0));
        std::cerr << "Config.txt não encontrado! Usando mapa 15x15 padrão." << std::endl;
    }

    if (startX != -1 && startY != -1) {
        cursorX = startX;
        cursorY = startY;
    } else {
        cursorX = MAP_WIDTH / 2;
        cursorY = MAP_HEIGHT / 2;
    }
    
    gameWon = false;
    gameOver = false;
    hasShovel = false;
    lastTime = glfwGetTime();
    lastDogMoveTime = lastTime;
    ballTileIdx = 0;
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if ((gameWon || gameOver) && key != GLFW_KEY_ESCAPE) return;

    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        if (key == GLFW_KEY_ESCAPE) {
            resetGame();
            return;
        }

        // Lógica de usar a pá: o próximo WASD especifica a direção
        if (hasShovel) {
            int tx = cursorX, ty = cursorY;
            bool targetPressed = false;
            if (key == GLFW_KEY_W) { ty--; targetPressed = true; }
            else if (key == GLFW_KEY_S) { ty++; targetPressed = true; }
            else if (key == GLFW_KEY_A) { tx--; targetPressed = true; }
            else if (key == GLFW_KEY_D) { tx++; targetPressed = true; }

            if (targetPressed) {
                if (tx >= 0 && tx < MAP_WIDTH && ty >= 0 && ty < MAP_HEIGHT) {
                    if (tilemap[ty][tx] == TILE_HOLE) {
                        tilemap[ty][tx] = TILE_GRASS;
                        std::cout << "Buraco removido com a pá!" << std::endl;
                    } else {
                        std::cout << "Não há buraco nessa direção. A pá foi desperdiçada!" << std::endl;
                    }
                }
                hasShovel = false;
                return; // Consome a ação da pá e não move a bola
            }
        }

        // Lógica de pegar a pá com ESPAÇO
        if (key == GLFW_KEY_SPACE) {
            if (tilemap[cursorY][cursorX] == TILE_SHOVEL) {
                hasShovel = true;
                tilemap[cursorY][cursorX] = TILE_GRASS;
                std::cout << "Pá coletada! O próximo WASD removerá um buraco na direção escolhida." << std::endl;
            }
            return;
        }

        bool moved = false;
        int nextX = cursorX;
        int nextY = cursorY;

        if (key == GLFW_KEY_W) {
            if (cursorY > 0) { nextY--; moved = true; }
        } else if (key == GLFW_KEY_S) {
            if (cursorY < MAP_HEIGHT - 1) { nextY++; moved = true; }
        } else if (key == GLFW_KEY_D) {
            if (cursorX < MAP_WIDTH - 1) { nextX++; moved = true; }
        } else if (key == GLFW_KEY_A) {
            if (cursorX > 0) { nextX--; moved = true; }
        }

        if (moved && tilemap[nextY][nextX] != TILE_HOLE) {
            cursorX = nextX;
            cursorY = nextY;
            ballTileIdx = rand() % (BALL_TILES_X * BALL_TILES_Y);

            if (tilemap[cursorY][cursorX] == TILE_GOAL) {
                gameWon = true;
                std::cout << "Parabéns! Você alcançou o objetivo!" << std::endl;
            } else if (tilemap[cursorY][cursorX] == TILE_DOG) {
                gameOver = true;
                std::cout << "Game Over! Você encostou no cachorro!" << std::endl;
            }
        }
    }
}

GLuint loadTexture(const char* filename, int* outW = nullptr, int* outH = nullptr) {
    int width, height, channels;
    stbi_uc* data = stbi_load(filename, &width, &height, &channels, 4);
    if (!data) {
        std::cerr << "Failed to load texture: " << filename << std::endl;
        return 0;
    }

    if (outW) *outW = width;
    if (outH) *outH = height;

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    stbi_image_free(data);
    return texture;
}

void drawTile(int x, int y, int tileIdx, int xOffset) {
    int tx = tileIdx % SPRITESHEET_TILES_X;
    int ty = tileIdx / SPRITESHEET_TILES_X;

    float u0 = (float)tx / SPRITESHEET_TILES_X;
    float v0 = (float)ty / SPRITESHEET_TILES_Y;
    float u1 = (float)(tx + 1) / SPRITESHEET_TILES_X;
    float v1 = (float)(ty + 1) / SPRITESHEET_TILES_Y;

    int xpos = (x - y) * (TILE_WIDTH / 2) + xOffset;
    int ypos = (x + y) * (TILE_HEIGHT / 2);

    glBegin(GL_QUADS);
    glTexCoord2f(u0, v0); glVertex2i(xpos, ypos);
    glTexCoord2f(u1, v0); glVertex2i(xpos + TILE_WIDTH, ypos);
    glTexCoord2f(u1, v1); glVertex2i(xpos + TILE_WIDTH, ypos + TILE_HEIGHT);
    glTexCoord2f(u0, v1); glVertex2i(xpos, ypos + TILE_HEIGHT);
    glEnd();
}

void drawBall(int x, int y, int tileIdx, int xOffset, GLuint ballTex) {
    glBindTexture(GL_TEXTURE_2D, ballTex);
    int tx = tileIdx % BALL_TILES_X;
    int ty = tileIdx / BALL_TILES_X;

    float u0 = (float)tx / BALL_TILES_X;
    float v0 = (float)ty / BALL_TILES_Y;
    float u1 = (float)(tx + 1) / BALL_TILES_X;
    float v1 = (float)(ty + 1) / BALL_TILES_Y;

    int xpos = (x - y) * (TILE_WIDTH / 2) + xOffset;

    // Ajustar Bola no centro do tile
    int ypos = (x + y) * (TILE_HEIGHT / 2) - (TILE_HEIGHT / 4);

    glBegin(GL_QUADS);
    glTexCoord2f(u0, v0); glVertex2i(xpos, ypos);
    glTexCoord2f(u1, v0); glVertex2i(xpos + TILE_WIDTH, ypos);
    glTexCoord2f(u1, v1); glVertex2i(xpos + TILE_WIDTH, ypos + TILE_HEIGHT);
    glTexCoord2f(u0, v1); glVertex2i(xpos, ypos + TILE_HEIGHT);
    glEnd();
}

void renderScene(GLuint tileTex, GLuint ballTex) {
    int xOffset = 700 - (TILE_WIDTH / 2);
    int yOffset = 50;

    glPushMatrix();
    glTranslatef(0, (float)yOffset, 0);

    // Renderiza mapa
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tileTex);
    for (int y = 0; y < MAP_HEIGHT; ++y) {
        for (int x = 0; x < MAP_WIDTH; ++x) {
            if (x == cursorX && y == cursorY) {
                glColor4f(0.5f, 0.5f, 0.5f, 1.0f); // Cinza onde a bola está
            } else {
                glColor4f(1.0f, 1.0f, 1.0f, 1.0f); // Branco normal
            }
            drawTile(x, y, tilemap[y][x], xOffset);
        }
    }
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f); // Reseta cor

    // Renderiza bola
    drawBall(cursorX, cursorY, ballTileIdx, xOffset, ballTex);

    glPopMatrix();
}

int main() {
    srand(time(NULL));
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_SAMPLES, 0);
    glfwWindowHint(GLFW_RESIZABLE, GL_FALSE);

    GLFWwindow* window = glfwCreateWindow(1400, 1000, "FutDog", NULL, NULL);
    if (!window) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, key_callback);

    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to initialize GLEW" << std::endl;
        return -1;
    }

    int tw, th;
    GLuint tileTex = loadTexture("spritesheet.png", &tw, &th);
    TILE_WIDTH = tw / SPRITESHEET_TILES_X;
    TILE_HEIGHT = th / SPRITESHEET_TILES_Y;

    GLuint ballTex = loadTexture("balls.png");
    if (tileTex == 0 || ballTex == 0) return -1;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, 1400, 1000, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    resetGame();

    while (!glfwWindowShouldClose(window)) {
        double currentTime = glfwGetTime();

        if (!gameWon && !gameOver) {
            if (currentTime - lastDogMoveTime >= DOG_MOVE_INTERVAL) {
                updateDogs();
                lastDogMoveTime = currentTime;
            }
        }

        int fbWidth, fbHeight;
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        glViewport(0, 0, fbWidth, fbHeight);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        renderScene(tileTex, ballTex);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteTextures(1, &tileTex);
    glDeleteTextures(1, &ballTex);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
