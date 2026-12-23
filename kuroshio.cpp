// Kuroshio — Anime-meets-Tron Underwater Screen Saver for Windows 11
// Compile with MSVC: cl /O2 /EHsc kuroshio.cpp user32.lib gdi32.lib opengl32.lib /Fe:Kuroshio.scr
// Compile with MinGW: g++ -O2 -mwindows kuroshio.cpp -lopengl32 -lgdi32 -luser32 -o Kuroshio.scr

#define NOMINMAX
#include <windows.h>
#include <gl/GL.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <string>
#include <algorithm>

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")

static const float PI = 3.14159265358979323846f;
static const float WORLD_W = 5400.0f;
static const float WORLD_H = 2800.0f;

enum class Mode { Fullscreen, Preview, Config };

struct Vec2 {
    float x, y;
};

struct TrailPoint {
    float x, y;
    float life; // 1.0 -> 0.0
};

struct HeroFish {
    float x, y;
    float vx, vy;
    float targetX, targetY;
    float speed;
    float phase;
    float angle;
    float targetTimer;
    std::vector<TrailPoint> trail;
};

struct AmbientFish {
    float x, y;
    float vx, vy;
    float size;
    float phase;
    float r, g, b;
};

struct Dome {
    float x, y;
    float radius;
    float r, g, b;
};

struct CircuitCoral {
    float x, y;
    float height;
    float spread;
    float r, g, b;
    int branches;
};

struct Spore {
    float x, y;
    float vx, vy;
    float radius;
    float phase;
    float r, g, b;
};

struct Bubble {
    float x, y;
    float radius;
    float speed;
    float phase;
};

struct LightRay {
    float x;
    float width;
    float slant;
    float alpha;
    float speed;
};

// Global state
static Mode g_mode = Mode::Fullscreen;
static HWND g_hwnd = nullptr;
static HDC g_hdc = nullptr;
static HGLRC g_hglrc = nullptr;
static POINT g_initMouse = { -1, -1 };
static bool g_mouseInit = false;
static int g_width = 1920;
static int g_height = 1080;

static float g_camX = WORLD_W * 0.5f;
static float g_camY = WORLD_H * 0.5f;

static HeroFish g_hero;
static std::vector<AmbientFish> g_ambientFish;
static std::vector<Dome> g_domes;
static std::vector<CircuitCoral> g_corals;
static std::vector<Spore> g_spores;
static std::vector<Bubble> g_bubbles;
static std::vector<LightRay> g_rays;

float RandF(float a, float b) {
    return a + (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)) * (b - a);
}

int RandI(int a, int b) {
    return a + (rand() % (b - a + 1));
}

void PickHeroTarget() {
    g_hero.targetX = RandF(450.0f, WORLD_W - 450.0f);
    g_hero.targetY = RandF(350.0f, WORLD_H - 450.0f);
    g_hero.targetTimer = RandF(4.0f, 9.0f);
}

