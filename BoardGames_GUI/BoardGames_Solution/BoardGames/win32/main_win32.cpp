// ============================================================================
//  Board Game Hub - native Windows GUI (Win32 + GDI+), dark theme, no extra libraries.
//
//  This file knows nothing about individual games: everything comes from IGame /
//  allGames() (see GameFactory.cpp), so new games show up in the menu automatically.
//
//  Screens:  Menu  ->  Setup (names + Human / Smart AI / Random)  ->  Game
//  Extras :  hover fades, piece pop-in, falling discs, scoreboard, smooth menu scroll,
//            dark title bar, DPI scaling.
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
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "IGame.h"

using namespace Gdiplus;

// ----------------------------------------------------------------- helpers
static float S = 1.0f;                                   // DPI scale
static float sc(float v) { return v * S; }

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
static COLORREF CR(unsigned rgb) { return RGB((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255); }
static Color mix(unsigned a, unsigned b, float t, BYTE alpha = 255) {
    auto ch = [&](int sh) { return (BYTE)(((a >> sh) & 255) * (1 - t) + ((b >> sh) & 255) * t); };
    return Color(alpha, ch(16), ch(8), ch(0));
}
static unsigned shade(unsigned c, float f) {            // f<1 darker, f>1 lighter
    auto ch = [&](int sh) { int v = (int)(((c >> sh) & 255) * f); return (unsigned)std::min(255, std::max(0, v)); };
    return (ch(16) << 16) | (ch(8) << 8) | ch(0);
}

static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float easeOutCubic(float t) { t = 1 - clamp01(t); return 1 - t * t * t; }
static float easeOutBack(float t) { t = clamp01(t); const float c1 = 1.70158f, c3 = c1 + 1; float u = t - 1; return 1 + c3 * u * u * u + c1 * u * u; }
static float easeOutBounce(float t) {
    t = clamp01(t);
    const float n1 = 7.5625f, d1 = 2.75f;
    if (t < 1 / d1) return n1 * t * t;
    if (t < 2 / d1) { t -= 1.5f / d1; return n1 * t * t + 0.75f; }
    if (t < 2.5f / d1) { t -= 2.25f / d1; return n1 * t * t + 0.9375f; }
    t -= 2.625f / d1; return n1 * t * t + 0.984375f;
}
static ULONGLONG nowMs() { return GetTickCount64(); }

// ----------------------------------------------------------------- palette (dark theme)
namespace col {
const unsigned BG0 = 0x0a0e19, BG1 = 0x131a2c, PANEL = 0x131a2d, CARD = 0x18203a, CARD_HI = 0x222d4e, BORDER = 0x2a3558,
               FIELD = 0x0d1322, TEXT = 0xeaeefb, MUTED = 0x8e99ba, DIM = 0x566184,
               ACCENT = 0x7c5cff, ACCENT2 = 0x4f8cff, GOLD = 0xfacc15, GREEN = 0x34d399, RED = 0xfb7185,
               TILE = 0x18203a, TILE_HI = 0x26325a, MARK_X = 0x38bdf8, MARK_O = 0xf472b6;
}

// ----------------------------------------------------------------- drawing primitives
struct FontCache {
    std::unique_ptr<FontFamily> ff;
    std::map<int, std::unique_ptr<Font>> m;
    Font* get(float px, bool bold) {
        if (!ff) ff.reset(new FontFamily(L"Segoe UI"));
        int key = (int)(px * 4) * 2 + (bold ? 1 : 0);
        auto it = m.find(key);
        if (it != m.end()) return it->second.get();
        Font* f = new Font(ff.get(), px, bold ? FontStyleBold : FontStyleRegular, UnitPixel);
        m[key].reset(f);
        return f;
    }
    void clear() { m.clear(); ff.reset(); }
} gFonts;

static void roundPath(GraphicsPath& p, RectF r, float rad) {
    rad = std::min(rad, std::min(r.Width, r.Height) / 2);
    float d = rad * 2;
    if (d <= 0.5f) { p.AddRectangle(r); return; }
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
static void fillRoundGrad(Graphics& g, RectF r, float rad, Color top, Color bottom) {
    if (r.Height < 1 || r.Width < 1) return;
    GraphicsPath p; roundPath(p, r, rad);
    LinearGradientBrush b(PointF(r.X, r.Y), PointF(r.X, r.GetBottom()), top, bottom);
    g.FillPath(&b, &p);
}
static void strokeRound(Graphics& g, RectF r, float rad, Color c, float w = 1.0f) {
    GraphicsPath p; roundPath(p, r, rad);
    Pen pen(c, w); g.DrawPath(&pen, &p);
}
static void glow(Graphics& g, RectF r, float rad, unsigned rgb, float strength) {
    if (strength <= 0.01f) return;
    for (int i = 6; i >= 1; --i) {
        float e = sc(2.2f) * i;
        fillRound(g, RectF(r.X - e, r.Y - e, r.Width + 2 * e, r.Height + 2 * e), rad + e, C(rgb, (BYTE)(9 * strength)));
    }
}
static void text(Graphics& g, const std::string& s, RectF r, float px, bool bold, Color c,
                 StringAlignment h = StringAlignmentNear, StringAlignment v = StringAlignmentNear,
                 bool ellipsis = false, bool wrap = true) {
    if (s.empty()) return;
    Font* f = gFonts.get(px, bold);
    StringFormat sf; sf.SetAlignment(h); sf.SetLineAlignment(v);
    if (!wrap) sf.SetFormatFlags(StringFormatFlagsNoWrap);
    sf.SetTrimming(ellipsis ? StringTrimmingEllipsisCharacter : StringTrimmingNone);
    SolidBrush b(c);
    std::wstring w = W(s);
    g.DrawString(w.c_str(), -1, f, r, &sf, &b);
}
static float textWidth(Graphics& g, const std::string& s, float px, bool bold) {
    Font* f = gFonts.get(px, bold);
    RectF box;
    std::wstring w = W(s);
    g.MeasureString(w.c_str(), -1, f, PointF(0, 0), StringFormat::GenericTypographic(), &box);
    return box.Width;
}
static void pill(Graphics& g, RectF r, const std::string& label, unsigned rgb, float px = 11) {   // small tag
    fillRound(g, r, r.Height / 2, C(rgb, 40));
    text(g, label, r, px, true, C(rgb), StringAlignmentCenter, StringAlignmentCenter, false, false);
}

// ----------------------------------------------------------------- app state
enum class Screen { Menu, Setup, Game };
enum HitKind { H_CARD = 1, H_EXIT, H_BACK, H_RESTART, H_PAL, H_START, H_SETUPBACK, H_TYPE };
struct Hit { RectF r; int kind; int arg; };

static const PType kTypeOrder[3] = { PType::Human, PType::SmartAI, PType::Random };
static const char* kTypeName[3] = { "Human", "Smart AI", "Random" };
enum { ID_TIMER_AI = 1, ID_TIMER_ANIM = 2 };

struct App {
    HWND hwnd = nullptr;
    HWND edit[2] = {};
    HFONT uiFont = nullptr;
    HBRUSH editBrush = nullptr;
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
    int W = 1180, H = 760;
    // animation / presentation state
    bool animating = false;
    ULONGLONG screenAt = 0;
    std::unordered_map<int, float> hov;
    float scroll = 0, scrollTarget = 0, maxScroll = 0;
    std::vector<std::string> prev;           // last seen cell texts
    std::vector<ULONGLONG> stamp;            // when a cell last got a piece
    std::vector<char> last;                  // cell was changed by the latest move
    int wins[2] = { 0, 0 }, draws = 0;
    bool counted = false;
} A;

static bool humanTurn() { return A.game && !A.game->isOver() && A.game->playerIsHuman(A.game->currentPlayer()) && !A.aiBusy; }
static bool over(const RectF& r) { return r.Contains((float)A.mx, (float)A.my); }
static void invalidate() { InvalidateRect(A.hwnd, nullptr, FALSE); }

static float hoverAnim(int key, bool target) {
    float& h = A.hov[key];
    float t = target ? 1.f : 0.f, d = t - h;
    if (std::fabs(d) < 0.015f) h = t;
    else { h += d * 0.26f; A.animating = true; }
    return h;
}

static void setScreen(Screen s) { A.screen = s; A.screenAt = nowMs(); }

// ----------------------------------------------------------------- layout
static RectF boardArea() { return RectF(sc(24), sc(92), (float)A.W - sc(24) - sc(344), (float)A.H - sc(92) - sc(24)); }
static RectF panelRect() { return RectF((float)A.W - sc(328), sc(92), sc(304), (float)A.H - sc(92) - sc(24)); }

static RectF boardRect() {
    if (!A.game) return RectF();
    RectF a = boardArea();
    bool discs = A.game->style() == RenderStyle::Discs;
    float extra = discs ? 0.8f : 0.f, pad = sc(18);
    int R = A.game->rows(), Cn = A.game->cols();
    float cell = std::min((a.Width - 2 * pad) / Cn, (a.Height - 2 * pad) / (R + extra));
    float w = cell * Cn, h = cell * (R + extra);
    return RectF(a.X + (a.Width - w) / 2, a.Y + (a.Height - h) / 2 + cell * extra, w, cell * R);
}
static bool cellAt(int px, int py, int& r, int& c) {
    if (!A.game) return false;
    RectF b = boardRect();
    int R = A.game->rows(), Cn = A.game->cols();
    float cell = b.Width / Cn;
    bool discs = A.game->style() == RenderStyle::Discs;
    float top = discs ? b.Y - cell * 0.8f : b.Y;
    if (px < b.X || px >= b.GetRight() || py < top || py >= b.GetBottom()) return false;
    c = (int)((px - b.X) / cell);
    r = (int)((py - b.Y) / cell);
    if (discs && r < 0) r = 0;
    if (r < 0 || r >= R || c < 0 || c >= Cn) return false;
    return !A.game->cellHidden(r, c);
}

struct SetupLayout { RectF card, title, rules, label[2], box[2], seg[2], start, back; };
static SetupLayout setupLayout() {
    SetupLayout L;
    float cw = std::min(sc(740), (float)A.W - sc(40)), x0 = ((float)A.W - cw) / 2, pad = sc(34);
    float top = std::max(sc(30), ((float)A.H - sc(440)) / 2);
    L.card = RectF(x0, top, cw, sc(440));
    L.title = RectF(x0 + pad, top + sc(26), cw - 2 * pad, sc(40));
    L.rules = RectF(x0 + pad, top + sc(72), cw - 2 * pad, sc(44));
    float y = top + sc(132), inner = cw - 2 * pad;
    for (int i = 0; i < 2; ++i) {
        L.label[i] = RectF(x0 + pad + sc(20), y, inner, sc(22));
        L.box[i] = RectF(x0 + pad, y + sc(28), inner * 0.46f, sc(46));
        L.seg[i] = RectF(L.box[i].GetRight() + sc(16), y + sc(28), inner - L.box[i].Width - sc(16), sc(46));
        y += sc(100);
    }
    L.start = RectF(x0 + pad, y + sc(8), sc(200), sc(50));
    L.back = RectF(L.start.GetRight() + sc(14), y + sc(8), sc(120), sc(50));
    return L;
}
static void positionSetupControls() {
    SetupLayout L = setupLayout();
    for (int i = 0; i < 2; ++i) {
        float eh = sc(26);
        MoveWindow(A.edit[i], (int)(L.box[i].X + sc(16)), (int)(L.box[i].Y + (L.box[i].Height - eh) / 2),
                   (int)(L.box[i].Width - sc(32)), (int)eh, TRUE);
    }
}
static void showSetupControls(bool show) {
    for (int i = 0; i < 2; ++i) ShowWindow(A.edit[i], show ? SW_SHOW : SW_HIDE);
}

// ----------------------------------------------------------------- board presentation state
static void syncBoard(bool animate) {
    if (!A.game) return;
    int R = A.game->rows(), Cn = A.game->cols(), n = R * Cn;
    if ((int)A.prev.size() != n) { A.prev.assign(n, ""); A.stamp.assign(n, 0); A.last.assign(n, 0); }
    if (animate) std::fill(A.last.begin(), A.last.end(), 0);
    ULONGLONG t = nowMs();
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < Cn; ++c) {
            int i = r * Cn + c;
            std::string s = A.game->cellHidden(r, c) ? std::string() : A.game->cellText(r, c);
            if (s != A.prev[i]) {
                if (!s.empty()) {
                    A.stamp[i] = animate ? t : 0;
                    if (animate && s != "#") A.last[i] = 1;
                }
                A.prev[i] = s;
            }
        }
}

static void checkOver() {
    if (!A.game || !A.game->isOver() || A.counted) return;
    A.counted = true;
    std::string rt = A.game->resultText();
    if (rt == "Draw!") { ++A.draws; return; }
    for (int i = 0; i < 2; ++i)
        if (rt == A.game->playerName(i) + " wins!") { ++A.wins[i]; return; }
}

// ----------------------------------------------------------------- actions
static void fixPaletteSelection() {
    if (A.game && A.palSel >= 0 && !A.game->paletteEnabled(A.palSel)) A.palSel = -1;
}

static void scheduleAI() {
    KillTimer(A.hwnd, ID_TIMER_AI);
    if (!A.game || A.game->isOver() || A.game->playerIsHuman(A.game->currentPlayer())) { A.aiBusy = false; return; }
    A.aiBusy = true;
    SetTimer(A.hwnd, ID_TIMER_AI, 550, nullptr);
}

static void goMenu() {
    KillTimer(A.hwnd, ID_TIMER_AI);
    A.aiBusy = false;
    A.game.reset();
    showSetupControls(false);
    setScreen(Screen::Menu);
    invalidate();
}

static void openSetup(int idx) {
    const GameInfo& gi = allGames()[idx];
    if (A.setupFor != idx) {
        A.setup = Setup{};
        A.setup.names[0] = "Player 1"; A.setup.names[1] = "Player 2";
        A.setupFor = idx;
        A.wins[0] = A.wins[1] = A.draws = 0;
    }
    A.gameIdx = idx;
    for (int i = 0; i < 2; ++i) {
        SetWindowTextW(A.edit[i], W(A.setup.names[i]).c_str());
        if (A.setup.types[i] == PType::SmartAI && !gi.hasSmartAI) A.setup.types[i] = PType::Random;
    }
    setScreen(Screen::Setup);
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
        }
        if (_stricmp(A.setup.names[0].c_str(), A.setup.names[1].c_str()) == 0) A.setup.names[1] += " (2)";   // names must differ (scoreboard)
        A.wins[0] = A.wins[1] = A.draws = 0;
        showSetupControls(false);
    }
    KillTimer(A.hwnd, ID_TIMER_AI);
    A.game = makeGame(A.gameIdx, A.setup);
    A.palSel = -1;
    A.aiBusy = false;
    A.counted = false;
    A.msg.clear();
    A.prev.clear();
    syncBoard(false);
    setScreen(Screen::Game);
    SetFocus(A.hwnd);
    scheduleAI();
    invalidate();
}

