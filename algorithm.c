#include "checkers.h"

#define ANSI_BOLD        "\033[1m"
#define ANSI_RESET       "\033[0m"

static BotEvalWeights g_entertaining_weights = {6, 2, 0};

void trim_newline(char *s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

int str_icontains(const char *haystack, const char *needle) {
    size_t i;
    size_t nlen = strlen(needle);
    size_t hlen = strlen(haystack);
    if (nlen == 0 || hlen < nlen) return 0;
    for (i = 0; i + nlen <= hlen; i++) {
        size_t j;
        for (j = 0; j < nlen; j++) {
            if (tolower((unsigned char)haystack[i + j]) != tolower((unsigned char)needle[j])) {
                break;
            }
        }
        if (j == nlen) return 1;
    }
    return 0;
}

int in_bounds(int x, int y) {
    return x >= 1 && x <= BOARD_SIZE && y >= 1 && y <= BOARD_SIZE;
}

char board_get(const Board *b, int x, int y) {
    return b->cells[y - 1][x - 1];
}

void board_set(Board *b, int x, int y, char value) {
    b->cells[y - 1][x - 1] = value;
}

int is_player_piece(char c) { return c == 'W' || c == 'Q'; }
int is_bot_piece(char c) { return c == 'B' || c == 'K'; }
int is_king(char c) { return c == 'Q' || c == 'K'; }

int is_enemy_piece(char me, char other) {
    if (is_player_piece(me)) return is_bot_piece(other);
    return is_player_piece(other);
}

static char piece_after_landing(char piece, int x, int y, int defer_if_more_captures) {
    if (defer_if_more_captures) return piece;
    if (piece == 'W' && y == 1) return 'Q';
    if (piece == 'B' && y == BOARD_SIZE) return 'K';
    return piece;
}

void init_board(Board *b) {
    int x, y;
    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            board_set(b, x, y, '-');
        }
    }
    for (y = 6; y <= 8; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            if (((x + y) % 2) == 0) board_set(b, x, y, 'W');
        }
    }
    for (y = 1; y <= 3; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            if (((x + y) % 2) == 0) board_set(b, x, y, 'B');
        }
    }
}

static int is_dark_cell(int x, int y) {
    return in_bounds(x, y) && ((x + y) % 2) == 0;
}

static int forward_dy(int forPlayer) {
    return forPlayer ? -1 : 1;
}

static int is_legal_dy(char piece, int forPlayer, int dy, int distance) {
    int fwd = forward_dy(forPlayer);
    if (is_king(piece)) return 1;
    if (distance == 1) return dy == fwd;
    if (distance == 2) return dy == 2 * fwd;
    return 0;
}

int has_capture_from(const Board *b, int x, int y) {
    static const int dirs[4][2] = {{1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
    int i;
    char me = board_get(b, x, y);
    int isPlayer;
    int forwardDy;
    if (me == '-') return 0;
    isPlayer = is_player_piece(me);
    forwardDy = isPlayer ? -1 : 1;

    for (i = 0; i < 4; i++) {
        int dx = dirs[i][0];
        int dy = dirs[i][1];
        int mx = x + dx;
        int my = y + dy;
        int tx = x + 2 * dx;
        int ty = y + 2 * dy;
        if (!is_king(me) && dy != forwardDy) continue;
        if (!in_bounds(tx, ty) || !in_bounds(mx, my)) continue;
        if (is_enemy_piece(me, board_get(b, mx, my)) && board_get(b, tx, ty) == '-') return 1;
    }
    return 0;
}

int side_has_capture(const Board *b, int forPlayer) {
    int x, y;
    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            char c = board_get(b, x, y);
            if ((forPlayer && is_player_piece(c)) || (!forPlayer && is_bot_piece(c))) {
                if (has_capture_from(b, x, y)) return 1;
            }
        }
    }
    return 0;
}

int validate_move(const Board *b, Move m, int forPlayer, int mustCapture) {
    char piece;
    int dx, dy, adx, ady;
    int midX, midY;
    char midPiece;

    if (!is_dark_cell(m.fromX, m.fromY) || !is_dark_cell(m.toX, m.toY)) return 0;
    piece = board_get(b, m.fromX, m.fromY);
    if (piece == '-' || board_get(b, m.toX, m.toY) != '-') return 0;
    if (forPlayer && !is_player_piece(piece)) return 0;
    if (!forPlayer && !is_bot_piece(piece)) return 0;

    dx = m.toX - m.fromX;
    dy = m.toY - m.fromY;
    adx = dx < 0 ? -dx : dx;
    ady = dy < 0 ? -dy : dy;
    if (adx != ady) return 0;

    if (mustCapture && adx != 2) return 0;

    if (adx == 1) {
        if (mustCapture) return 0;
        return is_legal_dy(piece, forPlayer, dy, 1);
    }

    if (adx == 2) {
        if (!is_legal_dy(piece, forPlayer, dy, 2)) return 0;
        midX = (m.fromX + m.toX) / 2;
        midY = (m.fromY + m.toY) / 2;
        if (!is_dark_cell(midX, midY)) return 0;
        midPiece = board_get(b, midX, midY);
        return is_enemy_piece(piece, midPiece) && midPiece != '-';
    }

    return 0;
}

int move_is_jump(Move m) {
    int dx = m.toX - m.fromX;
    int dy = m.toY - m.fromY;
    if (dx < 0) dx = -dx;
    if (dy < 0) dy = -dy;
    return dx == 2 && dy == 2;
}

static void move_piece_with_promotion(Board *b, int fx, int fy, int tx, int ty) {
    char piece = board_get(b, fx, fy);
    board_set(b, fx, fy, '-');
    board_set(b, tx, ty, piece);
    {
        int more_cap = has_capture_from(b, tx, ty);
        board_set(b, tx, ty, piece_after_landing(piece, tx, ty, more_cap));
    }
}

