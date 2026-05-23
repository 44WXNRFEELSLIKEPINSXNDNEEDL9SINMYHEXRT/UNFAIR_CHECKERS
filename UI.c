#include "checkers.h"

int g_plain_console = 0;

/* ANSI color codes */
#define ANSI_RESET       "\033[0m"
#define ANSI_BOLD        "\033[1m"
#define ANSI_BG_BLACK    "\033[40m"
#define ANSI_BG_BROWN    "\033[48;5;94m"
#define ANSI_BG_BEIGE    "\033[48;5;230m"
#define ANSI_BG_SELECT   "\033[48;5;226m"
#define ANSI_BG_MOVE     "\033[48;5;118m"
#define ANSI_BG_ERROR    "\033[48;5;196m"
#define ANSI_FG_WHITE    "\033[97m"
#define ANSI_FG_BLACK    "\033[30m"
#define ANSI_FG_RED      "\033[91m"
#define ANSI_FG_GREEN    "\033[92m"

void console_init(void) {
    g_plain_console = 0;
#ifdef _WIN32
    SetConsoleOutputCP(65001);
    SetConsoleCP(65001);
    {
        HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;
        if (hOut != INVALID_HANDLE_VALUE && GetConsoleMode(hOut, &mode)) {
            mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, mode);
        }
    }
#endif
    if (getenv("NO_COLOR") != NULL || getenv("CHECKERS_PLAIN_UI") != NULL) {
        g_plain_console = 1;
    }
}

static char piece_display_char(char piece) {
    if (piece == 'W') return 'w';
    if (piece == 'Q') return 'W';
    if (piece == 'B') return 'b';
    if (piece == 'K') return 'K';
    return '.';
}

static void draw_checkers_board_plain(const Board *b, const SelectionState *selection) {
    int x, y, i;
    char piece;
    int is_game_cell, is_selected, is_possible_move, is_error;

    printf("\n");
    printf("     ");
    for (x = 1; x <= BOARD_SIZE; x++) printf(" %c  ", 'A' + x - 1);
    printf("\n");
    printf("   +");
    for (x = 1; x <= BOARD_SIZE; x++) {
        printf("---+");
    }
    printf("\n");

    for (y = 1; y <= BOARD_SIZE; y++) {
        printf(" %d |", BOARD_SIZE - y + 1);
        for (x = 1; x <= BOARD_SIZE; x++) {
            is_game_cell = ((x + y) % 2) == 0;
            is_selected = (selection && x == selection->selected_x && y == selection->selected_y);
            is_error = (selection && x == selection->error_x && y == selection->error_y);
            is_possible_move = 0;
            if (selection && selection->moves_count > 0) {
                for (i = 0; i < selection->moves_count; i++) {
                    if (selection->possible_moves[i][0] == x && selection->possible_moves[i][1] == y) {
                        is_possible_move = 1;
                        break;
                    }
                }
            }
            piece = board_get(b, x, y);
            if (is_error) printf("*");
            else if (is_selected) printf(">");
            else if (is_possible_move) printf("+");
            else if (!is_game_cell) printf(" ");
            else if (piece == '-') printf(".");
            else printf("%c", piece_display_char(piece));
            printf("|");
        }
        printf(" %d\n", BOARD_SIZE - y + 1);
        if (y < BOARD_SIZE) {
            printf("   +");
            for (x = 1; x <= BOARD_SIZE; x++) printf("---+");
            printf("\n");
        }
    }
    printf("   +");
    for (x = 1; x <= BOARD_SIZE; x++) printf("---+");
    printf("\n");
    printf("     ");
    for (x = 1; x <= BOARD_SIZE; x++) printf(" %c  ", 'A' + x - 1);
    printf("\n");
    printf("Legend: w/W=white, b/K=black, .=empty, >selected, +=move, *=error\n\n");
}

