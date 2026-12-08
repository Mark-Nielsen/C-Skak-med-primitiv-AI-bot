// Vindue, menu, input, tegning af bræt og eval bar, AI-tur.
//   ./chess            starter fra startstillingen
//   ./chess "<FEN>"    starter fra en vilkårlig stilling

// raylib har sin egen struct "Color" og makroerne WHITE og BLACK, som støder
// sammen med skakkens Color, WHITE og BLACK fra board.h. Derfor omdøber vi
// raylibs Color til RColor mens raylib.h læses, og fjerner de to makroer.
// (Raylibs færdige farvemakroer som RAYWHITE kan derfor ikke bruges her.)
#define Color RColor
#include "raylib.h"
#undef Color
#undef WHITE
#undef BLACK

#include "board.h"
#include "engine.h"
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

// ---------- Layout og farver ----------

const int WINDOW_W = 740;
const int WINDOW_H = 720;
const int BAR_X = 20,   BAR_Y = 20,   BAR_W = 40, BAR_H = 640;
const int BOARD_X = 80, BOARD_Y = 20, SQ = 80;     // felter på 80 px
const int STATUS_X = 80, STATUS_Y = 670, STATUS_SIZE = 20;

const RColor COL_BACKGROUND = { 48, 46, 43, 255 };
const RColor COL_LIGHT      = { 240, 217, 181, 255 };
const RColor COL_DARK       = { 181, 136, 99, 255 };
const RColor COL_LAST_MOVE  = { 246, 246, 105, 150 };
const RColor COL_SELECTED   = { 100, 180, 100, 170 };
const RColor COL_CHECK      = { 230, 60, 60, 200 };
const RColor COL_DOT        = { 40, 40, 40, 90 };
const RColor COL_WHITE      = { 245, 245, 245, 255 };
const RColor COL_BLACK      = { 30, 30, 30, 255 };
const RColor COL_GRAY       = { 150, 150, 150, 255 };
const RColor COL_TEXT       = { 230, 230, 230, 255 };

// ---------- Spillets tilstand ----------

struct Game {
    Board board;
    std::string startFEN;           // stillingen der startes fra (og nulstilles til)
    bool inMenu = true;
    bool vsAI = false;
    Color humanColor = WHITE;       // bruges kun mod AI

    std::vector<Move> moveList;     // spillede træk (til markering af sidste træk)
    std::vector<Move> legal;        // lovlige træk i nuværende stilling
    GameResult result = ONGOING;
    int eval = 0;                   // seneste evaluate(), fra hvids side

    int selected = -1;              // valgt felt, ellers -1
    bool promoting = false;         // venter på valg af forvandlingsbrik
    Move promoMove;                 // forvandlingstrækket der venter
};

// Kaldes efter hvert træk (og ved start): opdater resultat, lovlige træk og eval
void updateAfterMove(Game& g) {
    g.legal = g.board.legalMoves();
    g.result = g.board.result();
    if (g.result == ONGOING) g.eval = evaluate(g.board);
    g.selected = -1;
    g.promoting = false;
}

void startGame(Game& g, bool vsAI, Color humanColor) {
    g.board.loadFEN(g.startFEN);
    g.vsAI = vsAI;
    g.humanColor = humanColor;
    g.moveList.clear();
    g.inMenu = false;
    updateAfterMove(g);
}

void playMove(Game& g, const Move& m) {
    g.board.makeMove(m);
    g.moveList.push_back(m);
    updateAfterMove(g);
}

void undoOne(Game& g) {
    if (g.moveList.empty()) return;
    g.board.undoMove();
    g.moveList.pop_back();
}

// U: ét træk i 1v1, mod AI så mange træk at det igen er din tur (normalt to)
void undo(Game& g) {
    undoOne(g);
    if (g.vsAI) {
        while (!g.moveList.empty() && g.board.sideToMove() != g.humanColor) undoOne(g);
    }
    updateAfterMove(g);
}

bool isAITurn(const Game& g) {
    return !g.inMenu && g.vsAI && g.board.sideToMove() != g.humanColor && g.result == ONGOING;
}

