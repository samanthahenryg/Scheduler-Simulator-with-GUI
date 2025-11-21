#include <ncurses.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/*
   Este archivo implementa una interfaz ncurses genérica para tu programa
   de gestión de procesos. Para mostrar información, solo debes llamar
   a gui_refresh() desde tu main, pasando la lista de procesos como texto.

   Ejemplo esperado desde main:

       gui_init();
       gui_refresh("PID 123 sleeping\nPID 456 running\n");
       gui_loop();
       gui_end();
*/

static WINDOW *win_title;
static WINDOW *win_process;
static WINDOW *win_input;
static WINDOW *win_msg;

static char command_buffer[256];
static char status_message[256] = "";

// -------------------------------------------------------
// Inicializar GUI
// -------------------------------------------------------
void gui_init() {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    win_title   = newwin(3, cols,      0, 0);
    win_process = newwin(rows - 10, cols, 3, 0);
    win_input   = newwin(3, cols, rows - 7, 0);
    win_msg     = newwin(4, cols, rows - 4, 0);

    // Title bar
    wbkgd(win_title, A_REVERSE);
    mvwprintw(win_title, 1, 2, "Process Manager - ncurses interface");
    wrefresh(win_title);

    // Input placeholder
    mvwprintw(win_input, 1, 2, "Command: ");
    wrefresh(win_input);
}

// -------------------------------------------------------
// Mostrar procesos en ventana correspondiente
// -------------------------------------------------------
void gui_refresh(const char *process_list_text) {
    werase(win_process);
    box(win_process, 0, 0);
    mvwprintw(win_process, 1, 2, "Active Processes:");
    mvwprintw(win_process, 3, 2, "%s", process_list_text);
    wrefresh(win_process);

    // Mensajes
    werase(win_msg);
    box(win_msg, 0, 0);
    mvwprintw(win_msg, 1, 2, "Status: %s", status_message);
    wrefresh(win_msg);
}

// -------------------------------------------------------
// Obtener entrada del usuario (comandos tipo shell)
// -------------------------------------------------------
static void gui_get_command(char *buffer) {
    werase(win_input);
    box(win_input, 0, 0);
    mvwprintw(win_input, 1, 2, "Command: ");
    wrefresh(win_input);

    echo();
    wgetnstr(win_input, buffer, 200);
    noecho();
}

// -------------------------------------------------------
// Loop principal de la interfaz (bloqueante)
// Devuelve los comandos ingresados para que main los procese
// -------------------------------------------------------
char *gui_loop_iteration() {
    gui_get_command(command_buffer);

    // Guardar en status
    snprintf(status_message, sizeof(status_message), "Command received: %s", command_buffer);

    return command_buffer;
}

// -------------------------------------------------------
// Ejecutar el loop completo hasta comando "quit"
// -------------------------------------------------------
void gui_loop() {
    while (1) {
        gui_loop_iteration();

        if (strcmp(command_buffer, "quit") == 0)
            break;
    }
}

// -------------------------------------------------------
void gui_end() {
    delwin(win_title);
    delwin(win_process);
    delwin(win_input);
    delwin(win_msg);
    endwin();
}
#include <ncurses.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

/*
   Este archivo implementa una interfaz ncurses genérica para tu programa
   de gestión de procesos. Para mostrar información, solo debes llamar
   a gui_refresh() desde tu main, pasando la lista de procesos como texto.

   Ejemplo esperado desde main:

       gui_init();
       gui_refresh("PID 123 sleeping\nPID 456 running\n");
       gui_loop();
       gui_end();
*/

static WINDOW *win_title;
static WINDOW *win_process;
static WINDOW *win_input;
static WINDOW *win_msg;

static char command_buffer[256];
static char status_message[256] = "";

// -------------------------------------------------------
// Inicializar GUI
// -------------------------------------------------------
void gui_init() {
    initscr();
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    int rows, cols;
    getmaxyx(stdscr, rows, cols);

    win_title   = newwin(3, cols,      0, 0);
    win_process = newwin(rows - 10, cols, 3, 0);
    win_input   = newwin(3, cols, rows - 7, 0);
    win_msg     = newwin(4, cols, rows - 4, 0);

    // Title bar
    wbkgd(win_title, A_REVERSE);
    mvwprintw(win_title, 1, 2, "Process Manager - ncurses interface");
    wrefresh(win_title);

    // Input placeholder
    mvwprintw(win_input, 1, 2, "Command: ");
    wrefresh(win_input);
}

// -------------------------------------------------------
// Mostrar procesos en ventana correspondiente
// -------------------------------------------------------
void gui_refresh(const char *process_list_text) {
    werase(win_process);
    box(win_process, 0, 0);
    mvwprintw(win_process, 1, 2, "Active Processes:");
    mvwprintw(win_process, 3, 2, "%s", process_list_text);
    wrefresh(win_process);

    // Mensajes
    werase(win_msg);
    box(win_msg, 0, 0);
    mvwprintw(win_msg, 1, 2, "Status: %s", status_message);
    wrefresh(win_msg);
}

// -------------------------------------------------------
// Obtener entrada del usuario (comandos tipo shell)
// -------------------------------------------------------
static void gui_get_command(char *buffer) {
    werase(win_input);
    box(win_input, 0, 0);
    mvwprintw(win_input, 1, 2, "Command: ");
    wrefresh(win_input);

    echo();
    wgetnstr(win_input, buffer, 200);
    noecho();
}

// -------------------------------------------------------
// Loop principal de la interfaz (bloqueante)
// Devuelve los comandos ingresados para que main los procese
// -------------------------------------------------------
char *gui_loop_iteration() {
    gui_get_command(command_buffer);

    // Guardar en status
    snprintf(status_message, sizeof(status_message), "Command received: %s", command_buffer);

    return command_buffer;
}

// -------------------------------------------------------
// Ejecutar el loop completo hasta comando "quit"
// -------------------------------------------------------
void gui_loop() {
    while (1) {
        gui_loop_iteration();

        if (strcmp(command_buffer, "quit") == 0)
            break;
    }
}

// -------------------------------------------------------
void gui_end() {
    delwin(win_title);
    delwin(win_process);
    delwin(win_input);
    delwin(win_msg);
    endwin();
}
