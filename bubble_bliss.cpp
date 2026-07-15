#define _USE_MATH_DEFINES
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <gdiplus.h>
#include <dwmapi.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm>

#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "dwmapi.lib")

using namespace Gdiplus;

constexpr int WIDTH = 900;
constexpr int HEIGHT = 680;
constexpr int MAX_BUBBLES = 50;
constexpr int FRAME_MS = 15;

static const Color BUBBLE_COLORS[] = {
    Color(200, 0, 191, 255),
    Color(190, 127, 255, 212),
    Color(180, 255, 105, 180),
    Color(185, 255, 215, 0),
    Color(175, 0, 250, 154),
    Color(170, 221, 160, 221),
    Color(190, 135, 206, 235),
    Color(180, 255, 160, 122),
    Color(175, 152, 251, 152),
    Color(185, 255, 107, 157),
    Color(190, 72, 209, 204),
    Color(180, 255, 182, 193),
    Color(170, 176, 224, 230),
    Color(185, 255, 255, 102),
    Color(175, 173, 216, 230),
    Color(190, 100, 200, 255),
    Color(180, 255, 140, 200),
    Color(185, 200, 255, 100),
};
constexpr int NUM_COLORS = sizeof(BUBBLE_COLORS) / sizeof(BUBBLE_COLORS[0]);

static float frand() { return (float)rand() / (float)RAND_MAX; }
static float frand_range(float a, float b) { return a + frand() * (b - a); }

static void AddRoundRectPath(GraphicsPath& p, RectF r, float rad) {
    float d = rad * 2.0f;
    p.AddArc(r.X, r.Y, d, d, 180.0f, 90.0f);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270.0f, 90.0f);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0.0f, 90.0f);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90.0f, 90.0f);
    p.CloseFigure();
}

static void FillEllipseGrad(Graphics& g, float cx, float cy, float rx, float ry,
    Color centerCol, Color surroundCol, float cxOff, float cyOff)
{
    GraphicsPath gp;
    gp.AddEllipse(cx - rx, cy - ry, 2.0f * rx, 2.0f * ry);
    PathGradientBrush pb(&gp);
    pb.SetCenterColor(centerCol);
    INT scnt = 1;
    pb.SetSurroundColors(&surroundCol, &scnt);
    pb.SetCenterPoint(PointF(cx + cxOff, cy + cyOff));
    g.FillEllipse(&pb, cx - rx, cy - ry, 2.0f * rx, 2.0f * ry);
}

// --- Frutiger Aero floating leaf ---
struct Leaf {
    float x, y, size, angle, rotSpeed, swayPhase, swayAmp;
    Color color;
    bool dead;

    Leaf() {
        x = frand_range(-50.0f, WIDTH + 50.0f);
        y = frand_range(-50.0f, HEIGHT + 50.0f);
        size = frand_range(15.0f, 40.0f);
        angle = frand_range(0, 2.0f * (float)M_PI);
        rotSpeed = frand_range(-1.0f, 1.0f);
        swayPhase = frand_range(0, 2.0f * (float)M_PI);
        swayAmp = frand_range(5.0f, 20.0f);
        BYTE g = (BYTE)(int)(160 + frand_range(0, 80));
        color = Color((BYTE)(int)(100 + frand_range(0, 60)), 80, g, 60);
        dead = false;
    }

    void update(float dt) {
        y += frand_range(8.0f, 20.0f) * dt;
        x += sinf(swayPhase) * swayAmp * dt;
        angle += rotSpeed * dt;
        swayPhase += dt * 1.5f;
        if (y > HEIGHT + 60) dead = true;
    }

    void draw(Graphics& g) const {
        GraphicsPath lp;
        float hw = size * 0.5f, hh = size * 0.2f;
        lp.AddBezier(0.0f, 0.0f, hw, -hh, hw*0.5f, -hh*0.3f, 0.0f, 0.0f);
        lp.AddBezier(0.0f, 0.0f, hw*0.5f, hh*0.3f, hw, hh, 0.0f, 0.0f);

        Matrix m;
        m.Translate(x, y);
        m.Rotate(angle * 180.0f / (float)M_PI);
        lp.Transform(&m);

        SolidBrush lb(color);
        g.FillPath(&lb, &lp);
        Pen lp2(Color((BYTE)(color.GetA() + 40), 60, 140, 40), 0.8f);
        g.DrawPath(&lp2, &lp);
    }
};