static void afterMove() {
    syncBoard(true);
    checkOver();
    fixPaletteSelection();
    scheduleAI();
}

static void onCell(int r, int c) {
    if (!humanTurn()) return;
    A.msg.clear();
    if (!A.game->humanMove(r, c, A.palSel)) A.msg = A.game->lastError();
    else afterMove();
    invalidate();
}

static void onAITimer() {
    KillTimer(A.hwnd, ID_TIMER_AI);
    if (!A.game || A.screen != Screen::Game) return;
    bool ok = A.game->stepAI();
    A.aiBusy = false;
    if (!ok && !A.game->isOver()) A.msg = "The computer could not find a move.";
    else afterMove();
    invalidate();
}

// ----------------------------------------------------------------- widgets
static void button(Graphics& g, RectF r, const std::string& label, int kind, int arg = 0,
                   int style = 0 /*0 normal 1 primary 2 checked*/, bool enabled = true, float px = 15) {
    float hv = hoverAnim(kind * 1000 + arg, enabled && over(r));
    if (!enabled) {
        fillRound(g, r, sc(10), C(0x151c33));
        text(g, label, r, px, false, C(0x4a5576), StringAlignmentCenter, StringAlignmentCenter, true, false);
        return;
    }
    if (style == 1) {
        glow(g, r, sc(12), col::ACCENT, hv);
        fillRoundGrad(g, r, sc(12), mix(col::ACCENT, 0xa08aff, hv * 0.5f), mix(col::ACCENT2, 0x7aa7ff, hv * 0.5f));
    } else if (style == 2) {
        fillRoundGrad(g, r, sc(10), C(shade(col::ACCENT, 1.05f + 0.1f * hv)), C(shade(col::ACCENT2, 1.0f + 0.1f * hv)));
    } else {
        fillRound(g, r, sc(10), mix(col::CARD, col::CARD_HI, hv));
        strokeRound(g, r, sc(10), mix(col::BORDER, col::ACCENT, hv * 0.8f), 1.2f);
    }
    text(g, label, r, px, style != 0, C(col::TEXT), StringAlignmentCenter, StringAlignmentCenter, true, false);
    A.hits.push_back({ r, kind, arg });
}

