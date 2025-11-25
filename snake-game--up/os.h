#pragma once

// --- Configurações ---
const unsigned int WIDTH = 40;
const unsigned int HEIGHT = 20;

#define RESET   "\033[0m"
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define MAGENTA "\033[1;35m"
#define CYAN    "\033[1;36m"
#define WHITE   "\033[1;37m"
#define BORDER_COLOR "\033[38;5;240m" // Cinza escuro para borda

// --- Códigos de Cor ANSI ---
#define RESET   "\033[0m"
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define MAGENTA "\033[1;35m"
#define CYAN    "\033[1;36m"
#define WHITE   "\033[1;37m"

#ifdef _WIN32
#include <windows.h> // Para Sleep()
#include <conio.h>   // Para _kbhit() e _getch()
#else
#include <unistd.h>  // Para usleep()
#include <termios.h> // Para controle de terminal (POSIX)
#include <fcntl.h>   // Para controle de entrada não bloqueante (POSIX)
#endif

#ifdef _WIN32
// Funções de controle de terminal para Windows (não são estritamente necessárias
// para o _kbhit/_getch, mas ajudam a manter a estrutura)
void setupTerminal() {
    // Não é necessário fazer nada aqui para o Windows com _kbhit/_getch
}

void restoreTerminal() {
    // Não é necessário fazer nada aqui para o Windows
}

// Verifica se uma tecla foi pressionada e retorna o caractere
char getch_nonblock() {
    if (_kbhit()) {
        return _getch();
    }
    return 0;
}

void sleep_ms(int ms) {
    Sleep(ms);
}

#else // POSIX (Linux, macOS)

// Configura o terminal para entrada não bloqueante
void setupTerminal() {
    struct termios t;
    tcgetattr(STDIN_FILENO, &t);
    t.c_lflag &= ~(ICANON | ECHO); // Desliga o modo canônico e o eco
    tcsetattr(STDIN_FILENO, TCSANOW, &t);

    // Configura a entrada para não bloqueante
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
}

// Restaura as configurações originais do terminal
void restoreTerminal() {
    struct termios t;
    tcgetattr(STDIN_FILENO, &t);
    t.c_lflag |= (ICANON | ECHO); // Liga o modo canônico e o eco
    tcsetattr(STDIN_FILENO, TCSANOW, &t);

    // Restaura a entrada para bloqueante (opcional, mas boa prática)
    int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, flags & ~O_NONBLOCK);
}

// Verifica se uma tecla foi pressionada e retorna o caractere
char getch_nonblock() {
    char buf = 0;
    read(STDIN_FILENO, &buf, 1);
    return buf;
}

void sleep_ms(int ms) {
    usleep(ms * 1000); // usleep usa microsegundos
}

#endif