// --- Water ripple ---
static void drawWaterRipple(Graphics& g, int w, int h, float time) {
    int baseY = h - 40;
    for (int layer = 0; layer < 5; layer++) {
        float amp = 8.0f + layer * 4.0f;
        float freq = 0.015f + layer * 0.003f;
        float speed = 2.0f + layer * 0.5f;
        BYTE alpha = (BYTE)(int)(20 + layer * 8);

        PointF* pts = new PointF[w + 2];
        pts[0] = PointF(0, (REAL)h);
        for (int x = 0; x <= w; x++) {
            float yy = baseY + layer * 10.0f
                + sinf(x * freq + time * speed + layer * 1.2f) * amp
                + sinf(x * freq * 2.3f + time * speed * 0.7f + layer * 0.5f) * amp * 0.4f;
            pts[x + 1] = PointF((REAL)x, yy);
        }
        pts[w + 1] = PointF((REAL)w, (REAL)h);

        GraphicsPath rp;
        rp.AddPolygon(pts, w + 2);
        delete[] pts;

        SolidBrush rb(Color(alpha, 180, 230, 250));
        g.FillPath(&rb, &rp);
    }
}

// --- Glass reflection overlay ---
static void drawGlassOverlay(Graphics& g, int w, int h, float time) {
    LinearGradientBrush glass(PointF(0,0), PointF((REAL)w,(REAL)h),
        Color(0, 255, 255, 255), Color(0, 255, 255, 255));
    // Simple diagonal glass sweep
    float cx = w * fmod(time * 0.2f, 1.2f) - 50;
    PointF pts[] = {
        PointF(cx - 30, 0), PointF(cx + 30, 0),
        PointF(cx + 80, (REAL)h), PointF(cx + 20, (REAL)h)
    };
    GraphicsPath gp;
    gp.AddPolygon(pts, 4);
    SolidBrush gb(Color(25, 255, 255, 255));
    g.FillPath(&gb, &gp);
}

struct Bubble {
    float x, y, radius;
    float vy, vx;
    float baseX, phase;
    Color color;
    int alpha;
    float highlightPhase;
    float sheenPhase;

    Bubble() {
        radius = frand_range(20.0f, 70.0f);
        x = frand_range(radius, WIDTH - radius);
        y = HEIGHT + radius + frand_range(0.0f, 150.0f);
        baseX = x;
        phase = frand_range(0.0f, 2.0f * (float)M_PI);
        vy = -frand_range(20.0f, 60.0f);
        vx = 0;
        int ci = rand() % NUM_COLORS;
        color = BUBBLE_COLORS[ci];
        alpha = 0;
        highlightPhase = frand_range(0.0f, 2.0f * (float)M_PI);
        sheenPhase = frand_range(0.0f, 2.0f * (float)M_PI);
    }

    void update(float dt) {
        alpha = min(alpha + 4, 210);
        phase += dt * 0.8f;
        baseX += sinf(phase - dt * 0.8f) * 15.0f * 0.02f;
        x = baseX + sinf(phase) * 15.0f;
        y += vy * dt;
        highlightPhase += dt * 0.5f;
        sheenPhase += dt * 0.3f;
    }

    bool isOffscreen() const { return y + radius < -50.0f; }
    bool contains(float px, float py) const {
        float dx = px - x, dy = py - y;
        return dx*dx + dy*dy <= radius*radius;
    }
};

struct Particle {
    float x, y, vx, vy, radius;
    Color color;
    int alpha;
    float life;

    Particle(float x, float y, Color c, float r) {
        this->x = x; this->y = y; this->color = c; this->radius = r;
        float ang = frand_range(0, 2.0f * (float)M_PI);
        float spd = frand_range(60, 220);
        vx = cosf(ang) * spd; vy = sinf(ang) * spd;
        alpha = 230; life = 1.0f;
    }

    void update(float dt) {
        x += vx * dt; y += vy * dt;
        vy += 150.0f * dt;
        alpha = max(0, alpha - (int)(450 * dt));
        life -= dt * 1.4f;
        radius *= (1.0f - dt * 0.6f);
        if (radius < 1.0f) radius = 1.0f;
    }

    bool isDead() const { return alpha <= 0 || life <= 0; }
};

