#include <iostream>
#include <vector>
#include <string>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include "os.h" // Inclui as funções de terminal (setupTerminal, restoreTerminal, getch_nonblock, sleep_ms)
#include <algorithm> // Para std::find

using namespace std;

// --- Configurações do Jogo ---
const int INITIAL_TICK_RATE_MS = 120; // Velocidade inicial (tempo entre ticks de lógica em ms)
const int MIN_TICK_RATE_MS = 40;    // Velocidade máxima (limite)
const int TICK_RATE_DECREMENT = 5;  // Redução de ms por fruta comida
int currentTickRateMs = INITIAL_TICK_RATE_MS;
const int SUB_TICKS = 8;       // fluidez visual (quantos frames de desenho por tick de lógica)
const float SPEED = 1.0f / SUB_TICKS; // Distância percorrida por frame de desenho

// --- Estado do Jogo ---
bool gameOver = false;
int score = 0;

// Posição real da cabeça (float)
float headX = WIDTH / 2.0f;
float headY = HEIGHT / 2.0f;

int foodX, foodY;

enum Direction { STOP, LEFT, RIGHT, UP, DOWN };
Direction dir = STOP;

// Cauda: armazena posições exatas do tick anterior
struct Segment { int x, y; };
vector<Segment> tail;

// Ocupação do grid (usado para checar colisão e posicionar comida)
bool occupied[HEIGHT][WIDTH] = { false };

// --- Funções de Lógica ---

void placeFood() {
    // Limpa o array de ocupação
    memset(occupied, 0, sizeof(occupied));

    // Marca a cabeça como ocupada (posição inicial)
    occupied[(int)round(headY)][(int)round(headX)] = true;

    // Marca a cauda como ocupada
    for (const auto& seg : tail) {
        occupied[seg.y][seg.x] = true;
    }

    // Encontra uma posição livre para a comida
    vector<Segment> freeSpots;
    for (int y = 0; y < HEIGHT; ++y) {
        for (int x = 0; x < WIDTH; ++x) {
            if (!occupied[y][x]) {
                freeSpots.push_back({ x, y });
            }
        }
    }

    if (freeSpots.empty()) {
        // Se não houver espaço, o jogo termina (improvável, mas seguro)
        gameOver = true;
        return;
    }

    // Escolhe um ponto livre aleatoriamente
    int index = rand() % freeSpots.size();
    foodX = freeSpots[index].x;
    foodY = freeSpots[index].y;
}

void Setup() {
    currentTickRateMs = INITIAL_TICK_RATE_MS;
    gameOver = false;
    score = 0;
    dir = STOP;
    headX = WIDTH / 2.0f;
    headY = HEIGHT / 2.0f;
    tail.clear();

    srand(time(0));

    // Configura o terminal e limpa a tela
    setupTerminal();
    cout << "\033[?25l\033[2J\033[H";

    // Posiciona a primeira comida
    placeFood();
}

void Draw() {
    // Cor da borda com efeito de pulsação
    string borderColor = "\033[38;2;" + to_string(100 + (int)(155 * (sin(clock() / 300.0) + 1) / 2)) + ";50;255m";

    cout << "\033[H";  // volta ao topo

    // Borda superior
    cout << borderColor << string(WIDTH + 2, '#') << "\033[0m\n";

    for (int y = 0; y < HEIGHT; ++y) {
        cout << borderColor << "#" << "\033[0m";
        for (int x = 0; x < WIDTH; ++x) {
            bool drawn = false;

            // Cabeça (desenha se a célula for a mais próxima da posição float)
            int roundedHeadX = (int)round(headX);
            int roundedHeadY = (int)round(headY);

            if (x == roundedHeadX && y == roundedHeadY) {
                cout << "\033[96m@\033[0m";
                drawn = true;
            }
            // Comida
            else if (x == foodX && y == foodY) {
                cout << "\033[91m♥\033[0m";
                drawn = true;
            }
            // Cauda
            else {
                // A cauda é desenhada apenas se a célula estiver ocupada
                bool isTail = false;
                for (const auto& seg : tail) {
                    if (seg.x == x && seg.y == y) {
                        isTail = true;
                        break;
                    }
                }
                if (isTail) {
                    cout << "\033[92mo\033[0m";
                    drawn = true;
                }
            }

            if (!drawn) cout << " ";
        }
        cout << borderColor << "#" << "\033[0m\n";
    }

    // Borda inferior
    cout << borderColor << string(WIDTH + 2, '#') << "\033[0m\n";

    // HUD
    cout << "\033[93m Pontuação: " << score
        << "   |   Tamanho: " << (tail.size() + 1) << "\033[0m\n";
    cout << "\033[97m W/A/S/D ou 8/4/5/6 • X/0 sair \033[0m\n";

    cout << flush;
}

