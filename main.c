#include "checkers.h"

#define ANSI_BOLD        "\033[1m"
#define ANSI_RESET       "\033[0m"
#define ANSI_FG_RED      "\033[91m"
#define ANSI_FG_GREEN    "\033[92m"

static const char *skip_complain_keyword(const char *line) {
    size_t len = strlen(line);
    size_t i;
    for (i = 0; i + 7 <= len; i++) {
        if (str_icontains(line + i, "complain") &&
            (i == 0 || !isalnum((unsigned char)line[i - 1]))) {
            const char *p = line + i + 8;
            while (*p && isspace((unsigned char)*p)) p++;
            if (*p == ':' || *p == '-' || *p == ',') p++;
            while (*p && isspace((unsigned char)*p)) p++;
            return p;
        }
        if (i + 5 <= len && str_icontains(line + i, "zhaloba")) {
            const char *p = line + i + 6;
            while (*p && isspace((unsigned char)*p)) p++;
            return p;
        }
    }
    return NULL;
}

static int parse_cell_only_line(const char *line, int *cellX, int *cellY) {
    const char *p = line;
    while (*p && isspace((unsigned char)*p)) p++;
    if (!parse_single_cell(p, cellX, cellY)) return 0;
    while (*p && (isalnum((unsigned char)*p) || isspace((unsigned char)*p))) p++;
    while (*p && isspace((unsigned char)*p)) p++;
    return *p == '\0';
}

static int parse_complain_command(const char *line, int *cellX, int *cellY, int *haveCell) {
    const char *tail;
    const char *p;
    if (!str_icontains(line, "complain") && !str_icontains(line, "zhaloba") &&
        !str_icontains(line, "zhalob")) {
        return 0;
    }
    *haveCell = 0;
    tail = skip_complain_keyword(line);
    if (tail && *tail && parse_single_cell(tail, cellX, cellY)) {
        *haveCell = 1;
        return 1;
    }
    for (p = line; *p; p++) {
        if (parse_single_cell(p, cellX, cellY)) {
            const char *q = p;
            while (*q && (isalnum((unsigned char)*q) || isspace((unsigned char)*q))) q++;
            if (*q == '\0' || strchr(":;,", (unsigned char)*q)) {
                *haveCell = 1;
                return 1;
            }
        }
    }
    return 1;
}

static int parse_autoshow_command(const char *line, int *outValue) {
    if (!str_icontains(line, "autoshow")) return 0;
    if (str_icontains(line, "on") || str_icontains(line, "true") || str_icontains(line, "1")) {
        *outValue = 1;
        return 1;
    }
    if (str_icontains(line, "off") || str_icontains(line, "false") || str_icontains(line, "0")) {
        *outValue = 0;
        return 1;
    }
    return -1;
}

static Difficulty read_mode(void) {
    char line[INPUT_SIZE];
    while (1) {
        printf("\n" ANSI_BOLD "Choose difficulty:" ANSI_RESET "\n");
        printf("  1 - Easy         (lookahead 1 ply; rare subtle cheating)\n");
        printf("  2 - Medium       (lookahead 3 plies; occasional cheating)\n");
        printf("  3 - Hard         (lookahead 5 plies; rare discreet cheating)\n");
        printf("  4 - Entertaining (showy cheating; shallow move search)\n");
        printf("Enter: ");
        if (!fgets(line, sizeof(line), stdin)) return MODE_EASY;
        trim_newline(line);

        if (line[0] == '1' || str_icontains(line, "easy")) {
            printf("Selected: EASY\n");
            return MODE_EASY;
        }
        if (line[0] == '2' || str_icontains(line, "medium")) {
            printf("Selected: MEDIUM\n");
            return MODE_MEDIUM;
        }
        if (line[0] == '3' || str_icontains(line, "hard")) {
            printf("Selected: HARD\n");
            return MODE_HARD;
        }
        if (line[0] == '4' || str_icontains(line, "entertain")) {
            printf("Selected: ENTERTAINING\n");
            return MODE_ENTERTAINING;
        }
        printf("Unknown mode. Use: 1/easy, 2/medium, 3/hard, or 4/entertaining\n");
    }
}