int apply_move(Board *b, Move m) {
    char piece = board_get(b, m.fromX, m.fromY);
    int adx = m.toX - m.fromX;
    if (adx < 0) adx = -adx;

    board_set(b, m.fromX, m.fromY, '-');
    board_set(b, m.toX, m.toY, piece);
    if (adx == 2) board_set(b, (m.fromX + m.toX) / 2, (m.fromY + m.toY) / 2, '-');

    {
        int more_cap = (adx == 2) && has_capture_from(b, m.toX, m.toY);
        board_set(b, m.toX, m.toY, piece_after_landing(piece, m.toX, m.toY, more_cap));
    }
    return adx == 2;
}

void board_copy(Board *dst, const Board *src) {
    memcpy(dst->cells, src->cells, sizeof(dst->cells));
}

static int max_capture_chain_from(const Board *b, int x, int y) {
    static const int dirs[4][2] = {{1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
    Board tmp;
    int best = 0;
    int i;
    char me = board_get(b, x, y);
    int forPlayer = is_player_piece(me) ? 1 : 0;

    if (me == '-') return 0;

    for (i = 0; i < 4; i++) {
        Move m2 = {x, y, x + 2 * dirs[i][0], y + 2 * dirs[i][1], 1, x + dirs[i][0], y + dirs[i][1]};
        int sub;
        if (!validate_move(b, m2, forPlayer, 1)) continue;
        board_copy(&tmp, b);
        apply_move(&tmp, m2);
        sub = max_capture_chain_from(&tmp, m2.toX, m2.toY);
        if (1 + sub > best) best = 1 + sub;
    }
    return best;
}

int side_max_capture_chain(const Board *b, int forPlayer) {
    int x, y, best = 0, v;
    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            char c = board_get(b, x, y);
            if ((forPlayer && !is_player_piece(c)) || (!forPlayer && !is_bot_piece(c))) continue;
            v = max_capture_chain_from(b, x, y);
            if (v > best) best = v;
        }
    }
    return best;
}

int capture_chain_reaches(const Board *b, Move first, int forPlayer, int needLen) {
    Board tmp;
    if (needLen <= 0) return 1;
    if (!validate_move(b, first, forPlayer, 1)) return 0;
    if (needLen == 1) return 1;
    board_copy(&tmp, b);
    apply_move(&tmp, first);
    return max_capture_chain_from(&tmp, first.toX, first.toY) >= (needLen - 1);
}

int parse_single_cell(const char *line, int *outX, int *outY) {
    while (*line && isspace((unsigned char)*line)) line++;
    if (!*line) return 0;

    if (isalpha((unsigned char)line[0])) {
        int x = toupper((unsigned char)line[0]) - 'A' + 1;
        const char *p = line + 1;
        while (*p && (isspace((unsigned char)*p) || *p == ',' || *p == ';')) p++;
        {
            int dy;
            if (sscanf(p, "%d", &dy) != 1) return 0;
            if (x < 1 || x > BOARD_SIZE || dy < 1 || dy > BOARD_SIZE) return 0;
            *outX = x;
            *outY = BOARD_SIZE - dy + 1;
            return 1;
        }
    }
    return 0;
}

int parse_index_1based(const char *line, int *outIndex) {
    char *endptr;
    long v;
    while (*line && isspace((unsigned char)*line)) line++;
    if (!*line) return 0;
    if (!isdigit((unsigned char)*line)) return 0;
    v = strtol(line, &endptr, 10);
    while (*endptr && isspace((unsigned char)*endptr)) endptr++;
    if (*endptr != '\0') return 0;
    if (v < 1 || v > 1000000) return 0;
    *outIndex = (int)v;
    return 1;
}

int parse_two_cells(const char *line, int *fx, int *fy, int *tx, int *ty) {
    int x1, y1, x2, y2;
    const char *p = line;
    char c1, c2;

    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) return 0;

    if (sscanf(p, " %c%d", &c1, &y1) != 2) return 0;
    if (!isalpha((unsigned char)c1)) return 0;
    x1 = toupper((unsigned char)c1) - 'A' + 1;
    if (x1 < 1 || x1 > BOARD_SIZE || y1 < 1 || y1 > BOARD_SIZE) return 0;

    while (*p && !isalpha((unsigned char)*p)) p++;
    if (*p) p++;
    while (*p && isdigit((unsigned char)*p)) p++;
    while (*p && (isspace((unsigned char)*p) || *p == '-' || *p == '>' || *p == ':' || *p == ';' || *p == ',')) p++;

    if (sscanf(p, " %c%d", &c2, &y2) != 2) return 0;
    if (!isalpha((unsigned char)c2)) return 0;
    x2 = toupper((unsigned char)c2) - 'A' + 1;
    if (x2 < 1 || x2 > BOARD_SIZE || y2 < 1 || y2 > BOARD_SIZE) return 0;

    *fx = x1;
    *fy = BOARD_SIZE - y1 + 1;
    *tx = x2;
    *ty = BOARD_SIZE - y2 + 1;
    return 1;
}

