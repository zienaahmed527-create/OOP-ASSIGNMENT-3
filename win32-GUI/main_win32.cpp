// ============================================================================
//  Board Game Hub - native Windows GUI (Win32 API + GDI+), no extra libraries.
//
//  This file knows nothing about individual games. Everything it shows comes
//  from IGame / allGames() (see GameFactory.cpp), so new games appear in the
//  menu automatically.
//
//  Screens:  Menu  ->  Setup (names + Human / Smart AI / Random Computer)  ->  Game
// ============================================================================
#define NOMINMAX
#include <windows.h>
#include <objidl.h>   // GDI+ needs PROPID
#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "IGame.h"

using namespace Gdiplus;

// ----------------------------------------------------------------- helpers
static std::wstring W(const std::string& s) {
    if (s.empty()) return L"";
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
static std::string U(const std::wstring& w) {
    if (w.empty()) return "";
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, nullptr, nullptr);
    return s;
}
static Color C(unsigned rgb, BYTE a = 255) { return Color(a, (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255); }

static void roundPath(GraphicsPath& p, RectF r, float rad) {
    float d = rad * 2;
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
}
static void fillRound(Graphics& g, RectF r, float rad, Color c) {
    GraphicsPath p; roundPath(p, r, rad);
    SolidBrush b(c); g.FillPath(&b, &p);
}
static void text(Graphics& g, const std::string& s, RectF r, float px, bool bold, Color c,
                 StringAlignment h = StringAlignmentNear, StringAlignment v = StringAlignmentNear) {
    FontFamily ff(L"Segoe UI");
    Font f(&ff, px, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
    StringFormat sf; sf.SetAlignment(h); sf.SetLineAlignment(v);
    SolidBrush b(c);
    std::wstring w = W(s);
    g.DrawString(w.c_str(), -1, &f, r, &sf, &b);
}

// ----------------------------------------------------------------- palette
namespace col {
const unsigned BG = 0x121a30, PANEL = 0x18223f, CARD = 0x26335a, CARD_HOVER = 0x31427a, CARD_BORDER = 0x33437a,
               TEXT = 0xe8ecf6, MUTED = 0x93a0c0, PRIMARY = 0x3d6df0, GOLD = 0xffd54f, GREEN = 0xa5d6a7, RED = 0xff8a80,
               TILE = 0x1f2a48, TILE_HOVER = 0x2f3d66;
}

// ----------------------------------------------------------------- app state
enum class Screen { Menu, Setup, Game };
enum HitKind { H_CARD, H_EXIT, H_BACK, H_RESTART, H_PAL, H_START, H_SETUPBACK };
struct Hit { RectF r; int kind; int arg; };

static const PType kTypeOrder[3] = { PType::Human, PType::SmartAI, PType::Random };
static const wchar_t* kTypeName[3] = { L"Human", L"Smart AI", L"Random Computer" };
enum { ID_TIMER_AI = 1 };

struct App {
    HWND hwnd = nullptr;
    HWND edit[2] = {}, combo[2] = {};
    HFONT uiFont = nullptr;
    Screen screen = Screen::Menu;
    int gameIdx = 0;
    int setupFor = -1;
    Setup setup;
    std::unique_ptr<IGame> game;
    int palSel = -1;
    bool aiBusy = false;
    std::string msg;
    std::vector<Hit> hits;
    int mx = -1, my = -1;
    int W = 1000, H = 640;
} A;

static bool humanTurn() { return A.game && !A.game->isOver() && A.game->playerIsHuman(A.game->currentPlayer()) && !A.aiBusy; }

// ----------------------------------------------------------------- layout
static RectF boardArea() { return RectF(16, 64, (float)A.W - 16 - 332, (float)A.H - 64 - 16); }
static RectF panelRect() { return RectF((float)A.W - 316, 64, 300, (float)A.H - 64 - 16); }

static RectF boardRect() {
    if (!A.game) return RectF();
    RectF a = boardArea();
    float cell = min(a.Width / A.game->cols(), a.Height / A.game->rows());
    float w = cell * A.game->cols(), h = cell * A.game->rows();
    return RectF(a.X + (a.Width - w) / 2, a.Y + (a.Height - h) / 2, w, h);
}
static bool cellAt(int px, int py, int& r, int& c) {
    if (!A.game) return false;
    RectF b = boardRect();
    if (!b.Contains((float)px, (float)py)) return false;
    float cell = b.Width / A.game->cols();
    c = (int)((px - b.X) / cell);
    r = (int)((py - b.Y) / cell);
    return r >= 0 && r < A.game->rows() && c >= 0 && c < A.game->cols();
}

struct SetupLayout { float x0, w; RectF title, rules, lbl[2], edit[2], combo[2], start, back; };
static SetupLayout setupLayout() {
    SetupLayout L;
    L.w = min(640.0f, (float)A.W - 40);
    L.x0 = ((float)A.W - L.w) / 2;
    L.title = RectF(L.x0, 50, L.w, 40);
    L.rules = RectF(L.x0, 94, L.w, 44);
    float y = 160;
    for (int i = 0; i < 2; ++i) {
        L.lbl[i] = RectF(L.x0, y, L.w, 24);
        L.edit[i] = RectF(L.x0, y + 28, L.w - 230, 32);
        L.combo[i] = RectF(L.x0 + L.w - 220, y + 28, 220, 32);
        y += 90;
    }
    L.start = RectF(L.x0, y + 20, 170, 42);
    L.back = RectF(L.x0 + 186, y + 20, 120, 42);
    return L;
}
static void positionSetupControls() {
    SetupLayout L = setupLayout();
    for (int i = 0; i < 2; ++i) {
        MoveWindow(A.edit[i], (int)L.edit[i].X, (int)L.edit[i].Y, (int)L.edit[i].Width, (int)L.edit[i].Height, TRUE);
        MoveWindow(A.combo[i], (int)L.combo[i].X, (int)L.combo[i].Y, (int)L.combo[i].Width, 200, TRUE);
    }
}
static void showSetupControls(bool show) {
    for (int i = 0; i < 2; ++i) {
        ShowWindow(A.edit[i], show ? SW_SHOW : SW_HIDE);
        ShowWindow(A.combo[i], show ? SW_SHOW : SW_HIDE);
    }
}

// ----------------------------------------------------------------- actions
static void invalidate() { InvalidateRect(A.hwnd, nullptr, FALSE); }

static void fixPaletteSelection() {
    if (A.game && A.palSel >= 0 && !A.game->paletteEnabled(A.palSel)) A.palSel = -1;
}

static void scheduleAI() {
    KillTimer(A.hwnd, ID_TIMER_AI);
    if (!A.game || A.game->isOver() || A.game->playerIsHuman(A.game->currentPlayer())) { A.aiBusy = false; return; }
    A.aiBusy = true;
    SetTimer(A.hwnd, ID_TIMER_AI, 450, nullptr);
}

static void goMenu() {
    KillTimer(A.hwnd, ID_TIMER_AI);
    A.aiBusy = false;
    A.game.reset();
    showSetupControls(false);
    A.screen = Screen::Menu;
    invalidate();
}

static void openSetup(int idx) {
    const GameInfo& gi = allGames()[idx];
    if (A.setupFor != idx) {
        A.setup = Setup{};
        A.setup.names[0] = "Player 1"; A.setup.names[1] = "Player 2";
        A.setupFor = idx;
    }
    A.gameIdx = idx;
    for (int i = 0; i < 2; ++i) {
        SetWindowTextW(A.edit[i], W(A.setup.names[i]).c_str());
        SendMessageW(A.combo[i], CB_RESETCONTENT, 0, 0);
        int sel = 0, n = 0;
        for (int t = 0; t < 3; ++t) {
            if (kTypeOrder[t] == PType::SmartAI && !gi.hasSmartAI) continue;   // game has no smart AI
            SendMessageW(A.combo[i], CB_ADDSTRING, 0, (LPARAM)kTypeName[t]);
            SendMessageW(A.combo[i], CB_SETITEMDATA, n, (LPARAM)t);
            if (kTypeOrder[t] == A.setup.types[i]) sel = n;
            ++n;
        }
        SendMessageW(A.combo[i], CB_SETCURSEL, sel, 0);
    }
    A.screen = Screen::Setup;
    positionSetupControls();
    showSetupControls(true);
    invalidate();
}

static void startGame() {
    if (A.screen == Screen::Setup) {                       // read the setup form
        for (int i = 0; i < 2; ++i) {
            wchar_t buf[128] = {};
            GetWindowTextW(A.edit[i], buf, 127);
            std::string n = U(buf);
            while (!n.empty() && n.back() == ' ') n.pop_back();
            while (!n.empty() && n.front() == ' ') n.erase(n.begin());
            A.setup.names[i] = n.empty() ? "Player " + std::to_string(i + 1) : n;
            int sel = (int)SendMessageW(A.combo[i], CB_GETCURSEL, 0, 0);
            int t = (int)SendMessageW(A.combo[i], CB_GETITEMDATA, sel < 0 ? 0 : sel, 0);
            A.setup.types[i] = kTypeOrder[t];
        }
        showSetupControls(false);
    }
    KillTimer(A.hwnd, ID_TIMER_AI);
    A.game = makeGame(A.gameIdx, A.setup);
    A.palSel = -1;
    A.aiBusy = false;
    A.msg.clear();
    A.screen = Screen::Game;
    SetFocus(A.hwnd);
    scheduleAI();
    invalidate();
}

static void onCell(int r, int c) {
    if (!humanTurn()) return;
    A.msg.clear();
    if (!A.game->humanMove(r, c, A.palSel)) A.msg = A.game->lastError();
    else { fixPaletteSelection(); scheduleAI(); }
    invalidate();
}

static void onAITimer() {
    KillTimer(A.hwnd, ID_TIMER_AI);
    if (!A.game || A.screen != Screen::Game) return;
    bool ok = A.game->stepAI();
    A.aiBusy = false;
    if (!ok && !A.game->isOver()) A.msg = "The computer could not find a move.";
    else { fixPaletteSelection(); scheduleAI(); }
    invalidate();
}

// ----------------------------------------------------------------- drawing
static bool over(const RectF& r) { return r.Contains((float)A.mx, (float)A.my); }

static void button(Graphics& g, RectF r, const std::string& label, int kind, int arg = 0,
                   bool primary = false, bool checked = false, bool enabled = true, float px = 15) {
    bool hov = enabled && over(r);
    Color fill = checked ? C(col::PRIMARY) : primary ? C(hov ? 0x5a84ff : col::PRIMARY) : C(hov ? col::CARD_HOVER : col::CARD);
    if (!enabled) fill = C(0x1a2340);
    fillRound(g, r, 8, fill);
    text(g, label, r, px, primary || checked, enabled ? C(col::TEXT) : C(0x5c6788), StringAlignmentCenter, StringAlignmentCenter);
    if (enabled) A.hits.push_back({ r, kind, arg });
}

static void drawMenu(Graphics& g) {
    text(g, "Board Game Hub", RectF(40, 28, 700, 44), 32, true, C(col::TEXT));
    text(g, "Pick a game. Play against a friend, a random computer or the smart AI.", RectF(40, 74, 900, 24), 15, false, C(col::MUTED));

    const auto& games = allGames();
    int n = (int)games.size() + 1;                                  // +1 = Exit card
    int cols = std::max(2, std::min(4, A.W / 320));
    int rows = (n + cols - 1) / cols;
    float gap = 14, x0 = 40, y0 = 120;
    float cw = ((float)A.W - 2 * x0 - gap * (cols - 1)) / cols;
    float ch = std::min(150.0f, ((float)A.H - y0 - 30 - gap * (rows - 1)) / rows);
    for (int i = 0; i < n; ++i) {
        RectF r(x0 + (i % cols) * (cw + gap), y0 + (i / cols) * (ch + gap), cw, ch);
        bool hov = over(r);
        fillRound(g, r, 12, C(hov ? col::CARD_HOVER : col::CARD));
        if (i < (int)games.size()) {
            text(g, games[i].title, RectF(r.X + 18, r.Y + 16, r.Width - 36, 28), 18, true, C(col::TEXT));
            text(g, games[i].rules, RectF(r.X + 18, r.Y + 50, r.Width - 36, r.Height - 56), 14, false, C(col::MUTED));
            A.hits.push_back({ r, H_CARD, i });
        } else {
            text(g, "Exit", r, 18, true, C(col::TEXT), StringAlignmentCenter, StringAlignmentCenter);
            A.hits.push_back({ r, H_EXIT, 0 });
        }
    }
}

static void drawSetup(Graphics& g) {
    SetupLayout L = setupLayout();
    const GameInfo& gi = allGames()[A.gameIdx];
    text(g, gi.title, L.title, 28, true, C(col::TEXT));
    text(g, gi.rules, L.rules, 15, false, C(col::MUTED));
    const std::string labels[2] = { gi.p1Label, gi.p2Label };
    for (int i = 0; i < 2; ++i) {
        text(g, labels[i] + " - name and type", L.lbl[i], 14, true, C(col::TEXT));
    }
    button(g, L.start, "Start game", H_START, 0, true);
    button(g, L.back, "< Back", H_SETUPBACK);
}

static Color symbolColor(const std::string& t) {
    if (t == "X") return C(0x4fc3f7);
    if (t == "O") return C(0xffb74d);
    if (t == "S") return C(0x81c784);
    if (t == "U") return C(0xce93d8);
    if (t.size() == 1 && t[0] >= '0' && t[0] <= '9') return ((t[0] - '0') % 2) ? C(0x4fc3f7) : C(0xffb74d);
    return C(0xeceff1);
}

static void drawBoard(Graphics& g) {
    if (!A.game) return;
    const int R = A.game->rows(), Cn = A.game->cols();
    RectF b = boardRect();
    float cell = b.Width / Cn;
    bool live = humanTurn();
    int hr = -1, hc = -1;
    if (live && !cellAt(A.mx, A.my, hr, hc)) hr = hc = -1;

    if (A.game->style() == RenderStyle::Discs) {
        fillRound(g, RectF(b.X - 8, b.Y - 8, b.Width + 16, b.Height + 16), 16, C(0x1e4fa3));
        if (live && hc >= 0) fillRound(g, RectF(b.X + hc * cell, b.Y, cell, b.Height), 10, C(0xffffff, 28));
        for (int r = 0; r < R; ++r)
            for (int c = 0; c < Cn; ++c) {
                RectF cr(b.X + c * cell + cell * .09f, b.Y + r * cell + cell * .09f, cell * .82f, cell * .82f);
                std::string t = A.game->cellText(r, c);
                Color fill = C(0x0f1b33);
                if (t == "X") fill = C(0xe53935); else if (t == "O") fill = C(0xfdd835);
                SolidBrush br(fill); g.FillEllipse(&br, cr);
                if (!t.empty()) {
                    SolidBrush sh(C(0xffffff, 45));
                    g.FillEllipse(&sh, RectF(cr.X + cell * .12f, cr.Y + cell * .12f, cr.Width * .42f, cr.Height * .42f));
                }
            }
        return;
    }

    for (int r = 0; r < R; ++r)
        for (int c = 0; c < Cn; ++c) {
            RectF cr(b.X + c * cell + 3, b.Y + r * cell + 3, cell - 6, cell - 6);
            std::string t = A.game->cellText(r, c);
            if (t == "#") {                                         // obstacle
                fillRound(g, cr, 10, C(0x37474f));
                Pen p(C(0x78909c), 3);
                float m = cell * .22f;
                g.DrawLine(&p, cr.X + m, cr.Y + m, cr.GetRight() - m, cr.GetBottom() - m);
                g.DrawLine(&p, cr.GetRight() - m, cr.Y + m, cr.X + m, cr.GetBottom() - m);
                continue;
            }
            bool hov = live && r == hr && c == hc && t.empty();
            fillRound(g, cr, 10, C(hov ? col::TILE_HOVER : col::TILE));
            if (!t.empty()) text(g, t, cr, cell * 0.5f, true, symbolColor(t), StringAlignmentCenter, StringAlignmentCenter);
        }
}

static void drawPanel(Graphics& g) {
    RectF p = panelRect();
    fillRound(g, p, 12, C(col::PANEL));
    const float pad = 16;
    float x = p.X + pad, w = p.Width - 2 * pad, y = p.Y + pad;
    IGame& G = *A.game;
    int cur = G.currentPlayer();

    std::string head; Color hc = C(col::TEXT);
    if (G.isOver()) { head = G.resultText(); hc = C(col::GOLD); }
    else head = G.playerName(cur) + (A.aiBusy ? " is thinking..." : "'s turn");
    text(g, head, RectF(x, y, w, 56), 20, true, hc);
    y += 60;

    for (int i = 0; i < 2; ++i) {
        bool active = !G.isOver() && i == cur;
        std::string kind = G.playerIsHuman(i) ? "human" : "computer";
        text(g, active ? ">" : " ", RectF(x, y, 16, 22), 14, true, C(col::GOLD));
        text(g, G.playerName(i) + "  (" + G.playerSymbol(i) + ", " + kind + ")", RectF(x + 16, y, w - 16, 22), 14, active, active ? C(col::TEXT) : C(col::MUTED));
        y += 24;
    }
    y += 8;
    std::string inf = G.info();
    if (!inf.empty()) { text(g, inf, RectF(x, y, w, 22), 14, true, C(col::GREEN)); y += 26; }
    if (!A.msg.empty()) { text(g, A.msg, RectF(x, y, w, 40), 14, false, C(col::RED)); y += 40; }

    auto items = G.palette();
    if (!items.empty()) {
        int cols = items.size() > 9 ? 7 : 3;
        float gap = 4, bw = (w - gap * (cols - 1)) / cols, bh = 32;
        for (size_t i = 0; i < items.size(); ++i) {
            RectF r(x + (i % cols) * (bw + gap), y + 6 + (i / cols) * (bh + gap), bw, bh);
            bool en = humanTurn() && G.paletteEnabled(items[i].value);
            button(g, r, items[i].label, H_PAL, items[i].value, false, A.palSel == items[i].value && en, en, 15);
        }
    }

    float by = p.GetBottom() - pad - 42;
    button(g, RectF(x, by, w, 42), G.isOver() ? "Play again" : "Restart", H_RESTART, 0, true);
    text(g, G.hint(), RectF(x, by - 110, w, 102), 13, false, C(col::MUTED), StringAlignmentNear, StringAlignmentFar);
}

static void drawGame(Graphics& g) {
    button(g, RectF(16, 14, 90, 36), "< Menu", H_BACK);
    text(g, allGames()[A.gameIdx].title, RectF(120, 12, 700, 40), 24, true, C(col::TEXT), StringAlignmentNear, StringAlignmentCenter);
    drawBoard(g);
    drawPanel(g);
}

static void paint(HDC hdc) {
    RECT rc; GetClientRect(A.hwnd, &rc);
    int w = rc.right, h = rc.bottom;
    if (w <= 0 || h <= 0) return;
    HDC mem = CreateCompatibleDC(hdc);
    HBITMAP bmp = CreateCompatibleBitmap(hdc, w, h);
    HGDIOBJ old = SelectObject(mem, bmp);
    {
        Graphics g(mem);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        SolidBrush bg(C(col::BG));
        g.FillRectangle(&bg, 0, 0, w, h);
        A.hits.clear();
        switch (A.screen) {
        case Screen::Menu:  drawMenu(g); break;
        case Screen::Setup: drawSetup(g); break;
        case Screen::Game:  drawGame(g); break;
        }
    }
    BitBlt(hdc, 0, 0, w, h, mem, 0, 0, SRCCOPY);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
}

// ----------------------------------------------------------------- window proc
static void onClick(int x, int y) {
    for (auto it = A.hits.rbegin(); it != A.hits.rend(); ++it) {
        if (!it->r.Contains((float)x, (float)y)) continue;
        switch (it->kind) {
        case H_CARD:      openSetup(it->arg); break;
        case H_EXIT:      DestroyWindow(A.hwnd); break;
        case H_BACK:      goMenu(); break;
        case H_SETUPBACK: goMenu(); break;
        case H_START:     startGame(); break;
        case H_RESTART:   startGame(); break;
        case H_PAL:       A.palSel = it->arg; A.msg.clear(); invalidate(); break;
        }
        return;
    }
    int r, c;
    if (A.screen == Screen::Game && cellAt(x, y, r, c)) onCell(r, c);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        A.hwnd = hwnd;
        A.uiFont = CreateFontW(-17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        for (int i = 0; i < 2; ++i) {
            A.edit[i] = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
                                        0, 0, 100, 30, hwnd, nullptr, nullptr, nullptr);
            A.combo[i] = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST,
                                         0, 0, 100, 200, hwnd, nullptr, nullptr, nullptr);
            SendMessageW(A.edit[i], WM_SETFONT, (WPARAM)A.uiFont, TRUE);
            SendMessageW(A.combo[i], WM_SETFONT, (WPARAM)A.uiFont, TRUE);
            SendMessageW(A.edit[i], EM_SETLIMITTEXT, 30, 0);
        }
        return 0;
    }
    case WM_SIZE:
        A.W = LOWORD(lp); A.H = HIWORD(lp);
        if (A.screen == Screen::Setup) positionSetupControls();
        invalidate();
        return 0;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = { 820, 560 };
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
        paint(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
    {
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        A.mx = (short)LOWORD(lp); A.my = (short)HIWORD(lp);
        invalidate();
        return 0;
    }
    case WM_MOUSELEAVE: A.mx = A.my = -1; invalidate(); return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            bool hand = false;
            for (auto& h : A.hits) if (h.r.Contains((float)A.mx, (float)A.my)) hand = true;
            int r, c;
            if (A.screen == Screen::Game && humanTurn() && cellAt(A.mx, A.my, r, c)) hand = true;
            SetCursor(LoadCursor(nullptr, hand ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;
    case WM_LBUTTONDOWN: onClick((short)LOWORD(lp), (short)HIWORD(lp)); return 0;
    case WM_TIMER: if (wp == ID_TIMER_AI) onAITimer(); return 0;
    case WM_CHAR:
        if (A.screen == Screen::Game && A.game && humanTurn() && wp < 128) {          // type a letter / digit to pick it
            char ch = (char)toupper((int)wp);
            for (auto& it : A.game->palette())
                if (it.label.size() == 1 && it.label[0] == ch && A.game->paletteEnabled(it.value)) { A.palSel = it.value; A.msg.clear(); invalidate(); }
        }
        return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ----------------------------------------------------------------- entry point
static void fixWorkingDirectory() {
    // Word Tic-Tac-Toe loads "dic.txt" from the working directory.
    // Look next to the exe and a few folders above it (Visual Studio puts the exe in x64\Debug).
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring dir = path;
    for (int i = 0; i < 5; ++i) {
        size_t p = dir.find_last_of(L"\\/");
        if (p == std::wstring::npos) return;
        dir = dir.substr(0, p);
        if (GetFileAttributesW((dir + L"\\dic.txt").c_str()) != INVALID_FILE_ATTRIBUTES) {
            SetCurrentDirectoryW(dir.c_str());
            return;
        }
    }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    SetProcessDPIAware();
    fixWorkingDirectory();

    GdiplusStartupInput gsi; ULONG_PTR token;
    GdiplusStartup(&token, &gsi, nullptr);

    WNDCLASSEXW wc = { sizeof(wc) };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.lpszClassName = L"BoardGameHubWnd";
    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Board Game Hub", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                                CW_USEDEFAULT, CW_USEDEFAULT, 1060, 700, nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    A.game.reset();
    GdiplusShutdown(token);
    return (int)m.wParam;
}