static MainMenuChoice read_main_menu(void) {
    char line[INPUT_SIZE];
    while (1) {
        printf("\n" ANSI_BOLD "Main menu" ANSI_RESET "\n");
        printf("  1 — Human vs Bot     (you vs a cheating opponent)\n");
        printf("  2 — Bot vs Bot       (watch bots cheat and accuse each other)\n");
        printf("  3 — About the program\n");
        printf("  help — command reference for in-game controls\n");
        printf("Choose 1, 2, 3, or help: ");
        if (!fgets(line, sizeof(line), stdin)) return MENU_HUMAN_VS_BOT;
        trim_newline(line);
        if (line[0] == '1') return MENU_HUMAN_VS_BOT;
        if (line[0] == '2') return MENU_BOT_VS_BOT;
        if (line[0] == '3' || str_icontains(line, "about")) return MENU_ABOUT;
        if (str_icontains(line, "help")) {
            print_command_help();
            continue;
        }
        if (str_icontains(line, "human") || str_icontains(line, "player")) return MENU_HUMAN_VS_BOT;
        if (str_icontains(line, "bot vs bot") || str_icontains(line, "both bots"))
            return MENU_BOT_VS_BOT;
        printf("Please enter 1, 2, 3, or help.\n");
    }
}

static void read_two_bot_difficulties(Difficulty *whiteOut, Difficulty *blackOut) {
    printf("\nWHITE (plays first) — difficulty (easy / medium / hard / entertaining): ");
    *whiteOut = read_mode();
    printf("BLACK — difficulty (easy / medium / hard / entertaining): ");
    *blackOut = read_mode();
}

static int read_bvb_watch_prompt(void) {
    char line[INPUT_SIZE];
    while (1) {
        printf("\nWatch: 1 = next move only (prompt again), 2 = play entire game (same display, no stops): ");
        if (!fgets(line, sizeof(line), stdin)) return 1;
        trim_newline(line);
        if (line[0] == '2') return 0;
        if (line[0] == '1') return 1;
        if (str_icontains(line, "all") || str_icontains(line, "entire") || str_icontains(line, "full")) return 0;
        if (str_icontains(line, "next") || str_icontains(line, "step")) return 1;
        printf("Enter 1 or 2.\n");
    }
}