void InitWorld() {
    g_hero.x = WORLD_W * 0.5f;
    g_hero.y = WORLD_H * 0.5f;
    g_hero.vx = 120.0f;
    g_hero.vy = 10.0f;
    g_hero.speed = 135.0f;
    g_hero.phase = 0.0f;
    g_hero.angle = 0.0f;
    g_hero.trail.clear();
    PickHeroTarget();

    g_camX = g_hero.x;
    g_camY = g_hero.y;

    // Ambient neon fish
    g_ambientFish.clear();
    for (int i = 0; i < 45; ++i) {
        AmbientFish f{};
        f.x = RandF(100.0f, WORLD_W - 100.0f);
        f.y = RandF(150.0f, WORLD_H - 250.0f);
        f.vx = RandF(35.0f, 85.0f) * (RandI(0, 1) ? 1.0f : -1.0f);
        f.vy = RandF(-12.0f, 12.0f);
        f.size = RandF(10.0f, 24.0f);
        f.phase = RandF(0.0f, 2.0f * PI);
        int palette = RandI(0, 2);
        if (palette == 0) { f.r = 0.1f; f.g = 0.95f; f.b = 1.0f; }       // Cyan
        else if (palette == 1) { f.r = 1.0f; f.g = 0.25f; f.b = 0.75f; } // Magenta
        else { f.r = 1.0f; f.g = 0.75f; f.b = 0.2f; }                    // Amber
        g_ambientFish.push_back(f);
    }

    // Crystal / Glass Domes (echoing the reference image + Tron glow)
    g_domes.clear();
    for (int i = 0; i < 8; ++i) {
        Dome d{};
        d.x = RandF(400.0f, WORLD_W - 400.0f);
        d.y = WORLD_H - RandF(180.0f, 320.0f);
        d.radius = RandF(90.0f, 170.0f);
        if (i % 2 == 0) { d.r = 0.15f; d.g = 0.9f; d.b = 1.0f; }
        else { d.r = 0.95f; d.g = 0.35f; d.b = 0.85f; }
        g_domes.push_back(d);
    }

    // Tron Circuit Corals
    g_corals.clear();
    for (int i = 0; i < 36; ++i) {
        CircuitCoral c{};
        c.x = RandF(100.0f, WORLD_W - 100.0f);
        c.y = WORLD_H - 120.0f;
        c.height = RandF(120.0f, 340.0f);
        c.spread = RandF(40.0f, 110.0f);
        c.branches = RandI(3, 6);
        int p = RandI(0, 2);
        if (p == 0) { c.r = 0.0f; c.g = 0.95f; c.b = 0.85f; }
        else if (p == 1) { c.r = 0.3f; c.g = 0.65f; c.b = 1.0f; }
        else { c.r = 1.0f; c.g = 0.3f; c.b = 0.65f; }
        g_corals.push_back(c);
    }

    // Bioluminescent spores
    g_spores.clear();
    for (int i = 0; i < 220; ++i) {
        Spore s{};
        s.x = RandF(0.0f, WORLD_W);
        s.y = RandF(0.0f, WORLD_H);
        s.vx = RandF(-12.0f, 12.0f);
        s.vy = RandF(-18.0f, 8.0f);
        s.radius = RandF(1.5f, 4.5f);
        s.phase = RandF(0.0f, 2.0f * PI);
        int p = RandI(0, 2);
        if (p == 0) { s.r = 0.2f; s.g = 1.0f; s.b = 0.9f; }
        else if (p == 1) { s.r = 1.0f; s.g = 0.8f; s.b = 0.3f; }
        else { s.r = 0.9f; s.g = 0.3f; s.b = 1.0f; }
        g_spores.push_back(s);
    }

    // Bubbles
    g_bubbles.clear();
    for (int i = 0; i < 90; ++i) {
        Bubble b{};
        b.x = RandF(0.0f, WORLD_W);
        b.y = RandF(0.0f, WORLD_H);
        b.radius = RandF(2.5f, 8.0f);
        b.speed = RandF(40.0f, 100.0f);
        b.phase = RandF(0.0f, 2.0f * PI);
        g_bubbles.push_back(b);
    }

    // Volumetric light rays
    g_rays.clear();
    for (int i = 0; i < 14; ++i) {
        LightRay r{};
        r.x = RandF(0.0f, WORLD_W);
        r.width = RandF(140.0f, 340.0f);
        r.slant = RandF(180.0f, 420.0f);
        r.alpha = RandF(0.04f, 0.10f);
        r.speed = RandF(10.0f, 28.0f) * (RandI(0, 1) ? 1.0f : -1.0f);
        g_rays.push_back(r);
    }
}

