// CowKit 0.39.10: what Consed's Win32 interface asks for besides, and the rich edit control.  The same file runs on Windows.
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif
#include <windows.h>
#include <commctrl.h>
#include <richedit.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wincodec.h>
#ifndef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <msvcrt.h>
#endif
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                                        \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
static int changes, asked;
static bool skip;
static LRESULT CALLBACK host(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_NOTIFY && reinterpret_cast<const NMHDR *>(b)->code == NM_CUSTOMDRAW && reinterpret_cast<const NMCUSTOMDRAW *>(b)->dwDrawStage == CDDS_PREPAINT) {
        ++asked;
        auto n = reinterpret_cast<const NMCUSTOMDRAW *>(b);
        if (skip) {
            auto red = CreateSolidBrush(RGB(200, 0, 100));
            RECT r{};
            GetClientRect(n->hdr.hwndFrom, &r);
            FillRect(n->hdc, &r, red);
            DeleteObject(red);
            return CDRF_SKIPDEFAULT;
        }
        return CDRF_DODEFAULT;
    }
    if (m == WM_COMMAND && HIWORD(a) == EN_CHANGE)
        ++changes;
    return DefWindowProcW(h, m, a, b);
}
static int CALLBACK font(const LOGFONTW *f, const TEXTMETRICW *t, DWORD, LPARAM p) {
    ++*reinterpret_cast<int *>(p);
    return f->lfFaceName[0] && t->tmHeight > 0;
}
static HANDLE heard;
static long netEvents;
struct Net {
    SOCKET s;
    WSAEVENT e;
};
static VOID CALLBACK onNet(PVOID p, BOOLEAN) {
    auto n = static_cast<Net *>(p);
    WSANETWORKEVENTS v{};
    if (!WSAEnumNetworkEvents(n->s, n->e, &v) && v.lNetworkEvents) {
        netEvents |= v.lNetworkEvents;
        SetEvent(heard);
    }
}
static int ticks;
static VOID CALLBACK onTime(PVOID, BOOLEAN late) { ticks += late != 0; }
static HBITMAP dib(int w, int h, unsigned **px) {
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    return CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, reinterpret_cast<void **>(px), nullptr, 0);
}
static int found(const unsigned *px, int n, unsigned c) {
    int k = 0;
    for (int i = 0; i < n; ++i)
        k += (px[i] & 0xffffff) == c;
    return k;
}
int main(int, char **) {
    // ---- rectangles, the screen
    RECT a{0, 0, 10, 10}, b{20, 5, 30, 40}, none{5, 5, 5, 9}, r{};
    CHECK(UnionRect(&r, &a, &b) && r.left == 0 && r.top == 0 && r.right == 30 && r.bottom == 40);
    CHECK(UnionRect(&r, &none, &b) && r.left == 20 && UnionRect(&r, &a, &none) && r.right == 10 && !UnionRect(&r, &none, &none) && IsRectEmpty(&r));
    r = a;
    CHECK(UnionRect(&r, &r, &b) && r.right == 30 && SetRectEmpty(&r) && !r.right);
    MONITORINFO mi{};
    mi.cbSize = sizeof mi;
    CHECK(GetMonitorInfoW(MonitorFromRect(&a, MONITOR_DEFAULTTONEAREST), &mi) && GetDoubleClickTime() >= 200);
    // ---- fonts, text in bytes, a DIB's description
    auto d = CreateCompatibleDC(nullptr);
    LOGFONTW lf{};
    lf.lfCharSet = DEFAULT_CHARSET;
    int fonts = 0, same = 0;
    CHECK(EnumFontFamiliesExW(d, &lf, font, LPARAM(&fonts), 0) && fonts > 0);
    lstrcpynW(lf.lfFaceName, L"No Such Font 1990", LF_FACESIZE);
    EnumFontFamiliesExW(d, &lf, font, LPARAM(&same), 0);
    CHECK(!same);
    unsigned *px{};
    auto bmp = dib(80, 30, &px);
    CHECK(bmp && px);
    auto oldBmp = SelectObject(d, bmp);
    RECT all{0, 0, 80, 30};
    SetBkColor(d, RGB(0, 0, 255));
    SetTextColor(d, RGB(255, 255, 0));
    CHECK(ExtTextOutA(d, 2, 2, ETO_OPAQUE | ETO_CLIPPED, &all, "ACGT", 4, nullptr));
    GdiFlush();
    CHECK(found(px, 2400, 0x0000ff) > 1500 && found(px, 2400, 0xffff00) > 5);
    DIBSECTION ds{};
    CHECK(GetObjectW(bmp, sizeof ds, &ds) == sizeof ds && ds.dsBm.bmWidth == 80 && ds.dsBmih.biBitCount == 32 && ds.dsBm.bmBits == px);
    GdiSetBatchLimit(1);
    CHECK(GdiSetBatchLimit(0) == 1);
    std::puts("rectangles, fonts, DIB OK");
    // ---- a PNG from the bitmap
    CHECK(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)));
    {
        IWICImagingFactory *f{};
        IWICBitmap *w{};
        IWICStream *s{};
        IWICBitmapEncoder *e{};
        IWICBitmapFrameEncode *o{};
        CHECK(SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&f))));
        CHECK(SUCCEEDED(f->CreateBitmapFromHBITMAP(bmp, nullptr, WICBitmapIgnoreAlpha, &w)));
        UINT x = 0, y = 0;
        CHECK(SUCCEEDED(w->GetSize(&x, &y)) && x == 80 && y == 30);
        CHECK(SUCCEEDED(f->CreateStream(&s)) && SUCCEEDED(s->InitializeFromFilename(L"yours_more.png", GENERIC_WRITE)));
        CHECK(SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng, nullptr, &e)) && SUCCEEDED(e->Initialize(s, WICBitmapEncoderNoCache)));
        CHECK(SUCCEEDED(e->CreateNewFrame(&o, nullptr)) && SUCCEEDED(o->Initialize(nullptr)));
        CHECK(SUCCEEDED(o->WriteSource(w, nullptr)) && SUCCEEDED(o->Commit()) && SUCCEEDED(e->Commit()));
        o->Release();
        e->Release();
        s->Release();
        w->Release();
        f->Release();
        auto png = std::fopen("yours_more.png", "rb");
        char head[8]{};
        CHECK(png && std::fread(head, 1, 8, png) == 8 && !std::memcmp(head + 1, "PNG", 3));
        std::fclose(png);
        std::remove("yours_more.png");
    }
    std::puts("PNG OK");
    // ---- the environment, the registry, folders
    wchar_t t[300]{};
    CHECK(SetEnvironmentVariableW(L"YOURS_MORE", L"\x732b 1") && GetEnvironmentVariableW(L"YOURS_MORE", t, 300) == 3 && t[0] == 0x732b);
    CHECK(SetEnvironmentVariableW(L"YOURS_MORE", nullptr) && !GetEnvironmentVariableW(L"YOURS_MORE", t, 300));
    DWORD v = 28, n = sizeof v, kind = 0, back = 0;
    const wchar_t key[] = L"Software\\YOURS_more_test";
    CHECK(!RegSetKeyValueW(HKEY_CURRENT_USER, key, L"hours", REG_DWORD, &v, sizeof v));
    CHECK(!RegGetValueW(HKEY_CURRENT_USER, key, L"hours", RRF_RT_REG_DWORD, &kind, &back, &n) && back == 28 && kind == REG_DWORD && n == 4);
    n = sizeof t;
    CHECK(RegGetValueW(HKEY_CURRENT_USER, key, L"hours", RRF_RT_REG_SZ, nullptr, t, &n) == ERROR_UNSUPPORTED_TYPE);
    CHECK(RegGetValueW(HKEY_CURRENT_USER, key, L"days", RRF_RT_ANY, nullptr, nullptr, nullptr) == ERROR_FILE_NOT_FOUND);
    CHECK(!RegDeleteKeyW(HKEY_CURRENT_USER, key));
    PWSTR dir{};
    CHECK(SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Pictures, KF_FLAG_DONT_VERIFY, nullptr, &dir)) && dir && std::wcslen(dir) > 3);
    CoTaskMemFree(dir);
    std::puts("environment, registry, folders OK");
    // ---- waiting
    auto e = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    auto from = GetTickCount64();
    MSG m;
    while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
    }
    CHECK(MsgWaitForMultipleObjects(1, &e, FALSE, 60, QS_ALLINPUT) == WAIT_TIMEOUT && GetTickCount64() - from >= 40);
    SetEvent(e);
    CHECK(MsgWaitForMultipleObjects(1, &e, FALSE, 1000, QS_ALLINPUT) == WAIT_OBJECT_0);
    ResetEvent(e);
    HANDLE wait{};
    CHECK(RegisterWaitForSingleObject(&wait, e, onTime, nullptr, 30, WT_EXECUTEDEFAULT));
    Sleep(200);
    CHECK(UnregisterWaitEx(wait, INVALID_HANDLE_VALUE) && ticks >= 1); // Windows, by its book, goes on; Wine 9 says it once
    const int was = ticks;
    Sleep(80);
    CHECK(ticks == was);
    std::puts("waiting OK");
    // ---- a socket's events, as Consed watches its own
    WSADATA wsa;
    CHECK(!WSAStartup(MAKEWORD(2, 2), &wsa));
    heard = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    auto server = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    socklen_t size = sizeof at;
    CHECK(!bind(server, reinterpret_cast<sockaddr *>(&at), sizeof at) && !listen(server, 2) && !getsockname(server, reinterpret_cast<sockaddr *>(&at), &size));
    Net ns{server, WSACreateEvent()};
    HANDLE hs{}, hc{};
    CHECK(!WSAEventSelect(server, ns.e, FD_READ | FD_ACCEPT | FD_CLOSE) && RegisterWaitForSingleObject(&hs, ns.e, onNet, &ns, INFINITE, WT_EXECUTEINWAITTHREAD));
    auto client = socket(AF_INET, SOCK_STREAM, 0);
    CHECK(!connect(client, reinterpret_cast<sockaddr *>(&at), sizeof at));
    CHECK(WaitForSingleObject(heard, 3000) == WAIT_OBJECT_0 && (netEvents & FD_ACCEPT));
    auto one = accept(server, nullptr, nullptr);
    CHECK(one != INVALID_SOCKET);
    Net nc{one, WSACreateEvent()};
    CHECK(!WSAEventSelect(one, nc.e, FD_READ | FD_CLOSE) && RegisterWaitForSingleObject(&hc, nc.e, onNet, &nc, INFINITE, WT_EXECUTEINWAITTHREAD));
    char text[20]{};
    netEvents = 0;
    CHECK(send(client, "Contig1", 7, 0) == 7);
    CHECK(WaitForSingleObject(heard, 3000) == WAIT_OBJECT_0 && (netEvents & FD_READ) && recv(one, text, 20, 0) == 7);
    Sleep(60);
    ResetEvent(heard);
    netEvents = 0;
    closesocket(client);
    CHECK(WaitForSingleObject(heard, 3000) == WAIT_OBJECT_0 && (netEvents & FD_CLOSE));
    for (auto p : {&ns, &nc}) {
        WSAEventSelect(p->s, nullptr, 0);
        CHECK(UnregisterWaitEx(p == &ns ? hs : hc, INVALID_HANDLE_VALUE) && WSACloseEvent(p->e));
        closesocket(p->s);
    }
    std::puts("socket events OK");
    // ---- the rich edit control