static void run_bot_vs_bot(DifficultyNode *evalTree, Difficulty whiteModeIn, Difficulty blackModeIn) {
    Board board;
    Difficulty whiteMode = whiteModeIn;
    Difficulty blackMode = blackModeIn;
    int promptEachPly = 1;
    int firstPlyDone = 0;
    SelectionState empty_sel = {-1, -1, 0, {0}, {{0}}, -1, -1};

    printf("\n╔════════════════════════════════════════════════════════╗\n");
    printf("║           Bot vs Bot (cheating + detection)            ║\n");
    printf("║         WHITE: %-6s      BLACK: %-6s               ║\n", mode_name(whiteMode), mode_name(blackMode));
    printf("╚════════════════════════════════════════════════════════╝\n\n");

    init_board(&board);
    draw_checkers_board(&board, &empty_sel);

    for (;;) {
        Board before;
        int ch, hl, rudeness, fp, forfeit;
        Board legalOnly;

        if (count_side_pieces(&board, 0) == 0 || !has_any_legal_move(&board, 0)) {
            printf(ANSI_BOLD "Result:" ANSI_RESET " WHITE wins.\n");
            break;
        }
        if (count_side_pieces(&board, 1) == 0 || !has_any_legal_move(&board, 1)) {
            printf(ANSI_BOLD "Result:" ANSI_RESET " BLACK wins.\n");
            break;
        }

        board_copy(&before, &board);
        bot_play_turn_side(&board, whiteMode, evalTree, 1, 1, 0, &ch, &hl, &legalOnly, &rudeness, NULL);
        if (bvb_detector_resolves(blackMode, ch, rudeness, &fp, &forfeit)) {
            if (fp) {
                printf(ANSI_BOLD "[BLACK false cheat call]" ANSI_RESET " Innocent WHITE gets stronger.\n");
                bump_difficulty(&whiteMode);
                if (forfeit) {
                    printf(ANSI_BOLD "BLACK forfeits." ANSI_RESET " WHITE wins.\n");
                    break;
                }
            } else if (ch) {
                printf(ANSI_BOLD "[BLACK caught WHITE cheating]" ANSI_RESET " Sanctions applied.\n");
                if (hl) {
                    board_copy(&board, &legalOnly);
                } else {
                    int ch2, hl2, r2;
                    Board leg2;
                    board_copy(&board, &before);
                    bot_play_turn_side(&board, whiteMode, evalTree, 1, 1, 0, &ch2, &hl2, &leg2, &r2, NULL);
                }
            }
        }

        draw_checkers_board(&board, &empty_sel);
        if (!firstPlyDone) {
            printf(ANSI_BOLD "— First ply (WHITE) —" ANSI_RESET "\n");
            printf("Current skills: WHITE %s | BLACK %s\n", mode_name(whiteMode), mode_name(blackMode));
            firstPlyDone = 1;
            promptEachPly = read_bvb_watch_prompt();
        } else if (promptEachPly) {
            if (read_bvb_watch_prompt() == 0) promptEachPly = 0;
        }

        if (count_side_pieces(&board, 0) == 0 || !has_any_legal_move(&board, 0)) {
            printf(ANSI_BOLD "Result:" ANSI_RESET " WHITE wins.\n");
            break;
        }

        board_copy(&before, &board);
        bot_play_turn_side(&board, blackMode, evalTree, 0, 1, 0, &ch, &hl, &legalOnly, &rudeness, NULL);
        if (bvb_detector_resolves(whiteMode, ch, rudeness, &fp, &forfeit)) {
            if (fp) {
                printf(ANSI_BOLD "[WHITE false cheat call]" ANSI_RESET " Innocent BLACK gets stronger.\n");
                bump_difficulty(&blackMode);
                if (forfeit) {
                    printf(ANSI_BOLD "WHITE forfeits." ANSI_RESET " BLACK wins.\n");
                    break;
                }
            } else if (ch) {
                printf(ANSI_BOLD "[WHITE caught BLACK cheating]" ANSI_RESET " Sanctions applied.\n");
                if (hl) {
                    board_copy(&board, &legalOnly);
                } else {
                    int ch2, hl2, r2;
                    Board leg2;
                    board_copy(&board, &before);
                    bot_play_turn_side(&board, blackMode, evalTree, 0, 1, 0, &ch2, &hl2, &leg2, &r2, NULL);
                }
            }
        }

        draw_checkers_board(&board, &empty_sel);
        if (promptEachPly) {
            if (read_bvb_watch_prompt() == 0) promptEachPly = 0;
        }

        if (count_side_pieces(&board, 1) == 0 || !has_any_legal_move(&board, 1)) {
            printf(ANSI_BOLD "Result:" ANSI_RESET " BLACK wins.\n");
            break;
        }
    }

    printf("Bot vs Bot finished.\n");
}