struct LightRay {
    float x, width, speed, alpha;
    BYTE r, g, b;
    LightRay() {
        x = frand_range(-100.0f, WIDTH + 100.0f);
        width = frand_range(40.0f, 120.0f);
        speed = frand_range(10.0f, 30.0f);
        alpha = frand_range(0.04f, 0.12f);
        int t = rand() % 4;
        switch (t) {
            case 0: r=255; g=255; b=255; break;
            case 1: r=255; g=230; b=200; break;
            case 2: r=220; g=235; b=255; break;
            case 3: r=255; g=220; b=240; break;
        }
    }
    void update(float dt) {
        x += speed * dt;
        if (x > WIDTH + 200) x = -width - 80;
    }
};

static std::vector<Bubble> bubbles;
static std::vector<Particle> particles;
static std::vector<LightRay> lightRays;
static std::vector<Leaf> leaves;
static int spawnTimer = 0;
static int leafSpawnTimer = 0;
static int frameCount = 0;

HICON CreateBubbleIcon(int size) {
    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;
    HDC hdc = GetDC(nullptr);
    HBITMAP hColor = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, hdc);
    if (!hColor) return nullptr;
    memset(bits, 0, (size_t)size * size * 4);

    Bitmap bmp(hColor, nullptr);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeHighQuality);
    float r = size / 2.0f - 2.0f;
    float cx = size / 2.0f, cy = size / 2.0f;

    FillEllipseGrad(g, cx, cy, r, r,
        Color(255, 255, 255, 255), Color(200, 100, 200, 255), -r*0.2f, -r*0.2f);

    float hl = r * 0.55f;
    FillEllipseGrad(g, cx - r*0.35f, cy - r*0.4f, hl*0.5f, hl*0.25f,
        Color(220, 255, 255, 255), Color(0, 255, 255, 255), hl*0.15f, hl*0.1f);

    Pen op(Color(120, 255, 255, 255), 1.0f);
    g.DrawEllipse(&op, cx - r, cy - r, 2.0f*r, 2.0f*r);

    int maskRow = ((size + 31) / 32) * 4;
    std::vector<BYTE> maskData((size_t)maskRow * size, 0xFF);
    HBITMAP hMask = CreateBitmap(size, size, 1, 1, maskData.data());

    ICONINFO ii = {};
    ii.fIcon = TRUE;
    ii.hbmColor = hColor;
    ii.hbmMask = hMask;
    HICON hIcon = CreateIconIndirect(&ii);

    DeleteObject(hMask);
    DeleteObject(hColor);
    return hIcon;
}

HCURSOR CreateBubbleCursor() {
    int s = 32;
    Bitmap bmp(s, s, PixelFormat32bppARGB);
    Graphics g(&bmp);
    g.SetSmoothingMode(SmoothingModeHighQuality);
    float r = 8.0f, cx = 12.0f, cy = 12.0f;

    FillEllipseGrad(g, cx, cy, r, r,
        Color(190, 255, 255, 255), Color(70, 0, 191, 255), -r*0.3f, -r*0.3f);

    float hl = r * 0.5f;
    FillEllipseGrad(g, cx - r*0.3f, cy - r*0.4f, hl*0.5f, hl*0.25f,
        Color(180, 255, 255, 255), Color(0, 255, 255, 255), hl*0.15f, hl*0.1f);

    ICONINFO ii = {};
    ii.fIcon = FALSE;
    ii.xHotspot = 8;
    ii.yHotspot = 8;
    HICON hTmp = nullptr;
    bmp.GetHICON(&hTmp);
    if (!hTmp) return LoadCursor(nullptr, IDC_ARROW);
    GetIconInfo(hTmp, &ii);
    DestroyIcon(hTmp);
    HCURSOR hCur = CreateIconIndirect(&ii);
    if (ii.hbmMask) DeleteObject(ii.hbmMask);
    if (ii.hbmColor) DeleteObject(ii.hbmColor);
    return hCur ? hCur : LoadCursor(nullptr, IDC_ARROW);
}

void drawBackground(Graphics& g, int w, int h, float time) {
    Color top(230, 210, 235, 250);
    Color bot(220, 70, 140, 165);
    LinearGradientBrush bg(PointF(0,0), PointF(0,(REAL)h), top, bot);
    g.FillRectangle(&bg, 0, 0, w, h);

    for (auto& lr : lightRays) {
        Color lc((BYTE)(lr.alpha * 255.0f), lr.r, lr.g, lr.b);
        PointF pts[] = {
            PointF(lr.x, 0),
            PointF(lr.x + lr.width * 0.4f, 0),
            PointF(lr.x + lr.width * 1.3f, (REAL)h),
            PointF(lr.x + lr.width * 0.3f, (REAL)h)
        };
        GraphicsPath rp;
        rp.AddPolygon(pts, 4);
        SolidBrush rayBrush(lc);
        g.FillPath(&rayBrush, &rp);
    }

    drawWaterRipple(g, w, h, time);
}