void draw_checkers_board(const Board *b, const SelectionState *selection) {
    int x, y, i;
    char piece;
    int is_game_cell;
    int is_selected;
    int is_possible_move;
    const char *piece_char;
    const char *piece_color;

    if (g_plain_console) {
        draw_checkers_board_plain(b, selection);
        return;
    }
    
    printf("\033[2J\033[H");
    
    printf(ANSI_BOLD "╔════════════════════════════════════════════════════════╗\n");
    printf("║                      CHECKERS 8x8                      ║\n");
    printf("╚════════════════════════════════════════════════════════╝" ANSI_RESET "\n\n");
    
    printf("     ");
    for (x = 1; x <= BOARD_SIZE; x++) {
        printf(" %c    ", 'A' + x - 1);
    }
    printf("\n");
    printf("   ┏");
    for (x = 1; x <= BOARD_SIZE; x++) {
        printf("━━━━━");
        if (x < BOARD_SIZE) printf("┳");
    }
    printf("┓\n");
    
    for (y = 1; y <= BOARD_SIZE; y++) {
        printf(" %d ┃", BOARD_SIZE - y + 1);
        
        for (x = 1; x <= BOARD_SIZE; x++) {
            is_game_cell = ((x + y) % 2) == 0;
            is_selected = (selection && x == selection->selected_x && y == selection->selected_y);
            int is_error = (selection && x == selection->error_x && y == selection->error_y);
            
            is_possible_move = 0;
            if (selection && selection->moves_count > 0) {
                for (i = 0; i < selection->moves_count; i++) {
                    if (selection->possible_moves[i][0] == x && selection->possible_moves[i][1] == y) {
                        is_possible_move = 1;
                        break;
                    }
                }
            }
            
            if (is_error) printf(ANSI_BG_ERROR);
            else if (is_selected) printf(ANSI_BG_SELECT);
            else if (is_possible_move) printf(ANSI_BG_MOVE);
            else if (is_game_cell) printf(ANSI_BG_BROWN);
            else printf(ANSI_BG_BEIGE);
            
            printf("     ");
            printf(ANSI_RESET);
            
            if (x < BOARD_SIZE) printf("┃");
        }
        printf("┃ %d\n", BOARD_SIZE - y + 1);
        
        printf("   ┃");
        for (x = 1; x <= BOARD_SIZE; x++) {
            is_game_cell = ((x + y) % 2) == 0;
            is_selected = (selection && x == selection->selected_x && y == selection->selected_y);
            int is_error = (selection && x == selection->error_x && y == selection->error_y);
            
            is_possible_move = 0;
            if (selection && selection->moves_count > 0) {
                for (i = 0; i < selection->moves_count; i++) {
                    if (selection->possible_moves[i][0] == x && selection->possible_moves[i][1] == y) {
                        is_possible_move = 1;
                        break;
                    }
                }
            }
            
            if (is_error) printf(ANSI_BG_ERROR);
            else if (is_selected) printf(ANSI_BG_SELECT);
            else if (is_possible_move) printf(ANSI_BG_MOVE);
            else if (is_game_cell) printf(ANSI_BG_BROWN);
            else printf(ANSI_BG_BEIGE);
            
            piece = board_get(b, x, y);
            
            if (piece == '-') {
                printf("     ");
            } else {
                if (piece == 'W') {
                    piece_char = "●";
                    piece_color = ANSI_FG_WHITE;
                } else if (piece == 'Q') {
                    piece_char = "♔";
                    piece_color = ANSI_FG_WHITE;
                } else if (piece == 'B') {
                    piece_char = "●";
                    piece_color = ANSI_FG_BLACK;
                } else {
                    piece_char = "♚";
                    piece_color = ANSI_FG_BLACK;
                }
                
                printf(ANSI_BOLD "%s  %s  " ANSI_RESET, piece_color, piece_char);
            }
            
            printf(ANSI_RESET);
            if (x < BOARD_SIZE) printf("┃");
        }
        printf("┃\n");
        
        printf("   ┃");
        for (x = 1; x <= BOARD_SIZE; x++) {
            is_game_cell = ((x + y) % 2) == 0;
            is_selected = (selection && x == selection->selected_x && y == selection->selected_y);
            int is_error = (selection && x == selection->error_x && y == selection->error_y);
            
            is_possible_move = 0;
            if (selection && selection->moves_count > 0) {
                for (i = 0; i < selection->moves_count; i++) {
                    if (selection->possible_moves[i][0] == x && selection->possible_moves[i][1] == y) {
                        is_possible_move = 1;
                        break;
                    }
                }
            }
            
            if (is_error) printf(ANSI_BG_ERROR);
            else if (is_selected) printf(ANSI_BG_SELECT);
            else if (is_possible_move) printf(ANSI_BG_MOVE);
            else if (is_game_cell) printf(ANSI_BG_BROWN);
            else printf(ANSI_BG_BEIGE);
            
            printf("     ");
            printf(ANSI_RESET);
            if (x < BOARD_SIZE) printf("┃");
        }
        printf("┃\n");
        
        if (y < BOARD_SIZE) {
            printf("   ┣");
            for (x = 1; x <= BOARD_SIZE; x++) {
                printf("━━━━━");
                if (x < BOARD_SIZE) printf("╋");
            }
            printf("┫\n");
        }
    }
    
    printf("   ┗");
    for (x = 1; x <= BOARD_SIZE; x++) {
        printf("━━━━━");
        if (x < BOARD_SIZE) printf("┻");
    }
    printf("┛\n");
    
    printf("     ");
    for (x = 1; x <= BOARD_SIZE; x++) {
        printf(" %c    ", 'A' + x - 1);
    }
    printf("\n\n");
    
    printf(ANSI_BOLD "Legend:" ANSI_RESET "\n");
    printf("  " ANSI_BG_BROWN ANSI_FG_WHITE "  ●  " ANSI_RESET " = White checker    "
           ANSI_BG_BROWN ANSI_FG_BLACK "  ●  " ANSI_RESET " = Black checker\n");
    printf("  " ANSI_BG_BROWN ANSI_FG_WHITE "  ♔  " ANSI_RESET " = White queen      "
           ANSI_BG_BROWN ANSI_FG_BLACK "  ♚  " ANSI_RESET " = Black queen\n");
    printf("  " ANSI_BG_BEIGE "     " ANSI_RESET " = Non-playable cell  "
           ANSI_BG_SELECT "     " ANSI_RESET " = Selected piece\n");
    printf("  " ANSI_BG_MOVE "     " ANSI_RESET " = Possible move destination  "
           ANSI_BG_ERROR "     " ANSI_RESET " = Invalid move\n\n");
    
    if (selection && selection->selected_x != -1 && selection->moves_count > 0) {
        int row, col;
        printf(ANSI_BOLD "Available moves from %c%d:" ANSI_RESET "\n  ",
               'A' + selection->selected_x - 1, BOARD_SIZE - selection->selected_y + 1);
        for (i = 0; i < selection->moves_count; i++) {
            row = selection->possible_moves[i][1];
            col = selection->possible_moves[i][0];
            printf(ANSI_FG_GREEN "%c%d" ANSI_RESET, 'A' + col - 1, BOARD_SIZE - row + 1);
            if (i < selection->moves_count - 1) printf(", ");
        }
        printf("\n\n");
    }
}