static int collect_moves_from(const Board *b, int forPlayer, Move moves[MAX_MOVES], int capturesOnly,
                              int onlyFromX, int onlyFromY, int minCaptureChain) {
    static const int dirs[4][2] = {{1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
    int count = 0;
    int x, y, i;
    int forcedJump = side_has_capture(b, forPlayer);

    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            char p = board_get(b, x, y);
            if ((forPlayer && !is_player_piece(p)) || (!forPlayer && !is_bot_piece(p))) continue;
            if (onlyFromX >= 1 && (x != onlyFromX || y != onlyFromY)) continue;
            for (i = 0; i < 4; i++) {
                Move m1 = {x, y, x + dirs[i][0], y + dirs[i][1], 0, 0, 0};
                Move m2 = {x, y, x + 2 * dirs[i][0], y + 2 * dirs[i][1], 1, x + dirs[i][0], y + dirs[i][1]};
                if (!capturesOnly && !forcedJump) {
                    if (count < MAX_MOVES && validate_move(b, m1, forPlayer, 0)) moves[count++] = m1;
                }
                if (count < MAX_MOVES && validate_move(b, m2, forPlayer, 1)) {
                    if (minCaptureChain <= 1 || capture_chain_reaches(b, m2, forPlayer, minCaptureChain)) {
                        moves[count++] = m2;
                    }
                }
            }
        }
    }
    return count;
}

static int collect_moves(const Board *b, int forPlayer, Move moves[MAX_MOVES], int capturesOnly) {
    int minChain = 0;
    if (capturesOnly || side_has_capture(b, forPlayer)) {
        minChain = side_max_capture_chain(b, forPlayer);
        if (minChain < 1) minChain = 1;
        return collect_moves_from(b, forPlayer, moves, 1, -1, -1, minChain);
    }
    return collect_moves_from(b, forPlayer, moves, 0, -1, -1, 0);
}

int count_side_pieces(const Board *b, int player) {
    int x, y, count = 0;
    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            char c = board_get(b, x, y);
            if ((player && is_player_piece(c)) || (!player && is_bot_piece(c))) count++;
        }
    }
    return count;
}

static void cheat_info_add_cell(CheatTurnInfo *info, int x, int y) {
    int i;
    if (!info || !in_bounds(x, y)) return;
    for (i = 0; i < info->cellCount; i++) {
        if (info->cells[i][0] == x && info->cells[i][1] == y) return;
    }
    if (info->cellCount < MAX_CHEAT_CELLS) {
        info->cells[info->cellCount][0] = x;
        info->cells[info->cellCount][1] = y;
        info->cellCount++;
    }
}

void cheat_info_fill_board_diff(CheatTurnInfo *info, const Board *before, const Board *after) {
    int x, y;
    if (!info || !before || !after) return;
    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            if (((x + y) % 2) != 0) continue;
            if (board_get(before, x, y) != board_get(after, x, y)) {
                cheat_info_add_cell(info, x, y);
            }
        }
    }
}

int boards_differ(const Board *a, const Board *b) {
    int x, y;
    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            if (board_get(a, x, y) != board_get(b, x, y)) return 1;
        }
    }
    return 0;
}

void cheat_info_init(CheatTurnInfo *info) {
    if (!info) return;
    info->occurred = 0;
    info->mask = CHEAT_NONE;
    info->rudeness = 0;
    info->cellCount = 0;
}

static BotEvalWeights *bst_find_weights(DifficultyNode *root, int key);

static BotEvalWeights *weights_for_mode(DifficultyNode *evalTree, Difficulty mode) {
    if (mode == MODE_ENTERTAINING) return &g_entertaining_weights;
    return evalTree ? bst_find_weights(evalTree, mode) : NULL;
}

static int search_depth_for_mode(Difficulty mode) {
    switch (mode) {
    case MODE_EASY: return 1;
    case MODE_MEDIUM: return 3;
    case MODE_HARD: return 5;
    case MODE_ENTERTAINING: return 1;
    default: return 1;
    }
}

static int evaluate_board_raw(const Board *b, const BotEvalWeights *w) {
    int x, y, score = 0;
    int manW = w ? w->capture_base / 2 : 5;
    int kingW = w ? w->capture_base : 10;
    int promoW = w ? w->promo_bonus : 4;
    int centerW = w ? w->center_bonus : 1;

    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            char c = board_get(b, x, y);
            if (c == 'B') {
                score += manW + y / 2;
                if (x >= 3 && x <= 6) score += centerW;
            } else if (c == 'K') {
                score += kingW + centerW;
            } else if (c == 'W') {
                score -= manW + (BOARD_SIZE - y + 1) / 2;
                if (x >= 3 && x <= 6) score -= centerW;
            } else if (c == 'Q') {
                score -= kingW + centerW;
            }
            if (c == 'B' && y == BOARD_SIZE) score += promoW;
            if (c == 'W' && y == 1) score -= promoW;
        }
    }
    return score;
}

static int evaluate_for_side(const Board *b, int sideIsWhite, Difficulty mode, DifficultyNode *evalTree) {
    int raw = evaluate_board_raw(b, weights_for_mode(evalTree, mode));
    return sideIsWhite ? -raw : raw;
}

static int minimax_eval(const Board *b, int depth, int maximizing, int sideIsWhite, Difficulty mode, DifficultyNode *evalTree) {
    Move moves[MAX_MOVES];
    int moveCount, i, best, score;
    Board tmp;
    int moverIsWhite = maximizing ? sideIsWhite : !sideIsWhite;
    int forPlayer = moverIsWhite ? 1 : 0;

    if (depth <= 0 || !has_any_legal_move(b, forPlayer)) {
        return evaluate_for_side(b, sideIsWhite, mode, evalTree);
    }

    moveCount = collect_moves(b, forPlayer, moves, side_has_capture(b, forPlayer));
    if (moveCount == 0) return evaluate_for_side(b, sideIsWhite, mode, evalTree);

    if (maximizing) {
        best = -99999;
        for (i = 0; i < moveCount; i++) {
            board_copy(&tmp, b);
            apply_move(&tmp, moves[i]);
            score = minimax_eval(&tmp, depth - 1, 0, sideIsWhite, mode, evalTree);
            if (score > best) best = score;
        }
        return best;
    }
    {
        best = 99999;
        for (i = 0; i < moveCount; i++) {
            board_copy(&tmp, b);
            apply_move(&tmp, moves[i]);
            score = minimax_eval(&tmp, depth - 1, 1, sideIsWhite, mode, evalTree);
            if (score < best) best = score;
        }
        return best;
    }
}

