#include <iostream>
#include <vector>
#include <queue>
#include <string>
#include <cstdlib>
#include <cctype>

#ifdef _WIN32
#include <conio.h>
#else
#include <termios.h>
#include <unistd.h>
#endif

namespace Dir {
    constexpr int UP    = 1 << 0;
    constexpr int RIGHT = 1 << 1;
    constexpr int DOWN  = 1 << 2;
    constexpr int LEFT  = 1 << 3;
}

enum class TileType {
    Empty,
    Source,
    Sink,
    Straight, // 2 otwarcia naprzeciwko
    Elbow     // 2 otwarcia pod katem prostym
};

struct Tile {
    TileType type = TileType::Empty;
    int mask = 0; // bitowa maska kierunkow (UP, RIGHT, DOWN, LEFT)
    bool rotatable = false;
};

int rotateMaskCW(int mask) {
    int next = 0;
    if (mask & Dir::UP)    next |= Dir::RIGHT;
    if (mask & Dir::RIGHT) next |= Dir::DOWN;
    if (mask & Dir::DOWN)  next |= Dir::LEFT;
    if (mask & Dir::LEFT)  next |= Dir::UP;
    return next;
}

int oppositeDir(int d) {
    switch (d) {
        case Dir::UP:    return Dir::DOWN;
        case Dir::RIGHT: return Dir::LEFT;
        case Dir::DOWN:  return Dir::UP;
        case Dir::LEFT:  return Dir::RIGHT;
        default:         return 0;
    }
}

void deltaForDir(int d, int& dr, int& dc) {
    dr = 0;
    dc = 0;
    if (d == Dir::UP)    dr = -1;
    if (d == Dir::DOWN)  dr = 1;
    if (d == Dir::LEFT)  dc = -1;
    if (d == Dir::RIGHT) dc = 1;
}

std::string describeTile(const Tile& t) {
    switch (t.type) {
        case TileType::Empty:
            return "Puste pole (.)";
        case TileType::Source:
            return "Wejscie S (wylot w dol)";
        case TileType::Sink:
            return "Ujscie E (wejscie z gory ^)";
        case TileType::Straight:
            if (t.mask == (Dir::UP | Dir::DOWN)) return "Rura prosta | (gora + dol)";
            return "Rura prosta - (lewo + prawo)";
        case TileType::Elbow:
            if (t.mask == (Dir::DOWN | Dir::RIGHT)) return "Kolanko r (dol + prawo)";
            if (t.mask == (Dir::DOWN | Dir::LEFT))  return "Kolanko 7 (dol + lewo)";
            if (t.mask == (Dir::UP | Dir::RIGHT))   return "Kolanko L (gora + prawo)";
            if (t.mask == (Dir::UP | Dir::LEFT))    return "Kolanko J (gora + lewo)";
            return "Kolanko";
    }
    return "Nieznane";
}

std::vector<std::string> tileBigBlock(const Tile& t, bool isCursor) {
    char b = isCursor ? '[' : ' ';
    char e = isCursor ? ']' : ' ';

    if (t.type == TileType::Empty || t.mask == 0) {
        return {
            {b, ' ', e},
            {' ', '.', ' '},
            {b, ' ', e}
        };
    }

    if (t.type == TileType::Source) {
        return {
            {b, 'S', e},
            {' ', '|', ' '},
            {b, 'v', e}
        };
    }

    if (t.type == TileType::Sink) {
        return {
            {b, '^', e},
            {' ', 'E', ' '},
            {b, ' ', e}
        };
    }

    if (t.type == TileType::Straight) {
        if (t.mask & (Dir::UP | Dir::DOWN)) {
            return {
                {b, '|', e},
                {' ', '|', ' '},
                {b, '|', e}
            };
        }
        return {
            {b, ' ', e},
            {'-', '-', '-'},
            {b, ' ', e}
        };
    }

    // Elbow (kolanko): r = dol+prawo, 7 = dol+lewo, L = gora+prawo, J = gora+lewo
    if (t.mask == (Dir::DOWN | Dir::RIGHT)) {
        return {
            {b, ' ', e},
            {' ', 'r', '-'},
            {b, '|', e}
        };
    }
    if (t.mask == (Dir::DOWN | Dir::LEFT)) {
        return {
            {b, ' ', e},
            {'-', '7', ' '},
            {b, '|', e}
        };
    }
    if (t.mask == (Dir::UP | Dir::RIGHT)) {
        return {
            {b, '|', e},
            {' ', 'L', '-'},
            {b, ' ', e}
        };
    }
    if (t.mask == (Dir::UP | Dir::LEFT)) {
        return {
            {b, '|', e},
            {'-', 'J', ' '},
            {b, ' ', e}
        };
    }

    return {
        {b, ' ', e},
        {' ', '.', ' '},
        {b, ' ', e}
    };
}