static void background(Graphics& g, int w, int h) {
    LinearGradientBrush bg(PointF(0, 0), PointF(0, (float)h), C(col::BG0), C(col::BG1));
    g.FillRectangle(&bg, 0, 0, w, h);
    auto blob = [&](float cx, float cy, float rad, unsigned rgb, BYTE a) {
        GraphicsPath p; p.AddEllipse(cx - rad, cy - rad, rad * 2, rad * 2);
        PathGradientBrush pg(&p);
        pg.SetCenterColor(C(rgb, a));
        Color sur = C(rgb, 0); int n = 1;
        pg.SetSurroundColors(&sur, &n);
        g.FillPath(&pg, &p);
    };
    blob(sc(120), sc(60), sc(520), col::ACCENT, 34);
    blob((float)w - sc(80), (float)h - sc(40), sc(560), col::ACCENT2, 26);
}

// ----------------------------------------------------------------- menu
static void drawMenu(Graphics& g) {
    const auto& games = allGames();
    float x0 = sc(44), gap = sc(18), viewTop = sc(132);
    float viewH = (float)A.H - viewTop;

    // header
    {
        Font* f = gFonts.get(sc(38), true);
        LinearGradientBrush gb(PointF(x0, 0), PointF(x0 + sc(360), 0), C(0xffffff), C(0xb7a6ff));
        std::wstring t = L"Board Game Hub";
        g.DrawString(t.c_str(), -1, f, RectF(x0, sc(26), sc(700), sc(52)), nullptr, &gb);
        text(g, "Pick a game. Play a friend, a random computer, or the smart AI.", RectF(x0, sc(80), sc(800), sc(26)), sc(15), false, C(col::MUTED));
        RectF ex((float)A.W - x0 - sc(96), sc(38), sc(96), sc(40));
        button(g, ex, "Exit", H_EXIT, 0, 0, true, sc(15));
        pill(g, RectF((float)A.W - x0 - sc(96) - sc(100), sc(46), sc(88), sc(24)), std::to_string(games.size()) + " games", col::ACCENT, sc(12));
    }

    int cols = (int)(((float)A.W - 2 * x0 + gap) / (sc(270) + gap));
    cols = std::max(1, std::min(4, cols));
    int rows = ((int)games.size() + cols - 1) / cols;
    float cw = ((float)A.W - 2 * x0 - gap * (cols - 1)) / cols, ch = sc(148);
    float content = rows * ch + (rows - 1) * gap + sc(30);
    A.maxScroll = std::max(0.f, content - viewH);
    A.scrollTarget = std::max(0.f, std::min(A.maxScroll, A.scrollTarget));
    if (std::fabs(A.scrollTarget - A.scroll) > 0.5f) { A.scroll += (A.scrollTarget - A.scroll) * 0.3f; A.animating = true; }
    else A.scroll = A.scrollTarget;

    GraphicsState st = g.Save();
    g.SetClip(RectF(0, viewTop - sc(6), (float)A.W, viewH + sc(6)));
    for (int i = 0; i < (int)games.size(); ++i) {
        RectF r(x0 + (i % cols) * (cw + gap), viewTop + (i / cols) * (ch + gap) - A.scroll, cw, ch);
        if (r.GetBottom() < viewTop - sc(10) || r.Y > (float)A.H) continue;
        const GameInfo& gi = games[i];
        bool inView = (float)A.my >= viewTop;
        float hv = hoverAnim(H_CARD * 1000 + i, inView && over(r));
        RectF d(r.X, r.Y - sc(4) * hv, r.Width, r.Height);                // lift on hover
        glow(g, d, sc(18), gi.accent, hv * 1.4f);
        fillRoundGrad(g, d, sc(18), mix(col::CARD, col::CARD_HI, hv), mix(0x121935, 0x1a2342, hv));
        strokeRound(g, d, sc(18), mix(col::BORDER, gi.accent, 0.15f + hv * 0.85f, (BYTE)(110 + 145 * hv)), 1.4f);

        // badge
        float bs = sc(48);
        RectF bd(d.X + sc(18), d.Y + sc(18), bs, bs);
        {
            GraphicsPath p; roundPath(p, bd, sc(14));
            LinearGradientBrush gb(PointF(bd.X, bd.Y), PointF(bd.GetRight(), bd.GetBottom()), C(shade(gi.accent, 1.1f)), C(shade(gi.accent, 0.62f)));
            g.FillPath(&gb, &p);
        }
        text(g, gi.badge, bd, gi.badge.size() > 2 ? sc(14) : sc(17), true, C(0xffffff), StringAlignmentCenter, StringAlignmentCenter, false, false);
        text(g, gi.title, RectF(bd.GetRight() + sc(14), d.Y + sc(18), d.Width - bs - sc(52), sc(28)), sc(17), true, C(col::TEXT), StringAlignmentNear, StringAlignmentNear, true, false);
        text(g, "2 players", RectF(bd.GetRight() + sc(14), d.Y + sc(46), d.Width - bs - sc(52), sc(20)), sc(12), false, C(col::DIM), StringAlignmentNear, StringAlignmentNear, true, false);
        text(g, gi.rules, RectF(d.X + sc(18), d.Y + sc(78), d.Width - sc(36), d.Height - sc(78) - sc(38)), sc(13), false, C(col::MUTED), StringAlignmentNear, StringAlignmentNear, true);
        if (gi.hasSmartAI) pill(g, RectF(d.X + sc(18), d.GetBottom() - sc(34), sc(74), sc(22)), "Smart AI", col::GREEN);
        pill(g, RectF(d.X + sc(18) + (gi.hasSmartAI ? sc(82) : 0), d.GetBottom() - sc(34), sc(62), sc(22)), "Random", col::MUTED);

        // hit area limited to the visible list
        float top = std::max(r.Y, viewTop), bot = std::min(r.GetBottom(), (float)A.H);
        if (bot > top) A.hits.push_back({ RectF(r.X, top, r.Width, bot - top), H_CARD, i });
    }
    g.Restore(st);
}