void playAIMove(Game& g) {
    // bestMove får en kopi, så en fejl i søgningen ikke kan ødelægge spillets bræt
    Board copy = g.board;
    Move m = bestMove(copy);

    // Tjek at trækket er lovligt; ellers spilles første lovlige træk
    bool ok = false;
    for (const Move& legalMove : g.legal) {
        if (legalMove == m) ok = true;
    }
    if (!ok) {
        std::printf("Advarsel: bestMove() returnerede et ulovligt træk (%s%s)\n",
                    squareName(m.from).c_str(), squareName(m.to).c_str());
        m = g.legal[0];
    }
    playMove(g, m);
}

// ---------- Koordinater ----------

// Øverste venstre hjørne af et felt på skærmen. Hvid er altid i bunden.
int squareX(int sq) { return BOARD_X + fileOf(sq) * SQ; }
int squareY(int sq) { return BOARD_Y + (7 - rankOf(sq)) * SQ; }

// Feltet under musen, eller -1 hvis musen er uden for brættet
int squareAt(int x, int y) {
    if (x < BOARD_X || x >= BOARD_X + 8 * SQ) return -1;
    if (y < BOARD_Y || y >= BOARD_Y + 8 * SQ) return -1;
    int file = (x - BOARD_X) / SQ;
    int row = (y - BOARD_Y) / SQ;
    return (7 - row) * 8 + file;
}

// Forvandlingsboksen dækker målfeltet med 2x2 små felter: Q R / B N
const PieceType PROMO_PIECES[4] = { QUEEN, ROOK, BISHOP, KNIGHT };

int promoBoxX(int to, int i) { return squareX(to) + (i % 2) * (SQ / 2); }
int promoBoxY(int to, int i) { return squareY(to) + (i / 2) * (SQ / 2); }

// ---------- Input ----------

void handleClick(Game& g, int x, int y) {
    // Venter vi på valg af forvandlingsbrik?
    if (g.promoting) {
        for (int i = 0; i < 4; i++) {
            int bx = promoBoxX(g.promoMove.to, i);
            int by = promoBoxY(g.promoMove.to, i);
            if (x >= bx && x < bx + SQ / 2 && y >= by && y < by + SQ / 2) {
                Move m = g.promoMove;
                m.promotion = PROMO_PIECES[i];
                playMove(g, m);
                return;
            }
        }
        // Klik uden for boksen fortryder valget
        g.promoting = false;
        g.selected = -1;
        return;
    }

    int sq = squareAt(x, y);
    if (sq < 0) {
        g.selected = -1;
        return;
    }

    // Er der valgt en brik, og er feltet et af dens målfelter?
    if (g.selected >= 0) {
        for (const Move& m : g.legal) {
            if (m.from != g.selected || m.to != sq) continue;
            if (m.promotion != NONE) {
                g.promoting = true;
                g.promoMove = m;
            } else {
                playMove(g, m);
            }
            return;
        }
    }

    // Klik på egen brik vælger den, alt andet fravælger
    Piece p = g.board.at(sq);
    if (p.type != NONE && p.color == g.board.sideToMove()) g.selected = sq;
    else g.selected = -1;
}

// ---------- Tegning ----------

// Tegner tekst centreret om (cx, cy)
void drawCenteredText(const char* text, int cx, int cy, int size, RColor color) {
    int w = MeasureText(text, size);
    DrawText(text, cx - w / 2, cy - size / 2, size, color);
}

// ---------- Brikbilleder ----------