std::vector<std::vector<bool>> computeConnected(const std::vector<std::vector<Tile>>& board) {
    int rows = static_cast<int>(board.size());
    int cols = static_cast<int>(board[0].size());
    std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));
    std::queue<std::pair<int, int>> q;

    int startR = -1, startC = -1;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (board[r][c].type == TileType::Source) {
                startR = r;
                startC = c;
            }
        }
    }
    if (startR == -1) return visited;

    visited[startR][startC] = true;
    q.push({startR, startC});

    int dirs[4] = {Dir::UP, Dir::RIGHT, Dir::DOWN, Dir::LEFT};
    while (!q.empty()) {
        auto [r, c] = q.front();
        q.pop();

        for (int d : dirs) {
            if (!(board[r][c].mask & d)) continue;
            int dr = 0, dc = 0;
            deltaForDir(d, dr, dc);
            int nr = r + dr;
            int nc = c + dc;
            if (nr < 0 || nr >= rows || nc < 0 || nc >= cols) continue;
            if (visited[nr][nc]) continue;

            if (board[nr][nc].mask & oppositeDir(d)) {
                visited[nr][nc] = true;
                q.push({nr, nc});
            }
        }
    }
    return visited;
}

bool reachedSink(const std::vector<std::vector<Tile>>& board,
                 const std::vector<std::vector<bool>>& connected) {
    for (size_t r = 0; r < board.size(); ++r) {
        for (size_t c = 0; c < board[r].size(); ++c) {
            if (board[r][c].type == TileType::Sink && connected[r][c]) {
                return true;
            }
        }
    }
    return false;
}

void clearScreen() {
#ifdef _WIN32
    std::system("cls");
#else
    std::cout << "\033[2J\033[H";
#endif
}

char readKey() {
#ifdef _WIN32
    int ch = _getch();
    if (ch == 0 || ch == 224) {
        int ext = _getch();
        if (ext == 72) return 'w';
        if (ext == 80) return 's';
        if (ext == 75) return 'a';
        if (ext == 77) return 'd';
        return 0;
    }
    return static_cast<char>(ch);
#else
    struct termios oldt{}, newt{};
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);

    char c = 0;
    if (read(STDIN_FILENO, &c, 1) != 1) c = 0;
    if (c == '\033') {
        char seq[2];
        if (read(STDIN_FILENO, &seq[0], 1) == 1 && read(STDIN_FILENO, &seq[1], 1) == 1) {
            if (seq[0] == '[') {
                if (seq[1] == 'A') c = 'w';
                else if (seq[1] == 'B') c = 's';
                else if (seq[1] == 'C') c = 'd';
                else if (seq[1] == 'D') c = 'a';
            }
        } else {
            c = 27; // Esc
        }
    }

    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    return c;
#endif
}

int promptStageSelection(int currentStage, int totalStages) {
    std::cout << "\n\033[33mWYBOR POZIOMU (1-" << totalStages
              << ", aktualny: " << currentStage << "): wpisz numer i wcisnij Enter (Esc = anuluj): \033[0m"
              << std::flush;

    std::string input;
    while (true) {
        char k = readKey();
        if (k == 0) continue;
        if (k == 27) {
            return currentStage;
        }
        if (k == '\r' || k == '\n') {
            if (input.empty()) return currentStage;
            int chosen = std::atoi(input.c_str());
            if (chosen >= 1 && chosen <= totalStages) {
                return chosen;
            }
            input.clear();
            std::cout << "\n\033[31mNieprawidlowy numer. Podaj wartosc 1-" << totalStages << ": \033[0m"
                      << std::flush;
        } else if (k == 8 || k == 127) {
            if (!input.empty()) {
                input.pop_back();
                std::cout << "\b \b" << std::flush;
            }
        } else if (std::isdigit(static_cast<unsigned char>(k))) {
            if (input.size() < 2) {
                input.push_back(k);
                std::cout << k << std::flush;
            }
        }
    }
}