// ----------------------------------------------------------------- setup
static void drawSetup(Graphics& g) {
    SetupLayout L = setupLayout();
    const GameInfo& gi = allGames()[A.gameIdx];
    glow(g, L.card, sc(24), gi.accent, 0.8f);
    fillRoundGrad(g, L.card, sc(24), C(0x1a2240), C(0x131a30));
    strokeRound(g, L.card, sc(24), C(col::BORDER), 1.3f);
    // accent strip
    {
        GraphicsPath p; roundPath(p, RectF(L.card.X, L.card.Y, L.card.Width, sc(6)), sc(3));
        SolidBrush b(C(gi.accent)); g.FillPath(&b, &p);
    }
    text(g, gi.title, L.title, sc(28), true, C(col::TEXT), StringAlignmentNear, StringAlignmentNear, true, false);
    text(g, gi.rules, L.rules, sc(15), false, C(col::MUTED));

    const std::string labels[2] = { gi.p1Label, gi.p2Label };
    const unsigned dots[2] = { col::MARK_X, col::MARK_O };
    for (int i = 0; i < 2; ++i) {
        SolidBrush db(C(dots[i]));
        g.FillEllipse(&db, RectF(L.label[i].X - sc(20), L.label[i].Y + sc(6), sc(10), sc(10)));
        text(g, labels[i], L.label[i], sc(15), true, C(col::TEXT));
        // name field background (the native EDIT sits on top of it)
        fillRound(g, L.box[i], sc(12), C(col::FIELD));
        strokeRound(g, L.box[i], sc(12), C(col::BORDER), 1.2f);
        // segmented control: Human | Smart AI | Random
        fillRound(g, L.seg[i], sc(12), C(col::FIELD));
        strokeRound(g, L.seg[i], sc(12), C(col::BORDER), 1.2f);
        std::vector<int> opts;
        for (int t = 0; t < 3; ++t) if (!(kTypeOrder[t] == PType::SmartAI && !gi.hasSmartAI)) opts.push_back(t);
        float in = sc(4), ow = (L.seg[i].Width - 2 * in) / opts.size();
        for (size_t k = 0; k < opts.size(); ++k) {
            int t = opts[k];
            RectF o(L.seg[i].X + in + k * ow, L.seg[i].Y + in, ow, L.seg[i].Height - 2 * in);
            bool sel = A.setup.types[i] == kTypeOrder[t];
            float hv = hoverAnim(H_TYPE * 1000 + i * 3 + t, over(o));
            if (sel) fillRoundGrad(g, o, sc(9), C(col::ACCENT), C(shade(col::ACCENT2, 0.95f)));
            else if (hv > 0.01f) fillRound(g, o, sc(9), C(col::CARD_HI, (BYTE)(255 * hv)));
            text(g, kTypeName[t], o, sc(14), sel, C(sel ? 0xffffff : (hv > 0.3f ? col::TEXT : col::MUTED)), StringAlignmentCenter, StringAlignmentCenter, true, false);
            A.hits.push_back({ o, H_TYPE, i * 3 + t });
        }
    }
    button(g, L.start, "Start game", H_START, 0, 1, true, sc(16));
    button(g, L.back, "Back", H_SETUPBACK, 0, 0, true, sc(15));
}