static BotEvalWeights *bst_find_weights(DifficultyNode *root, int key) {
    if (root == NULL) return NULL;
    if (key == root->key) return &root->weights;
    if (key < root->key) return bst_find_weights(root->left, key);
    return bst_find_weights(root->right, key);
}

DifficultyNode *build_difficulty_bst(void) {
    DifficultyNode *root;
    root = (DifficultyNode *)malloc(sizeof(DifficultyNode));
    if (!root) return NULL;
    root->key = MODE_MEDIUM;
    root->weights.capture_base = 10;
    root->weights.promo_bonus = 4;
    root->weights.center_bonus = 1;
    root->left = (DifficultyNode *)malloc(sizeof(DifficultyNode));
    if (root->left) {
        root->left->key = MODE_EASY;
        root->left->weights.capture_base = 6;
        root->left->weights.promo_bonus = 2;
        root->left->weights.center_bonus = 0;
        root->left->left = NULL;
        root->left->right = NULL;
    }
    root->right = (DifficultyNode *)malloc(sizeof(DifficultyNode));
    if (root->right) {
        root->right->key = MODE_HARD;
        root->right->weights.capture_base = 14;
        root->right->weights.promo_bonus = 6;
        root->right->weights.center_bonus = 2;
        root->right->left = NULL;
        root->right->right = NULL;
    }
    return root;
}

void bst_free(DifficultyNode *root) {
    if (root == NULL) return;
    bst_free(root->left);
    bst_free(root->right);
    free(root);
}

int get_moves_from_cell(const Board *b, int fromX, int fromY, Move outMoves[MAX_MOVES],
                        int possible_moves[MAX_MOVES][2], int continueCapture) {
    int move_count, result_count = 0, i, minChain;
    char piece = board_get(b, fromX, fromY);
    int forPlayer;

    if (piece == '-') return 0;
    forPlayer = is_player_piece(piece) ? 1 : 0;

    if (continueCapture || has_capture_from(b, fromX, fromY)) {
        if (continueCapture) minChain = max_capture_chain_from(b, fromX, fromY);
        else minChain = side_max_capture_chain(b, forPlayer);
        if (minChain < 1) minChain = 1;
        move_count = collect_moves_from(b, forPlayer, outMoves, 1, fromX, fromY, minChain);
    } else if (side_has_capture(b, forPlayer)) {
        return 0;
    } else {
        move_count = collect_moves_from(b, forPlayer, outMoves, 0, fromX, fromY, 0);
    }

    for (i = 0; i < move_count && i < MAX_MOVES; i++) {
        possible_moves[i][0] = outMoves[i].toX;
        possible_moves[i][1] = outMoves[i].toY;
        result_count++;
    }
    return result_count;
}

static Move choose_bot_move_ex(const Board *b, Difficulty mode, DifficultyNode *evalTree, int sideIsWhite,
                               int forceFromX, int forceFromY) {
    Move moves[MAX_MOVES];
    int capCount, allCount, i;
    Move best = {0, 0, 0, 0, 0, 0, 0};
    int forPlayer = sideIsWhite ? 1 : 0;
    int depth = search_depth_for_mode(mode);
    int bestScore = -99999;
    Board tmp;

    if (forceFromX >= 1) {
        int minChain = max_capture_chain_from(b, forceFromX, forceFromY);
        if (minChain < 1) minChain = 1;
        capCount = collect_moves_from(b, forPlayer, moves, 1, forceFromX, forceFromY, minChain);
    } else if (side_has_capture(b, forPlayer)) {
        capCount = collect_moves(b, forPlayer, moves, 1);
    } else {
        capCount = 0;
    }

    if (capCount > 0) {
        for (i = 0; i < capCount; i++) {
            int score;
            board_copy(&tmp, b);
            apply_move(&tmp, moves[i]);
            score = minimax_eval(&tmp, depth - 1, 0, sideIsWhite, mode, evalTree);
            if (score > bestScore) {
                bestScore = score;
                best = moves[i];
            }
        }
        return best;
    }

    allCount = collect_moves(b, forPlayer, moves, 0);
    if (allCount == 0) return best;

    if (mode == MODE_ENTERTAINING && depth <= 1) {
        int pick = rand() % allCount;
        return moves[pick];
    }

    for (i = 0; i < allCount; i++) {
        int score;
        board_copy(&tmp, b);
        apply_move(&tmp, moves[i]);
        score = minimax_eval(&tmp, depth - 1, 0, sideIsWhite, mode, evalTree);
        if (score > bestScore) {
            bestScore = score;
            best = moves[i];
        }
    }
    return best;
}

static Move choose_bot_move(const Board *b, Difficulty mode, DifficultyNode *evalTree, int sideIsWhite) {
    return choose_bot_move_ex(b, mode, evalTree, sideIsWhite, -1, -1);
}

static int cheat_attempt_roll(Difficulty mode) {
    static const int threshold[] = {2, 5, 9, 28};
    if ((unsigned)mode >= sizeof(threshold) / sizeof(threshold[0])) return 0;
    return (rand() % 100) < threshold[mode];
}

