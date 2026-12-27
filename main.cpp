#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <string>
#include <memory>
#include <chrono>
#include <fstream>
#include "model.h"
using namespace Gdiplus;
using Clock = chrono::steady_clock;
double now() {
    return chrono::duration<double>(Clock::now().time_since_epoch()).count();
}
unique_ptr<Painter> cat;
#include "menu.h"
#include "app.h"
#ifdef TESTCAT
void savePng(Bitmap &img, const wchar_t *name) {
    CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    img.Save(name, &png);
}
#include "test.h"
void tests() {
    MenuView ui;
    ui.demo.animate(.016f);
    Bitmap screen(MW, MH, PixelFormat32bppPARGB);
    {
        Graphics g(&screen);
        ui.paint(g);
    }
    savePng(screen, L"menu.png");
    ui.draft.skin = skins[1];
    {
        Graphics g(&screen);
        ui.paint(g);
    }
    savePng(screen, L"black.png");
    ui.popup = Custom;
    ui.field = Iris;
    ui.key = GreenBar;
    {
        Graphics g(&screen);
        ui.paint(g);
    }
    savePng(screen, L"rgb.png");
    ui.popup = Pattern;
    {
        Graphics g(&screen);
        ui.paint(g);
    }
    savePng(screen, L"pattern.png");
    Bitmap pic(1200, 1000, PixelFormat32bppARGB);
    Graphics g(&pic);
    g.Clear(Color(0xff595775));
    int i = 0;
    for (Act a : {Idle, Walk, Walk, Walk, Walk, Walk, Walk, Walk, Sit, Rest, Nap, Stretch, Dig, Wash,
                  Jump, Bat}) {
        Brain b(1);
        b.act = a;
        b.age = 1.2;
        b.time = 1;
        b.dur = 2.9;
        b.angle = i > 0 ? .79f : 0;
        b.pose.yaw = b.angle;
        b.phase = i * .96f;
        b.animate(.016f);
        cat->render(b.pose, skins[(i > 2 && i < 8) ? i - 3 : 0], 292, 84, 3);
        Bitmap pet(292, 292, 292 * 4, PixelFormat32bppPARGB, (BYTE *)cat->out.data());
        g.DrawImage(&pet, i % 4 * 300, i / 4 * 250 - 31);
        i++;
    }
    savePng(pic, L"poses.png");
    double t = now();
    Brain b(2);
    for (int j = 0; j < 600; j++) {
        b.time += .016f;
        b.animate(.016f);
        cat->render(b.pose, skins[0], 124, 34, 3);
    }
    ofstream("bench.txt") << (now() - t) * 1000 / 600 << " ms";
}
#endif
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR args, int) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    GdiplusStartupInput input;
    ULONG_PTR token;
    GdiplusStartup(&token, &input, nullptr);
    cat = make_unique<Painter>();
#ifdef TESTCAT
    tests();
    simulation();
    if (wcscmp(args, L"movie") == 0)
        movie();
#else
    int rc = run(wcscmp(args, L"--quiet") == 0);
#endif
    cat.reset();
    GdiplusShutdown(token);
#ifdef TESTCAT
    return 0;
#else
    return rc;
#endif
}