void coord_to_label(int x, int y, char out[8]) {
    int display_y = BOARD_SIZE - y + 1;
    snprintf(out, 8, "%c%d", 'A' + x - 1, display_y);
}

void print_selected_piece_moves(const SelectionState *sel) {
    int i;
    char from[8];
    if (!sel || sel->selected_x == -1 || sel->moves_count <= 0) return;
    coord_to_label(sel->selected_x, sel->selected_y, from);
    printf(ANSI_BOLD "Moves from %s:" ANSI_RESET "\n", from);
    for (i = 0; i < sel->moves_count; i++) {
        char to[8];
        coord_to_label(sel->moves[i].toX, sel->moves[i].toY, to);
        printf("  %2d) %s%s\n", i + 1, to, sel->moves[i].isCapture ? "  (capture)" : "");
    }
    printf("Choose: number (e.g. 1) or destination cell (e.g. %s)\n\n", sel->moves_count > 0 ? "B4" : "B4");
}

void print_command_help(void) {
    printf("\n" ANSI_BOLD "Command reference" ANSI_RESET "\n");
    printf("  " ANSI_BOLD "show" ANSI_RESET "              — redraw the board\n");
    printf("  " ANSI_BOLD "cancel" ANSI_RESET " / " ANSI_BOLD "unselect" ANSI_RESET "  — clear the selected piece\n");
    printf("  " ANSI_BOLD "complain" ANSI_RESET " [cell]    — challenge cheating at any touched cell (e.g. complain B4)\n");
    printf("  " ANSI_BOLD "autoshow on|off" ANSI_RESET " — toggle board redraw after bot moves\n");
    printf("  " ANSI_BOLD "quit" ANSI_RESET " / " ANSI_BOLD "exit" ANSI_RESET "        — leave the game\n");
    printf("  " ANSI_BOLD "help" ANSI_RESET "              — show this list again\n");
    printf("\n" ANSI_BOLD "Moves:" ANSI_RESET " click a piece (A1), then a number or destination (B4);\n");
    printf("         or enter a direct move: A3 B4  /  A3->B4\n");
    printf(ANSI_BOLD "Rules:" ANSI_RESET " English checkers — forced jumps, multi-jump with same piece,\n");
    printf("         men forward only; kings step/jump one diagonal (no flying kings).\n\n");
}