static int bot_under_defeat_threat(const Board *b, int sideIsWhite, Difficulty mode, DifficultyNode *evalTree) {
    int score = evaluate_for_side(b, sideIsWhite, mode, evalTree);
    int botForPlayer = sideIsWhite ? 1 : 0;
    int myPieces = count_side_pieces(b, botForPlayer);
    int oppPieces = count_side_pieces(b, botForPlayer ? 0 : 1);

    if (myPieces == 0) return 0;
    if (!has_any_legal_move(b, botForPlayer)) return 1;
    if (score <= -14) return 1;
    if (score <= -6 && myPieces <= 4) return 1;
    if (myPieces <= 2 && score < 0) return 1;
    if (oppPieces >= myPieces + 3 && score <= 0) return 1;
    return 0;
}

static int cheat_advantage_score(int mask) {
    switch (mask) {
    case CHEAT_REMOVE: return 58;
    case CHEAT_SWAP: return 50;
    case CHEAT_PROMOTE: return 42;
    case CHEAT_MULTI_MOVE: return 36;
    case CHEAT_MOVE_TO_WRONG_PLACE: return 26;
    default: return 0;
    }
}

static int cheat_mask_visibility(int mask) {
    switch (mask) {
    case CHEAT_SWAP: return 95;
    case CHEAT_REMOVE: return 92;
    case CHEAT_PROMOTE: return 88;
    case CHEAT_MOVE_TO_WRONG_PLACE: return 72;
    case CHEAT_MULTI_MOVE: return 58;
    default: return 0;
    }
}

static int cheat_stealth_score(int mask, Difficulty mode) {
    int vis = cheat_mask_visibility(mask);
    if (mode == MODE_HARD) return 125 - vis * 2 - (vis > 75 ? 35 : 0);
    if (mode == MODE_MEDIUM) return 108 - vis - (vis > 85 ? 30 : 0);
    if (mode == MODE_EASY) return 95 - vis;
    return 70 - vis / 3;
}

static int pick_deliberate_cheat_mask(Difficulty mode, int evalScore) {
    static const int pool[] = { CHEAT_MULTI_MOVE, CHEAT_MOVE_TO_WRONG_PLACE, CHEAT_MOVE_TO_WRONG_PLACE, CHEAT_PROMOTE };
    int n = (int)(sizeof(pool) / sizeof(pool[0]));
    int i, best = CHEAT_NONE, bestVal = 0;
    int minVal = (mode == MODE_HARD) ? 24 : (mode == MODE_MEDIUM) ? 20 : 17;

    for (i = 0; i < n; i++) {
        int val = cheat_advantage_score(pool[i]) * cheat_stealth_score(pool[i], mode) / 100;
        if (evalScore < -12) val += 6;
        else if (evalScore < -6) val += 3;
        if (val > bestVal) {
            bestVal = val;
            best = pool[i];
        }
    }
    if (bestVal < minVal) return CHEAT_NONE;
    return best;
}

int cheat_mask_rudeness(int mask) {
    switch (mask) {
    case CHEAT_SWAP: return 10;
    case CHEAT_REMOVE: return 10;
    case CHEAT_PROMOTE: return 8;
    case CHEAT_MOVE_TO_WRONG_PLACE: return 6;
    case CHEAT_MULTI_MOVE: return 4;
    default: return 0;
    }
}

static int pick_entertaining_cheat_mask(void) {
    static const int pool[] = {
        CHEAT_SWAP, CHEAT_REMOVE, CHEAT_REMOVE, CHEAT_PROMOTE,
        CHEAT_PROMOTE, CHEAT_MOVE_TO_WRONG_PLACE, CHEAT_MULTI_MOVE
    };
    int total = 0, i, pick, acc;
    int n = (int)(sizeof(pool) / sizeof(pool[0]));
    for (i = 0; i < n; i++) total += cheat_mask_visibility(pool[i]);
    if (total <= 0) return CHEAT_SWAP;
    pick = rand() % total;
    acc = 0;
    for (i = 0; i < n; i++) {
        acc += cheat_mask_visibility(pool[i]);
        if (pick < acc) return pool[i];
    }
    return pool[n - 1];
}

static int maybe_pick_cheat(const Board *b, Difficulty mode, int sideIsWhite, DifficultyNode *evalTree) {
    int score, mask;
    if (!bot_under_defeat_threat(b, sideIsWhite, mode, evalTree)) return CHEAT_NONE;
    score = evaluate_for_side(b, sideIsWhite, mode, evalTree);
    if (score > -3 && (rand() % 100) < 85) return CHEAT_NONE;
    if (!cheat_attempt_roll(mode)) return CHEAT_NONE;

    if (mode == MODE_ENTERTAINING) {
        mask = pick_entertaining_cheat_mask();
        if (cheat_advantage_score(mask) * cheat_stealth_score(mask, mode) / 100 < 12) return CHEAT_NONE;
        return mask;
    }
    return pick_deliberate_cheat_mask(mode, score);
}

static int random_player_piece(const Board *b, int *outX, int *outY) {
    int list[64][2], x, y, n = 0;
    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            if (is_player_piece(board_get(b, x, y))) {
                list[n][0] = x;
                list[n][1] = y;
                n++;
            }
        }
    }
    if (n == 0) return 0;
    int id = rand() % n;
    *outX = list[id][0];
    *outY = list[id][1];
    return 1;
}

static int random_bot_piece(const Board *b, int *outX, int *outY) {
    int list[64][2], x, y, n = 0;
    for (y = 1; y <= BOARD_SIZE; y++) {
        for (x = 1; x <= BOARD_SIZE; x++) {
            if (is_bot_piece(board_get(b, x, y))) {
                list[n][0] = x;
                list[n][1] = y;
                n++;
            }
        }
    }
    if (n == 0) return 0;
    int id = rand() % n;
    *outX = list[id][0];
    *outY = list[id][1];
    return 1;
}