#ifdef _WIN32
    LoadLibraryW(L"Msftedit.dll");
#endif
    WNDCLASSW wc{};
    wc.lpfnWndProc = host;
    wc.lpszClassName = L"yoursmoretest";
    wc.hInstance = GetModuleHandleW(nullptr);
    RegisterClassW(&wc);
    auto top = CreateWindowExW(0, wc.lpszClassName, L"more", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 40, 40, 400, 300, nullptr, nullptr, wc.hInstance, nullptr);
    CHECK(top);
    auto k = CreateWindowExW(0, L"RICHEDIT50W", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_NOHIDESEL | ES_AUTOHSCROLL | ES_AUTOVSCROLL, 0, 0, 300, 200, top, HMENU(5), nullptr, nullptr);
    CHECK(k);
    SendMessageW(k, EM_EXLIMITTEXT, 0, 0x7ffffffe);
    SETTEXTEX ste{ST_DEFAULT, 1200};
    CHECK(SendMessageW(k, EM_SETTEXTEX, WPARAM(&ste), LPARAM(L"read one\nread two\r\nread three")) == 1);
    CHECK(SendMessageW(k, EM_GETLINECOUNT, 0, 0) == 3 && SendMessageW(k, EM_EXLINEFROMCHAR, 0, 9) == 1 && SendMessageW(k, EM_LINEINDEX, 2, 0) == 18);
    wchar_t got[80]{};
    CHECK(GetWindowTextW(k, got, 80) == 30 && !std::wcscmp(got, L"read one\r\nread two\r\nread three"));
    CHARRANGE cr{9, 17}, now{};
    SendMessageW(k, EM_EXSETSEL, 0, LPARAM(&cr));
    SendMessageW(k, EM_EXGETSEL, 0, LPARAM(&now));
    CHECK(now.cpMin == 9 && now.cpMax == 17);
    CHARFORMAT2W cf{};
    cf.cbSize = sizeof cf;
    cf.dwMask = CFM_COLOR | CFM_BACKCOLOR;
    cf.crTextColor = RGB(255, 0, 0);
    cf.crBackColor = RGB(0, 255, 0);
    CHECK(SendMessageW(k, EM_SETCHARFORMAT, SCF_SELECTION, LPARAM(&cf)) == 1);
    CHARFORMAT2W is{};
    is.cbSize = sizeof is;
    SendMessageW(k, EM_GETCHARFORMAT, SCF_SELECTION, LPARAM(&is));
    CHARFORMAT2W wrong{};
    wrong.cbSize = 7;
    CHECK(!SendMessageW(k, EM_GETCHARFORMAT, SCF_SELECTION, LPARAM(&wrong)) && !wrong.dwMask);
    CHECK(is.crTextColor == RGB(255, 0, 0) && is.crBackColor == RGB(0, 255, 0));
    cr = {0, 0};
    SendMessageW(k, EM_EXSETSEL, 0, LPARAM(&cr));
    CHECK(SendMessageW(k, EM_SETBKGNDCOLOR, 0, RGB(0, 0, 200)) != RGB(0, 0, 200));
    UpdateWindow(k);
    unsigned *shot{};
    auto pic = dib(300, 200, &shot);
    SelectObject(d, pic);
    CHECK(PrintWindow(k, d, 0));
    GdiFlush();
    // green behind one line of the three, blue behind everything else, red letters on the green
    CHECK(found(shot, 60000, 0x00ff00) > 300 && found(shot, 60000, 0x0000c8) > 40000 && found(shot, 60000, 0xff0000) > 5);
    // Told only when asked for
    changes = 0;
    SendMessageW(k, EM_REPLACESEL, 0, LPARAM(L"new\n"));
    CHECK(!changes && SendMessageW(k, EM_GETLINECOUNT, 0, 0) == 4);
    cr = {13, 21}; // the green one has moved along
    SendMessageW(k, EM_EXSETSEL, 0, LPARAM(&cr));
    is = {};
    is.cbSize = sizeof is;
    SendMessageW(k, EM_GETCHARFORMAT, SCF_SELECTION, LPARAM(&is));
    CHECK(is.crBackColor == RGB(0, 255, 0));
    SendMessageW(k, EM_SETEVENTMASK, 0, ENM_CHANGE);
    SendMessageW(k, EM_REPLACESEL, 0, LPARAM(L"x"));
    CHECK(changes == 1 && SendMessageW(k, EM_GETEVENTMASK, 0, 0) == ENM_CHANGE);
    SelectObject(d, oldBmp);
    DeleteObject(pic);
    DeleteObject(bmp);
    DeleteDC(d);
    DestroyWindow(top);
    std::puts("rich edit OK");
