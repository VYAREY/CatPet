#pragma once
void headings() {
    constexpr int side = 300;
    Bitmap pic(3 * side, 3 * side, PixelFormat32bppPARGB);
    Graphics g(&pic);
    g.Clear(Color(0xffeae9e9));
    vector<Box> desk{{0, 0, 3200, 3200, 1}};
    ofstream log("headings.txt");
    int bad = 0, trials = 0;
    for (int y = -1; y <= 1; y++)
        for (int x = -1; x <= 1; x++) {
            Brain b(17);
            b.pos = {1600, 1600};
            b.animate(0);
            V ray{float(x), float(y)};
            if (x || y) {
                b.go(Chase);
                for (int f = 0; f < 40; f++)
                    b.step(1.f / 60, b.pos + ray * 720, desk, false, 34);
            }
            cat->render(b.pose, skins[1], side, 102, 3);
            Bitmap pet(side, side, 4 * side, PixelFormat32bppPARGB, (BYTE *)cat->out.data());
            g.DrawImage(&pet, (x + 1) * side, (y + 1) * side);
        }
    savePng(pic, L"headings.png");
    for (int hz : {30, 60, 120})
        for (Act a : {Walk, Zoom, Chase})
            for (int j = 0; j < 72; j++) {
                float t = tau * j / 72;
                V ray{sin(t), cos(t)};
                Brain b(43);
                b.pos = {1600, 1600};
                b.animate(0);
                V dest = b.pos + ray * 870;
                b.target = dest;
                b.go(a);
                for (int i = 0; i < hz; i++) {
                    V prev = b.pos;
                    b.step(1.f / hz, dest, desk, false, 34);
                    if ((b.pos - prev).len() < .001f)
                        continue;
                    for (float angle : {b.pose.yaw, b.pose.yaw + b.pose.look}) {
                        V forward = V{sin(angle), groundScale * cos(angle)}.unit();
                        if (forward.dot(ray) < .99996f)
                            bad++;
                    }
                }
                if ((b.pos - V{1600, 1600}).len() < 20)
                    bad++;
                trials++;
            }
    log << "Directions and frame rates: " << trials << ", errors: " << bad << "\n";
}
void simulation() {
    headings();
    ofstream log("simulation.txt");
    Brain b(42);
    b.pos = {500, 500};
    vector<Box> desk{{0, 0, 1920, 1032, 1}, {1920, 0, 3400, 920, 1.25f}};
    V cursor{314, 305};
    float lastEar = 0;
    int ears = 0;
    int counts[Spin + 1] = {};
    int invalid = 0;
    for (int i = 0; i < 60 * 3600; i++) {
        if (i < 60)
            cursor.x = i % 16 < 8 ? 100.f : 320.f;
        b.step(1 / 60.f, cursor, desk, i % 6300 > 5000, 34);
        if (b.earAge == 0) {
            if (b.time - lastEar < 7.99f)
                invalid++;
            lastEar = b.time;
            ears++;
        }
        counts[b.act]++;
        if (!isfinite(b.pose.head.y) || !isfinite(b.pose.yaw) || !isfinite(b.pos.x) ||
            !isfinite(b.pos.y))
            invalid++;
    }
    log << "Twitch events " << ears << ", invalid " << invalid << "\n";
    for (int i = 0; i <= Spin; i++)
        log << i << " " << counts[i] << "\n";
}
void movie() {
    CreateDirectoryW(L"frames", nullptr);
    constexpr int w = 1080, h = 780, k = 256;
    vector<Box> desk{{0, 0, w / 2, h / 2, 1}};
    Brain b(62);
    b.pos = {270, 333};
    b.animate(0);
    V cursor{270, 90};
    ofstream log("movie.txt");
    for (int i = 0; i < 720; i++) {
        // The same state machine, layout and clock as the desktop app.
        if (i == 32 || i == 217 || i == 508)
            b.go(Stalk, .62f);
        if (i == 217)
            cursor = {452, 310};
        if (i == 378) {
            b.go(Walk);
            b.target = {263, b.pos.y};
            b.faceDelta(b.target - b.pos);
        }
        if (i == 508)
            cursor = {107, 104};
        if (i == 635) {
            b.go(Walk);
            b.target = {b.pos.x, 327};
            b.faceDelta(b.target - b.pos);
        }
        b.step(1.f / 60, cursor, desk, false, 34);
        log << i << " " << b.act << " " << b.pos.x << " " << b.pos.y << " " << b.pose.yaw << "\n";
        Bitmap pic(w, h, PixelFormat32bppPARGB);
        {
            Graphics g(&pic);
            g.Clear(Color(0xffeae9e9));
            g.SetSmoothingMode(SmoothingModeAntiAlias);
            if ((i >= 32 && i < 378) || (i >= 508 && i < 635)) {
                int cx = int(cursor.x * 2), cy = int(cursor.y * 2);
                Point arrow[] = {{cx, cy},           {cx + 2, 37 + cy},  {cx + 11, 28 + cy},
                                 {cx + 18, 42 + cy}, {cx + 25, 39 + cy}, {cx + 18, 25 + cy},
                                 {cx + 31, 24 + cy}};
                SolidBrush fill(col(0xfffefa));
                Pen edgePen(col(0x282534), 2.6f);
                edgePen.SetLineJoin(LineJoinRound);
                g.FillPolygon(&fill, arrow, 7);
                g.DrawPolygon(&edgePen, arrow, 7);
            }
            float x = b.pos.x * 2 - k / 2, y = (b.pos.y - b.lift) * 2 - k / 2 - .901f * 68;
            cat->render(b.pose, skins[1], k, 68, 3, x - roundf(x), y - roundf(y));
            Bitmap pet(k, k, 4 * k, PixelFormat32bppPARGB, (BYTE *)cat->out.data());
            g.DrawImage(&pet, int(roundf(x)), int(roundf(y)));
        }
        wchar_t name[128];
        swprintf_s(name, L"frames\\%04d.png", i);
        savePng(pic, name);
    }
}