static void run_checkers_game(DifficultyNode *evalTree) {
    Board board;
    Board boardBeforeOpponentTurn;
    Board boardOpponentLegalOnly;
    CheatHistoryEntry cheatHistory[MAX_CHEAT_HISTORY];
    int cheatHistCount = 0;
    Difficulty mode;
    char line[INPUT_SIZE];
    int gameOver = 0;
    int wrongComplaintsOnHard = 0;
    int showFieldAlways = 1;
    int continue_cap_x = -1;
    int continue_cap_y = -1;
    SelectionState selection = {-1, -1, 0, {0}, {{0}}, -1, -1};

    init_board(&board);
    
    printf("╔════════════════════════════════════════════════════════╗\n");
    printf("║         CHECKERS 8x8 - Welcome!                        ║\n");
    printf("╚════════════════════════════════════════════════════════╝\n");
    
    printf("\nOpponent (BLACK) difficulty — ");
    mode = read_mode();

    printf("\n" ANSI_BOLD "Game started. Opponent: %s" ANSI_RESET "\n", mode_name(mode));
    print_command_help();
    
    while (!gameOver) {
        Move playerMove = {0, 0, 0, 0, 0, 0, 0};
        int mustCapture;
        int toggleValue;
        int toggleState;
        int move_from_set = 0;

        if (count_side_pieces(&board, 0) == 0 || !has_any_legal_move(&board, 0)) {
            printf("\n" ANSI_BOLD "Congratulations! You win!" ANSI_RESET "\n");
            break;
        }
        if (count_side_pieces(&board, 1) == 0 || !has_any_legal_move(&board, 1)) {
            printf("\n" ANSI_BOLD "Regret: you lose. Better luck next game." ANSI_RESET "\n");
            break;
        }

        if (continue_cap_x >= 1) {
            selection.selected_x = continue_cap_x;
            selection.selected_y = continue_cap_y;
            selection.moves_count = get_moves_from_cell(&board, continue_cap_x, continue_cap_y,
                                                        selection.moves, selection.possible_moves, 1);
            {
                char lbl[8];
                coord_to_label(continue_cap_x, continue_cap_y, lbl);
                printf(ANSI_BOLD "Continue capturing with %s!" ANSI_RESET "\n", lbl);
            }
        }

        draw_checkers_board(&board, &selection);
        
        while (!move_from_set) {
            printf("Your move > ");
            if (!fgets(line, sizeof(line), stdin)) {
                gameOver = 1;
                break;
            }
            trim_newline(line);

            if (str_icontains(line, "quit") || str_icontains(line, "exit")) {
                gameOver = 1;
                break;
            }

            if (str_icontains(line, "show")) {
                draw_checkers_board(&board, &selection);
                continue;
            }

            if (str_icontains(line, "cancel") || str_icontains(line, "unselect")) {
                selection.selected_x = -1;
                selection.selected_y = -1;
                selection.moves_count = 0;
                selection.error_x = -1;
                selection.error_y = -1;
                draw_checkers_board(&board, &selection);
                continue;
            }

            {
                int cx = 0, cy = 0, haveCell = 0;
                int res;
                if (cheatHistCount > 0 && parse_cell_only_line(line, &cx, &cy)) {
                    haveCell = 1;
                    res = cheat_history_resolve(&board, cheatHistory, &cheatHistCount, cx, cy, 1);
                    if (res == 1) {
                        printf(ANSI_BOLD "Complaint accepted." ANSI_RESET
                               " Board restored to the fair position. Your turn.\n");
                        {
                            SelectionState empty_sel = {-1, -1, 0, {0}, {{0}}, -1, -1};
                            draw_checkers_board(&board, &empty_sel);
                        }
                        continue;
                    }
                    if (res == -1) {
                        char lbl[8];
                        coord_to_label(cx, cy, lbl);
                        printf("Cell %s is not among recorded violation cells. "
                               "Type " ANSI_BOLD "complain" ANSI_RESET " to list them.\n", lbl);
                        continue;
                    }
                }
                if (parse_complain_command(line, &cx, &cy, &haveCell)) {
                    res = cheat_history_resolve(&board, cheatHistory, &cheatHistCount, cx, cy, haveCell);
                    if (res == 1) {
                        printf(ANSI_BOLD "Complaint accepted." ANSI_RESET
                               " Board restored to the fair position. Your turn.\n");
                        {
                            SelectionState empty_sel = {-1, -1, 0, {0}, {{0}}, -1, -1};
                            draw_checkers_board(&board, &empty_sel);
                        }
                    } else if (res == -2) {
                        cheat_history_print_pending(cheatHistory, cheatHistCount);
                    } else if (res == -1) {
                        char lbl[8];
                        coord_to_label(cx, cy, lbl);
                        printf("Cell %s is not among recorded cheat cells. "
                               "Use " ANSI_BOLD "complain" ANSI_RESET " to list them (format: A1..H8).\n",
                               lbl);
                    } else {
                        printf(ANSI_BOLD "No cheat or rule violation was recorded for the last opponent turn."
                               ANSI_RESET "\n");
                        printf("  If you saw two lines like " ANSI_BOLD "(same turn: capture continues)"
                               ANSI_RESET ", that is " ANSI_BOLD "one legal turn" ANSI_RESET
                               " (continued jump), not a second move.\n");
                        printf("  Only complain when the program listed " ANSI_BOLD "Touched cells"
                               ANSI_RESET " after the move.\n");
                        if (mode == MODE_EASY) mode = MODE_MEDIUM;
                        else if (mode == MODE_MEDIUM) mode = MODE_HARD;
                        else wrongComplaintsOnHard++;

                        if (wrongComplaintsOnHard >= 2 &&
                            (mode == MODE_HARD || mode == MODE_ENTERTAINING)) {
                            printf(ANSI_BOLD "Two wrong complaints. You lose." ANSI_RESET "\n");
                            gameOver = 1;
                            break;
                        }
                        printf("Complaint rejected. Opponent difficulty is now %s.\n",
                               mode_name(mode));
                    }
                    continue;
                }
            }

            if (str_icontains(line, "help")) {
                print_command_help();
                continue;
            }

            toggleState = parse_autoshow_command(line, &toggleValue);
            if (toggleState == 1) {
                showFieldAlways = toggleValue;
                printf("Autoshow is now %s.\n", showFieldAlways ? "ON" : "OFF");
                continue;
            }
            if (toggleState == -1) {
                printf("Use: autoshow on  OR  autoshow off\n");
                continue;
            }

            {
                int fx, fy, tx, ty;
                if (parse_two_cells(line, &fx, &fy, &tx, &ty)) {
                    if (continue_cap_x >= 1 && (fx != continue_cap_x || fy != continue_cap_y)) {
                        printf("You must continue capturing with the same piece.\n");
                        continue;
                    }
                    playerMove.fromX = fx;
                    playerMove.fromY = fy;
                    playerMove.toX = tx;
                    playerMove.toY = ty;
                    playerMove.isCapture = 0;
                    playerMove.capturedX = 0;
                    playerMove.capturedY = 0;
                    move_from_set = 1;
                    break;
                }
            }

            if (selection.selected_x != -1 && selection.moves_count > 0) {
                int idx;
                if (parse_index_1based(line, &idx)) {
                    if (idx >= 1 && idx <= selection.moves_count) {
                        playerMove = selection.moves[idx - 1];
                        move_from_set = 1;
                        break;
                    }
                    printf("Index out of range. Use 1..%d\n", selection.moves_count);
                    continue;
                }
                {
                    int tx, ty;
                    if (parse_single_cell(line, &tx, &ty)) {
                        int i;
                        for (i = 0; i < selection.moves_count; i++) {
                            if (selection.moves[i].toX == tx && selection.moves[i].toY == ty) {
                                playerMove = selection.moves[i];
                                move_from_set = 1;
                                break;
                            }
                        }
                        if (move_from_set) break;
                        {
                            char lbl[8];
                            coord_to_label(tx, ty, lbl);
                            printf("That destination (%s) is not in the move list. Choose a number 1..%d.\n",
                                   lbl, selection.moves_count);
                        }
                        continue;
                    }
                }
            }

            {
                int parsed_x = -1, parsed_y = -1;
                if (parse_single_cell(line, &parsed_x, &parsed_y)) {
                    if (in_bounds(parsed_x, parsed_y) && is_player_piece(board_get(&board, parsed_x, parsed_y))) {
                        char fromLbl[8];
                        selection.selected_x = parsed_x;
                        selection.selected_y = parsed_y;
                        if (continue_cap_x >= 1 && (parsed_x != continue_cap_x || parsed_y != continue_cap_y)) {
                            printf("You must continue capturing with the same piece.\n");
                            continue;
                        }
                        selection.moves_count = get_moves_from_cell(&board, parsed_x, parsed_y,
                                                                    selection.moves, selection.possible_moves,
                                                                    (continue_cap_x >= 1) ? 1 : 0);
                        coord_to_label(parsed_x, parsed_y, fromLbl);
                        if (selection.moves_count <= 0) {
                            printf("Selected %s, but no legal moves from it.\n", fromLbl);
                            selection.selected_x = -1;
                            selection.selected_y = -1;
                            selection.moves_count = 0;
                            continue;
                        }
                        draw_checkers_board(&board, &selection);
                        print_selected_piece_moves(&selection);
                        continue;
                    } else if (!in_bounds(parsed_x, parsed_y)) {
                        printf("Coordinates out of bounds.\n");
                        continue;
                    } else {
                        char lbl[8];
                        coord_to_label(parsed_x, parsed_y, lbl);
                        printf("No player piece at %s.\n", lbl);
                        continue;
                    }
                }
            }

            printf("Invalid input. Piece: A1; move: number or B4; direct: A3 B4; commands: help/show/cancel/complain/autoshow/quit\n");
        }

        if (gameOver) break;

        {
            int move_ok = 0;
            int adx = playerMove.toX - playerMove.fromX;
            if (adx < 0) adx = -adx;

            if (continue_cap_x >= 1) {
                int jumpDx = playerMove.toX - playerMove.fromX;
                int jumpDy = playerMove.toY - playerMove.fromY;
                if (jumpDx < 0) jumpDx = -jumpDx;
                if (jumpDy < 0) jumpDy = -jumpDy;
                if (playerMove.fromX == continue_cap_x && playerMove.fromY == continue_cap_y &&
                    jumpDx == 2 && jumpDy == 2 &&
                    validate_move(&board, playerMove, 1, 1)) {
                    move_ok = 1;
                } else if (playerMove.fromX == continue_cap_x && playerMove.fromY == continue_cap_y) {
                    printf(ANSI_BOLD "During a capture sequence you must jump 2 cells — "
                           "no quiet steps allowed." ANSI_RESET "\n");
                }
            } else {
                mustCapture = side_has_capture(&board, 1);
                if (validate_move(&board, playerMove, 1, mustCapture)) {
                    if (mustCapture && adx == 2) {
                        int sideMax = side_max_capture_chain(&board, 1);
                        if (capture_chain_reaches(&board, playerMove, 1, sideMax)) move_ok = 1;
                    } else if (!mustCapture) {
                        move_ok = 1;
                    }
                }
            }
            if (!move_ok) {
                printf(ANSI_BOLD ANSI_FG_RED "Illegal move!" ANSI_RESET " Try again.\n");
                selection.error_x = playerMove.toX;
                selection.error_y = playerMove.toY;
                draw_checkers_board(&board, &selection);
                selection.selected_x = -1;
                selection.selected_y = -1;
                selection.moves_count = 0;
                selection.error_x = -1;
                selection.error_y = -1;
                continue;
            }
        }
        
        apply_move(&board, playerMove);
        selection.selected_x = -1;
        selection.selected_y = -1;
        selection.moves_count = 0;
        selection.error_x = -1;
        selection.error_y = -1;

        if (move_is_jump(playerMove) && has_capture_from(&board, playerMove.toX, playerMove.toY)) {
            continue_cap_x = playerMove.toX;
            continue_cap_y = playerMove.toY;
            printf(ANSI_BOLD "Continue capturing (same piece)..." ANSI_RESET "\n");
            draw_checkers_board(&board, &selection);
            continue;
        }
        continue_cap_x = -1;
        continue_cap_y = -1;

        {
            CheatTurnInfo cheatInfo;
            int hadLegal = 0;
            int cheated = 0;
            board_copy(&boardBeforeOpponentTurn, &board);
            cheat_info_init(&cheatInfo);
            bot_play_turn(&board, mode, evalTree, 1, &cheated, &hadLegal, &boardOpponentLegalOnly, &cheatInfo);
            if (boards_differ(&board, &boardOpponentLegalOnly)) {
                if (!cheatInfo.occurred) {
                    cheat_info_fill_board_diff(&cheatInfo, &boardBeforeOpponentTurn, &board);
                    if (cheatInfo.cellCount > 0) {
                        cheatInfo.occurred = 1;
                        cheatInfo.mask = CHEAT_MULTI_MOVE;
                        cheatInfo.rudeness = cheat_mask_rudeness(CHEAT_MULTI_MOVE);
                    }
                } else {
                    cheat_info_fill_board_diff(&cheatInfo, &boardBeforeOpponentTurn, &board);
                }
            }
            if (cheatInfo.occurred) {
                cheat_history_push(cheatHistory, &cheatHistCount, &boardBeforeOpponentTurn,
                                   &boardOpponentLegalOnly, &board, hadLegal, &cheatInfo);
            }
            printf(ANSI_FG_GREEN "Bot moved." ANSI_RESET "\n");
            if (!cheatInfo.occurred && hadLegal &&
                !boards_differ(&board, &boardOpponentLegalOnly)) {
                printf("  (One turn by rules — continued captures are shown on separate lines.)\n");
            }
            if (cheatHistCount > 0) {
                int ci = cheatHistCount - 1;
                int j;
                char lbl[8];
                printf(ANSI_BOLD "Notice:" ANSI_RESET " opponent may have cheated.");
                if (cheatHistory[ci].cellCount > 0) {
                    printf(" Touched cells:");
                    for (j = 0; j < cheatHistory[ci].cellCount; j++) {
                        coord_to_label(cheatHistory[ci].cells[j][0], cheatHistory[ci].cells[j][1], lbl);
                        printf(" %s", lbl);
                    }
                }
                printf("\n  Challenge: " ANSI_BOLD "complain B4" ANSI_RESET
                       " (any listed cell). Multiple turns: " ANSI_BOLD "complain" ANSI_RESET
                       " then a cell.\n");
            }
        }

        if (showFieldAlways) {
            SelectionState empty_sel = {-1, -1, 0, {0}, {{0}}, -1, -1};
            draw_checkers_board(&board, &empty_sel);
        }

        if (count_side_pieces(&board, 0) == 0 || !has_any_legal_move(&board, 0)) {
            printf(ANSI_BOLD "Congratulations! You win!" ANSI_RESET "\n");
            gameOver = 1;
        } else if (count_side_pieces(&board, 1) == 0 || !has_any_legal_move(&board, 1)) {
            printf(ANSI_BOLD "Regret: you lose. Better luck next game." ANSI_RESET "\n");
            gameOver = 1;
        }
    }

    printf("\n" ANSI_BOLD "Game finished." ANSI_RESET "\n");
}

int main(void) {
    DifficultyNode *evalTree = build_difficulty_bst();
    MainMenuChoice menu;

    console_init();
    srand((unsigned int)time(NULL));

    for (;;) {
        menu = read_main_menu();
        if (menu == MENU_ABOUT) {
            print_about_program();
            continue;
        }
        if (menu == MENU_BOT_VS_BOT) {
            Difficulty whiteMode, blackMode;
            read_two_bot_difficulties(&whiteMode, &blackMode);
            run_bot_vs_bot(evalTree, whiteMode, blackMode);
        } else {
            run_checkers_game(evalTree);
        }
        break;
    }

    bst_free(evalTree);
    return 0;
}