#ifndef _WIN32 // Windows: only with version 6 of the common controls, by a manifest
    // ---- 0.39.12: the parent draws a button, a picture beside its words
    {
        auto top2 = CreateWindowExW(0, L"yoursmoretest", L"b", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 40, 40, 300, 200, nullptr, nullptr, nullptr, nullptr);
        auto push = CreateWindowExW(0, L"BUTTON", L"Print", WS_CHILD | WS_VISIBLE, 10, 10, 100, 30, top2, HMENU(9), nullptr, nullptr);
        unsigned *q{}, *half{};
        auto m2 = CreateCompatibleDC(nullptr);
        auto shot2 = dib(100, 30, &q), dot = dib(16, 16, &half);
        for (int i = 0; i < 256; ++i)
            half[i] = i % 16 < 8 ? 0xff00c800u : 0; // its left half is seen
        SelectObject(m2, shot2);
        auto list = ImageList_Create(16, 16, ILC_COLOR32, 1, 0);
        CHECK(ImageList_Add(list, dot, nullptr) == 0);
        BUTTON_IMAGELIST bil{list, {0, 0, 3, 0}, BUTTON_IMAGELIST_ALIGN_RIGHT}, is2{};
        CHECK(SendMessageW(push, BCM_SETIMAGELIST, 0, LPARAM(&bil)) && SendMessageW(push, BCM_GETIMAGELIST, 0, LPARAM(&is2)) && is2.himl == list && is2.margin.right == 3);
        InvalidateRect(push, nullptr, TRUE);
        CHECK(PrintWindow(push, m2, 0) && asked && found(q, 3000, 0x00c800) == 128);
        skip = true;
        InvalidateRect(push, nullptr, TRUE);
        CHECK(PrintWindow(push, m2, 0) && found(q, 3000, 0xc80064) == 3000);
        skip = false;
        DestroyWindow(top2);
        ImageList_Destroy(list);
        DeleteDC(m2);
        DeleteObject(shot2);
        DeleteObject(dot);
        IFileOpenDialog *ask{};
        DWORD options = 0;
        IFileDialogCustomize *more{};
        CHECK(SUCCEEDED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&ask))) && SUCCEEDED(ask->GetOptions(&options)) && (options & FOS_FILEMUSTEXIST));
        CHECK(SUCCEEDED(ask->QueryInterface(IID_PPV_ARGS(&more))) && SUCCEEDED(more->AddText(1, L"which?")) && more->Release() && !ask->Release());
        IShellItem *home{};
        LPWSTR name{};
        CHECK(SUCCEEDED(SHCreateItemFromParsingName(L"/tmp", nullptr, IID_PPV_ARGS(&home))) && SUCCEEDED(home->GetDisplayName(SIGDN_FILESYSPATH, &name)) && std::wcsstr(name, L"tmp"));
        CoTaskMemFree(name);
        home->Release();
    }
    std::puts("custom drawing, pictures on buttons, the file dialog's objects OK");
