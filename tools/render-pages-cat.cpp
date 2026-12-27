// From the repo root in an x64 Developer Command Prompt:
// cl /nologo /O2 /EHsc /std:c++17 tools\render-pages-cat.cpp /Fe:render-pages-cat.exe /link gdiplus.lib
// render-pages-cat.exe
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>
#include "../model.h"

using namespace Gdiplus;

namespace {
constexpr int frameSize = 224;
constexpr int columns = 10;
constexpr int waveFrames = 76;
constexpr int nodFrames = 24;
constexpr float fps = 24.f;
constexpr float scale = 66.f;

Pose seated() {
    Brain cat(42);
    cat.act = Sit;
    cat.age = 1.f;
    cat.animate(0.f);
    Pose pose = cat.pose;
    pose.yaw = -.61f;
    pose.pitch = -.36f;
    pose.roll = .055f;
    pose.look = .32f;
    pose.eyes = 1.f;
    // Curl the tail around the visible side of the seated cat.
    pose.tail[1].x *= -1;
    pose.tail[2].x *= -1;
    pose.tail[3].x *= -1;
    return pose;
}

Pose wave(Pose p, float t) {
    float lift = ramp(.16f, .52f, t) * (1 - ramp(1.54f, 1.89f, t));
    float sweep = sin(tau * (t - .48f) * 2.25f);
    p.foot[1] = {(-.64f + .21f * sweep) * lift, (1.38f + .36f * sweep) * lift, (.89f - .12f * sweep) * lift};
    p.head.x -= .055f * lift;
    p.roll += .075f * lift;
    float blink = ramp(2.35f, 2.43f, t) * (1 - ramp(2.45f, 2.55f, t));
    p.eyes -= blink;
    return p;
}

Pose nod(Pose p, float t) {
    float dip = sin(pi * ramp(.02f, .47f, t));
    float smallerDip = .49f * sin(pi * ramp(.46f, .88f, t));
    float down = dip + smallerDip;
    p.pitch += .63f * down;
    p.head.y -= .108f * down;
    p.head.z += .044f * down;
    p.eyes -= .16f * down;
    return p;
}

Status savePng(Bitmap& bitmap, const wchar_t* path) {
    const CLSID encoder = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    return bitmap.Save(path, &encoder);
}

bool renderAssets() {
    Painter painter;
    Pose pose = seated();
    Bitmap atlas(columns * frameSize, ((waveFrames + nodFrames + columns - 1) / columns) * frameSize,
                 PixelFormat32bppPARGB);
    {
        Graphics graphics(&atlas);
        graphics.Clear(Color(0, 0, 0, 0));
        graphics.SetCompositingMode(CompositingModeSourceCopy);
        for (int i = 0; i < waveFrames + nodFrames; ++i) {
            Pose current = i < waveFrames ? wave(pose, i / fps) : nod(pose, (i - waveFrames) / fps);
            painter.render(current, skins[0], frameSize, scale, 3, 8.f, -4.f);
            Bitmap frame(frameSize, frameSize, frameSize * 4, PixelFormat32bppPARGB,
                         reinterpret_cast<BYTE*>(painter.out.data()));
            graphics.DrawImage(&frame, (i % columns) * frameSize, (i / columns) * frameSize,
                               frameSize, frameSize);
            if (i == 0 && savePng(frame, L"docs/assets/cat-poster.png") != Ok)
                return false;
        }
    }
    return savePng(atlas, L"docs/assets/cat-frames.png") == Ok;
}
} // namespace

int main() {
    GdiplusStartupInput input;
    ULONG_PTR token;
    if (GdiplusStartup(&token, &input, nullptr) != Ok)
        return 1;
    bool ok = renderAssets();
    GdiplusShutdown(token);
    return ok ? 0 : 1;
}
