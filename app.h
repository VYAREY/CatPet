#pragma once
#include <windowsx.h>
#include <shellscalingapi.h>
#include <cstdio>
#include <cstdlib>
constexpr UINT TRAY_MSG = WM_APP + 43, OPEN_MSG = WM_APP + 44;
constexpr auto PET_CLASS = L"CatPet.Native.Pet", MENU_CLASS = L"CatPet.Native.Settings";
UINT trayAgain;
HWND petWnd, editor;
HINSTANCE instance;
HICON appIcon;
MenuView menu;
Brain brain(GetTickCount());
Config current;
vector<Box> screens;
wstring folder, ini;
bool visible = false, paused = false;
NOTIFYICONDATAW tray{};
bool importLegacy(const wstring &legacyFolder, Config &value) {
    ifstream file(legacyFolder + L"\\skin.json", ios::binary);
    if (!file)
        return false;
    char buf[2049] = {};
    file.read(buf, 2048);
    string data(buf);
    auto val = [&](string key) {
        auto i = data.find("\"" + key + "\"");
        if (i == string::npos)
            return string();
        i = data.find(':', i);
        if (i == string::npos)
            return string();
        i = data.find_first_not_of(" \r\n\t\"", i + 1);
        if (i == string::npos)
            return string();
        return data.substr(i, data.find_first_of("\" ,\r\n\t}", i) - i);
    };
    auto readColor = [&](string key, U &c) {
        string str = val(key);
        if (str.size() != 7 || str.front() != '#' ||
            str.find_first_not_of("0123456789abcdefABCDEF", 1) != string::npos)
            return false;
        c = strtoul(str.c_str() + 1, nullptr, 16);
        return true;
    };
    Skin s{};
    if (!readColor("fur", s.fur) || !readColor("mark", s.mark) || !readColor("eyes", s.eyes))
        return false;
    string pat = val("pattern");
    s.pattern = pat == "stripes" ? 1 : pat == "point" ? 2 : 0;
    s.pupil = val("pupil") == "true";
    constexpr Skin original[] = {{0xeee8da, 0xcfc6b2, 0x1c1a19, 0, false},
                                 {0x181617, 0x333033, 0xe0b43c, 0, true},
                                 {0xe58f3f, 0xb65d20, 0x4f8f3c, 1, true},
                                 {0x9d9994, 0x524e4b, 0xd9a520, 1, true},
                                 {0xefe6d2, 0x5c4236, 0x4a90d9, 2, true}};
    for (int i = 0; i < 5; i++)
        if (s == original[i]) {
            s = skins[i];
            break;
        }
    value.skin = s;
    return true;
}
bool readSettings(const wstring &filename, Config &value) {
    ifstream f(filename);
    Config c;
    Skin &s = c.skin;
    if (f >> hex >> s.fur >> s.mark >> s.eyes >> dec >> s.pattern >> s.pupil >> c.size &&
        max({s.fur, s.mark, s.eyes}) <= 0xffffff && c.size >= 0 && c.size < 4 && s.pattern >= 0 &&
        s.pattern < 3) {
        if (s == Skin{0x302d38, 0x50495a, 0xffc64a, 0, true})
            s = skins[1];
        value = c;
        return true;
    }
    return false;
}
bool loadConfig() {
    wchar_t path[32768];
    DWORD len = GetEnvironmentVariable(L"APPDATA", path, 32768);
    if (len == 0 || len >= 32768)
        return false;
    folder = wstring(path) + L"\\CatPet";
    ini = folder + L"\\native.ini";
    if (readSettings(ini, current))
        return true;
    // Import earlier DeskCat preferences read-only. Save writes only to CatPet.
    const wstring legacy = wstring(path) + L"\\DeskCat";
    if (!readSettings(legacy + L"\\native.ini", current))
        importLegacy(legacy, current);
    return false;
}
bool persist(Config c) {
    if (folder.empty())
        return false;
    CreateDirectoryW(folder.c_str(), nullptr);
    auto file = ini + L".tmp";
    ofstream f(file, ios::trunc);
    auto s = c.skin;
    f << hex << s.fur << " " << s.mark << " " << s.eyes << " " << dec << s.pattern << " " << s.pupil
      << " " << c.size << "\n";
    f.close();
    if (!f ||
        !MoveFileExW(file.c_str(), ini.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(file.c_str());
        return false;
    }
    current = c;
    brain.pos = Brain::fit(brain.pos, Brain::nearBox(brain.pos, screens), sizes[c.size]);
    brain.go(Idle, 1.7f);
    return true;
}
BOOL CALLBACK recordScreen(HMONITOR m, HDC, LPRECT, LPARAM) {
    MONITORINFOEXW info{};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(m, &info))
        return TRUE;
    UINT dx = 96, dy = 96;
    GetDpiForMonitor(m, MDT_EFFECTIVE_DPI, &dx, &dy);
    RECT r = info.rcWork;
    DEVMODEW mode{};
    mode.dmSize = sizeof mode;
    float rate = EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode)
                     ? float(mode.dmDisplayFrequency)
                     : 60.f;
    screens.push_back({float(r.left), float(r.top), float(r.right), float(r.bottom), dx / 96.f,
                       clamp(rate, 60.f, 120.f)});
    return TRUE;
}
void scan() {
    screens.clear();
    EnumDisplayMonitors(nullptr, nullptr, recordScreen, 0);
    if (screens.empty())
        screens.push_back(
            {0, 0, float(GetSystemMetrics(SM_CXSCREEN)), float(GetSystemMetrics(SM_CYSCREEN)), 1});
    brain.pos = Brain::fit(brain.pos, Brain::nearBox(brain.pos, screens), sizes[current.size]);
    brain.go(Idle, 2);
}
void showMenu() {

    if (!visible) {
        POINT pt{};
        GetCursorPos(&pt);
        Box b = Brain::nearBox({float(pt.x), float(pt.y)}, screens);
        menu.reset();
        menu.draft = current;
        menu.demo.animate(0);
        menu.scale = min({b.scale, (b.b - b.t - 12) / MH, (b.r - b.l - 12) / MW});
        int w = lroundf(MW * menu.scale), h = lroundf(MH * menu.scale);
        SetWindowPos(editor, HWND_TOP, int((b.l + b.r - w) * .5f), int((b.t + b.b - h) * .5f), w, h,
                     SWP_SHOWWINDOW);
        visible = true;
    }
    ShowWindow(editor, SW_RESTORE);
    SetForegroundWindow(editor);
    InvalidateRect(editor, nullptr, FALSE);
}
void hideMenu() {
    visible = false;
    ShowWindow(editor, SW_HIDE);
    menu.reset();
}
void change(int id) {
    Skin &s = menu.draft.skin;
    int i = preset(s);
    if (menu.popup == Custom) {
        if (id < RedBar || id > BlueBar)
            menu.endColor(id == ColorDone);
        InvalidateRect(editor, nullptr, FALSE);
        return;
    }
    if (id == Quit) {
        PostMessage(petWnd, WM_CLOSE, 0, 0);
        return;
    }
    if (id == Close || id == Cancel) {
        hideMenu();
        return;
    }
    if (id == Apply) {
        if (persist(menu.draft))
            hideMenu();
        else
            MessageBox(editor, L"Could not save your settings to AppData.", L"CatPet",
                       MB_OK | MB_ICONWARNING);
        return;
    }
    if (id == Prev || id == Next)
        s = skins[i < 0 ? (id == Next ? 0 : 4) : (i + (id == Next ? 1 : 4)) % 5];
    if (id == Pupils)
        s.pupil = !s.pupil;
    if (id >= Small && id <= Huge)
        menu.draft.size = id - Small;
    if (id >= Fur && id <= Pattern) {
        menu.popup = id;
        menu.hot = menu.key = 0;
    } else {
        if (menu.popup == Pattern && id >= Plain && id <= Pointed)
            s.pattern = id - Plain;
        if (menu.popup >= Fur && menu.popup <= Iris) {
            U &c = menu.popup == Fur ? s.fur : menu.popup == Mark ? s.mark : s.eyes;
            if (id >= Swatch && id < Custom)
                c = palette[id - Swatch];
            if (id == Custom) {
                menu.field = menu.popup;
                menu.before = c;
                menu.popup = Custom;
                menu.key = RedBar;
                menu.hot = 0;
                InvalidateRect(editor, nullptr, FALSE);
                return;
            }
        }
        if (menu.popup)
            menu.key = menu.hot = 0;
        menu.popup = 0;
    }
    InvalidateRect(editor, nullptr, FALSE);
}
LRESULT CALLBACK settingsProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    auto id = [&]() {
        return menu.hit(int(GET_X_LPARAM(lp) / menu.scale), int(GET_Y_LPARAM(lp) / menu.scale));
    };
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        int w = lroundf(MW * menu.scale), h = lroundf(MH * menu.scale);
        if (!menu.frame)
            menu.frame = make_unique<Bitmap>(w, h, PixelFormat32bppPARGB);
        {
            Graphics g(menu.frame.get());
            menu.paint(g);
        }
        {
            Graphics dst(dc);
            dst.DrawImage(menu.frame.get(), 0, 0, w, h);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DPICHANGED:
        if (visible) {
            RECT r = *(RECT *)lp;
            Box b = Brain::nearBox({float(r.left), float(r.top)}, screens);
            menu.scale = min({LOWORD(wp) / 96.f, (b.b - b.t - 12) / MH, (b.r - b.l - 12) / MW});
            menu.reset();
            SetWindowPos(hwnd, nullptr, r.left, r.top, lroundf(MW * menu.scale),
                         lroundf(MH * menu.scale), SWP_NOZORDER | SWP_NOACTIVATE);
        }
        return 0;
    case WM_CLOSE:
        hideMenu();
        return 0;
    case WM_MOUSEMOVE: {
        TRACKMOUSEEVENT event{sizeof(TRACKMOUSEEVENT), TME_LEAVE, hwnd, 0};
        TrackMouseEvent(&event);
        if (menu.popup == Custom && menu.held >= RedBar && menu.held <= BlueBar) {
            menu.adjust(menu.held, int(GET_X_LPARAM(lp) / menu.scale));
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        int hot = id();
        SetCursor(LoadCursor(nullptr, hot ? IDC_HAND : IDC_ARROW));
        if (menu.hot != hot) {
            menu.hot = hot;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }
    case WM_MOUSELEAVE:
        menu.hot = 0;
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    case WM_LBUTTONDOWN:
        menu.key = 0;
        menu.held = id();
        if (!menu.held && menu.popup) {
            menu.endColor(false);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        if (!menu.held && GET_Y_LPARAM(lp) < 55 * menu.scale) {
            SendMessage(hwnd, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            return 0;
        }
        if (menu.held) {
            menu.adjust(menu.held, int(GET_X_LPARAM(lp) / menu.scale));
            SetCapture(hwnd);
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    case WM_LBUTTONUP: {
        int action = menu.held;
        menu.held = 0;
        if (GetCapture() == hwnd)
            ReleaseCapture();
        if (action && id() == action)
            change(action);
        return 0;
    }
    case WM_CAPTURECHANGED:
        menu.held = 0;
        return 0;
    case WM_KEYDOWN: {
        if (menu.popup == Custom) {
            if (wp == VK_RETURN || wp == VK_SPACE) {
                change(menu.key == ColorBack ? ColorBack : ColorDone);
                return 0;
            }
            if ((wp == VK_LEFT || wp == VK_RIGHT) && menu.key >= RedBar && menu.key <= BlueBar) {
                menu.adjust(menu.key, wp == VK_LEFT ? -1 : 1, true);
                InvalidateRect(hwnd, nullptr, FALSE);
                return 0;
            }
        }
        if (wp == VK_ESCAPE) {
            if (menu.popup)
                change(None);
            else
                hideMenu();
            return 0;
        }
        if (wp == VK_RETURN || wp == VK_SPACE) {
            change(menu.key ? menu.key : menu.popup ? None : Apply);
            return 0;
        }
        if (!menu.popup && (wp == VK_LEFT || wp == VK_RIGHT)) {
            change(wp == VK_LEFT ? Prev : Next);
            return 0;
        }
        if (wp == VK_TAB || wp == VK_DOWN || wp == VK_UP || wp == VK_LEFT || wp == VK_RIGHT) {
            int first = menu.popup == Custom    ? RedBar
                        : menu.popup == Pattern ? Plain
                        : menu.popup            ? Swatch
                                                : Close;
            int end = menu.popup == Custom    ? ColorDone
                      : menu.popup == Pattern ? Pointed
                      : menu.popup            ? Custom
                                              : Apply;
            int dir =
                wp == VK_LEFT || wp == VK_UP || (wp == VK_TAB && GetKeyState(VK_SHIFT) < 0) ? -1 : 1;
            menu.key = menu.key ? menu.key + dir : first;
            if (menu.key < first)
                menu.key = end;
            if (menu.key > end)
                menu.key = first;
            menu.hot = 0;
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        break;
    }
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}
void trayMenu() {

    POINT p;
    GetCursorPos(&p);
    HMENU m = CreatePopupMenu();
    AppendMenuW(m, MF_STRING, 1, L"Settings…");
    SetMenuDefaultItem(m, 1, FALSE);
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    for (int i = 0; i < 5; i++)
        AppendMenuW(m, MF_STRING | (current.skin == skins[i] ? MF_CHECKED : 0), 10 + i, names[i]);
    AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(m, MF_STRING, 2, paused ? L"Resume" : L"Pause");
    AppendMenuW(m, MF_STRING, 3, L"Exit");
    SetForegroundWindow(petWnd);
    int choice = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, p.x, p.y, 0, petWnd, nullptr);
    DestroyMenu(m);
    PostMessage(petWnd, WM_NULL, 0, 0);
    if (choice == 1)
        showMenu();
    if (choice == 2)
        paused = !paused;
    if (choice == 3)
        PostMessage(petWnd, WM_CLOSE, 0, 0);
    if (choice >= 10 && choice < 15) {
        Config c = current;
        c.skin = skins[choice - 10];
        if (persist(c)) {
            if (visible)
                menu.draft = c;
        } else
            MessageBoxW(nullptr, L"Could not save your settings.", L"CatPet", MB_ICONWARNING);
    }
}
LRESULT CALLBACK petProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == trayAgain && trayAgain) {
        Shell_NotifyIconW(NIM_ADD, &tray);
        return 0;
    }
    switch (msg) {
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_NCHITTEST:
        return HTTRANSPARENT;
    case WM_DISPLAYCHANGE:
    case WM_SETTINGCHANGE:
        scan();
        return 0;
    case OPEN_MSG:
        showMenu();
        return 0;
    case TRAY_MSG:
        if (lp == WM_LBUTTONUP || lp == NIN_KEYSELECT)
            showMenu();
        if (lp == WM_RBUTTONUP)
            trayMenu();
        return 0;
    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hwnd, msg, wp, lp);
}
struct Surface {
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bmp = nullptr, original = nullptr;
    void *bits = nullptr;
    int n = 0;
    ~Surface() {
        if (original)
            SelectObject(dc, original);
        if (bmp)
            DeleteObject(bmp);
        DeleteDC(dc);
    }
    bool resize(int k) {
        if (k == n)
            return true;
        BITMAPINFO bi{};
        auto &h = bi.bmiHeader;
        h.biSize = sizeof(h);
        h.biWidth = k;
        h.biHeight = -k;
        h.biPlanes = 1;
        h.biBitCount = 32;
        void *data;
        HBITMAP next = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &data, nullptr, 0);
        if (!next)
            return false;
        auto prev = (HBITMAP)SelectObject(dc, next);
        if (!original)
            original = prev;
        if (bmp)
            DeleteObject(bmp);
        bmp = next;
        n = k;
        bits = data;
        return true;
    }
    void draw() {
        Box b = Brain::nearBox(brain.pos, screens);
        float scale = sizes[current.size] * b.scale;
        if (!resize(int(ceil(scale * 1.82f)) * 2))
            return;
        float px = brain.pos.x - n * .5f, py = brain.pos.y - n * .5f - .901f * scale - brain.lift;
        POINT dest{lroundf(px), lroundf(py)}, zero{};
        cat->render(brain.pose, current.skin, n, scale, scale > 47 ? 2 : 3, px - dest.x, py - dest.y);
        memcpy(bits, cat->out.data(), size_t(n) * n * 4);
        if (brain.act == Nap && brain.age > .6f) {
            Bitmap img(n, n, n * 4, PixelFormat32bppPARGB, (BYTE *)bits);
            Graphics g(&img);
            g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            float t = float(fmod(brain.time * .47, 1.));
            Font f(L"Segoe UI", scale * .48f, FontStyleBold, UnitPixel);
            SolidBrush br(Color(BYTE(255 * sin(pi * t)), 245, 238, 255)),
                outline(Color(BYTE(225 * sin(pi * t)), 55, 42, 70));
            float x = n * .5f + scale * (.48f + .28f * t), y = n * .5f - scale * (.58f + .62f * t);
            for (int a : {-1, 1})
                for (int d : {-1, 1})
                    g.DrawString(L"z", 1, &f, PointF(x + a, y + d), &outline);
            g.DrawString(L"z", 1, &f, PointF(x, y), &br);
        }

        SIZE size{n, n};
        BLENDFUNCTION blendFn{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
        UpdateLayeredWindow(petWnd, nullptr, &dest, &size, dc, &zero, 0, &blendFn, ULW_ALPHA);
    }
};
int run(bool silent) {
    instance = GetModuleHandle(nullptr);
    HANDLE lock = CreateMutex(nullptr, FALSE, L"Local\\CatPet.Native");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (auto wnd = FindWindowW(PET_CLASS, nullptr))
            PostMessage(wnd, OPEN_MSG, 0, 0);
        CloseHandle(lock);
        return 0;
    }
    bool known = loadConfig();
    scan();
    Box b = Brain::nearBox({0, 0}, screens);
    brain.pos = {mix(b.l, b.r, .26f), mix(b.t, b.b, .58f)};
    appIcon = (HICON)LoadImage(instance, MAKEINTRESOURCE(1), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR);
    WNDCLASSEX wc{};
    wc.cbSize = sizeof wc;
    wc.hInstance = instance;
    wc.hIcon = appIcon;
    wc.hIconSm = appIcon;
    wc.lpfnWndProc = petProc;
    wc.lpszClassName = PET_CLASS;
    RegisterClassEx(&wc);
    wc.lpfnWndProc = settingsProc;
    wc.lpszClassName = MENU_CLASS;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassEx(&wc);
    petWnd = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        PET_CLASS, L"CatPet", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, instance, nullptr);
    editor = CreateWindowEx(WS_EX_APPWINDOW, MENU_CLASS, L"CatPet — Settings", WS_POPUP | WS_SYSMENU, 0,
                            0, MW, MH, nullptr, nullptr, instance, nullptr);
    if (!editor || !petWnd)
        return 1;
    int attr = 2;
    DwmSetWindowAttribute(editor, 33, &attr, sizeof attr);
    trayAgain = RegisterWindowMessageW(L"TaskbarCreated");
    tray.cbSize = sizeof tray;
    tray.hWnd = petWnd;
    tray.uID = 1;
    tray.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
    tray.uCallbackMessage = TRAY_MSG;
    tray.hIcon = appIcon;
    wcscpy_s(tray.szTip, L"CatPet — Settings");
    bool trayOK = Shell_NotifyIconW(NIM_ADD, &tray) != FALSE;
    Surface layer;
    brain.animate(0);
    layer.draw();
    ShowWindow(petWnd, SW_SHOWNOACTIVATE);
    if (!silent && !known)
        showMenu();
    HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, 2, TIMER_ALL_ACCESS);
    if (!timer)
        timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    double prev = now(), next = prev, refresh = prev, retry = prev + 5;
    bool done = false;
    while (!done) {
        MSG m;
        while (PeekMessage(&m, nullptr, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT) {
                done = true;
                break;
            }
            TranslateMessage(&m);
            DispatchMessage(&m);
        }
        if (done)
            break;
        double tick = now();
        if (!trayOK && tick > retry) {
            trayOK = Shell_NotifyIconW(NIM_ADD, &tray) != FALSE;
            retry = tick + 30;
        }
        if (tick >= next) {
            float dt = float(min(.08, tick - prev));
            prev = tick;
            POINT p{};
            GetCursorPos(&p);
            LASTINPUTINFO input{sizeof input, 0};
            bool away = GetLastInputInfo(&input) && GetTickCount() - input.dwTime >= 20000;
            if (!paused)
                brain.step(dt, {float(p.x), float(p.y)}, screens, away, sizes[current.size]);
            layer.draw();
            if (visible) {
                menu.demo.time += dt;
                menu.demo.age += dt;
                menu.demo.animate(dt);
                if (tick >= refresh) {
                    InvalidateRect(editor, nullptr, FALSE);
                    refresh = tick + .032;
                }
            }
            bool active =
                brain.act != Idle && brain.act != Nap && brain.act != Sit && brain.act != Rest;
            double hz = visible                             ? 60
                        : paused                            ? 4
                        : brain.act == Nap && brain.age > 1 ? 20
                        : active                            ? Brain::nearBox(brain.pos, screens).hz
                                                            : 60;
            next = max(next + 1 / hz, tick + .5 / hz);
        }
        double wait = next - now();
        if (wait <= 0)
            continue;
        LARGE_INTEGER due;
        due.QuadPart = -max(1LL, (long long)(wait * 1e7));
        if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE))
            MsgWaitForMultipleObjectsEx(1, &timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
        else
            MsgWaitForMultipleObjectsEx(0, nullptr, DWORD(ceil(wait * 1000)), QS_ALLINPUT,
                                        MWMO_INPUTAVAILABLE);
    }
    if (timer)
        CloseHandle(timer);
    Shell_NotifyIconW(NIM_DELETE, &tray);
    menu.reset();
    DestroyWindow(editor);
    DestroyWindow(petWnd);
    DestroyIcon(appIcon);
    CloseHandle(lock);
    return 0;
}
