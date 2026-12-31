static void mockLog(DWORD, DWORD&);
// Desktop finto (Progman > SHELLDLL_DefView > SysListView32) per provare in Wine.
static HWND mLV; static bool mDrag = false; static int mItem = -1; static POINT mOff;
static LRESULT CALLBACK mProg(HWND h, UINT u, WPARAM w, LPARAM l) { return DefWindowProcW(h, u, w, l); }
static LRESULT CALLBACK mView(HWND h, UINT u, WPARAM w, LPARAM l) {
    if (u == WM_NOTIFY && ((NMHDR*)l)->code == LVN_BEGINDRAG) {
        NMLISTVIEW* n = (NMLISTVIEW*)l; mItem = n->iItem; POINT p; ListView_GetItemPosition(mLV, mItem, &p); mOff = { n->ptAction.x - p.x, n->ptAction.y - p.y }; mDrag = true; SetCapture(h); return 0; }
    if (u == WM_LBUTTONUP && mDrag) { mDrag = false; ReleaseCapture(); int x = (short)LOWORD(l) - mOff.x, y = (short)HIWORD(l) - mOff.y;
        x = 20 + (int)lround((x - 20) / 76.) * 76; y = 20 + (int)lround((y - 20) / 100.) * 100; ListView_SetItemPosition32(mLV, mItem, x, y); return 0; }
    return DefWindowProcW(h, u, w, l);
}
static void mockStart() {
    HANDLE ev = CreateEventW(0, 0, 0, 0);
    std::thread([ev] {
        INITCOMMONCONTROLSEX ic{ sizeof ic, ICC_LISTVIEW_CLASSES }; InitCommonControlsEx(&ic);
        HINSTANCE I = GetModuleHandleW(0); int sw = GetSystemMetrics(SM_CXSCREEN), sh = GetSystemMetrics(SM_CYSCREEN);
        WNDCLASSW a{}; a.lpfnWndProc = mProg; a.hInstance = I; a.lpszClassName = L"Progman"; RegisterClassW(&a);
        a.lpfnWndProc = mView; a.lpszClassName = L"SHELLDLL_DefView"; RegisterClassW(&a);
        HWND p = CreateWindowExW(0, L"Progman", L"", WS_POPUP | WS_VISIBLE | WS_CLIPCHILDREN, 0, 0, sw, sh, 0, 0, I, 0);
        HWND v = CreateWindowExW(0, L"SHELLDLL_DefView", L"", WS_CHILD | WS_CLIPSIBLINGS | WS_VISIBLE, 0, 0, 420, 340, p, 0, I, 0);
        mLV = CreateWindowExW(0, L"SysListView32", L"", WS_CHILD | WS_VISIBLE | LVS_ICON, 0, 0, 420, 340, v, 0, I, 0);
        ListView_SetBkColor(mLV, RGB(20, 34, 70)); ListView_SetTextBkColor(mLV, CLR_NONE); ListView_SetTextColor(mLV, RGB(255, 255, 255));
        HIMAGELIST il = ImageList_Create(48, 48, ILC_COLOR32, 1, 1); HDC s = GetDC(0), d = CreateCompatibleDC(s); HBITMAP b = CreateCompatibleBitmap(s, 48, 48); HGDIOBJ o = SelectObject(d, b);
        RECT r{ 0,0,48,48 }; HBRUSH br = CreateSolidBrush(RGB(240, 170, 50)); FillRect(d, &r, br); SelectObject(d, o); ImageList_Add(il, b, 0);
        ListView_SetImageList(mLV, il, LVSIL_NORMAL); ListView_SetIconSpacing(mLV, 76, 100);
        for (int i = 0; i < 3; i++) { LVITEMW t{}; t.mask = LVIF_TEXT | LVIF_IMAGE; t.iItem = i; wchar_t n[8] = L"Icona0"; n[5] += i; t.pszText = n; SendMessageW(mLV, LVM_INSERTITEMW, 0, (LPARAM)&t); }
        SetTimer(0, 0, 3000, 0);
        SetEvent(ev); MSG m; bool done = false; while (GetMessageW(&m, 0, 0, 0)) { if (m.message == WM_TIMER && !m.hwnd && !done) { done = true; for (int i = 0; i < 3; i++) ListView_SetItemPosition32(mLV, i, 20 + 76 * i, 120); } TranslateMessage(&m); DispatchMessageW(&m); }
    }).detach();
    WaitForSingleObject(ev, 5000);
}
static void iconThread() {
    auto pr = std::make_shared<Profile>(); pr->size = 48; pr->base.assign(48, 0.f); DWORD lt = 0;
    while (!g_quit) {
        Snapshot s; s.tick = GetTickCount(); s.ok = true;
        for (int i = 0; i < 3; i++) { POINT p; ListView_GetItemPosition(mLV, i, &p); s.icons.push_back({ L"i" + std::to_wstring(i), p.x, p.y, ListView_GetItemState(mLV, i, LVIS_SELECTED) != 0, pr }); }
        { std::lock_guard<std::mutex> lk(g_mx); g_snap = s; }
        mockLog(s.tick, lt);
        WaitForSingleObject(g_wake, g_fastPoll ? 30 : 200);
    }
}
