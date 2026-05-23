#ifndef CHECKERS_H
#define CHECKERS_H

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#define BOARD_SIZE 8
#define MAX_MOVES 256
#define INPUT_SIZE 256
#define MAX_CHEAT_HISTORY 16
#define MAX_CHEAT_CELLS 12

typedef enum {
    MODE_EASY = 0,
    MODE_MEDIUM = 1,
    MODE_HARD = 2,
    MODE_ENTERTAINING = 3
} Difficulty;

typedef enum {
    MENU_HUMAN_VS_BOT = 0,
    MENU_BOT_VS_BOT = 1,
    MENU_ABOUT = 2
} MainMenuChoice;

typedef enum {
    CHEAT_NONE = 0,
    CHEAT_MOVE_TO_WRONG_PLACE = 1,
    CHEAT_MULTI_MOVE = 2,
    CHEAT_PROMOTE = 4,
    CHEAT_REMOVE = 8,
    CHEAT_SWAP = 16
} CheatMask;

typedef enum {
    RECORD_STEP_MOVE = 0,
    RECORD_CHEAT_SWAP = 1,
    RECORD_CHEAT_PROMOTE = 2,
    RECORD_CHEAT_REMOVE = 3,
    RECORD_CHEAT_MULTI = 4
} RecordStepKind;

typedef struct {
    int fromX;
    int fromY;
    int toX;
    int toY;
    int isCapture;
    int capturedX;
    int capturedY;
} Move;

typedef struct {
    char cells[BOARD_SIZE][BOARD_SIZE];
} Board;

typedef struct {
    int valid;
    int hadLegal;
    Board beforeTurn;
    Board legalAfter;
    Board afterCheat;
    int cellCount;
    int cells[MAX_CHEAT_CELLS][2];
} CheatHistoryEntry;

typedef struct {
    int occurred;
    int mask;
    int rudeness;
    int cellCount;
    int cells[MAX_CHEAT_CELLS][2];
} CheatTurnInfo;

typedef struct BotEvalWeights {
    int capture_base;
    int promo_bonus;
    int center_bonus;
} BotEvalWeights;

typedef struct DifficultyNode {
    int key;
    BotEvalWeights weights;
    struct DifficultyNode *left;
    struct DifficultyNode *right;
} DifficultyNode;

typedef struct {
    RecordStepKind kind;
    int ply;
    int white_to_move;
    union {
        Move move;
        struct {
            int ax, ay, bx, by;
        } swap;
        struct {
            int x, y;
        } cell;
        struct {
            Move first;
            Move second;
        } multi;
    } u;
} GameRecordStep;

typedef struct MoveListNode {
    GameRecordStep step;
    struct MoveListNode *next;
} MoveListNode;

typedef struct {
    int selected_x;
    int selected_y;
    int moves_count;
    Move moves[MAX_MOVES];
    int possible_moves[MAX_MOVES][2];
    int error_x;
    int error_y;
} SelectionState;

/* Глобальные переменные */
extern int g_plain_console;

/* Общие утилиты */
void trim_newline(char *s);
int str_icontains(const char *haystack, const char *needle);
int in_bounds(int x, int y);

/* Графика и интерфейс (graphics.c) */
void console_init(void);
void draw_checkers_board(const Board *b, const SelectionState *selection);
void coord_to_label(int x, int y, char out[8]);
void print_selected_piece_moves(const SelectionState *sel);
void print_command_help(void);
void print_about_program(void);
void cheat_history_print_pending(const CheatHistoryEntry *hist, int count);
void print_record_step_line(const GameRecordStep *s, const char *sideLabel);

/* Логика и ИИ (logic.c) */
char board_get(const Board *b, int x, int y);
void board_set(Board *b, int x, int y, char value);
int is_player_piece(char c);
int is_bot_piece(char c);
void init_board(Board *b);
void board_copy(Board *dst, const Board *src);
int boards_differ(const Board *a, const Board *b);
const char *mode_name(Difficulty d);
void bump_difficulty(Difficulty *d);

int parse_single_cell(const char *line, int *outX, int *outY);
int parse_index_1based(const char *line, int *outIndex);
int parse_two_cells(const char *line, int *fx, int *fy, int *tx, int *ty);

int has_any_legal_move(const Board *b, int forPlayer);
int count_side_pieces(const Board *b, int player);
int side_has_capture(const Board *b, int forPlayer);
int validate_move(const Board *b, Move m, int forPlayer, int mustCapture);
int move_is_jump(Move m);
int apply_move(Board *b, Move m);
int has_capture_from(const Board *b, int x, int y);
int side_max_capture_chain(const Board *b, int forPlayer);
int capture_chain_reaches(const Board *b, Move first, int forPlayer, int needLen);
int get_moves_from_cell(const Board *b, int fromX, int fromY, Move outMoves[MAX_MOVES], int possible_moves[MAX_MOVES][2], int continueCapture);

void bot_play_turn(Board *b, Difficulty mode, DifficultyNode *evalTree, int cheats_enabled, int *cheatedThisTurn, int *hadLegalMoveOut, Board *legalBoardOut, CheatTurnInfo *cheatInfoOut);
void bot_play_turn_side(Board *b, Difficulty mode, DifficultyNode *evalTree, int sideIsWhite, int cheats_enabled, int silent, int *cheatedThisTurn, int *hadLegalMoveOut, Board *legalBoardOut, int *cheatRudenessOut, CheatTurnInfo *cheatInfoOut);

int cheat_mask_rudeness(int mask);
void cheat_info_init(CheatTurnInfo *info);
void cheat_info_fill_board_diff(CheatTurnInfo *info, const Board *before, const Board *after);
void cheat_history_push(CheatHistoryEntry *hist, int *count, const Board *beforeTurn, const Board *legalAfter, const Board *afterCheat, int hadLegal, const CheatTurnInfo *info);
int cheat_history_resolve(Board *board, CheatHistoryEntry *hist, int *count, int cellX, int cellY, int haveCell);

int bvb_detector_resolves(Difficulty detectorMode, int cheatOccurred, int rudeness, int *falseAccusation, int *forfeitDetector);

DifficultyNode *build_difficulty_bst(void);
void bst_free(DifficultyNode *root);

#endif // CHECKERS_H