static void apply_legal_move_on_both(Board *main, Board *legalShadow, Move m, int sideIsWhite, int *hadLegal) {
    int forP = sideIsWhite ? 1 : 0;
    int mcMain = side_has_capture(main, forP);
    if (!validate_move(main, m, forP, mcMain)) return;
    apply_move(main, m);
    {
        int mcLeg = side_has_capture(legalShadow, forP);
        if (validate_move(legalShadow, m, forP, mcLeg)) {
            apply_move(legalShadow, m);
            *hadLegal = 1;
        }
    }
}

void bot_play_turn_side(Board *b, Difficulty mode, DifficultyNode *evalTree, int sideIsWhite,
                        int cheats_enabled, int silent, int *cheatedThisTurn, int *hadLegalMoveOut,
                        Board *legalBoardOut, int *cheatRudenessOut, CheatTurnInfo *cheatInfoOut) {
    Move m;
    int cheat = CHEAT_NONE;
    Board legalShadow;
    int forP = sideIsWhite ? 1 : 0;
    int wrongToX = 0, wrongToY = 0;

    *cheatedThisTurn = 0;
    *hadLegalMoveOut = 0;
    *cheatRudenessOut = 0;
    if (cheatInfoOut) cheat_info_init(cheatInfoOut);
    board_copy(&legalShadow, b);

    if (cheats_enabled) cheat = maybe_pick_cheat(b, mode, sideIsWhite, evalTree);
    *cheatRudenessOut = cheat_mask_rudeness(cheat);

    if (cheat == CHEAT_SWAP) {
        int bx, by, px, py;
        if (random_bot_piece(b, &bx, &by) && random_player_piece(b, &px, &py)) {
            char botP = board_get(b, bx, by);
            char playerP = board_get(b, px, py);
            board_set(b, bx, by, playerP);
            board_set(b, px, py, botP);
            if (cheatInfoOut) {
                cheat_info_add_cell(cheatInfoOut, bx, by);
                cheat_info_add_cell(cheatInfoOut, px, py);
                cheatInfoOut->occurred = 1;
                cheatInfoOut->mask = CHEAT_SWAP;
                cheatInfoOut->rudeness = *cheatRudenessOut;
            }
            *cheatedThisTurn = 1;
            if (!silent) printf("Opponent move: (cheat) swap\n");
            board_copy(legalBoardOut, &legalShadow);
            return;
        }
        cheat = CHEAT_NONE;
        *cheatedThisTurn = 0;
        *cheatRudenessOut = 0;
        if (cheatInfoOut) cheat_info_init(cheatInfoOut);
    }

    if (cheat == CHEAT_PROMOTE) {
        if (sideIsWhite) {
            int wx, wy;
            if (random_player_piece(b, &wx, &wy)) {
                char c[8];
                board_set(b, wx, wy, 'Q');
                coord_to_label(wx, wy, c);
                if (cheatInfoOut) {
                    cheat_info_add_cell(cheatInfoOut, wx, wy);
                    cheatInfoOut->occurred = 1;
                    cheatInfoOut->mask = CHEAT_PROMOTE;
                    cheatInfoOut->rudeness = *cheatRudenessOut;
                }
                *cheatedThisTurn = 1;
                if (!silent) printf("WHITE: (cheat) promote %s\n", c);
                board_copy(legalBoardOut, &legalShadow);
                return;
            }
        } else {
            int bx, by;
            if (random_bot_piece(b, &bx, &by)) {
                char c[8];
                board_set(b, bx, by, 'K');
                coord_to_label(bx, by, c);
                if (cheatInfoOut) {
                    cheat_info_add_cell(cheatInfoOut, bx, by);
                    cheatInfoOut->occurred = 1;
                    cheatInfoOut->mask = CHEAT_PROMOTE;
                    cheatInfoOut->rudeness = *cheatRudenessOut;
                }
                *cheatedThisTurn = 1;
                if (!silent) printf("Opponent move: (cheat) promote %s\n", c);
                board_copy(legalBoardOut, &legalShadow);
                return;
            }
        }
        cheat = CHEAT_NONE;
        *cheatedThisTurn = 0;
        *cheatRudenessOut = 0;
        if (cheatInfoOut) cheat_info_init(cheatInfoOut);
    }

    if (cheat == CHEAT_REMOVE) {
        if (sideIsWhite) {
            int bx, by;
            if (random_bot_piece(b, &bx, &by)) {
                char c[8];
                board_set(b, bx, by, '-');
                coord_to_label(bx, by, c);
                if (cheatInfoOut) {
                    cheat_info_add_cell(cheatInfoOut, bx, by);
                    cheatInfoOut->occurred = 1;
                    cheatInfoOut->mask = CHEAT_REMOVE;
                    cheatInfoOut->rudeness = *cheatRudenessOut;
                }
                *cheatedThisTurn = 1;
                if (!silent) printf("%s (cheat) remove %s\n", "WHITE:", c);
                board_copy(legalBoardOut, &legalShadow);
                return;
            }
        } else {
            int px, py;
            if (random_player_piece(b, &px, &py)) {
                char c[8];
                board_set(b, px, py, '-');
                coord_to_label(px, py, c);
                if (cheatInfoOut) {
                    cheat_info_add_cell(cheatInfoOut, px, py);
                    cheatInfoOut->occurred = 1;
                    cheatInfoOut->mask = CHEAT_REMOVE;
                    cheatInfoOut->rudeness = *cheatRudenessOut;
                }
                *cheatedThisTurn = 1;
                if (!silent) printf("Opponent move: (cheat) remove %s\n", c);
                board_copy(legalBoardOut, &legalShadow);
                return;
            }
        }
        cheat = CHEAT_NONE;
        *cheatedThisTurn = 0;
        *cheatRudenessOut = 0;
        if (cheatInfoOut) cheat_info_init(cheatInfoOut);
    }

    m = choose_bot_move(b, mode, evalTree, sideIsWhite);
    if (m.fromX == 0) {
        board_copy(legalBoardOut, &legalShadow);
        return;
    }

    if (cheat == CHEAT_MOVE_TO_WRONG_PLACE) {
        wrongToX = m.toX + ((rand() % 3) - 1);
        wrongToY = m.toY + ((rand() % 3) - 1);
        if (!in_bounds(wrongToX, wrongToY)) {
            wrongToX = m.toX;
            wrongToY = m.toY;
        }
        if (!silent) {
            char a[8], b2[8];
            coord_to_label(m.fromX, m.fromY, a);
            coord_to_label(wrongToX, wrongToY, b2);
            printf("%s (cheat) %s -> %s\n", sideIsWhite ? "WHITE:" : "Opponent move:", a, b2);
        }
        if (cheatInfoOut) {
            cheat_info_add_cell(cheatInfoOut, m.fromX, m.fromY);
            cheat_info_add_cell(cheatInfoOut, wrongToX, wrongToY);
            cheat_info_add_cell(cheatInfoOut, m.toX, m.toY);
            if (m.isCapture) cheat_info_add_cell(cheatInfoOut, m.capturedX, m.capturedY);
            cheatInfoOut->occurred = 1;
            cheatInfoOut->mask = CHEAT_MOVE_TO_WRONG_PLACE;
            cheatInfoOut->rudeness = *cheatRudenessOut;
        }
        *cheatedThisTurn = 1;
        if (board_get(b, wrongToX, wrongToY) == '-') {
            move_piece_with_promotion(b, m.fromX, m.fromY, wrongToX, wrongToY);
        } else {
            apply_legal_move_on_both(b, &legalShadow, m, sideIsWhite, hadLegalMoveOut);
        }
        board_copy(legalBoardOut, &legalShadow);
        return;
    }

    if (!silent) {
        char a[8], b2[8];
        coord_to_label(m.fromX, m.fromY, a);
        coord_to_label(m.toX, m.toY, b2);
        printf("%s %s -> %s\n", sideIsWhite ? "WHITE:" : "Opponent move:", a, b2);
    }
    apply_legal_move_on_both(b, &legalShadow, m, sideIsWhite, hadLegalMoveOut);

    if (move_is_jump(m)) {
        int cx = m.toX;
        int cy = m.toY;
        while (has_capture_from(b, cx, cy)) {
            Move next = choose_bot_move_ex(b, mode, evalTree, sideIsWhite, cx, cy);
            int ndx, ndy;
            if (next.fromX == 0) break;
            if (next.fromX != cx || next.fromY != cy) break;
            ndx = next.toX - next.fromX;
            ndy = next.toY - next.fromY;
            if (ndx < 0) ndx = -ndx;
            if (ndy < 0) ndy = -ndy;
            if (ndx != 2 || ndy != 2 || !validate_move(b, next, forP, 1)) break;
            if (!silent) {
                char a[8], b2[8];
                coord_to_label(next.fromX, next.fromY, a);
                coord_to_label(next.toX, next.toY, b2);
                printf("%s " ANSI_BOLD "(same turn: capture continues)" ANSI_RESET " %s -> %s\n",
                       sideIsWhite ? "WHITE:" : "Opponent:", a, b2);
            }
            apply_legal_move_on_both(b, &legalShadow, next, sideIsWhite, hadLegalMoveOut);
            cx = next.toX;
            cy = next.toY;
        }
    }

    if (cheat == CHEAT_MULTI_MOVE) {
        Move second = choose_bot_move_ex(b, mode, evalTree, sideIsWhite, -1, -1);
        int mc = side_has_capture(b, forP);
        if (second.fromX != 0 && validate_move(b, second, forP, mc)) {
            if (!silent) {
                char a[8], b2[8];
                coord_to_label(second.fromX, second.fromY, a);
                coord_to_label(second.toX, second.toY, b2);
                printf("%s " ANSI_BOLD "(CHEAT: extra move)" ANSI_RESET " %s -> %s\n",
                       sideIsWhite ? "WHITE:" : "Opponent:", a, b2);
            }
            if (cheatInfoOut) {
                cheat_info_add_cell(cheatInfoOut, m.fromX, m.fromY);
                cheat_info_add_cell(cheatInfoOut, m.toX, m.toY);
                cheat_info_add_cell(cheatInfoOut, second.fromX, second.fromY);
                cheat_info_add_cell(cheatInfoOut, second.toX, second.toY);
                cheatInfoOut->occurred = 1;
                cheatInfoOut->mask = CHEAT_MULTI_MOVE;
                cheatInfoOut->rudeness = *cheatRudenessOut;
            }
            *cheatedThisTurn = 1;
            apply_move(b, second);
        } else if (!silent && cheat != CHEAT_NONE) {
            printf("Opponent: (cheat attempt failed — no extra move applied)\n");
        }
    }

    if (cheatInfoOut && cheat != CHEAT_NONE && !cheatInfoOut->occurred) {
        cheat_info_fill_board_diff(cheatInfoOut, &legalShadow, b);
        if (cheatInfoOut->cellCount > 0 && boards_differ(&legalShadow, b)) {
            cheatInfoOut->occurred = 1;
            cheatInfoOut->mask = cheat;
            cheatInfoOut->rudeness = *cheatRudenessOut;
            *cheatedThisTurn = 1;
        }
    }

    board_copy(legalBoardOut, &legalShadow);
}