void drawBubble(Graphics& g, const Bubble& b) {
    float r = b.radius, cx = b.x, cy = b.y;
    int a = b.alpha;
    float t = b.sheenPhase;

    Color glowCol(b.color.GetR(), b.color.GetG(), b.color.GetB());
    glowCol = Color((BYTE)(a*0.12f), glowCol.GetR(), glowCol.GetG(), glowCol.GetB());
    SolidBrush glowBrush(glowCol);
    g.FillEllipse(&glowBrush, cx - r - 8, cy - r - 8, 2*r + 16, 2*r + 16);

    Color fillCol(b.color.GetR(), b.color.GetG(), b.color.GetB());
    fillCol = Color((BYTE)(a*0.35f), fillCol.GetR(), fillCol.GetG(), fillCol.GetB());
    SolidBrush fillBrush(fillCol);
    g.FillEllipse(&fillBrush, cx - r, cy - r, 2*r, 2*r);

    FillEllipseGrad(g, cx, cy, r, r,
        Color((BYTE)(a*0.9f), 255, 255, 255),
        Color((BYTE)(a*0.65f), b.color.GetR(), b.color.GetG(), b.color.GetB()),
        -r*0.25f, -r*0.25f);

    float hOffX = sinf(t) * 2.0f;
    float hOffY = cosf(t * 0.7f) * 1.5f;
    float hlw = r * 0.75f, hlh = r * 0.38f;
    FillEllipseGrad(g, cx - r*0.3f + hOffX, cy - r*0.4f + hOffY, hlw*0.5f, hlh*0.5f,
        Color((BYTE)(a*0.9f), 255, 255, 255), Color(0, 255, 255, 255),
        hlw*0.15f, hlh*0.15f);

    Color sheenCol1(Color((BYTE)(a*0.3f), (BYTE)(200+55*sinf(t)), (BYTE)(200+55*cosf(t*1.3f)), 255));
    float sw = r * 0.5f, sh = r * 0.08f;
    FillEllipseGrad(g, cx + r*0.1f, cy - r*0.55f, sw, sh,
        sheenCol1, Color(0, sheenCol1.GetR(), sheenCol1.GetG(), sheenCol1.GetB()),
        sw*0.2f, 0);

    float s2 = r * 0.15f;
    FillEllipseGrad(g, cx + r*0.25f, cy - r*0.65f, s2, s2*0.35f,
        Color((BYTE)(a*0.75f), 255, 255, 255), Color(0, 255, 255, 255),
        s2*0.2f, s2*0.1f);

    Pen rimPen(Color((BYTE)(a*0.3f), 255, 255, 255), 1.2f);
    g.DrawEllipse(&rimPen, cx - r, cy - r, 2*r, 2*r);
}

void drawParticles(Graphics& g, const std::vector<Particle>& particles) {
    for (auto& p : particles) {
        Color c(p.alpha, p.color.GetR(), p.color.GetG(), p.color.GetB());
        SolidBrush b(c);
        g.FillEllipse(&b, p.x - p.radius, p.y - p.radius, 2.0f*p.radius, 2.0f*p.radius);
    }
}