int maskBetween(int fromR, int fromC, int toR, int toC) {
    if (toR == fromR - 1 && toC == fromC) return Dir::UP;
    if (toR == fromR + 1 && toC == fromC) return Dir::DOWN;
    if (toR == fromR && toC == fromC + 1) return Dir::RIGHT;
    if (toR == fromR && toC == fromC - 1) return Dir::LEFT;
    return 0;
}

TileType inferPipeType(int mask) {
    bool horiz = (mask == (Dir::LEFT | Dir::RIGHT));
    bool vert  = (mask == (Dir::UP | Dir::DOWN));
    if (horiz || vert) return TileType::Straight;
    return TileType::Elbow;
}

void fillDensePipes(std::vector<std::vector<Tile>>& b, int stage) {
    int rows = static_cast<int>(b.size());
    int cols = static_cast<int>(b[0].size());

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (b[r][c].type != TileType::Empty) continue;

            int mod = (stage >= 9) ? 19 : 13;
            int hashVal = (r * 7 + c * 11 + stage * 3) % mod;
            if (hashVal == 0) continue;

            bool isElbow = ((r + c + stage) % 2 == 0);
            if (isElbow) {
                int orient = (r * 3 + c + stage) % 4;
                int mask = Dir::DOWN | Dir::RIGHT;
                if (orient == 1) mask = Dir::DOWN | Dir::LEFT;
                else if (orient == 2) mask = Dir::UP | Dir::LEFT;
                else if (orient == 3) mask = Dir::UP | Dir::RIGHT;
                b[r][c] = {TileType::Elbow, mask, true};
            } else {
                int mask = ((r + c + stage) % 2 == 0)
                               ? (Dir::LEFT | Dir::RIGHT)
                               : (Dir::UP | Dir::DOWN);
                b[r][c] = {TileType::Straight, mask, true};
            }
        }
    }
}

void appendStraightLine(std::vector<std::pair<int, int>>& path,
                        std::vector<std::vector<bool>>& used,
                        int targetR, int targetC) {
    while (!path.empty()) {
        auto [r, c] = path.back();
        if (r == targetR && c == targetC) break;

        int nr = r;
        int nc = c;
        if (c != targetC) {
            nc += (targetC > c) ? 1 : -1;
        } else if (r != targetR) {
            nr += (targetR > r) ? 1 : -1;
        }

        if (nr == r && nc == c) break;
        if (used[nr][nc]) break;

        path.push_back({nr, nc});
        used[nr][nc] = true;
    }
}