void UpdateWorld(float dt, float totalTime) {
    // Update Hero Fish
    g_hero.targetTimer -= dt;
    float dx = g_hero.targetX - g_hero.x;
    float dy = g_hero.targetY - g_hero.y;
    float dist = std::sqrt(dx * dx + dy * dy);

    if (dist < 80.0f || g_hero.targetTimer <= 0.0f) {
        PickHeroTarget();
        dx = g_hero.targetX - g_hero.x;
        dy = g_hero.targetY - g_hero.y;
        dist = std::sqrt(dx * dx + dy * dy);
    }

    if (dist > 1.0f) {
        float desiredVx = (dx / dist) * g_hero.speed;
        float desiredVy = (dy / dist) * g_hero.speed;
        g_hero.vx += (desiredVx - g_hero.vx) * (1.6f * dt);
        g_hero.vy += (desiredVy - g_hero.vy) * (1.6f * dt);
    }

    g_hero.x += g_hero.vx * dt;
    g_hero.y += g_hero.vy * dt;
    g_hero.angle = std::atan2(g_hero.vy, g_hero.vx);
    g_hero.phase += 6.5f * dt;

    // Add trail point
    static float trailAccum = 0.0f;
    trailAccum += dt;
    if (trailAccum >= 0.025f) {
        trailAccum = 0.0f;
        g_hero.trail.push_back({ g_hero.x, g_hero.y, 1.0f });
        if (g_hero.trail.size() > 75) {
            g_hero.trail.erase(g_hero.trail.begin());
        }
    }
    for (auto& tp : g_hero.trail) {
        tp.life -= 0.55f * dt;
    }

    // Spring-damped camera follow
    float camLerp = std::min(1.0f, 2.4f * dt);
    g_camX += (g_hero.x - g_camX) * camLerp;
    g_camY += (g_hero.y - g_camY) * camLerp;

    // Clamp camera to world bounds
    float halfW = g_width * 0.5f;
    float halfH = g_height * 0.5f;
    g_camX = std::clamp(g_camX, halfW, std::max(halfW, WORLD_W - halfW));
    g_camY = std::clamp(g_camY, halfH, std::max(halfH, WORLD_H - halfH));

    // Update ambient fish
    for (auto& f : g_ambientFish) {
        f.x += f.vx * dt;
        f.y += (f.vy + std::sin(totalTime * 1.5f + f.phase) * 8.0f) * dt;
        f.phase += 5.0f * dt;
        if (f.x < -100.0f) f.x = WORLD_W + 100.0f;
        if (f.x > WORLD_W + 100.0f) f.x = -100.0f;
        if (f.y < 100.0f) f.vy = std::abs(f.vy);
        if (f.y > WORLD_H - 180.0f) f.vy = -std::abs(f.vy);
    }

    // Update spores
    for (auto& s : g_spores) {
        s.x += (s.vx + std::sin(totalTime + s.phase) * 10.0f) * dt;
        s.y += s.vy * dt;
        s.phase += 2.0f * dt;
        if (s.y < 0.0f) s.y = WORLD_H;
        if (s.x < 0.0f) s.x = WORLD_W;
        if (s.x > WORLD_W) s.x = 0.0f;
    }

    // Update bubbles
    for (auto& b : g_bubbles) {
        b.y -= b.speed * dt;
        b.phase += 2.5f * dt;
        if (b.y < -20.0f) {
            b.y = WORLD_H - 100.0f;
            b.x = RandF(0.0f, WORLD_W);
        }
    }

    // Update light rays
    for (auto& r : g_rays) {
        r.x += r.speed * dt;
        if (r.x < -400.0f) r.x = WORLD_W + 400.0f;
        if (r.x > WORLD_W + 400.0f) r.x = -400.0f;
    }
}

void DrawCircle(float cx, float cy, float r, int segments, bool filled) {
    glBegin(filled ? GL_TRIANGLE_FAN : GL_LINE_LOOP);
    if (filled) glVertex2f(cx, cy);
    for (int i = 0; i <= segments; ++i) {
        float a = (2.0f * PI * i) / segments;
        glVertex2f(cx + std::cos(a) * r, cy + std::sin(a) * r);
    }
    glEnd();
}

