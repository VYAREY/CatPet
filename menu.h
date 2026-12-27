#pragma once
constexpr int MW = 408, MH = 598;
enum Action {
    None,
    Close,
    Quit,
    Prev,
    Next,
    Fur,
    Mark,
    Iris,
    Pattern,
    Pupils,
    Small,
    Medium,
    Large,
    Huge,
    Cancel,
    Apply,
    Plain,
    Stripe,
    Pointed,
    Swatch,
    Custom = Swatch + 16,
    RedBar,
    GreenBar,
    BlueBar,
    ColorBack,
    ColorDone
};
struct Zone {
    int x, y, w, h, id;
};
constexpr Zone buttons[] = {
    {352, 12, 36, 32, Close},  {262, 12, 82, 32, Quit},      {33, 123, 36, 38, Prev},
    {339, 123, 36, 38, Next},  {24, 286, 112, 44, Fur},      {148, 286, 112, 44, Mark},
    {272, 286, 112, 44, Iris}, {180, 354, 204, 38, Pattern}, {316, 408, 68, 34, Pupils},
    {180, 462, 48, 37, Small}, {232, 462, 48, 37, Medium},   {284, 462, 48, 37, Large},
    {336, 462, 48, 37, Huge},  {24, 529, 132, 46, Cancel},   {166, 529, 218, 46, Apply}};
constexpr U palette[] = {0xfff9ef, 0xcbbaa4, 0xf5a552, 0xbd5c28, 0x644338, 0xb2b1b8,
                         0x615e70, 0x0d0d13, 0xf990a7, 0xffc64a, 0x89d25c, 0x55cb84,
                         0x56d2ce, 0x62baff, 0x9473f1, 0xda95f3};
constexpr U cream = 0xfff4df, lilac = 0xd6c8f7, night = 0x221f39, deep = 0x15132b, edge = 0x665888,
            gold = 0xffcf80, mint = 0x8befc5;