// ----------------------------------------------------------------- board
static Color symbolColor(const std::string& t, BYTE a = 255) {
    if (t == "X") return C(col::MARK_X, a);
    if (t == "O") return C(col::MARK_O, a);
    if (t == "S") return C(0x34d399, a);
    if (t == "U") return C(0xc084fc, a);
    if (t.size() == 1 && t[0] >= '0' && t[0] <= '9') return ((t[0] - '0') % 2) ? C(col::MARK_X, a) : C(col::MARK_O, a);
    return C(0xeef1ff, a);
}

static void drawMark(Graphics& g, const std::string& t, RectF cr, float s, BYTE a) {
    if (s <= 0.002f || t.empty()) return;
    float w = std::min(cr.Width, cr.Height), cx = cr.X + cr.Width / 2, cy = cr.Y + cr.Height / 2;
    GraphicsState st = g.Save();
    g.TranslateTransform(cx, cy);
    g.ScaleTransform(s, s);
    if (t == "X") {
        Pen p(C(col::MARK_X, a), w * 0.115f);
        p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
        float d = w * 0.25f;
        g.DrawLine(&p, -d, -d, d, d);
        g.DrawLine(&p, d, -d, -d, d);
    } else if (t == "O") {
        Pen p(C(col::MARK_O, a), w * 0.115f);
        float r = w * 0.27f;
        g.DrawEllipse(&p, -r, -r, 2 * r, 2 * r);
    } else {
        text(g, t, RectF(-w / 2, -w / 2, w, w), w * 0.5f, true, symbolColor(t, a), StringAlignmentCenter, StringAlignmentCenter, false, false);
    }
    g.Restore(st);
}

static void drawDisc(Graphics& g, float cx, float cy, float rad, unsigned rgb, BYTE a = 255) {
    RectF e(cx - rad, cy - rad, rad * 2, rad * 2);
    LinearGradientBrush gb(PointF(e.X, e.Y), PointF(e.GetRight(), e.GetBottom()), C(shade(rgb, 1.25f), a), C(shade(rgb, 0.7f), a));
    g.FillEllipse(&gb, e);
    Pen ring(C(shade(rgb, 0.6f), (BYTE)(a * 0.8f)), rad * 0.1f);
    g.DrawEllipse(&ring, RectF(cx - rad * 0.68f, cy - rad * 0.68f, rad * 1.36f, rad * 1.36f));
    SolidBrush sh(C(0xffffff, (BYTE)(a * 0.22f)));
    g.FillEllipse(&sh, RectF(cx - rad * 0.55f, cy - rad * 0.7f, rad * 0.7f, rad * 0.5f));
}