std::vector<std::vector<Tile>> makeStage(int stage) {
    // Plansza 9 rzedow x 14 kolumn; ujscie E ma otwarcie wylacznie z gory (Dir::UP)
    const int rows = 9;
    const int cols = 14;
    std::vector<std::vector<Tile>> b(rows, std::vector<Tile>(cols));
    std::vector<std::vector<int>> pathMasks(rows, std::vector<int>(cols, 0));
    std::vector<std::vector<bool>> used(rows, std::vector<bool>(cols, false));

    int startR = 0, startC = 1;
    int sinkR = rows - 1;
    int sinkC = 4 + ((stage * 2) % (cols - 6));

    std::vector<std::pair<int, int>> path;
    path.push_back({startR, startC});
    used[startR][startC] = true;

    if (stage < 9) {
        int midR = 2 + (stage % 5);
        int turnC = 5 + ((stage * 3) % 7);
        if (turnC == sinkC) {
            turnC = (sinkC > 5) ? (sinkC - 2) : (sinkC + 2);
        }

        appendStraightLine(path, used, midR, startC);
        appendStraightLine(path, used, midR, turnC);
        appendStraightLine(path, used, sinkR - 1, turnC);
        appendStraightLine(path, used, sinkR - 1, sinkC);
        appendStraightLine(path, used, sinkR, sinkC);
    } else if (stage == 9) {
        // Poziom 9: dluzsza, bardziej kreta trasa z zawrotkami
        appendStraightLine(path, used, 1, startC);
        appendStraightLine(path, used, 1, 11);
        appendStraightLine(path, used, 3, 11);
        appendStraightLine(path, used, 3, 3);
        appendStraightLine(path, used, 5, 3);
        appendStraightLine(path, used, 5, 10);
        appendStraightLine(path, used, sinkR - 1, 10);
        appendStraightLine(path, used, sinkR - 1, sinkC);
        appendStraightLine(path, used, sinkR, sinkC);
    } else {
        // Poziom 10: najbardziej rozbudowana trasa na 9x14 z wieloma zakretami
        appendStraightLine(path, used, 2, startC);
        appendStraightLine(path, used, 2, 12);
        appendStraightLine(path, used, 4, 12);
        appendStraightLine(path, used, 4, 2);
        appendStraightLine(path, used, 6, 2);
        appendStraightLine(path, used, 6, 11);
        appendStraightLine(path, used, sinkR - 1, 11);
        appendStraightLine(path, used, sinkR - 1, sinkC);
        appendStraightLine(path, used, sinkR, sinkC);
    }

    for (size_t i = 0; i < path.size(); ++i) {
        auto [pr, pc] = path[i];
        if (i > 0) {
            auto [prevR, prevC] = path[i - 1];
            pathMasks[pr][pc] |= maskBetween(pr, pc, prevR, prevC);
        }
        if (i + 1 < path.size()) {
            auto [nextR, nextC] = path[i + 1];
            pathMasks[pr][pc] |= maskBetween(pr, pc, nextR, nextC);
        }
    }

    for (size_t i = 0; i < path.size(); ++i) {
        auto [pr, pc] = path[i];
        if (i == 0) {
            b[pr][pc] = {TileType::Source, Dir::DOWN, true};
        } else if (i + 1 == path.size()) {
            b[pr][pc] = {TileType::Sink, Dir::UP, true};
        } else {
            int m = pathMasks[pr][pc];
            b[pr][pc] = {inferPipeType(m), m, true};
        }
    }

    fillDensePipes(b, stage);

    // Etapy 1-8: lagodniejsze rozrzucenie; etapy 9-10: trudniejsze (wiecej przekreconych elementow)
    for (size_t i = 1; i + 1 < path.size(); ++i) {
        auto [pr, pc] = path[i];
        if (stage >= 9) {
            int turns = (static_cast<int>(i) * 2 + stage) % 3 + 1;
            for (int t = 0; t < turns; ++t) {
                b[pr][pc].mask = rotateMaskCW(b[pr][pc].mask);
            }
        } else if ((static_cast<int>(i) + stage) % 2 == 0) {
            b[pr][pc].mask = rotateMaskCW(b[pr][pc].mask);
        }
    }

    return b;
}

void drawTopMenu(int stage, int totalStages, int moves, int totalMoves, int curR, int curC, const Tile& curTile) {
    std::cout << "=== PLUMBER 9x14 | ETAP " << stage << "/" << totalStages
              << " | KURSOR: (" << curR << ", " << curC << ") [" << describeTile(curTile) << "]"
              << " | OBROTY: " << moves << " (Lacznie: " << (totalMoves + moves) << ") ===\n";
    std::cout << "--- MENU KLAWISZY ---\n";
    std::cout << "  WASD / Strzalki: ruch kursora (" << curR << "," << curC << ")   |   "
              << "R / Spacja: obrot 90 CW   |   L: wybor poziomu   |   E: nastepny etap (po wygranej)   |   X: reset   |   Q: wyjscie\n";
    std::cout << "  Kolory stale: \033[32mS = wejscie\033[0m, \033[31mE = ujscie (tylko z gory ^)\033[0m, "
              << "\033[36mblekit = polaczone z S\033[0m\n";
    std::cout << "  Symbole: | / - (proste), r / 7 / L / J (kolanka), . (puste)\n";
    std::cout << "------------------------------------------------------------------------------------------------------------------------\n\n";
}

std::string sideNavigatorLine(int r, int curR, int curC, const Tile& curTile, bool curConnected) {
    if (r == 0) return "| NAWIGATOR KURSORA";
    if (r == 1) return "| Pozycja: (" + std::to_string(curR) + ", " + std::to_string(curC) + ")";
    if (r == 2) return "| Wiersz : " + std::to_string(curR) + " / 8";
    if (r == 3) return "| Kolumna: " + std::to_string(curC) + " / 13";
    if (r == 4) return "| Element: " + describeTile(curTile);
    if (r == 5) return std::string("| Polacz.: ") + (curConnected ? "TAK (zasilane)" : "NIE");
    if (r == 6) return "| Obrot  : " + std::string(curTile.rotatable ? "Dostepny [R]" : "Brak");
    return "|";
}