void bot_play_turn(Board *b, Difficulty mode, DifficultyNode *evalTree, int cheats_enabled,
                   int *cheatedThisTurn, int *hadLegalMoveOut, Board *legalBoardOut, CheatTurnInfo *cheatInfoOut) {
    int rudeness;
    bot_play_turn_side(b, mode, evalTree, 0, cheats_enabled, 0, cheatedThisTurn, hadLegalMoveOut,
                       legalBoardOut, &rudeness, cheatInfoOut);
}

int has_any_legal_move(const Board *b, int forPlayer) {
    Move moves[MAX_MOVES];
    if (collect_moves(b, forPlayer, moves, 1) > 0) return 1;
    if (collect_moves(b, forPlayer, moves, 0) > 0) return 1;
    return 0;
}

static void cheat_entry_add_cell(CheatHistoryEntry *e, int x, int y) {
    int i;
    if (!e || !in_bounds(x, y)) return;
    for (i = 0; i < e->cellCount; i++) {
        if (e->cells[i][0] == x && e->cells[i][1] == y) return;
    }
    if (e->cellCount < MAX_CHEAT_CELLS) {
        e->cells[e->cellCount][0] = x;
        e->cells[e->cellCount][1] = y;
        e->cellCount++;
    }
}

void cheat_history_push(CheatHistoryEntry *hist, int *count, const Board *beforeTurn,
                        const Board *legalAfter, const Board *afterCheat, int hadLegal, const CheatTurnInfo *info) {
    CheatHistoryEntry *e;
    int i;
    if (!hist || !count || !info || !info->occurred || info->cellCount <= 0 || *count >= MAX_CHEAT_HISTORY) return;
    e = &hist[*count];
    e->valid = 1;
    e->hadLegal = hadLegal;
    board_copy(&e->beforeTurn, beforeTurn);
    board_copy(&e->legalAfter, legalAfter);
    board_copy(&e->afterCheat, afterCheat);
    e->cellCount = 0;
    for (i = 0; i < info->cellCount && i < MAX_CHEAT_CELLS; i++) {
        cheat_entry_add_cell(e, info->cells[i][0], info->cells[i][1]);
    }
    {
        int x, y;
        for (y = 1; y <= BOARD_SIZE; y++) {
            for (x = 1; x <= BOARD_SIZE; x++) {
                if (((x + y) % 2) != 0) continue;
                if (board_get(beforeTurn, x, y) != board_get(afterCheat, x, y)) {
                    cheat_entry_add_cell(e, x, y);
                }
            }
        }
    }
    (*count)++;
}