static void drawDiscBoard(Graphics& g) {
    const int R = A.game->rows(), Cn = A.game->cols();
    RectF b = boardRect();
    float cell = b.Width / Cn;
    bool live = humanTurn();
    int hr = -1, hc = -1;
    if (live && !cellAt(A.mx, A.my, hr, hc)) hr = hc = -1;
    ULONGLONG t = nowMs();
    const unsigned RED = 0xef4444, YEL = 0xfacc15;

    float hv = hoverAnim(77000, hc >= 0);
    if (hc >= 0 || hv > 0.01f) {
        static int lastCol = 0; if (hc >= 0) lastCol = hc;
        fillRound(g, RectF(b.X + lastCol * cell, b.Y - cell * 0.8f, cell, b.Height + cell * 0.8f), sc(12), C(0xffffff, (BYTE)(16 * hv)));
        int cur = A.game->currentPlayer();
        float bob = std::sin(t / 220.0f) * cell * 0.03f;
        drawDisc(g, b.X + lastCol * cell + cell / 2, b.Y - cell * 0.4f + bob, cell * 0.34f, cur == 0 ? RED : YEL, (BYTE)(170 * hv));
        A.animating = true;
    }
    // holes' dark backing, then the discs (they fall behind the frame)
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < Cn; ++c) {
            SolidBrush hb(C(0x070b16));
            g.FillEllipse(&hb, RectF(b.X + c * cell + cell * 0.09f, b.Y + r * cell + cell * 0.09f, cell * 0.82f, cell * 0.82f));
        }
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < Cn; ++c) {
            std::string s = A.game->cellText(r, c);
            if (s.empty()) continue;
            int i = r * Cn + c;
            float p = A.stamp[i] ? (float)(t - A.stamp[i]) / 560.f : 1.f;
            float off = 0;
            if (p < 1) { off = -(r + 1.3f) * cell * (1 - easeOutBounce(p)); A.animating = true; }
            drawDisc(g, b.X + c * cell + cell / 2, b.Y + r * cell + cell / 2 + off, cell * 0.37f, s == "X" ? RED : YEL);
            if (A.last[i] && p >= 1) {
                Pen hp(C(0xffffff, 90), sc(2)); g.DrawEllipse(&hp, RectF(b.X + c * cell + cell * 0.2f, b.Y + r * cell + cell * 0.2f, cell * 0.6f, cell * 0.6f));
            }
        }
    // the blue frame with round holes
    GraphicsPath fp; fp.SetFillMode(FillModeAlternate);
    float pad = sc(12);
    roundPath(fp, RectF(b.X - pad, b.Y - pad, b.Width + 2 * pad, b.Height + 2 * pad), sc(22));
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < Cn; ++c)
            fp.AddEllipse(RectF(b.X + c * cell + cell * 0.09f, b.Y + r * cell + cell * 0.09f, cell * 0.82f, cell * 0.82f));
    LinearGradientBrush fb(PointF(b.X, b.Y - pad), PointF(b.X, b.GetBottom() + pad), C(0x2f55d4), C(0x1c3496));
    g.FillPath(&fb, &fp);
    Pen fpn(C(0x5b82ff, 120), sc(1.5f)); g.DrawPath(&fpn, &fp);
}

static void drawBoard(Graphics& g) {
    if (!A.game) return;
    if (A.game->style() == RenderStyle::Discs) { drawDiscBoard(g); return; }

    const int R = A.game->rows(), Cn = A.game->cols();
    RectF b = boardRect();
    float cell = b.Width / Cn;
    bool live = humanTurn();
    int hr = -1, hc = -1;
    if (live && !cellAt(A.mx, A.my, hr, hc)) hr = hc = -1;
    ULONGLONG t = nowMs();

    // board backing (follows the visible cells so pyramid / diamond look right)
    float bp = sc(14);
    fillRoundGrad(g, RectF(b.X - bp, b.Y - bp, b.Width + 2 * bp, b.Height + 2 * bp), sc(22), C(0x121a33), C(0x0e1428));
    strokeRound(g, RectF(b.X - bp, b.Y - bp, b.Width + 2 * bp, b.Height + 2 * bp), sc(22), C(col::BORDER, 160), 1.3f);

    // what a hovering human would place
    std::string ghost;
    if (live) {
        std::string sym = A.game->playerSymbol(A.game->currentPlayer());
        if (A.palSel >= 0) { for (auto& it : A.game->palette()) if (it.value == A.palSel) ghost = it.label; }
        else if (sym == "X" || sym == "O" || sym == "S" || sym == "U") ghost = sym;
    }

    float inset = std::max(sc(3), cell * 0.04f);
    for (int r = 0; r < R; ++r)
        for (int c = 0; c < Cn; ++c) {
            if (A.game->cellHidden(r, c)) continue;
            int i = r * Cn + c;
            RectF cr(b.X + c * cell + inset, b.Y + r * cell + inset, cell - 2 * inset, cell - 2 * inset);
            std::string s = A.game->cellText(r, c);
            float rad = cell * 0.16f;
            if (s == "#") {                                          // obstacle
                fillRound(g, cr, rad, C(0x0b1020));
                Pen p(C(0x3e496e), std::max(sc(2.5f), cell * 0.04f)); p.SetStartCap(LineCapRound); p.SetEndCap(LineCapRound);
                float m = cell * 0.26f;
                g.DrawLine(&p, cr.X + m, cr.Y + m, cr.GetRight() - m, cr.GetBottom() - m);
                g.DrawLine(&p, cr.GetRight() - m, cr.Y + m, cr.X + m, cr.GetBottom() - m);
                continue;
            }
            bool hov = live && r == hr && c == hc && s.empty();
            float hv = hoverAnim(88000 + i, hov);
            fillRoundGrad(g, cr, rad, mix(col::TILE, col::TILE_HI, hv), mix(0x131a31, 0x1d2748, hv));
            if (A.last[i]) strokeRound(g, cr, rad, C(col::ACCENT, 200), sc(2.2f));
            if (!s.empty()) {
                float p = A.stamp[i] ? (float)(t - A.stamp[i]) / 280.f : 1.f;
                if (p < 1) A.animating = true;
                drawMark(g, s, cr, easeOutBack(p), 255);
            } else if (hv > 0.01f && !ghost.empty()) {
                drawMark(g, ghost, cr, 0.92f + 0.08f * hv, (BYTE)(95 * hv));
            }
            if (A.game->cellSelected(r, c)) {
                float pulse = 0.5f + 0.5f * std::sin(t / 160.0f);
                strokeRound(g, RectF(cr.X - sc(1), cr.Y - sc(1), cr.Width + sc(2), cr.Height + sc(2)), rad, C(col::GOLD, (BYTE)(180 + 75 * pulse)), sc(3.5f));
                A.animating = true;
            }
        }
}