void RenderWorld(float totalTime) {
    glViewport(0, 0, g_width, g_height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, g_width, g_height, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // 1. Deep Anime-meets-Tron Ocean Gradient
    glBegin(GL_QUADS);
    glColor3f(0.02f, 0.14f, 0.24f); glVertex2f(0, 0);
    glColor3f(0.02f, 0.14f, 0.24f); glVertex2f((float)g_width, 0);
    glColor3f(0.01f, 0.03f, 0.09f); glVertex2f((float)g_width, (float)g_height);
    glColor3f(0.01f, 0.03f, 0.09f); glVertex2f(0, (float)g_height);
    glEnd();

    // Parallax helper offset
    float camOffX = g_camX - g_width * 0.5f;
    float camOffY = g_camY - g_height * 0.5f;

    // 2. Far Layer (0.35x Parallax): Volumetric Light Rays
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glPushMatrix();
    glTranslatef(-camOffX * 0.35f, -camOffY * 0.2f, 0);
    for (const auto& r : g_rays) {
        glBegin(GL_QUADS);
        glColor4f(0.25f, 0.85f, 1.0f, r.alpha);
        glVertex2f(r.x, -200.0f);
        glVertex2f(r.x + r.width, -200.0f);
        glColor4f(0.25f, 0.85f, 1.0f, 0.0f);
        glVertex2f(r.x + r.width + r.slant, WORLD_H);
        glVertex2f(r.x + r.slant, WORLD_H);
        glEnd();
    }
    glPopMatrix();

    // 3. Mid Layer (0.70x Parallax): Tron Seabed Grid & Crystal Domes
    glPushMatrix();
    glTranslatef(-camOffX * 0.70f, -camOffY * 0.70f, 0);

    // Neon seabed perspective grid
    glLineWidth(1.2f);
    glBegin(GL_LINES);
    for (float gx = 0.0f; gx <= WORLD_W; gx += 120.0f) {
        glColor4f(0.0f, 0.75f, 0.95f, 0.16f);
        glVertex2f(gx, WORLD_H - 140.0f);
        glColor4f(0.0f, 0.75f, 0.95f, 0.02f);
        glVertex2f(gx, WORLD_H + 100.0f);
    }
    for (float gy = WORLD_H - 140.0f; gy <= WORLD_H + 40.0f; gy += 35.0f) {
        glColor4f(0.0f, 0.85f, 1.0f, 0.15f);
        glVertex2f(0.0f, gy);
        glVertex2f(WORLD_W, gy);
    }
    glEnd();

    // Crystal / Glass Domes
    for (const auto& d : g_domes) {
        glColor4f(d.r, d.g, d.b, 0.10f);
        DrawCircle(d.x, d.y, d.radius, 32, true);
        glLineWidth(2.0f);
        glColor4f(d.r, d.g, d.b, 0.55f);
        DrawCircle(d.x, d.y, d.radius, 32, false);
        glColor4f(1.0f, 1.0f, 1.0f, 0.25f);
        DrawCircle(d.x, d.y, d.radius * 0.82f, 24, false);
    }

    // Circuit Corals
    glLineWidth(2.0f);
    for (const auto& c : g_corals) {
        glBegin(GL_LINES);
        for (int b = 0; b < c.branches; ++b) {
            float sway = std::sin(totalTime * 1.2f + c.x * 0.01f + b) * 14.0f;
            float bx = c.x + (b - c.branches * 0.5f) * (c.spread / c.branches);
            float topY = c.y - c.height * (0.6f + 0.4f * std::sin(b * 1.3f + 1.0f));
            glColor4f(c.r, c.g, c.b, 0.15f);
            glVertex2f(c.x, c.y);
            glColor4f(c.r, c.g, c.b, 0.75f);
            glVertex2f(bx + sway, topY);
        }
        glEnd();
    }
    glPopMatrix();

    // 4. Hero Layer (1.0x): Spores, Bubbles, Ambient Fish, Hero Fish + Ribbon Trail
    glPushMatrix();
    glTranslatef(-camOffX, -camOffY, 0);

    // Bioluminescent spores
    for (const auto& s : g_spores) {
        float pulse = 0.45f + 0.45f * std::sin(s.phase);
        glColor4f(s.r, s.g, s.b, pulse);
        DrawCircle(s.x, s.y, s.radius, 10, true);
    }

    // Ambient fish
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (const auto& f : g_ambientFish) {
        glPushMatrix();
        glTranslatef(f.x, f.y, 0);
        if (f.vx < 0) glScalef(-1.0f, 1.0f, 1.0f);
        float wag = std::sin(f.phase) * f.size * 0.25f;
        glColor4f(f.r, f.g, f.b, 0.8f);
        glBegin(GL_TRIANGLES);
        glVertex2f(f.size, 0.0f);
        glVertex2f(-f.size * 0.7f, -f.size * 0.4f);
        glVertex2f(-f.size * 0.7f, f.size * 0.4f);
        glVertex2f(-f.size * 0.6f, 0.0f);
        glVertex2f(-f.size * 1.25f, -f.size * 0.45f + wag);
        glVertex2f(-f.size * 1.25f, f.size * 0.45f + wag);
        glEnd();
        glPopMatrix();
    }

    // Hero Fish Tron Ribbon Trail
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    if (g_hero.trail.size() > 1) {
        glLineWidth(4.0f);
        glBegin(GL_LINE_STRIP);
        for (const auto& tp : g_hero.trail) {
            float a = std::max(0.0f, tp.life) * 0.65f;
            glColor4f(0.15f, 0.95f, 1.0f, a);
            glVertex2f(tp.x, tp.y);
        }
        glEnd();
    }

    // Hero Fish (Anime-styled glowing Koi/Betta)
    glPushMatrix();
    glTranslatef(g_hero.x, g_hero.y, 0);
    glRotatef(g_hero.angle * (180.0f / PI), 0, 0, 1);

    float wag = std::sin(g_hero.phase) * 14.0f;
    // Flowing translucent fins
    glColor4f(0.1f, 0.95f, 1.0f, 0.45f);
    glBegin(GL_TRIANGLES);
    // Tail
    glVertex2f(-28.0f, 0.0f);
    glVertex2f(-78.0f, -26.0f + wag);
    glVertex2f(-78.0f, 26.0f + wag);
    // Dorsal
    glVertex2f(8.0f, -12.0f);
    glVertex2f(-22.0f, -34.0f + wag * 0.3f);
    glVertex2f(-18.0f, -10.0f);
    glEnd();

    // Glowing body
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 0.45f, 0.15f, 0.95f);
    glBegin(GL_POLYGON);
    glVertex2f(32.0f, 0.0f);
    glVertex2f(14.0f, -14.0f);
    glVertex2f(-18.0f, -11.0f);
    glVertex2f(-32.0f, 0.0f);
    glVertex2f(-18.0f, 11.0f);
    glVertex2f(14.0f, 14.0f);
    glEnd();

    // Neon rim & eye
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glColor4f(0.2f, 1.0f, 1.0f, 0.9f);
    DrawCircle(18.0f, -4.0f, 3.5f, 10, true);
    glPopMatrix();

    // Rising bubbles
    glLineWidth(1.2f);
    for (const auto& b : g_bubbles) {
        float bx = b.x + std::sin(b.phase) * 10.0f;
        glColor4f(0.55f, 0.92f, 1.0f, 0.45f);
        DrawCircle(bx, b.y, b.radius, 14, false);
    }

    glPopMatrix();
    SwapBuffers(g_hdc);
}