// Hver brik er et 16x16 pixel-billede skrevet direkte i koden, så der ikke
// skal bruges billedfiler. 'o' = fyld, '+' = detalje, '.' = gennemsigtig.
// Omridset tegnes automatisk rundt om figuren (se makePieceTexture).
const char* PAWN_ART[16] = {
    "................",
    "................",
    "................",
    ".......oo.......",
    "......oooo......",
    "......oooo......",
    ".......oo.......",
    "......oooo......",
    ".......oo.......",
    ".......oo.......",
    "......oooo......",
    ".....oooooo.....",
    "....oooooooo....",
    "....oooooooo....",
    "................",
    "................",
};
const char* KNIGHT_ART[16] = {
    "................",
    "................",
    ".....o.o........",
    "....ooooo.......",
    "...ooooooo......",
    "..o+ooooooo.....",
    ".oooooooooo.....",
    ".ooooooooooo....",
    ".oo...ooooooo...",
    "......ooooooo...",
    ".....oooooooo...",
    ".....oooooooo...",
    "....ooooooooo...",
    "..oooooooooooo..",
    "................",
    "................",
};
const char* BISHOP_ART[16] = {
    "................",
    ".......oo.......",
    "......oooo......",
    ".....oooo+o.....",
    ".....ooo+oo.....",
    ".....oo+ooo.....",
    ".....oooooo.....",
    "......oooo......",
    ".....oooooo.....",
    "......oooo......",
    "......oooo......",
    ".....oooooo.....",
    "....oooooooo....",
    "...oooooooooo...",
    "................",
    "................",
};
const char* ROOK_ART[16] = {
    "................",
    "................",
    "...oo.oooo.oo...",
    "...oooooooooo...",
    "...oooooooooo...",
    "....++++++++....",
    "....oooooooo....",
    "....oooooooo....",
    "....oooooooo....",
    "....oooooooo....",
    "....oooooooo....",
    "...oooooooooo...",
    "..oooooooooooo..",
    "..oooooooooooo..",
    "................",
    "................",
};
const char* QUEEN_ART[16] = {
    "................",
    "..o....oo....o..",
    "..oo..oooo..oo..",
    "..oooooooooooo..",
    "...oooooooooo...",
    "....oooooooo....",
    ".....oooooo.....",
    ".....oooooo.....",
    "....++++++++....",
    ".....oooooo.....",
    ".....oooooo.....",
    "....oooooooo....",
    "...oooooooooo...",
    "..oooooooooooo..",
    "................",
    "................",
};
const char* KING_ART[16] = {
    "................",
    ".......oo.......",
    "......oooo......",
    ".......oo.......",
    "..ooo..oo..ooo..",
    ".oooooooooooooo.",
    ".oooooooooooooo.",
    "..oooooooooooo..",
    "...oooooooooo...",
    "....oooooooo....",
    "....++++++++....",
    "....oooooooo....",
    "...oooooooooo...",
    "..oooooooooooo..",
    "................",
    "................",
};

// Teksturer til hver farve og briktype: pieceTextures[farve][type]
Texture2D pieceTextures[2][7];

// Er pixel (x, y) en del af figuren?
bool isFilled(const char* art[16], int x, int y) {
    if (x < 0 || x >= 16 || y < 0 || y >= 16) return false;
    return art[y][x] != '.';
}

Texture2D makePieceTexture(const char* art[16], Color side) {
    RColor fill    = (side == WHITE) ? RColor{ 245, 245, 240, 255 } : RColor{ 55, 55, 60, 255 };
    RColor detail  = (side == WHITE) ? RColor{ 20, 20, 20, 255 }    : RColor{ 190, 190, 190, 255 };
    RColor outline = { 15, 15, 15, 255 };

    Image img = GenImageColor(16, 16, RColor{ 0, 0, 0, 0 });
    for (int y = 0; y < 16; y++) {
        for (int x = 0; x < 16; x++) {
            char c = art[y][x];
            if (c == 'o') {
                ImageDrawPixel(&img, x, y, fill);
            } else if (c == '+') {
                ImageDrawPixel(&img, x, y, detail);
            } else if (isFilled(art, x - 1, y) || isFilled(art, x + 1, y) ||
                       isFilled(art, x, y - 1) || isFilled(art, x, y + 1)) {
                // Tom pixel ved siden af figuren bliver til omrids
                ImageDrawPixel(&img, x, y, outline);
            }
        }
    }
    Texture2D texture = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);  // skarpe pixels når de skaleres op
    return texture;
}

// Skal kaldes efter InitWindow()
void loadPieceTextures() {
    for (int c = 0; c < 2; c++) {
        Color side = (c == 0) ? WHITE : BLACK;
        pieceTextures[c][PAWN]   = makePieceTexture(PAWN_ART, side);
        pieceTextures[c][KNIGHT] = makePieceTexture(KNIGHT_ART, side);
        pieceTextures[c][BISHOP] = makePieceTexture(BISHOP_ART, side);
        pieceTextures[c][ROOK]   = makePieceTexture(ROOK_ART, side);
        pieceTextures[c][QUEEN]  = makePieceTexture(QUEEN_ART, side);
        pieceTextures[c][KING]   = makePieceTexture(KING_ART, side);
    }
}

void unloadPieceTextures() {
    for (int c = 0; c < 2; c++) {
        for (int t = PAWN; t <= KING; t++) UnloadTexture(pieceTextures[c][t]);
    }
}