// ----------------------------------------------------------------- side panel
static void drawPanel(Graphics& g) {
    RectF p = panelRect();
    fillRoundGrad(g, p, sc(20), C(0x182040), C(0x121a31));
    strokeRound(g, p, sc(20), C(col::BORDER, 200), 1.3f);
    const float pad = sc(18);
    float x = p.X + pad, w = p.Width - 2 * pad, y = p.Y + pad;
    IGame& G = *A.game;
    int cur = G.currentPlayer();
    ULONGLONG t = nowMs();
    const unsigned pc[2] = { col::MARK_X, col::MARK_O };

    // status card
    RectF sr(x, y, w, sc(88));
    if (G.isOver()) {
        float pulse = 0.5f + 0.5f * std::sin(t / 400.0f);
        glow(g, sr, sc(16), col::GOLD, 0.5f + 0.5f * pulse);
        fillRoundGrad(g, sr, sc(16), C(0x3a3010), C(0x241e0b));
        strokeRound(g, sr, sc(16), C(col::GOLD, 210), 1.6f);
        text(g, "GAME OVER", RectF(sr.X + sc(16), sr.Y + sc(12), sr.Width - sc(32), sc(16)), sc(11), true, C(col::GOLD, 170));
        text(g, G.resultText(), RectF(sr.X + sc(16), sr.Y + sc(30), sr.Width - sc(32), sc(50)), sc(22), true, C(col::GOLD), StringAlignmentNear, StringAlignmentNear, true);
        A.animating = true;
    } else {
        fillRound(g, sr, sc(16), C(0x0f162b));
        strokeRound(g, sr, sc(16), C(pc[cur], 150), 1.5f);
        text(g, "NOW PLAYING", RectF(sr.X + sc(16), sr.Y + sc(12), sr.Width - sc(32), sc(16)), sc(11), true, C(col::DIM));
        SolidBrush dot(C(pc[cur]));
        g.FillEllipse(&dot, RectF(sr.X + sc(16), sr.Y + sc(38), sc(12), sc(12)));
        text(g, G.playerName(cur), RectF(sr.X + sc(36), sr.Y + sc(30), sr.Width - sc(52), sc(28)), sc(20), true, C(col::TEXT), StringAlignmentNear, StringAlignmentNear, true, false);
        std::string sub;
        if (A.aiBusy) { sub = "thinking" + std::string((size_t)((t / 320) % 4), '.'); A.animating = true; }
        else sub = G.playerIsHuman(cur) ? "your move" : "computer";
        text(g, sub, RectF(sr.X + sc(36), sr.Y + sc(58), sr.Width - sc(52), sc(20)), sc(13), false, C(A.aiBusy ? col::ACCENT2 : col::MUTED));
    }
    y += sr.Height + sc(12);

    // players + scoreboard
    for (int i = 0; i < 2; ++i) {
        bool active = !G.isOver() && i == cur;
        RectF pr(x, y, w, sc(58));
        fillRound(g, pr, sc(14), C(active ? 0x1d2750 : 0x141b33));
        if (active) strokeRound(g, pr, sc(14), C(col::ACCENT, 200), 1.4f);
        RectF av(pr.X + sc(12), pr.Y + sc(11), sc(36), sc(36));
        fillRoundGrad(g, av, sc(18), C(shade(pc[i], 1.1f)), C(shade(pc[i], 0.62f)));
        std::string sym = G.playerSymbol(i);
        text(g, sym, av, sym.size() > 3 ? sc(8) : sym.size() > 1 ? sc(10) : sc(16), true, C(0xffffff), StringAlignmentCenter, StringAlignmentCenter, false, false);
        text(g, G.playerName(i), RectF(pr.X + sc(58), pr.Y + sc(10), pr.Width - sc(58) - sc(56), sc(22)), sc(15), true, C(active ? col::TEXT : 0xc3cbe6), StringAlignmentNear, StringAlignmentNear, true, false);
        text(g, G.playerIsHuman(i) ? "Human" : "Computer", RectF(pr.X + sc(58), pr.Y + sc(32), pr.Width - sc(58) - sc(56), sc(18)), sc(12), false, C(col::MUTED));
        text(g, std::to_string(A.wins[i]), RectF(pr.GetRight() - sc(60), pr.Y, sc(48), pr.Height), sc(26), true, C(active ? col::TEXT : col::MUTED), StringAlignmentFar, StringAlignmentCenter, false, false);
        y += pr.Height + sc(8);
    }
    text(g, "wins   -   draws: " + std::to_string(A.draws), RectF(x, y - sc(2), w, sc(18)), sc(12), false, C(col::DIM), StringAlignmentCenter);
    y += sc(24);

    std::string inf = G.info();
    if (!inf.empty()) { text(g, inf, RectF(x, y, w, sc(40)), sc(13), true, C(col::GREEN)); y += sc(24); if (inf.size() > 34) y += sc(16); }
    if (!A.msg.empty()) { text(g, A.msg, RectF(x, y, w, sc(40)), sc(13), false, C(col::RED)); y += sc(38); }

    auto items = G.palette();
    if (!items.empty()) {
        int cols = items.size() > 9 ? 7 : 3;
        float gp = sc(5), bw = (w - gp * (cols - 1)) / cols, bh = items.size() > 9 ? sc(32) : sc(40);
        for (size_t i = 0; i < items.size(); ++i) {
            RectF r(x + (i % cols) * (bw + gp), y + (i / cols) * (bh + gp), bw, bh);
            bool en = humanTurn() && G.paletteEnabled(items[i].value);
            button(g, r, items[i].label, H_PAL, items[i].value, A.palSel == items[i].value && en ? 2 : 0, en, sc(15));
        }
        y += ((int)(items.size() + cols - 1) / cols) * (bh + gp) + sc(4);
    }

    float by = p.GetBottom() - pad - sc(48);
    std::string hint = G.hint();
    float hh = by - sc(12) - y;
    if (!hint.empty() && hh > sc(40)) text(g, hint, RectF(x, by - sc(12) - std::min(hh, sc(120)), w, std::min(hh, sc(120))), sc(12.5f), false, C(col::MUTED), StringAlignmentNear, StringAlignmentFar);
    button(g, RectF(x, by, w, sc(48)), G.isOver() ? "Play again" : "Restart", H_RESTART, 0, 1, true, sc(16));
}

static void drawGame(Graphics& g) {
    button(g, RectF(sc(24), sc(22), sc(104), sc(44)), "<  Menu", H_BACK, 0, 0, true, sc(15));
    const GameInfo& gi = allGames()[A.gameIdx];
    text(g, gi.title, RectF(sc(148), sc(16), (float)A.W - sc(500), sc(36)), sc(26), true, C(col::TEXT), StringAlignmentNear, StringAlignmentNear, true, false);
    text(g, gi.rules, RectF(sc(148), sc(52), (float)A.W - sc(500), sc(24)), sc(13), false, C(col::MUTED), StringAlignmentNear, StringAlignmentNear, true, false);
    drawBoard(g);
    drawPanel(g);
}