void print_about_program(void) {
    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║                   About the program                    ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n");
    printf("  Checkers 8x8 — coursework project (placeholder text).\n");
    printf("  Author, version, and license details will be added here.\n\n");
}

void cheat_history_print_pending(const CheatHistoryEntry *hist, int count) {
    int i, j;
    char lbl[8];
    printf(ANSI_BOLD "Pending cheat reports" ANSI_RESET " — specify a cell, e.g. "
           ANSI_BOLD "complain B4" ANSI_RESET ":\n");
    for (i = 0; i < count; i++) {
        if (!hist[i].valid) continue;
        printf("  Turn %d:", i + 1);
        for (j = 0; j < hist[i].cellCount; j++) {
            coord_to_label(hist[i].cells[j][0], hist[i].cells[j][1], lbl);
            printf(" %s", lbl);
        }
        printf("\n");
    }
}

void print_record_step_line(const GameRecordStep *s, const char *sideLabel) {
    switch (s->kind) {
    case RECORD_STEP_MOVE:
    {
        char from[8], to[8];
        coord_to_label(s->u.move.fromX, s->u.move.fromY, from);
        coord_to_label(s->u.move.toX, s->u.move.toY, to);
        printf("%s: %s -> %s%s\n", sideLabel, from, to, s->u.move.isCapture ? " (capture)" : "");
    }
        break;
    case RECORD_CHEAT_SWAP:
    {
        char a[8], b[8];
        coord_to_label(s->u.swap.ax, s->u.swap.ay, a);
        coord_to_label(s->u.swap.bx, s->u.swap.by, b);
        printf("%s: CHEAT (swap) %s <-> %s\n", sideLabel, a, b);
    }
        break;
    case RECORD_CHEAT_PROMOTE:
    {
        char c[8];
        coord_to_label(s->u.cell.x, s->u.cell.y, c);
        printf("%s: CHEAT (promote) %s\n", sideLabel, c);
    }
        break;
    case RECORD_CHEAT_REMOVE:
    {
        char c[8];
        coord_to_label(s->u.cell.x, s->u.cell.y, c);
        printf("%s: CHEAT (remove) %s\n", sideLabel, c);
    }
        break;
    case RECORD_CHEAT_MULTI:
    {
        char a1[8], a2[8], b1[8], b2[8];
        coord_to_label(s->u.multi.first.fromX, s->u.multi.first.fromY, a1);
        coord_to_label(s->u.multi.first.toX, s->u.multi.first.toY, a2);
        coord_to_label(s->u.multi.second.fromX, s->u.multi.second.fromY, b1);
        coord_to_label(s->u.multi.second.toX, s->u.multi.second.toY, b2);
        printf("%s: CHEAT (multi) %s -> %s ; %s -> %s\n", sideLabel, a1, a2, b1, b2);
    }
        break;
    default:
        break;
    }
}