#endif
    // ---- 0.39.11: found by Copilot's review, and beside it
    wchar_t s[80]{};
    CHECK(lstrcpynW(s, L"Vaco", 80) == s && lstrcpynW(s, L"Vaco", 3) == s && !std::wcscmp(s, L"Va"));
    CHECK(MultiByteToWideChar(1252, 0, "\x80\x92\xe9", 3, s, 80) == 3 && s[0] == 0x20ac && s[1] == 0x2019 && s[2] == 0xe9);
    char c1[8]{};
    BOOL lost = TRUE;
    CHECK(WideCharToMultiByte(1252, 0, L"\x20ac\x2019\xe9", 3, c1, 8, nullptr, &lost) == 3 && !std::memcmp(c1, "\x80\x92\xe9", 3) && !lost);
    CHECK(WideCharToMultiByte(1252, 0, L"\x732b", 1, c1, 8, "*", &lost) == 1 && c1[0] == '*' && lost);
    LONG minus = -5;
    DWORD big = 4000000000u;
    wsprintfW(s, L"%ld|%lu|%I64d|%lx|%s|%5d", minus, big, 1234567890123ll, big, L"cat", 7);
    CHECK(!std::wcscmp(s, L"-5|4000000000|1234567890123|ee6b2800|cat|    7"));
    static HANDLE mutex, taken_;
    static int inOther;
    mutex = CreateMutexW(nullptr, TRUE, nullptr);
    CHECK(WaitForSingleObject(mutex, 0) == WAIT_OBJECT_0); // twice by its owner
    auto other = [](LPVOID) -> DWORD {
        inOther = WaitForSingleObject(mutex, 0) == WAIT_TIMEOUT && !ReleaseMutex(mutex) && GetLastError() == ERROR_NOT_OWNER;
        return 0;
    };
    auto th = CreateThread(nullptr, 0, other, nullptr, 0, nullptr);
    CHECK(WaitForSingleObject(th, 5000) == WAIT_OBJECT_0 && inOther == 1);
    CloseHandle(th);
    CHECK(ReleaseMutex(mutex) && ReleaseMutex(mutex) && !ReleaseMutex(mutex));
    taken_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    th = CreateThread(nullptr, 0, [](LPVOID) -> DWORD { WaitForSingleObject(mutex, INFINITE); SetEvent(taken_); Sleep(50); return 0; }, nullptr, 0, nullptr);
    CHECK(WaitForSingleObject(taken_, 5000) == WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(mutex, 5000) == WAIT_ABANDONED && ReleaseMutex(mutex)); // the thread ended with it
    CHECK(WaitForSingleObject(mutex, 0) == WAIT_OBJECT_0 && ReleaseMutex(mutex) && !SetEvent(mutex));
    CloseHandle(th);
    CloseHandle(taken_);
    CloseHandle(mutex);
    // An event told of the end of a wait is told when the callback has come back, not before
    static int inside;
    inside = 0;
    auto go = CreateEventW(nullptr, FALSE, TRUE, nullptr), over = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    HANDLE slow{};
    CHECK(RegisterWaitForSingleObject(&slow, go, [](PVOID, BOOLEAN) { inside = 1; Sleep(150); inside = 2; }, nullptr, INFINITE, WT_EXECUTEDEFAULT));
    Sleep(60);
    CHECK(!UnregisterWaitEx(slow, over) && GetLastError() == ERROR_IO_PENDING);
    CHECK(WaitForSingleObject(over, 0) == WAIT_TIMEOUT && WaitForSingleObject(over, 5000) == WAIT_OBJECT_0 && inside == 2);