// Tegner en brik centreret om (cx, cy) med bredde og højde size
void drawPiece(Piece p, int cx, int cy, int size) {
    Texture2D texture = pieceTextures[p.color][p.type];
    Rectangle source = { 0, 0, 16, 16 };
    Rectangle dest = { (float)(cx - size / 2), (float)(cy - size / 2), (float)size, (float)size };
    DrawTexturePro(texture, source, dest, Vector2{ 0, 0 }, 0, RColor{ 255, 255, 255, 255 });
}

void drawBoard(const Game& g) {
    for (int sq = 0; sq < 64; sq++) {
        int x = squareX(sq);
        int y = squareY(sq);
        bool light = (fileOf(sq) + rankOf(sq)) % 2 == 1;
        DrawRectangle(x, y, SQ, SQ, light ? COL_LIGHT : COL_DARK);

        // Koordinater i kanten af brættet
        if (fileOf(sq) == 0) {
            char label[2] = { char('1' + rankOf(sq)), 0 };
            DrawText(label, x + 3, y + 3, 14, light ? COL_DARK : COL_LIGHT);
        }
        if (rankOf(sq) == 0) {
            char label[2] = { char('a' + fileOf(sq)), 0 };
            DrawText(label, x + SQ - 11, y + SQ - 16, 14, light ? COL_DARK : COL_LIGHT);
        }
    }

    // Sidste træk i gult
    if (!g.moveList.empty()) {
        const Move& last = g.moveList.back();
        DrawRectangle(squareX(last.from), squareY(last.from), SQ, SQ, COL_LAST_MOVE);
        DrawRectangle(squareX(last.to), squareY(last.to), SQ, SQ, COL_LAST_MOVE);
    }

    // Kongen i rødt når den står i skak
    Color toMove = g.board.sideToMove();
    if (g.board.isInCheck(toMove)) {
        for (int sq = 0; sq < 64; sq++) {
            Piece p = g.board.at(sq);
            if (p.type == KING && p.color == toMove) {
                DrawRectangle(squareX(sq), squareY(sq), SQ, SQ, COL_CHECK);
            }
        }
    }

    // Valgt felt
    if (g.selected >= 0) {
        DrawRectangle(squareX(g.selected), squareY(g.selected), SQ, SQ, COL_SELECTED);
    }

    // Brikkerne
    for (int sq = 0; sq < 64; sq++) {
        Piece p = g.board.at(sq);
        if (p.type != NONE) drawPiece(p, squareX(sq) + SQ / 2, squareY(sq) + SQ / 2, 64);
    }

    // Prikker på den valgte briks målfelter
    if (g.selected >= 0 && !g.promoting) {
        for (const Move& m : g.legal) {
            if (m.from != g.selected) continue;
            if (m.promotion != NONE && m.promotion != QUEEN) continue;  // én prik per felt
            DrawCircle(squareX(m.to) + SQ / 2, squareY(m.to) + SQ / 2, 12, COL_DOT);
        }
    }
}

void drawPromotionBox(const Game& g) {
    if (!g.promoting) return;
    Color c = g.board.sideToMove();
    for (int i = 0; i < 4; i++) {
        int bx = promoBoxX(g.promoMove.to, i);
        int by = promoBoxY(g.promoMove.to, i);
        DrawRectangle(bx, by, SQ / 2, SQ / 2, COL_LIGHT);
        DrawRectangleLines(bx, by, SQ / 2, SQ / 2, COL_BLACK);
        Piece p;
        p.type = PROMO_PIECES[i];
        p.color = c;
        drawPiece(p, bx + SQ / 4, by + SQ / 4, 32);
    }
}

void drawEvalBar(const Game& g) {
    // Hvid andel af baren (hvid nedefra, sort ovenfra)
    double white = 0.5;
    std::string label;
    if (g.result == WHITE_WINS) {
        white = 1.0;
        label = "M";
    } else if (g.result == BLACK_WINS) {
        white = 0.0;
        label = "M";
    } else if (g.result != ONGOING) {
        white = 0.5;
        label = "0.00";
    } else {
        int e = g.eval;
        if (e > 1000) e = 1000;
        if (e < -1000) e = -1000;
        white = 0.5 + e / 2000.0;

        if (std::abs(g.eval) > MATE_SCORE - 1000) {
            label = "M";
        } else {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%+.2f", g.eval / 100.0);
            label = buf;
        }
    }

    int whiteHeight = (int)(white * BAR_H);
    DrawRectangle(BAR_X, BAR_Y, BAR_W, BAR_H - whiteHeight, COL_BLACK);
    DrawRectangle(BAR_X, BAR_Y + BAR_H - whiteHeight, BAR_W, whiteHeight, COL_WHITE);
    DrawRectangleLines(BAR_X, BAR_Y, BAR_W, BAR_H, COL_GRAY);

    // Tallet over baren
    drawCenteredText(label.c_str(), BAR_X + BAR_W / 2, BAR_Y / 2, 16, COL_TEXT);
}