// ----------------------------------------------------------------- paint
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
        g.SetPixelOffsetMode(PixelOffsetModeHalf);
        g.SetCompositingQuality(CompositingQualityHighQuality);
        g.SetTextRenderingHint(TextRenderingHintAntiAlias);
        A.animating = false;
        A.hits.clear();
        background(g, w, h);
        switch (A.screen) {
        case Screen::Menu:  drawMenu(g); break;
        case Screen::Setup: drawSetup(g); break;
        case Screen::Game:  if (A.game) drawGame(g); break;
        }
        float f = (float)(nowMs() - A.screenAt) / 240.f;                     // screen fade-in
        if (f < 1) {
            SolidBrush veil(C(col::BG0, (BYTE)(255 * (1 - easeOutCubic(f)))));
            g.FillRectangle(&veil, 0, 0, w, h);
            A.animating = true;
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
        case H_TYPE:      A.setup.types[it->arg / 3] = kTypeOrder[it->arg % 3]; invalidate(); break;
        case H_PAL:       A.palSel = it->arg; A.msg.clear(); invalidate(); break;
        }
        return;
    }
    int r, c;
    if (A.screen == Screen::Game && cellAt(x, y, r, c)) onCell(r, c);
}

static void applyDarkTitleBar(HWND hwnd) {
    HMODULE dwm = LoadLibraryW(L"dwmapi.dll");
    if (!dwm) return;
    typedef HRESULT(WINAPI* SetAttr)(HWND, DWORD, LPCVOID, DWORD);
    SetAttr f = (SetAttr)GetProcAddress(dwm, "DwmSetWindowAttribute");
    if (f) {
        BOOL dark = TRUE;
        f(hwnd, 20, &dark, sizeof dark);                 // immersive dark mode (Win10 20H1+/11)
        f(hwnd, 19, &dark, sizeof dark);                 // older builds
        COLORREF cap = CR(col::BG0), txt = CR(col::TEXT), bor = CR(col::BORDER);
        f(hwnd, 35, &cap, sizeof cap);                   // caption colour (Win11)
        f(hwnd, 36, &txt, sizeof txt);
        f(hwnd, 34, &bor, sizeof bor);
    }
    FreeLibrary(dwm);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        A.hwnd = hwnd;
        A.screenAt = nowMs();
        applyDarkTitleBar(hwnd);
        A.uiFont = CreateFontW(-(int)sc(18), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        A.editBrush = CreateSolidBrush(CR(col::FIELD));
        for (int i = 0; i < 2; ++i) {
            A.edit[i] = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL,
                                        0, 0, 100, 30, hwnd, nullptr, nullptr, nullptr);
            SendMessageW(A.edit[i], WM_SETFONT, (WPARAM)A.uiFont, TRUE);
            SendMessageW(A.edit[i], EM_SETLIMITTEXT, 24, 0);
        }
        SetTimer(hwnd, ID_TIMER_ANIM, 16, nullptr);
        return 0;
    }
    case WM_CTLCOLOREDIT: {
        HDC dc = (HDC)wp;
        SetTextColor(dc, CR(col::TEXT));
        SetBkColor(dc, CR(col::FIELD));
        return (LRESULT)A.editBrush;
    }
    case WM_SIZE:
        A.W = LOWORD(lp); A.H = HIWORD(lp);
        if (A.screen == Screen::Setup) positionSetupControls();
        invalidate();
        return 0;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize = { (LONG)sc(940), (LONG)sc(680) };
        return 0;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
        paint(hdc);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&tme);
        A.mx = (short)LOWORD(lp); A.my = (short)HIWORD(lp);
        invalidate();
        return 0;
    }
    case WM_MOUSELEAVE: A.mx = A.my = -1; invalidate(); return 0;
    case WM_MOUSEWHEEL:
        if (A.screen == Screen::Menu) {
            A.scrollTarget -= (float)GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA * sc(70);
            A.scrollTarget = std::max(0.f, std::min(A.maxScroll, A.scrollTarget));
            invalidate();
        }
        return 0;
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
    case WM_LBUTTONDOWN: SetFocus(hwnd); onClick((short)LOWORD(lp), (short)HIWORD(lp)); return 0;
    case WM_KEYDOWN:
        if (wp == VK_ESCAPE && A.screen != Screen::Menu) goMenu();
        return 0;
    case WM_TIMER:
        if (wp == ID_TIMER_AI) onAITimer();
        else if (wp == ID_TIMER_ANIM && A.animating) invalidate();
        return 0;
    case WM_CHAR:
        if (A.screen == Screen::Game && A.game && humanTurn() && wp < 128) {          // type a letter / digit to pick it
            char ch = (char)toupper((int)wp);
            for (auto& it : A.game->palette())
                if (it.label.size() == 1 && it.label[0] == ch && A.game->paletteEnabled(it.value)) { A.palSel = it.value; A.msg.clear(); invalidate(); }
        }
        return 0;
    case WM_DESTROY:
        KillTimer(hwnd, ID_TIMER_ANIM);
        PostQuitMessage(0);
        return 0;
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
    for (int i = 0; i < 6; ++i) {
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
    {
        HDC sdc = GetDC(nullptr);
        S = (float)GetDeviceCaps(sdc, LOGPIXELSX) / 96.0f;
        ReleaseDC(nullptr, sdc);
        if (S < 1.0f) S = 1.0f;
    }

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
                                CW_USEDEFAULT, CW_USEDEFAULT, (int)sc(1220), (int)sc(800), nullptr, nullptr, hInst, nullptr);
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    A.game.reset();
    A.hov.clear();
    gFonts.clear();
    if (A.uiFont) DeleteObject(A.uiFont);
    if (A.editBrush) DeleteObject(A.editBrush);
    GdiplusShutdown(token);
    return (int)m.wParam;
}