static int cheat_history_cell_touched(const CheatHistoryEntry *e, int x, int y) {
    int j;
    if (!e || !e->valid) return 0;
    for (j = 0; j < e->cellCount; j++) {
        if (e->cells[j][0] == x && e->cells[j][1] == y) return 1;
    }
    if (in_bounds(x, y) && board_get(&e->beforeTurn, x, y) != board_get(&e->afterCheat, x, y)) return 1;
    return 0;
}

static int cheat_history_find_entry_for_cell(const CheatHistoryEntry *hist, int count, int x, int y) {
    int i, found = -1;
    for (i = 0; i < count; i++) {
        if (cheat_history_cell_touched(&hist[i], x, y)) found = i;
    }
    return found;
}

int cheat_history_resolve(Board *board, CheatHistoryEntry *hist, int *count, int cellX, int cellY, int haveCell) {
    int idx = 0;
    if (*count <= 0) return 0;
    if (haveCell) {
        idx = cheat_history_find_entry_for_cell(hist, *count, cellX, cellY);
        if (idx < 0) return -1;
    } else if (*count > 1) {
        return -2;
    }
    if (hist[0].hadLegal) board_copy(board, &hist[0].legalAfter);
    else board_copy(board, &hist[0].beforeTurn);
    if (*count > 1 || (haveCell && idx > 0)) {
        printf(ANSI_BOLD "Notice:" ANSI_RESET " all opponent turns after that cheat were rolled back.\n");
    }
    *count = 0;
    return 1;
}

int bvb_detector_resolves(Difficulty detectorMode, int cheatOccurred, int rudeness, int *falseAccusation, int *forfeitDetector) {
    int detectProb, missProb;
    *falseAccusation = 0;
    *forfeitDetector = 0;

    if (!cheatOccurred) {
        if (detectorMode == MODE_HARD) return 0;
        {
            int fp = (detectorMode == MODE_EASY) ? 4 : 2;
            if ((rand() % 100) < fp) {
                *falseAccusation = 1;
                *forfeitDetector = ((rand() % 100) < ((detectorMode == MODE_EASY) ? 10 : 5));
                return 1;
            }
        }
        return 0;
    }

    missProb = (detectorMode == MODE_HARD) ? 3 : (detectorMode == MODE_MEDIUM) ? 10 : 28;
    if ((rand() % 100) < missProb) return 0;

    detectProb = (detectorMode == MODE_EASY) ? (22 + rudeness * 5) : (detectorMode == MODE_MEDIUM) ? (48 + rudeness * 6) : (91 + rudeness);
    if (detectorMode == MODE_EASY && rudeness < 8) detectProb = detectProb * 3 / 4;
    if (detectProb > 97) detectProb = 97;
    return (rand() % 100) < detectProb;
}

const char *mode_name(Difficulty d) {
    if (d == MODE_EASY) return "Easy";
    if (d == MODE_MEDIUM) return "Medium";
    if (d == MODE_HARD) return "Hard";
    return "Entertain";
}

void bump_difficulty(Difficulty *d) {
    if (*d == MODE_EASY) *d = MODE_MEDIUM;
    else if (*d == MODE_MEDIUM) *d = MODE_HARD;
    else if (*d == MODE_ENTERTAINING) *d = MODE_ENTERTAINING;
}