void SetupOpenGL(HWND hwnd) {
    g_hdc = GetDC(hwnd);
    PIXELFORMATDESCRIPTOR pfd{};
    pfd.nSize = sizeof(pfd);
    pfd.nVersion = 1;
    pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    int pf = ChoosePixelFormat(g_hdc, &pfd);
    SetPixelFormat(g_hdc, pf, &pfd);
    g_hglrc = wglCreateContext(g_hdc);
    wglMakeCurrent(g_hdc, g_hglrc);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            g_width = std::max(1, (int)(rc.right - rc.left));
            g_height = std::max(1, (int)(rc.bottom - rc.top));
            SetupOpenGL(hwnd);
            InitWorld();
            SetTimer(hwnd, 1, 16, nullptr);
            if (g_mode == Mode::Fullscreen) ShowCursor(FALSE);
            return 0;
        }
        case WM_SIZE: {
            g_width = std::max(1, (int)LOWORD(lParam));
            g_height = std::max(1, (int)HIWORD(lParam));
            return 0;
        }
        case WM_TIMER: {
            static DWORD startTick = GetTickCount();
            static DWORD lastTick = startTick;
            DWORD now = GetTickCount();
            float dt = std::min(0.05f, (now - lastTick) / 1000.0f);
            lastTick = now;
            float totalTime = (now - startTick) / 1000.0f;
            UpdateWorld(dt, totalTime);
            RenderWorld(totalTime);
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (g_mode == Mode::Fullscreen) {
                POINT pt;
                GetCursorPos(&pt);
                if (!g_mouseInit) {
                    g_initMouse = pt;
                    g_mouseInit = true;
                } else if (std::abs(pt.x - g_initMouse.x) > 12 || std::abs(pt.y - g_initMouse.y) > 12) {
                    PostQuitMessage(0);
                }
            }
            return 0;
        }
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
        case WM_MBUTTONDOWN:
        case WM_MOUSEWHEEL: {
            if (g_mode == Mode::Fullscreen) PostQuitMessage(0);
            return 0;
        }
        case WM_DESTROY: {
            KillTimer(hwnd, 1);
            if (g_mode == Mode::Fullscreen) ShowCursor(TRUE);
            if (g_hglrc) {
                wglMakeCurrent(nullptr, nullptr);
                wglDeleteContext(g_hglrc);
            }
            if (g_hdc) ReleaseDC(hwnd, g_hdc);
            PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR lpCmdLine, int) {
    srand((unsigned int)time(nullptr));
    std::string cmd = lpCmdLine ? lpCmdLine : "";
    HWND previewParent = nullptr;

    if (cmd.find("/c") != std::string::npos || cmd.find("-c") != std::string::npos) {
        MessageBoxA(nullptr,
            "Kuroshio Screen Saver\n\nFollows a luminous hero fish through an anime-meets-Tron underwater world.",
            "Kuroshio", MB_OK | MB_ICONINFORMATION);
        return 0;
    } else if (cmd.find("/p") != std::string::npos || cmd.find("-p") != std::string::npos) {
        g_mode = Mode::Preview;
        size_t pos = cmd.find_first_of("0123456789");
        if (pos != std::string::npos) previewParent = (HWND)std::stoull(cmd.substr(pos));
    }

    const char* className = "KuroshioScreenSaverClass";
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = className;
    RegisterClassExA(&wc);

    if (g_mode == Mode::Preview && previewParent) {
        RECT rc;
        GetClientRect(previewParent, &rc);
        g_hwnd = CreateWindowExA(0, className, "Kuroshio", WS_CHILD | WS_VISIBLE,
            0, 0, rc.right - rc.left, rc.bottom - rc.top, previewParent, nullptr, hInstance, nullptr);
    } else {
        int vx = GetSystemMetrics(SM_XVIRTUALSCREEN);
        int vy = GetSystemMetrics(SM_YVIRTUALSCREEN);
        int vw = GetSystemMetrics(SM_CXVIRTUALSCREEN);
        int vh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
        g_hwnd = CreateWindowExA(WS_EX_TOPMOST, className, "Kuroshio", WS_POPUP | WS_VISIBLE,
            vx, vy, vw, vh, nullptr, nullptr, hInstance, nullptr);
    }

    MSG msg{};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