#ifndef _WIN32 // Microsoft's description forbids it; Wine 9 lets it pass
    HANDLE twice[]{over, over};
    CHECK(WaitForMultipleObjects(2, twice, TRUE, 0) == WAIT_FAILED && WaitForMultipleObjects(0, twice, FALSE, 0) == WAIT_FAILED);
#endif
    CloseHandle(go);
    CloseHandle(over);
    auto e1 = CreateEventW(nullptr, TRUE, FALSE, L"yours_more_event"), e2 = CreateEventW(nullptr, TRUE, FALSE, L"yours_more_event");
    CHECK(e1 && e2 && GetLastError() == ERROR_ALREADY_EXISTS && SetEvent(e1) && WaitForSingleObject(e2, 0) == WAIT_OBJECT_0);
    CloseHandle(e1);
    CloseHandle(e2);
    auto n1 = CreateMutexW(nullptr, FALSE, L"yours_more_test"), n2 = CreateMutexW(nullptr, FALSE, L"yours_more_test");
    CHECK(n1 && n2 && GetLastError() == ERROR_ALREADY_EXISTS);
    CloseHandle(n1);
    CloseHandle(n2);
    std::puts("strings, code page 1252, mutexes OK");
    { // pens with ends, corners and dashes; bitmaps of one bit
        auto d = CreateCompatibleDC(nullptr);
        BITMAPINFO i{};
        i.bmiHeader.biSize = sizeof i.bmiHeader;
        i.bmiHeader.biWidth = 60;
        i.bmiHeader.biHeight = -40;
        i.bmiHeader.biPlanes = 1;
        i.bmiHeader.biBitCount = 32;
        void *bits{};
        auto b = CreateDIBSection(d, &i, DIB_RGB_COLORS, &bits, nullptr, 0);
        auto was = SelectObject(d, b);
        const RECT all{0, 0, 60, 40};
        auto clear = [&] { FillRect(d, &all, HBRUSH(GetStockObject(BLACK_BRUSH))); };
        auto lit = [&](int x, int y) { return GetPixel(d, x, y) != 0; };
        LOGBRUSH white{BS_SOLID, RGB(255, 255, 255), 0};
        auto with = [&](HPEN p, auto draw) {
            clear();
            CHECK(p);
            auto old = SelectObject(d, p);
            draw();
            SelectObject(d, old);
            DeleteObject(p);
            return 0;
        };
        auto level = [&] { MoveToEx(d, 20, 20, nullptr); LineTo(d, 40, 20); };
        with(ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_FLAT | PS_JOIN_MITER, 7, &white, 0, nullptr), level);
        CHECK(lit(30, 20) && lit(30, 18) && lit(30, 22) && !lit(30, 25) && !lit(30, 15) && !lit(17, 20) && !lit(43, 20));
        with(ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_SQUARE | PS_JOIN_MITER, 9, &white, 0, nullptr), level);
        CHECK(lit(17, 17) && lit(43, 17) && lit(43, 23) && !lit(12, 20) && !lit(48, 20));
        with(ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_ROUND | PS_JOIN_ROUND, 9, &white, 0, nullptr), level);
        CHECK(lit(17, 20) && lit(43, 20) && !lit(16, 16) && !lit(44, 24));
        const POINT hook[]{{10, 30}, {30, 30}, {30, 10}};
        with(ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_FLAT | PS_JOIN_MITER, 9, &white, 0, nullptr), [&] { Polyline(d, hook, 3); });
        CHECK(lit(33, 33) && lit(20, 30) && lit(30, 15) && !lit(20, 20));
        with(ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_FLAT | PS_JOIN_BEVEL, 9, &white, 0, nullptr), [&] { Polyline(d, hook, 3); });
        CHECK(!lit(33, 33) && lit(30, 30) && lit(31, 31));
        // the pieces of one line lie over each other at the corner: with XOR they do not undo themselves
        SetROP2(d, R2_XORPEN);
        with(ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_FLAT | PS_JOIN_MITER, 9, &white, 0, nullptr), [&] { Polyline(d, hook, 3); });
        CHECK(lit(30, 30) && lit(28, 28) && lit(33, 33));
        SetROP2(d, R2_COPYPEN);
        const DWORD four[]{4, 4};
        with(ExtCreatePen(PS_GEOMETRIC | PS_USERSTYLE | PS_ENDCAP_FLAT | PS_JOIN_MITER, 1, &white, 2, four), [&] { MoveToEx(d, 0, 5, nullptr); LineTo(d, 60, 5); });
        int on = 0, changes = 0;
        for (int x = 0; x < 60; ++x)
            on += lit(x, 5), changes += x && lit(x, 5) != lit(x - 1, 5);
        CHECK(on > 24 && on < 38 && changes > 11 && changes < 17 && lit(1, 5) && !lit(6, 5));
        with(CreatePen(PS_DOT, 1, RGB(255, 255, 255)), [&] { SetBkMode(d, TRANSPARENT); MoveToEx(d, 0, 5, nullptr); LineTo(d, 60, 5); });
        on = 0;
        for (int x = 0; x < 60; ++x)
            on += lit(x, 5);
        CHECK(on > 20 && on < 40);
        // one bit: what is the background's colour becomes white; back again in the text's and the background's colours
        const BYTE rows[]{0xa0, 0, 0x40, 0};
        auto m = CreateBitmap(3, 2, 1, 1, rows);
        BITMAP bm{};
        CHECK(m && GetObjectW(m, sizeof bm, &bm) && bm.bmBitsPixel == 1 && bm.bmWidth == 3 && bm.bmHeight == 2);
        auto e = CreateCompatibleDC(nullptr);
        auto wasE = SelectObject(e, m);
        SetTextColor(d, RGB(10, 20, 30));
        SetBkColor(d, RGB(200, 100, 50));
        CHECK(BitBlt(d, 0, 0, 3, 2, e, 0, 0, SRCCOPY));
        CHECK(GetPixel(d, 0, 0) == RGB(200, 100, 50) && GetPixel(d, 1, 0) == RGB(10, 20, 30) && GetPixel(d, 1, 1) == RGB(200, 100, 50));
        auto k = CreateBitmap(3, 2, 1, 1, nullptr);
        SelectObject(e, k);
        CHECK(BitBlt(e, 0, 0, 3, 2, d, 0, 0, SRCCOPY));
        CHECK(GetPixel(e, 0, 0) == RGB(255, 255, 255) && GetPixel(e, 1, 0) == 0 && GetPixel(e, 2, 0) == RGB(255, 255, 255) && GetPixel(e, 0, 1) == 0);
        // a copy past the edges of its source: what there is
        clear();
        SetTextColor(d, 0);
        SetBkColor(d, RGB(255, 255, 255));
        SelectObject(e, wasE);
        auto small = CreateCompatibleBitmap(d, 4, 4);
        wasE = SelectObject(e, small);
        const RECT four4{0, 0, 4, 4};
        FillRect(e, &four4, HBRUSH(GetStockObject(WHITE_BRUSH)));
        CHECK(BitBlt(d, 10, 10, 20, 20, e, 0, 0, SRCCOPY) && lit(10, 10) && lit(13, 13));
        SelectObject(e, wasE);
        DeleteObject(small);
        SelectObject(d, was);
        DeleteDC(e);
        DeleteDC(d);
        DeleteObject(m);
        DeleteObject(k);
        DeleteObject(b);
        std::puts("pens, one-bit bitmaps OK");
    }
    std::puts("MORE_TEST RESULT: PASS");
    return 0;
}