void drawSparkles(Graphics& g, int w, int h, float time) {
    for (int i = 0; i < 12; i++) {
        float sx = (float)((i * 137 + 50) % w);
        float sy = (float)(((i * 251 + 30 + i * 73) % h));
        float sz = 2.0f + sinf(time * 1.5f + i * 1.7f) * 1.8f;
        BYTE sa = (BYTE)(int)(50 + sinf(time * 2.0f + i * 2.3f) * 45);

        float off = i * 0.8f;
        float px = sx + sinf(time * 0.5f + i) * 20.0f;
        float py = sy + cosf(time * 0.7f + i * 0.5f) * 15.0f;

        GraphicsPath sp;
        float s2 = max(sz * 2.0f, 4.0f);
        sp.AddEllipse(px - s2, py - 0.8f, s2 * 2, 1.6f);
        sp.AddEllipse(px - 0.8f, py - s2, 1.6f, s2 * 2);

        PathGradientBrush sb(&sp);
        sb.SetCenterColor(Color(sa, 255, 255, 255));
        Color ssur[] = {Color(0, 255, 255, 255)};
        INT ssc = 1;
        sb.SetSurroundColors(ssur, &ssc);
        g.FillPath(&sb, &sp);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        SetTimer(hwnd, 1, FRAME_MS, nullptr);
        break;
    }
    case WM_LBUTTONDOWN: {
        float mx = (float)(short)LOWORD(lp), my = (float)(short)HIWORD(lp);
        for (int i = (int)bubbles.size() - 1; i >= 0; i--) {
            if (bubbles[i].contains(mx, my)) {
                for (int j = 0; j < 25; j++)
                    particles.emplace_back(mx, my, bubbles[i].color, frand_range(2, 9));
                bubbles.erase(bubbles.begin() + i);
                break;
            }
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        break;
    }
    case WM_TIMER: {
        float dt = FRAME_MS / 1000.0f;
        spawnTimer += FRAME_MS;
        if (spawnTimer > 400 && (int)bubbles.size() < MAX_BUBBLES) {
            bubbles.emplace_back();
            spawnTimer = 0;
        }
        leafSpawnTimer += FRAME_MS;
        if (leafSpawnTimer > 2000 && (int)leaves.size() < 12) {
            leaves.emplace_back();
            leafSpawnTimer = 0;
        }
        for (auto& b : bubbles) b.update(dt);
        bubbles.erase(std::remove_if(bubbles.begin(), bubbles.end(),
            [](const Bubble& b) { return b.isOffscreen(); }), bubbles.end());
        for (auto& p : particles) p.update(dt);
        particles.erase(std::remove_if(particles.begin(), particles.end(),
            [](const Particle& p) { return p.isDead(); }), particles.end());
        for (auto& lr : lightRays) lr.update(dt);
        for (auto& l : leaves) l.update(dt);
        leaves.erase(std::remove_if(leaves.begin(), leaves.end(),
            [](const Leaf& l) { return l.dead; }), leaves.end());
        frameCount++;
        InvalidateRect(hwnd, nullptr, FALSE);
        break;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBM = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HBITMAP oldBM = (HBITMAP)SelectObject(memDC, memBM);
        Graphics g(memDC);
        g.SetSmoothingMode(SmoothingModeHighQuality);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);

        float time = frameCount * FRAME_MS / 1000.0f;

        drawBackground(g, rc.right, rc.bottom, time);

        for (auto& l : leaves) l.draw(g);

        drawSparkles(g, rc.right, rc.bottom, time);

        for (auto& b : bubbles) drawBubble(g, b);
        drawParticles(g, particles);

        drawGlassOverlay(g, rc.right, rc.bottom, time);

        BitBlt(hdc, 0, 0, rc.right, rc.bottom, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBM);
        DeleteObject(memBM);
        DeleteDC(memDC);
        EndPaint(hwnd, &ps);
        break;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_DESTROY:
        KillTimer(hwnd, 1);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
    srand((unsigned int)time(nullptr));
    for (int i = 0; i < 8; i++) lightRays.emplace_back();
    for (int i = 0; i < 4; i++) leaves.emplace_back();
    for (int i = 0; i < 8; i++) bubbles.emplace_back();

    GdiplusStartupInput gsi;
    ULONG_PTR gToken;
    GdiplusStartup(&gToken, &gsi, nullptr);

    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.lpszClassName = L"BubbleBlissClass";
    wc.hCursor = CreateBubbleCursor();
    wc.hIcon = CreateBubbleIcon(32);
    wc.hIconSm = CreateBubbleIcon(16);
    RegisterClassEx(&wc);

    RECT wr = {0, 0, WIDTH, HEIGHT};
    AdjustWindowRectEx(&wr, WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, FALSE, 0);
    int winW = wr.right - wr.left, winH = wr.bottom - wr.top;
    HWND hwnd = CreateWindowEx(WS_EX_LAYERED | WS_EX_ACCEPTFILES,
        L"BubbleBlissClass", L"Bubble Bliss",
        WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, winW, winH,
        nullptr, nullptr, hInst, nullptr);
    if (!hwnd) { GdiplusShutdown(gToken); return 1; }

    SetLayeredWindowAttributes(hwnd, 0, 225, LWA_ALPHA);

    HICON hBig = CreateBubbleIcon(48);
    SendMessage(hwnd, WM_SETICON, ICON_BIG, (LPARAM)hBig);

    HRGN rgn = CreateRoundRectRgn(0, 0, winW, winH, 18, 18);
    SetWindowRgn(hwnd, rgn, TRUE);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    GdiplusShutdown(gToken);
    return (int)msg.wParam;
}