void Input() {
    char c = getch_nonblock();
    if (!c) return;
    switch (toupper(c)) {
        // Correção: Garante que a cobra não se mova para trás
    case 'A': case '4': if (dir != RIGHT) dir = LEFT;  break;
    case 'D': case '6': if (dir != LEFT)  dir = RIGHT; break;
    case 'W': case '8': if (dir != DOWN)  dir = UP;    break;
    case 'S': case '5': if (dir != UP)    dir = DOWN;  break;
    case 'X': case '0': gameOver = true; break;
    }
}

// === LÓGICA PRINCIPAL (roda só a cada tick real) ===
void Logic() {
    if (dir == STOP) return;

    int oldHeadX = (int)round(headX);
    int oldHeadY = (int)round(headY);

    // Move cabeça (float)
    switch (dir) {
    case LEFT:  headX -= SPEED; break;
    case RIGHT: headX += SPEED; break;
    case UP:    headY -= SPEED; break;
    case DOWN:  headY += SPEED; break;
    }

    // Wrap around (garante que a posição esteja dentro dos limites [0, WIDTH/HEIGHT))
    headX = fmod(headX + WIDTH * 10, WIDTH);
    headY = fmod(headY + HEIGHT * 10, HEIGHT);

    int newHeadX = (int)round(headX);
    int newHeadY = (int)round(headY);

    // Só atualiza a cauda quando a cabeça cruzou para uma nova célula
    if (newHeadX != oldHeadX || newHeadY != oldHeadY) {

        // 1. Colisão com a parede (já tratada pelo wrap around, mas pode ser útil para lógica de colisão)
        // if (newHeadX < 0 || newHeadX >= WIDTH || newHeadY < 0 || newHeadY >= HEIGHT) {
        //     gameOver = true;
        //     return;
        // }

        // 2. Colisão consigo mesma
        // A checagem de colisão deve ser feita ANTES de adicionar o novo segmento da cabeça
        // e DEPOIS de remover o último segmento da cauda (se for o caso).
        // No código original, a checagem era feita no array 'occupied', que não estava sendo
        // atualizado corretamente antes da checagem.

        // Adiciona novo segmento na posição antiga da cabeça
        Segment newSegment = { oldHeadX, oldHeadY };
        tail.insert(tail.begin(), newSegment);

        // Remove último segmento (se não comeu)
        bool ateFood = (newHeadX == foodX && newHeadY == foodY);
        if (!ateFood) {
            tail.pop_back();
        }

        // Checa colisão com a cauda (a nova cabeça está na posição de um segmento da cauda?)
        // O segmento mais novo (oldHeadX, oldHeadY) não deve ser contado, pois a cabeça
        // acabou de sair dele.
        for (size_t i = 1; i < tail.size(); ++i) {
            if (newHeadX == tail[i].x && newHeadY == tail[i].y) {
                gameOver = true;
                return;
            }
        }

        // 3. Comeu comida?
        if (ateFood) {
            score += 10;
            placeFood(); // Reposiciona a comida e atualiza o array 'occupied'

            // Aumenta a velocidade (diminui o tempo de tick)
            if (currentTickRateMs > MIN_TICK_RATE_MS) {
                currentTickRateMs -= TICK_RATE_DECREMENT;
                if (currentTickRateMs < MIN_TICK_RATE_MS) {
                    currentTickRateMs = MIN_TICK_RATE_MS;
                }
            }
        }
    }
}

void GameLoop() {
    // O loop de jogo original estava misturando a lógica de tick com a de desenho.
    // A correção é mover a lógica de tick para dentro de um loop de sub-ticks
    // para garantir que a lógica seja executada exatamente TICK_RATE_MS a cada vez.

    clock_t lastLogicTick = clock();

    while (!gameOver) {

        // 1. Entrada do Usuário (Input)
        Input();

        // 2. Lógica do Jogo (Logic)
        // O loop de lógica deve ser executado a cada currentTickRateMs
        if ((clock() - lastLogicTick) * 1000.0 / CLOCKS_PER_SEC >= currentTickRateMs) {
            Logic();
            lastLogicTick = clock();
        }

        // 3. Desenho (Draw)
        // O desenho deve ser executado o mais rápido possível para fluidez,
        // mas com um pequeno delay para evitar uso excessivo de CPU.
        Draw();
        sleep_ms(1000 / 60); // Limita o FPS de desenho a ~60 FPS (ou mais, dependendo do SUB_TICKS)
    }
}

int main() {
    Setup();

    // O loop principal do jogo foi movido para a função GameLoop
    GameLoop();

    // Game Over
    cout << "\033[2J\033[H";
    for (int i = 0; i < 20; ++i) {
        cout << "\033[32m*\033[0m";
        sleep_ms(50);
    }
    restoreTerminal();
    cout << "\033[?25h\033[2J\033[H";

    cout << "\033[95m╔═════════════════════════════════════╗\n"
        << "║              GAME OVER              ║\n"
        << "╚═════════════════════════════════════╝\033[0m\n\n"
        << "\033[93m Pontuação Final: " << score << "\033[0m\n"
        << "\033[92m Tamanho da Cobra: " << tail.size() + 1 << "\033[0m\n\n"
        << "Pressione Enter para sair...";
    cin.get();
    return 0;
}