void drawBoard(const std::vector<std::vector<Tile>>& board,
               const std::vector<std::vector<bool>>& connected,
               int curR, int curC, int moves, int stage, int totalStages, int totalMoves, bool won) {
    clearScreen();
    drawTopMenu(stage, totalStages, moves, totalMoves, curR, curC, board[curR][curC]);

    int rows = static_cast<int>(board.size());
    int cols = static_cast<int>(board[0].size());

    for (int r = 0; r < rows; ++r) {
        std::vector<std::vector<std::string>> rowBlocks(cols);
        std::vector<TileType> rowTypes(cols);
        std::vector<bool> rowConn(cols, false);

        for (int c = 0; c < cols; ++c) {
            bool isCursor = (r == curR && c == curC);
            rowTypes[c] = board[r][c].type;
            rowConn[c] = connected[r][c];
            auto blk = tileBigBlock(board[r][c], isCursor);
            rowBlocks[c].resize(3);
            for (int line = 0; line < 3; ++line) {
                rowBlocks[c][line] = std::string(1, blk[line][0]) +
                                      std::string(1, blk[line][1]) +
                                      std::string(1, blk[line][2]);
            }
        }

        for (int line = 0; line < 3; ++line) {
            for (int c = 0; c < cols; ++c) {
                const char* colorCode = nullptr;
                if (rowTypes[c] == TileType::Source) {
                    colorCode = "\033[32m"; // zielony dla wejscia S
                } else if (rowTypes[c] == TileType::Sink) {
                    colorCode = "\033[31m"; // czerwony dla ujscia E
                } else if (rowConn[c]) {
                    colorCode = "\033[36m"; // blekitny dla polaczonej rury
                }

                if (colorCode != nullptr) {
                    std::cout << colorCode;
                }
                std::cout << rowBlocks[c][line] << " ";
                if (colorCode != nullptr) {
                    std::cout << "\033[0m";
                }
            }

            if (line == 1) {
                std::cout << " " << sideNavigatorLine(r, curR, curC, board[curR][curC], connected[curR][curC]);
            }
            std::cout << "\n";
        }
        std::cout << "\n";
    }

    if (won) {
        if (stage < totalStages) {
            std::cout << "\n\033[32mETAP " << stage << " UKONCZONY w " << moves
                      << " obrotach! Wcisnij [E], aby przejsc do etapu " << (stage + 1) << ".\033[0m\n";
        } else {
            std::cout << "\n\033[32mGRATULACJE! Ukonczyles wszystkie " << totalStages
                      << " etapy w lacznej liczbie " << (totalMoves + moves)
                      << " obrotow! Wcisnij [L] aby wybrac poziom lub [Q], aby zakonczyc.\033[0m\n";
        }
    }
}

int main() {
    const int totalStages = 10;
    int stage = 1;
    auto board = makeStage(stage);
    int curR = 1, curC = 1;
    int moves = 0;
    int totalMoves = 0;

    while (true) {
        auto connected = computeConnected(board);
        bool won = reachedSink(board, connected);
        drawBoard(board, connected, curR, curC, moves, stage, totalStages, totalMoves, won);

        char k = readKey();
        if (k == 0) continue;
        k = static_cast<char>(std::tolower(static_cast<unsigned char>(k)));

        if (k == 'q') break;
        if (k == 'l') {
            int chosen = promptStageSelection(stage, totalStages);
            if (chosen != stage) {
                stage = chosen;
                board = makeStage(stage);
                curR = 1;
                curC = 1;
                moves = 0;
            }
            continue;
        }
        if (k == 'x') {
            board = makeStage(stage);
            curR = 1;
            curC = 1;
            moves = 0;
            continue;
        }
        if (k == 'e' && won && stage < totalStages) {
            totalMoves += moves;
            ++stage;
            board = makeStage(stage);
            curR = 1;
            curC = 1;
            moves = 0;
            continue;
        }
        if (k == 'w' && curR > 0) --curR;
        if (k == 's' && curR + 1 < static_cast<int>(board.size())) ++curR;
        if (k == 'a' && curC > 0) --curC;
        if (k == 'd' && curC + 1 < static_cast<int>(board[0].size())) ++curC;

        if (k == 'r' || k == ' ') {
            if (board[curR][curC].rotatable) {
                board[curR][curC].mask = rotateMaskCW(board[curR][curC].mask);
                ++moves;
            }
        }
    }
    return 0;
}