Color col(U c) {
    return Color(0xff000000 | c);
}
struct Art {
    Graphics &g;
    void box(int x, int y, int w, int h, U c) {
        SolidBrush br(col(c));
        g.FillRectangle(&br, x, y, w, h);
    }
    void panel(int x, int y, int w, int h, int r, U c, U stroke = 0, float thickness = 1) {
        GraphicsPath p;
        int d = 2 * r;
        p.AddArc(x, y, d, d, 180, 90);
        p.AddArc(x + w - d, y, d, d, 270, 90);
        p.AddArc(x + w - d, y + h - d, d, d, 0, 90);
        p.AddArc(x, y + h - d, d, d, 90, 90);
        p.CloseFigure();
        SolidBrush b(col(c));
        g.FillPath(&b, &p);
        if (stroke) {
            Pen pen(col(stroke), thickness);
            g.DrawPath(&pen, &p);
        }
    }
    void label(const wchar_t *s, int x, int y, int w, int h, int size, U c, bool bold = true,
               bool center = true) {
        Font f(L"Segoe UI", float(size), bold ? FontStyleBold : FontStyleRegular, UnitPixel);
        SolidBrush b(col(c));
        StringFormat fmt;
        fmt.SetAlignment(center ? StringAlignmentCenter : StringAlignmentNear);
        fmt.SetLineAlignment(StringAlignmentCenter);
        fmt.SetFormatFlags(StringFormatFlagsNoWrap);
        g.DrawString(s, -1, &f, RectF(float(x), float(y - 1), float(w), float(h)), &fmt, &b);
    }
    void line(int x, int y, int x1, int y1, U c, float width = 2.5f) {
        Pen p(col(c), width);
        p.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
        g.DrawLine(&p, x, y, x1, y1);
    }
    void sparkle(int x, int y, U c) {
        box(x - 1, y - 5, 2, 10, c);
        box(x - 5, y - 1, 10, 2, c);
        box(x - 2, y - 2, 4, 4, c);
    }
    void landscape() {
        // Original pixel landscape, drawn once at display scale.
        auto state = g.Save();
        g.SetSmoothingMode(SmoothingModeNone);
        g.SetClip(Rect(23, 61, 362, 164));
        g.TranslateTransform(23.f, 61.f);
        auto pix = [&](int x, int y, int w, int h, U c) { box(2 * x, 2 * y, 2 * w, 2 * h, c); };
        for (int j = 0; j < 68; j++) {
            V color = j < 42 ? blend(rgb(0x413b84), rgb(0xd886bc), j / 42.f)
                             : blend(rgb(0xd886bc), rgb(0xffc080), (j - 42) / 26.f);
            pix(0, j, 181, 1, pack(color));
        }
        mt19937 rng(1707);
        for (int i = 0; i < 63; i++)
            pix(rng() % 181, rng() % 44, 1, 1, i % 3 ? 0xc2a5e8 : 0xffe6c6);
        for (int i : {15, 46, 70, 113, 166, 129})
            sparkle(2 * i, 12 + int(rng() % 52), 0xffedb5);
        for (int j = -9; j <= 9; j++)
            for (int i = -9; i <= 9; i++)
                if (i * i + j * j <= 81 && (i - 4) * (i - 4) + (j + 3) * (j + 3) > 76)
                    pix(144 + i, 17 + j, 1, 1, 0xffebae);
        for (int i = 0; i < 11; i++) {
            int x = rng() % 205 - 24, y = rng() % 24 + 29;
            pix(x, y, 15, 1, 0xe29bc5);
            pix(x + 6, y - 2, 5, 2, 0xe29bc5);
            pix(x + 10, y - 1, 8, 1, 0xe29bc5);
        }
        for (int i = 0; i < 181; i++) {
            int top = int(50 + 6 * sin(i * .073f) + 4 * sin(.176f * i));
            pix(i, top, 1, 75 - top, 0x86609c);
            top = int(56 + 6 * sin(i * .08f + 1) + 2 * sin(i * .24f));
            pix(i, top, 1, 74 - top, 0x624b8c);
        }
        auto pine = [&](int x, int y, int h, U c) {
            pix(x, y - h, 1, h, c);
            for (int j = 0; j < 3; j++)
                for (int k = 0; k < h / 3; k++) {
                    int half = (k + j * 2) / 3;
                    pix(x - half, y - h + 1 + j * h / 4 + k, 1 + 2 * half, 1, c);
                }
        };
        for (int i = 0; i < 30; i++)
            pine(rng() % 181, 68, rng() % 15 + 7, 0x473d78);
        for (int x : {25, 36, 125, 133, 145}) {
            int y = 54 + rng() % 5;
            pix(x, y, 10, 10, 0x382e62);
            for (int j = 0; j < 6; j++)
                pix(x + 4 - j, y - 5 + j, 2 * j + 2, 1, 0x50335a);
            for (int u : {2, 6})
                pix(x + u, y + 3, 2, 3, 0xffcc79);
        }
        for (int i : {2, 9, 18, 31, 151, 162, 172, 180})
            pine(i, 70, 18 + int(abs(91 - i) * .32f) + int(rng() % 12), 0x302d5d);
        pix(0, 66, 181, 16, 0x285062);
        pix(0, 68, 181, 9, 0x438075);
        pix(0, 66, 181, 3, 0x83ba86);
        for (int i = 0; i < 260; i++)
            pix(rng() % 181, 65 + rng() % 15, 1 + rng() % 4, 1, i % 2 ? 0x529e83 : 0x326468);
        for (int i = 0; i < 42; i++) {
            int x = rng() % 181, y = 66 + rng() % 17;
            if (abs(x - 90) < 30)
                continue;
            pix(x, y - 4, 1, 5, 0x2d605d);
            pix(x - 1, y - 4, 3, 2, i % 2 ? 0xffabcd : 0xffd675);
            pix(x, y - 5, 1, 1, 0xfff5ba);
        }
        g.Restore(state);
    }
};
struct MenuView {
    Config draft{};
    int hot = 0, held = 0, popup = 0, key = 0;
    int field = 0;
    U before = 0;
    U &colorValue() {
        Skin &s = draft.skin;
        return field == Fur ? s.fur : field == Mark ? s.mark : s.eyes;
    }
    void endColor(bool use) {
        if (popup == Custom && !use)
            colorValue() = before;
        popup = key = hot = held = 0;
    }
    void adjust(int id, int dx, bool byKey = false) {
        if (popup != Custom || id < RedBar || id > BlueBar)
            return;
        U &c = colorValue();
        int shift = 8 * (BlueBar - id);
        int v = byKey ? int((c >> shift) & 255) + dx : ((dx - 109) * 255 + 101) / 202;
        c = (c & ~(255u << shift)) | (U(clamp(v, 0, 255)) << shift);
        key = id;
    }
    float scale = 1;
    Brain demo{721};
    unique_ptr<Bitmap> background, frame;
    void reset() {
        background.reset();
        frame.reset();
        endColor(false);
    }
    int hit(int x, int y) {
        if (popup == Custom) {
            if (x >= 92 && x <= 327 && y >= 339 && y < 456)
                return RedBar + (y - 339) / 39;
            if (y >= 464 && y <= 500) {
                if (x >= 38 && x <= 161)
                    return ColorBack;
                if (x >= 170 && x <= 370)
                    return ColorDone;
            }
            return None;
        }
        if (popup == Pattern) {
            if (x >= 180 && x <= 384 && y >= 397 && y < 517)
                return Plain + (y - 397) / 40;
            return None;
        }
        if (popup) {
            if (x >= 32 && x < 376 && y >= 351 && y < 433)
                return Swatch + (x - 32) / 43 + 8 * ((y - 351) / 41);
            return (x >= 34 && x < 374 && y >= 439 && y <= 475) ? Custom : None;
        }
        for (auto b : buttons)
            if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h)
                return b.id;
        return None;
    }
    void base(Graphics &g) {
        Art d{g};
        g.Clear(col(deep));
        d.panel(2, 2, 404, 594, 14, night, 0x9384c0, 2);
        d.panel(20, 58, 368, 170, 10, deep, 0x8772b2, 2);
        d.landscape();
        d.panel(352, 12, 36, 32, 8, 0x41375d, edge);
        d.label(L"CatPet", 65, 7, 170, 41, 23, cream, true, false);
        d.sparkle(156, 24, gold);
        d.sparkle(166, 32, 0xc1abef);
        d.box(24, 342, 360, 1, 0x443b60);
        d.box(24, 514, 360, 1, 0x443b60);
        d.label(L"Pattern", 24, 353, 155, 40, 16, cream, true, false);
        d.label(L"Black pupils", 24, 405, 235, 40, 16, cream, true, false);
        d.label(L"Cat size", 24, 460, 155, 40, 16, cream, true, false);
    }
    void paint(Graphics &g) {
        int w = lroundf(MW * scale), h = lroundf(MH * scale);
        if (!background) {
            background = make_unique<Bitmap>(w, h, PixelFormat32bppPARGB);
            {
                Graphics bg(background.get());
                bg.ScaleTransform(scale, scale);
                bg.SetSmoothingMode(SmoothingModeAntiAlias);
                bg.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
                base(bg);
                HDC dc = bg.GetHDC();
                int sz = lroundf(36 * scale);
                HICON icon = (HICON)LoadImageW(GetModuleHandle(nullptr), MAKEINTRESOURCE(1), IMAGE_ICON,
                                               sz, sz, LR_DEFAULTCOLOR);
                DrawIconEx(dc, int(22 * scale), int(9 * scale), icon, sz, sz, 0, nullptr, DI_NORMAL);
                DestroyIcon(icon);
                bg.ReleaseHDC(dc);
            }
        }
        g.DrawImage(background.get(), 0, 0, w, h);
        Skin s = draft.skin;
        int n = lroundf(210 * scale);
        cat->render(demo.pose, s, n, 58 * scale, 2);
        Bitmap pet(n, n, n * 4, PixelFormat32bppPARGB, (BYTE *)cat->out.data());
        g.DrawImage(&pet, int(204 * scale - n * .5f), int(140 * scale - n * .5f), n, n);
        g.ScaleTransform(scale, scale);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
        Art d{g};
        int which = preset(s);
        d.label(which < 0 ? L"Custom" : names[which], 52, 230, 304, 33, 19, cream);
        for (int i = 0; i < 5; i++)
            d.panel(167 + 16 * i, 265, 10, 5, 2, i == which ? gold : edge);
        for (auto z : buttons) {
            int id = z.id, x = z.x, y = z.y, wid = z.w, ht = z.h;
            bool hover = id == hot || id == key, down = id == held;
            U stroke = hover ? cream : edge, fill = hover ? 0x564979 : 0x393254;
            if (down)
                y += 2;
            if (id == Close) {
                d.panel(x, y, wid, ht, 8, hover ? 0xab506d : fill, stroke);
                d.line(x + 12, y + 10, x + 24, y + 22, cream);
                d.line(x + 24, y + 10, x + 12, y + 22, cream);
            } else if (id == Quit) {
                if (hover)
                    d.panel(x, y, wid, ht, 8, 0x563651, 0xb85f72);
                d.label(L"Exit", x, y, wid, ht, 14, hover ? cream : lilac);
            } else if (id == Pupils) {
                d.panel(x, y, wid, ht, 17, s.pupil ? mint : fill, hover ? cream : deep, 2);
                d.panel(x + (s.pupil ? 38 : 4), y + 4, 26, 26, 13, s.pupil ? 0x214d50 : lilac);
                if (s.pupil) {
                    d.line(x + 46, y + 17, x + 50, y + 21, mint);
                    d.line(x + 50, y + 21, x + 57, y + 13, mint);
                }
            } else {
                bool selected = id >= Small && id <= Huge && draft.size == id - Small;
                if (id == Apply || selected) {
                    fill = hover ? 0xffe3a8 : gold;
                    stroke = hover ? cream : 0xffe6ad;
                }
                if (id == Prev || id == Next) {
                    stroke = hover ? cream : 0xb6a3e6;
                    fill = hover ? 0x635380 : 0x32294d;
                }
                d.panel(x, y + 3, wid, ht, 9, id == Apply || selected ? 0xa35e50 : deep);
                d.panel(x, y, wid, ht, 9, fill, stroke, hover ? 2.f : 1.4f);
                if (id == Prev || id == Next) {
                    int sign = id == Prev ? 1 : -1;
                    d.line(x + 18 + 4 * sign, y + 11, x + 18 - 4 * sign, y + 19, cream, 3.5f);
                    d.line(x + 18 - 4 * sign, y + 19, x + 18 + 4 * sign, y + 27, cream, 3.5f);
                } else if (id >= Fur && id <= Iris) {
                    d.panel(x + 10, y + 10, 24, 24, 6,
                            id == Fur    ? s.fur
                            : id == Mark ? s.mark
                                         : s.eyes,
                            0xbdb0d7);
                    d.label(id == Fur    ? L"Fur"
                            : id == Mark ? L"Pattern"
                                         : L"Eyes",
                            x + 37, y, wid - 41, ht, 14, cream);
                } else if (id == Pattern) {
                    d.label(patterns[s.pattern], x + 12, y, 160, ht, 15, cream, true, false);
                    d.line(x + 174, y + 16, x + 180, y + 22, lilac);
                    d.line(x + 180, y + 22, x + 186, y + 16, lilac);
                } else if (id >= Small && id <= Huge) {
                    const wchar_t *labels[] = {L"S", L"M", L"L", L"XL"};
                    d.label(labels[id - Small], x, y, wid, ht, 15, selected ? night : lilac);
                } else if (id == Apply) {
                    d.line(x + 69, y + 24, x + 74, y + 29, night, 3);
                    d.line(x + 74, y + 29, x + 85, y + 17, night, 3);
                    d.label(L"Save", x + 26, y, wid - 10, ht, 17, night);
                } else
                    d.label(L"Cancel", x, y, wid, ht, 16, cream);
            }
        }
        if (popup == Custom) {
            d.panel(24, 282, 360, 232, 11, deep, lilac);
            U value = colorValue();
            d.label(field == Fur    ? L"Fur color"
                    : field == Mark ? L"Pattern color"
                                    : L"Eye color",
                    39, 289, 172, 40, 17, cream, true, false);
            d.panel(236, 296, 24, 24, 6, value, lilac);
            wchar_t text[16];
            swprintf_s(text, L"#%06X", value);
            d.label(text, 264, 289, 110, 40, 16, lilac);
            const wchar_t *labels[] = {L"Red", L"Green", L"Blue"};
            for (int j = 0; j < 3; j++) {
                int y = 358 + j * 39, shift = (2 - j) * 8, id = RedBar + j;
                int channel = int(value >> shift) & 255;
                U low = value & ~(255u << shift), high = low | (255u << shift);
                d.label(labels[j], 39, y - 16, 63, 32, 14, lilac, true, false);
                d.panel(104, y - 7, 212, 14, 5, deep, edge);
                LinearGradientBrush gradient(Point(109, y), Point(311, y), col(low), col(high));
                g.FillRectangle(&gradient, 109, y - 5, 202, 10);
                int thumb = 109 + (202 * channel + 127) / 255;
                d.panel(thumb - 7, y - 11, 14, 22, 6, (hot == id || key == id) ? gold : cream, deep, 2);
                swprintf_s(text, L"%d", channel);
                d.label(text, 324, y - 16, 47, 32, 15, cream);
            }
            d.panel(38, 464, 123, 36, 8, 0x393254,
                    (hot == ColorBack || key == ColorBack) ? cream : edge);
            d.label(L"Cancel", 38, 464, 123, 36, 15, cream);
            d.panel(170, 464, 200, 36, 8, (hot == ColorDone || key == ColorDone) ? 0xffe6af : gold,
                    gold);
            d.label(L"Use color", 170, 464, 200, 36, 15, night);
        } else if (popup == Pattern) {
            d.panel(179, 397, 206, 121, 9, deep, lilac);
            for (int i = 0; i < 3; i++) {
                int id = Plain + i, y = 398 + i * 40;
                if (hot == id || key == id)
                    d.panel(182, y + 1, 200, 36, 7, 0x51416f);
                d.label(patterns[i], 192, y, 183, 38, 15, i == s.pattern ? gold : cream, true, false);
            }
        } else if (popup) {
            d.panel(24, 339, 360, 148, 10, deep, lilac);
            for (int i = 0; i < 16; i++) {
                int x = 36 + i % 8 * 43, y = 354 + i / 8 * 41;
                bool on = hot == i + Swatch || key == i + Swatch;
                d.panel(x, y, 34, 32, 7, palette[i], on ? cream : edge, on ? 3 : 1);
            }
            d.panel(35, 439, 338, 36, 8, 0x393254, (hot == Custom || key == Custom) ? cream : edge);
            d.label(L"Custom color…", 35, 439, 338, 36, 15, cream);
        }
    }
};