std::string statusText(const Game& g) {
    std::string mode = g.vsAI ? "Mod AI" : "1v1";
    std::string side = (g.board.sideToMove() == WHITE) ? "Hvid" : "Sort";
    switch (g.result) {
        case WHITE_WINS:       return "Skakmat - Hvid vinder (R for ny)";
        case BLACK_WINS:       return "Skakmat - Sort vinder (R for ny)";
        case DRAW_STALEMATE:   return "Remis - pat (R for ny)";
        case DRAW_FIFTY_MOVES: return "Remis - 50-træksreglen (R for ny)";
        case DRAW_REPETITION:  return "Remis - trefoldig gentagelse (R for ny)";
        case DRAW_MATERIAL:    return "Remis - utilstrækkeligt materiale (R for ny)";
        default: break;
    }
    if (g.board.isInCheck(g.board.sideToMove())) return mode + " - Skak! " + side + " i træk";
    return mode + " - " + side + " i træk";
}

void drawMenu() {
    drawCenteredText("Skak", WINDOW_W / 2, 180, 60, COL_TEXT);
    DrawText("1  =  1v1 (to spillere ved samme skærm)", 170, 300, 20, COL_TEXT);
    DrawText("2  =  Mod AI, du spiller hvid", 170, 340, 20, COL_TEXT);
    DrawText("3  =  Mod AI, du spiller sort", 170, 380, 20, COL_TEXT);
    DrawText("Under spillet:  U = fortryd,  R = tilbage til menuen", 170, 470, 16, COL_GRAY);
}

// ---------- Hovedløkke ----------

int main(int argc, char** argv) {
    std::srand((unsigned)std::time(nullptr));

    Game g;
    g.startFEN = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";
    if (argc >= 2) g.startFEN = argv[1];
    g.board.loadFEN(g.startFEN);

    SetTraceLogLevel(LOG_WARNING);
    InitWindow(WINDOW_W, WINDOW_H, "Skak");
    SetTargetFPS(60);
    loadPieceTextures();

    while (!WindowShouldClose()) {
        // --- Input ---
        if (g.inMenu) {
            if (IsKeyPressed(KEY_ONE)   || IsKeyPressed(KEY_KP_1)) startGame(g, false, WHITE);
            if (IsKeyPressed(KEY_TWO)   || IsKeyPressed(KEY_KP_2)) startGame(g, true, WHITE);
            if (IsKeyPressed(KEY_THREE) || IsKeyPressed(KEY_KP_3)) startGame(g, true, BLACK);
        } else {
            if (IsKeyPressed(KEY_R)) {
                g.inMenu = true;
                g.board.loadFEN(g.startFEN);
                g.moveList.clear();
            }
            if (IsKeyPressed(KEY_U)) undo(g);

            // Klik ignoreres når det er AI'ens tur eller spillet er slut
            bool humanTurn = !isAITurn(g) && g.result == ONGOING;
            if (humanTurn && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                Vector2 mouse = GetMousePosition();
                handleClick(g, (int)mouse.x, (int)mouse.y);
            }
        }

        // --- Tegning ---
        BeginDrawing();
        ClearBackground(COL_BACKGROUND);
        if (g.inMenu) {
            drawMenu();
        } else {
            drawEvalBar(g);
            drawBoard(g);
            drawPromotionBox(g);
            DrawText(statusText(g).c_str(), STATUS_X, STATUS_Y, STATUS_SIZE, COL_TEXT);
        }
        EndDrawing();

        // --- AI-tur ---
        // Frame'en ovenfor er allerede vist (så spillerens træk ses), og først
        // nu regner AI'en. Vinduet fryser mens bestMove() kører.
        if (isAITurn(g)) playAIMove(g);
    }

    unloadPieceTextures();
    CloseWindow();
    return 0;
}
