#include "native_window.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <CoreGraphics/CoreGraphics.h>
#include <mutex>
#include <objc/message.h>
#include <objc/objc.h>
#include <objc/runtime.h>
#include <unordered_map>
#else
#include <dlfcn.h>
#endif

namespace audio_plugin_host {

#if defined(_WIN32)

// ============================================================================
// Windows (Win32 HWND)
// ============================================================================

namespace {

constexpr const wchar_t *kWindowClassName = L"AudioPluginHostNativeWindowClass";

std::wstring utf8_to_wide(const std::string &s) {
    if (s.empty()) {
        return {};
    }
    int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (len <= 0) {
        return {};
    }
    std::wstring out(static_cast<size_t>(len), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), len);
    return out;
}

DWORD make_window_style(bool resizable) {
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
    if (resizable) {
        style |= WS_THICKFRAME | WS_MAXIMIZEBOX;
    }
    return style;
}

} // namespace

struct NativePluginWindow::Impl {
    HWND hwnd = nullptr;
    int32_t width = 640;
    int32_t height = 480;
    bool resizable = true;
    bool open = false;
    bool user_closed = false;
    bool in_programmatic_resize = false;
    ResizeCallback on_resize;
    CloseCallback on_close;

    static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
        Impl *self = nullptr;
        if (msg == WM_NCCREATE) {
            auto *cs = reinterpret_cast<CREATESTRUCTW *>(lparam);
            self = static_cast<Impl *>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        } else {
            self = reinterpret_cast<Impl *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        }

        if (self != nullptr) {
            if (msg == WM_CLOSE) {
                self->user_closed = true;
                return 0;
            }
            if (msg == WM_SIZE && wparam != SIZE_MINIMIZED) {
                const int32_t nw = static_cast<int32_t>(LOWORD(lparam));
                const int32_t nh = static_cast<int32_t>(HIWORD(lparam));
                if (nw > 0 && nh > 0 && (nw != self->width || nh != self->height)) {
                    self->width = nw;
                    self->height = nh;
                    if (!self->in_programmatic_resize && self->on_resize) {
                        self->on_resize(nw, nh);
                    }
                }
            }
        }

        return DefWindowProcW(hwnd, msg, wparam, lparam);
    }

    static bool ensure_window_class() {
        static bool registered = false;
        if (registered) {
            return true;
        }
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = &Impl::wnd_proc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
        wc.lpszClassName = kWindowClassName;
        if (RegisterClassExW(&wc) != 0 || GetLastError() == ERROR_CLASS_ALREADY_EXISTS) {
            registered = true;
            return true;
        }
        return false;
    }
};

NativePluginWindow::NativePluginWindow() : impl(std::make_unique<Impl>()) {
}

NativePluginWindow::~NativePluginWindow() {
    close();
}

bool NativePluginWindow::create(const std::string &title, int32_t width, int32_t height, bool resizable) {
    close();
    if (!Impl::ensure_window_class()) {
        return false;
    }

    impl->width = std::max<int32_t>(width, 64);
    impl->height = std::max<int32_t>(height, 64);
    impl->resizable = resizable;
    impl->user_closed = false;

    const DWORD style = make_window_style(resizable);
    RECT rect = {0, 0, impl->width, impl->height};
    AdjustWindowRectEx(&rect, style, FALSE, 0);

    std::wstring wtitle = utf8_to_wide(title.empty() ? "Audio Plugin" : title);
    impl->hwnd = CreateWindowExW(0, kWindowClassName, wtitle.c_str(), style, CW_USEDEFAULT, CW_USEDEFAULT,
                                 rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr,
                                 GetModuleHandleW(nullptr), impl.get());
    if (impl->hwnd == nullptr) {
        return false;
    }

    impl->open = true;
    return true;
}

void NativePluginWindow::show() {
    if (impl->hwnd != nullptr) {
        ShowWindow(impl->hwnd, SW_SHOW);
        UpdateWindow(impl->hwnd);
    }
}

void NativePluginWindow::resize(int32_t width, int32_t height) {
    if (impl->hwnd == nullptr) {
        return;
    }
    impl->width = std::max<int32_t>(width, 64);
    impl->height = std::max<int32_t>(height, 64);

    const DWORD style = static_cast<DWORD>(GetWindowLongPtrW(impl->hwnd, GWL_STYLE));
    const DWORD ex_style = static_cast<DWORD>(GetWindowLongPtrW(impl->hwnd, GWL_EXSTYLE));
    RECT rect = {0, 0, impl->width, impl->height};
    AdjustWindowRectEx(&rect, style, FALSE, ex_style);

    impl->in_programmatic_resize = true;
    SetWindowPos(impl->hwnd, nullptr, 0, 0, rect.right - rect.left, rect.bottom - rect.top,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    impl->in_programmatic_resize = false;
}

void NativePluginWindow::set_resizable(bool resizable) {
    if (impl->hwnd == nullptr || impl->resizable == resizable) {
        return;
    }
    impl->resizable = resizable;
    const bool visible = IsWindowVisible(impl->hwnd) != FALSE;
    DWORD style = make_window_style(resizable);
    if (visible) {
        style |= WS_VISIBLE;
    }
    SetWindowLongPtrW(impl->hwnd, GWL_STYLE, static_cast<LONG_PTR>(style));
    resize(impl->width, impl->height);
}

void NativePluginWindow::set_title(const std::string &title) {
    if (impl->hwnd != nullptr) {
        std::wstring wtitle = utf8_to_wide(title);
        SetWindowTextW(impl->hwnd, wtitle.c_str());
    }
}

void NativePluginWindow::poll() {
    if (impl->hwnd == nullptr) {
        return;
    }
    MSG msg{};
    while (PeekMessageW(&msg, impl->hwnd, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (impl->user_closed) {
        impl->user_closed = false;
        if (impl->on_close) {
            impl->on_close();
        }
    }
}

void NativePluginWindow::close() {
    if (impl->hwnd != nullptr) {
        SetWindowLongPtrW(impl->hwnd, GWLP_USERDATA, 0);
        DestroyWindow(impl->hwnd);
        impl->hwnd = nullptr;
    }
    impl->open = false;
    impl->user_closed = false;
}

bool NativePluginWindow::is_open() const {
    return impl->open && impl->hwnd != nullptr;
}

const char *NativePluginWindow::get_api() const {
    return "win32";
}

void *NativePluginWindow::get_native_handle() const {
    return static_cast<void *>(impl->hwnd);
}

void NativePluginWindow::set_resize_callback(ResizeCallback cb) {
    impl->on_resize = std::move(cb);
}

void NativePluginWindow::set_close_callback(CloseCallback cb) {
    impl->on_close = std::move(cb);
}

void NativePluginWindow::pump_os_events() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

#elif defined(__APPLE__)

// ============================================================================
// macOS (Cocoa NSWindow + NSView via Objective-C runtime + AppKit)
// ============================================================================

namespace {

constexpr unsigned long kNSWindowStyleMaskTitled = 1ul << 0;
constexpr unsigned long kNSWindowStyleMaskClosable = 1ul << 1;
constexpr unsigned long kNSWindowStyleMaskMiniaturizable = 1ul << 2;
constexpr unsigned long kNSWindowStyleMaskResizable = 1ul << 3;
constexpr unsigned long kNSBackingStoreBuffered = 2ul;

std::mutex g_mac_windows_mutex;
std::unordered_map<void *, void *> g_mac_window_impls;

template <typename Ret, typename... Args> Ret objc_send(id target, const char *sel_name, Args... args) {
    using Fn = Ret (*)(id, SEL, Args...);
    return reinterpret_cast<Fn>(objc_msgSend)(target, sel_registerName(sel_name), args...);
}

CGRect objc_send_rect(id target, const char *sel_name) {
    SEL sel = sel_registerName(sel_name);
#if defined(__x86_64__)
    using Fn = void (*)(CGRect *, id, SEL);
    CGRect rect{};
    reinterpret_cast<Fn>(objc_msgSend_stret)(&rect, target, sel);
    return rect;
#else
    using Fn = CGRect (*)(id, SEL);
    return reinterpret_cast<Fn>(objc_msgSend)(target, sel);
#endif
}

id make_nsstring(const std::string &s) {
    id cls = reinterpret_cast<id>(objc_getClass("NSString"));
    return objc_send<id, const char *>(cls, "stringWithUTF8String:", s.c_str());
}

} // namespace

struct NativePluginWindow::Impl {
    id window = nullptr;
    id content_view = nullptr;
    id delegate = nullptr;
    int32_t width = 640;
    int32_t height = 480;
    bool resizable = true;
    bool open = false;
    bool user_closed = false;
    bool in_programmatic_resize = false;
    ResizeCallback on_resize;
    CloseCallback on_close;

    static Impl *lookup(id win) {
        std::lock_guard<std::mutex> lock(g_mac_windows_mutex);
        auto it = g_mac_window_impls.find(static_cast<void *>(win));
        return (it != g_mac_window_impls.end()) ? static_cast<Impl *>(it->second) : nullptr;
    }

    static BOOL delegate_window_should_close(id, SEL, id sender) {
        if (Impl *self = lookup(sender)) {
            self->user_closed = true;
        }
        return NO;
    }

    static void delegate_window_did_resize(id, SEL, id notification) {
        id sender = objc_send<id>(notification, "object");
        if (Impl *self = lookup(sender)) {
            if (self->content_view != nullptr) {
                CGRect frame = objc_send_rect(self->content_view, "frame");
                const int32_t nw = static_cast<int32_t>(frame.size.width);
                const int32_t nh = static_cast<int32_t>(frame.size.height);
                if (nw > 0 && nh > 0 && (nw != self->width || nh != self->height)) {
                    self->width = nw;
                    self->height = nh;
                    if (!self->in_programmatic_resize && self->on_resize) {
                        self->on_resize(nw, nh);
                    }
                }
            }
        }
    }

    static Class get_delegate_class() {
        static Class cls = nullptr;
        if (cls != nullptr) {
            return cls;
        }
        cls = objc_getClass("APHNativeWindowDelegate");
        if (cls != nullptr) {
            return cls;
        }
        Class super_cls = objc_getClass("NSObject");
        cls = objc_allocateClassPair(super_cls, "APHNativeWindowDelegate", 0);
        if (cls != nullptr) {
            class_addMethod(cls, sel_registerName("windowShouldClose:"),
                            reinterpret_cast<IMP>(&Impl::delegate_window_should_close), "c@:@");
            class_addMethod(cls, sel_registerName("windowDidResize:"),
                            reinterpret_cast<IMP>(&Impl::delegate_window_did_resize), "v@:@");
            objc_registerClassPair(cls);
        }
        return cls;
    }
};

NativePluginWindow::NativePluginWindow() : impl(std::make_unique<Impl>()) {
}

NativePluginWindow::~NativePluginWindow() {
    close();
}

bool NativePluginWindow::create(const std::string &title, int32_t width, int32_t height, bool resizable) {
    close();

    // Ensure NSApplication exists (needed for CLI; no-op inside Godot Editor).
    id ns_app_cls = reinterpret_cast<id>(objc_getClass("NSApplication"));
    if (ns_app_cls == nullptr) {
        return false;
    }
    objc_send<id>(ns_app_cls, "sharedApplication");

    impl->width = std::max<int32_t>(width, 64);
    impl->height = std::max<int32_t>(height, 64);
    impl->resizable = resizable;
    impl->user_closed = false;

    unsigned long style = kNSWindowStyleMaskTitled | kNSWindowStyleMaskClosable | kNSWindowStyleMaskMiniaturizable;
    if (resizable) {
        style |= kNSWindowStyleMaskResizable;
    }

    id win_cls = reinterpret_cast<id>(objc_getClass("NSWindow"));
    id win = objc_send<id>(win_cls, "alloc");
    if (win == nullptr) {
        return false;
    }

    CGRect rect = CGRectMake(200.0, 200.0, static_cast<CGFloat>(impl->width), static_cast<CGFloat>(impl->height));
    win = objc_send<id, CGRect, unsigned long, unsigned long, BOOL>(
        win, "initWithContentRect:styleMask:backing:defer:", rect, style, kNSBackingStoreBuffered, NO);
    if (win == nullptr) {
        return false;
    }

    objc_send<void, BOOL>(win, "setReleasedWhenClosed:", NO);
    objc_send<void, id>(win, "setTitle:", make_nsstring(title.empty() ? "Audio Plugin" : title));

    Class del_cls = Impl::get_delegate_class();
    if (del_cls != nullptr) {
        id del = objc_send<id>(objc_send<id>(reinterpret_cast<id>(del_cls), "alloc"), "init");
        impl->delegate = del;
        objc_send<void, id>(win, "setDelegate:", del);
    }

    impl->window = win;
    impl->content_view = objc_send<id>(win, "contentView");
    impl->open = true;

    {
        std::lock_guard<std::mutex> lock(g_mac_windows_mutex);
        g_mac_window_impls[static_cast<void *>(win)] = impl.get();
    }

    return impl->content_view != nullptr;
}

void NativePluginWindow::show() {
    if (impl->window != nullptr) {
        objc_send<void, id>(impl->window, "makeKeyAndOrderFront:", nullptr);
    }
}

void NativePluginWindow::resize(int32_t width, int32_t height) {
    if (impl->window == nullptr) {
        return;
    }
    impl->width = std::max<int32_t>(width, 64);
    impl->height = std::max<int32_t>(height, 64);
    impl->in_programmatic_resize = true;
    CGSize sz = CGSizeMake(static_cast<CGFloat>(impl->width), static_cast<CGFloat>(impl->height));
    objc_send<void, CGSize>(impl->window, "setContentSize:", sz);
    impl->in_programmatic_resize = false;
}

void NativePluginWindow::set_resizable(bool resizable) {
    if (impl->window == nullptr || impl->resizable == resizable) {
        return;
    }
    impl->resizable = resizable;
    unsigned long style = kNSWindowStyleMaskTitled | kNSWindowStyleMaskClosable | kNSWindowStyleMaskMiniaturizable;
    if (resizable) {
        style |= kNSWindowStyleMaskResizable;
    }
    objc_send<void, unsigned long>(impl->window, "setStyleMask:", style);
}

void NativePluginWindow::set_title(const std::string &title) {
    if (impl->window != nullptr) {
        objc_send<void, id>(impl->window, "setTitle:", make_nsstring(title));
    }
}

void NativePluginWindow::poll() {
    if (impl->user_closed) {
        impl->user_closed = false;
        if (impl->on_close) {
            impl->on_close();
        }
    }
}

void NativePluginWindow::close() {
    if (impl->window != nullptr) {
        {
            std::lock_guard<std::mutex> lock(g_mac_windows_mutex);
            g_mac_window_impls.erase(static_cast<void *>(impl->window));
        }
        objc_send<void, id>(impl->window, "setDelegate:", nullptr);
        objc_send<void>(impl->window, "close");
        objc_send<void>(impl->window, "release");
        impl->window = nullptr;
        impl->content_view = nullptr;
    }
    if (impl->delegate != nullptr) {
        objc_send<void>(impl->delegate, "release");
        impl->delegate = nullptr;
    }
    impl->open = false;
    impl->user_closed = false;
}

bool NativePluginWindow::is_open() const {
    return impl->open && impl->window != nullptr;
}

const char *NativePluginWindow::get_api() const {
    return "cocoa";
}

void *NativePluginWindow::get_native_handle() const {
    return static_cast<void *>(impl->content_view);
}

void NativePluginWindow::set_resize_callback(ResizeCallback cb) {
    impl->on_resize = std::move(cb);
}

void NativePluginWindow::set_close_callback(CloseCallback cb) {
    impl->on_close = std::move(cb);
}

void NativePluginWindow::pump_os_events() {
    id ns_app_cls = reinterpret_cast<id>(objc_getClass("NSApplication"));
    if (ns_app_cls == nullptr) {
        return;
    }
    id app = objc_send<id>(ns_app_cls, "sharedApplication");
    if (app == nullptr) {
        return;
    }
    id mode = make_nsstring("kCFRunLoopDefaultMode");
    while (true) {
        id ev = objc_send<id, unsigned long, id, id, BOOL>(app, "nextEventMatchingMask:untilDate:inMode:dequeue:", ~0ul,
                                                           nullptr, mode, YES);
        if (ev == nullptr) {
            break;
        }
        objc_send<void, id>(app, "sendEvent:", ev);
    }
    objc_send<void>(app, "updateWindows");
}

#else

// ============================================================================
// Linux (X11 via dlopen("libX11.so.6") — works on X11 and Wayland/XWayland)
// ============================================================================

namespace {

using XDisplay = struct _XDisplay;
using XWindow = unsigned long;
using XAtom = unsigned long;

constexpr int kXConfigureNotify = 22;
constexpr int kXClientMessage = 33;
constexpr long kXStructureNotifyMask = 1L << 17;
constexpr long kXPMinSize = 1L << 4;
constexpr long kXPMaxSize = 1L << 5;

struct XClientMessageEventCompat {
    int type;
    unsigned long serial;
    int send_event;
    XDisplay *display;
    XWindow window;
    XAtom message_type;
    int format;
    union {
        char b[20];
        short s[10];
        long l[5];
    } data;
};

struct XConfigureEventCompat {
    int type;
    unsigned long serial;
    int send_event;
    XDisplay *display;
    XWindow event;
    XWindow window;
    int x;
    int y;
    int width;
    int height;
    int border_width;
    XWindow above;
    int override_redirect;
};

union XEventCompat {
    int type;
    XClientMessageEventCompat xclient;
    XConfigureEventCompat xconfigure;
    long pad[24];
};

struct XSizeHintsCompat {
    long flags;
    int x, y;
    int width, height;
    int min_width, min_height;
    int max_width, max_height;
    int width_inc, height_inc;
    struct {
        int x;
        int y;
    } min_aspect, max_aspect;
    int base_width, base_height;
    int win_gravity;
};

struct X11Api {
    void *lib = nullptr;
    bool loaded = false;

    int (*XInitThreads)(void) = nullptr;
    XDisplay *(*XOpenDisplay)(const char *) = nullptr;
    int (*XCloseDisplay)(XDisplay *) = nullptr;
    int (*XDefaultScreen)(XDisplay *) = nullptr;
    XWindow (*XRootWindow)(XDisplay *, int) = nullptr;
    XWindow (*XCreateSimpleWindow)(XDisplay *, XWindow, int, int, unsigned int, unsigned int, unsigned int,
                                   unsigned long, unsigned long) = nullptr;
    int (*XDestroyWindow)(XDisplay *, XWindow) = nullptr;
    int (*XMapWindow)(XDisplay *, XWindow) = nullptr;
    int (*XResizeWindow)(XDisplay *, XWindow, unsigned int, unsigned int) = nullptr;
    int (*XStoreName)(XDisplay *, XWindow, const char *) = nullptr;
    XAtom (*XInternAtom)(XDisplay *, const char *, int) = nullptr;
    int (*XSetWMProtocols)(XDisplay *, XWindow, XAtom *, int) = nullptr;
    int (*XSelectInput)(XDisplay *, XWindow, long) = nullptr;
    void (*XSetWMNormalHints)(XDisplay *, XWindow, XSizeHintsCompat *) = nullptr;
    int (*XPending)(XDisplay *) = nullptr;
    int (*XNextEvent)(XDisplay *, XEventCompat *) = nullptr;
    int (*XFlush)(XDisplay *) = nullptr;
    int (*XSync)(XDisplay *, int) = nullptr;

    bool ensure_loaded() {
        if (loaded) {
            return lib != nullptr;
        }
        loaded = true;
        lib = dlopen("libX11.so.6", RTLD_LAZY | RTLD_LOCAL);
        if (lib == nullptr) {
            lib = dlopen("libX11.so", RTLD_LAZY | RTLD_LOCAL);
        }
        if (lib == nullptr) {
            return false;
        }

        auto load_sym = [&](auto &fn, const char *name) -> bool {
            fn = reinterpret_cast<std::remove_reference_t<decltype(fn)>>(dlsym(lib, name));
            return fn != nullptr;
        };

        XInitThreads = reinterpret_cast<int (*)(void)>(dlsym(lib, "XInitThreads"));
        const bool ok = load_sym(XOpenDisplay, "XOpenDisplay") && load_sym(XCloseDisplay, "XCloseDisplay") &&
                        load_sym(XDefaultScreen, "XDefaultScreen") && load_sym(XRootWindow, "XRootWindow") &&
                        load_sym(XCreateSimpleWindow, "XCreateSimpleWindow") &&
                        load_sym(XDestroyWindow, "XDestroyWindow") && load_sym(XMapWindow, "XMapWindow") &&
                        load_sym(XResizeWindow, "XResizeWindow") && load_sym(XStoreName, "XStoreName") &&
                        load_sym(XInternAtom, "XInternAtom") && load_sym(XSetWMProtocols, "XSetWMProtocols") &&
                        load_sym(XSelectInput, "XSelectInput") && load_sym(XSetWMNormalHints, "XSetWMNormalHints") &&
                        load_sym(XPending, "XPending") && load_sym(XNextEvent, "XNextEvent") &&
                        load_sym(XFlush, "XFlush") && load_sym(XSync, "XSync");
        if (!ok) {
            dlclose(lib);
            lib = nullptr;
            return false;
        }
        if (XInitThreads != nullptr) {
            XInitThreads();
        }
        return true;
    }
};

X11Api &get_x11() {
    static X11Api api;
    return api;
}

} // namespace

struct NativePluginWindow::Impl {
    XDisplay *display = nullptr;
    XWindow window = 0;
    XAtom wm_delete = 0;
    int32_t width = 640;
    int32_t height = 480;
    bool resizable = true;
    bool open = false;
    bool in_programmatic_resize = false;
    ResizeCallback on_resize;
    CloseCallback on_close;

    void apply_size_hints() {
        auto &x11 = get_x11();
        if (display == nullptr || window == 0) {
            return;
        }
        XSizeHintsCompat hints{};
        if (!resizable) {
            hints.flags = kXPMinSize | kXPMaxSize;
            hints.min_width = width;
            hints.min_height = height;
            hints.max_width = width;
            hints.max_height = height;
        } else {
            hints.flags = kXPMinSize;
            hints.min_width = 64;
            hints.min_height = 64;
        }
        x11.XSetWMNormalHints(display, window, &hints);
    }
};

NativePluginWindow::NativePluginWindow() : impl(std::make_unique<Impl>()) {
}

NativePluginWindow::~NativePluginWindow() {
    close();
}

bool NativePluginWindow::create(const std::string &title, int32_t width, int32_t height, bool resizable) {
    close();

    auto &x11 = get_x11();
    if (!x11.ensure_loaded()) {
        std::fprintf(stderr, "audio-plugin-host: libX11.so.6 not available; cannot open plugin UI window\n");
        return false;
    }

    impl->display = x11.XOpenDisplay(nullptr);
    if (impl->display == nullptr) {
        std::fprintf(stderr, "audio-plugin-host: XOpenDisplay failed (no DISPLAY?)\n");
        return false;
    }

    impl->width = std::max<int32_t>(width, 64);
    impl->height = std::max<int32_t>(height, 64);
    impl->resizable = resizable;

    const int screen = x11.XDefaultScreen(impl->display);
    const XWindow root = x11.XRootWindow(impl->display, screen);

    impl->window = x11.XCreateSimpleWindow(impl->display, root, 100, 100, static_cast<unsigned int>(impl->width),
                                           static_cast<unsigned int>(impl->height), 0, 0, 0x1e1e1e);
    if (impl->window == 0) {
        x11.XCloseDisplay(impl->display);
        impl->display = nullptr;
        return false;
    }

    x11.XStoreName(impl->display, impl->window, title.empty() ? "Audio Plugin" : title.c_str());
    impl->wm_delete = x11.XInternAtom(impl->display, "WM_DELETE_WINDOW", 0);
    x11.XSetWMProtocols(impl->display, impl->window, &impl->wm_delete, 1);
    x11.XSelectInput(impl->display, impl->window, kXStructureNotifyMask);
    impl->apply_size_hints();
    x11.XSync(impl->display, 0);

    impl->open = true;
    return true;
}

void NativePluginWindow::show() {
    auto &x11 = get_x11();
    if (impl->display != nullptr && impl->window != 0) {
        x11.XMapWindow(impl->display, impl->window);
        x11.XFlush(impl->display);
    }
}

void NativePluginWindow::resize(int32_t width, int32_t height) {
    auto &x11 = get_x11();
    if (impl->display == nullptr || impl->window == 0) {
        return;
    }
    impl->width = std::max<int32_t>(width, 64);
    impl->height = std::max<int32_t>(height, 64);
    impl->in_programmatic_resize = true;
    impl->apply_size_hints();
    x11.XResizeWindow(impl->display, impl->window, static_cast<unsigned int>(impl->width),
                      static_cast<unsigned int>(impl->height));
    x11.XFlush(impl->display);
    impl->in_programmatic_resize = false;
}

void NativePluginWindow::set_resizable(bool resizable) {
    if (impl->display == nullptr || impl->window == 0) {
        return;
    }
    impl->resizable = resizable;
    impl->apply_size_hints();
    get_x11().XFlush(impl->display);
}

void NativePluginWindow::set_title(const std::string &title) {
    auto &x11 = get_x11();
    if (impl->display != nullptr && impl->window != 0) {
        x11.XStoreName(impl->display, impl->window, title.c_str());
        x11.XFlush(impl->display);
    }
}

void NativePluginWindow::poll() {
    auto &x11 = get_x11();
    if (impl->display == nullptr || impl->window == 0) {
        return;
    }

    bool should_close = false;
    while (impl->display != nullptr && x11.XPending(impl->display) > 0) {
        XEventCompat ev{};
        x11.XNextEvent(impl->display, &ev);
        if (ev.type == kXClientMessage && static_cast<XAtom>(ev.xclient.data.l[0]) == impl->wm_delete) {
            should_close = true;
        } else if (ev.type == kXConfigureNotify && ev.xconfigure.window == impl->window) {
            const int32_t nw = ev.xconfigure.width;
            const int32_t nh = ev.xconfigure.height;
            if (nw > 0 && nh > 0 && (nw != impl->width || nh != impl->height)) {
                impl->width = nw;
                impl->height = nh;
                if (!impl->in_programmatic_resize && impl->on_resize) {
                    impl->on_resize(nw, nh);
                }
            }
        }
    }

    if (should_close && impl->on_close) {
        impl->on_close();
    }
}

void NativePluginWindow::close() {
    auto &x11 = get_x11();
    if (impl->display != nullptr) {
        if (impl->window != 0) {
            x11.XDestroyWindow(impl->display, impl->window);
            impl->window = 0;
        }
        x11.XFlush(impl->display);
        x11.XCloseDisplay(impl->display);
        impl->display = nullptr;
    }
    impl->open = false;
}

bool NativePluginWindow::is_open() const {
    return impl->open && impl->display != nullptr && impl->window != 0;
}

const char *NativePluginWindow::get_api() const {
    return "x11";
}

void *NativePluginWindow::get_native_handle() const {
    return reinterpret_cast<void *>(static_cast<uintptr_t>(impl->window));
}

void NativePluginWindow::set_resize_callback(ResizeCallback cb) {
    impl->on_resize = std::move(cb);
}

void NativePluginWindow::set_close_callback(CloseCallback cb) {
    impl->on_close = std::move(cb);
}

void NativePluginWindow::pump_os_events() {
    // Each X11 NativePluginWindow owns its own Display* and pumps it in poll().
}

#endif

// ============================================================================
// ScopedGlContextGuard — save/restore host OpenGL context around plugin UI calls
// ============================================================================

#if defined(_WIN32)

ScopedGlContextGuard::ScopedGlContextGuard() {
    HMODULE gl = GetModuleHandleA("opengl32.dll");
    if (gl == nullptr) {
        return;
    }
    using WglGetCurrentDCFn = HDC(WINAPI *)();
    using WglGetCurrentContextFn = HGLRC(WINAPI *)();
    auto get_dc = reinterpret_cast<WglGetCurrentDCFn>(GetProcAddress(gl, "wglGetCurrentDC"));
    auto get_ctx = reinterpret_cast<WglGetCurrentContextFn>(GetProcAddress(gl, "wglGetCurrentContext"));
    if (get_dc == nullptr || get_ctx == nullptr) {
        return;
    }
    HGLRC ctx = get_ctx();
    HDC dc = get_dc();
    if (ctx != nullptr && dc != nullptr) {
        primary_display = dc;
        primary_context = ctx;
    }
}

ScopedGlContextGuard::~ScopedGlContextGuard() {
    if (primary_context == nullptr || primary_display == nullptr) {
        return;
    }
    HMODULE gl = GetModuleHandleA("opengl32.dll");
    if (gl == nullptr) {
        return;
    }
    using WglGetCurrentDCFn = HDC(WINAPI *)();
    using WglGetCurrentContextFn = HGLRC(WINAPI *)();
    using WglMakeCurrentFn = BOOL(WINAPI *)(HDC, HGLRC);
    auto get_dc = reinterpret_cast<WglGetCurrentDCFn>(GetProcAddress(gl, "wglGetCurrentDC"));
    auto get_ctx = reinterpret_cast<WglGetCurrentContextFn>(GetProcAddress(gl, "wglGetCurrentContext"));
    auto make_cur = reinterpret_cast<WglMakeCurrentFn>(GetProcAddress(gl, "wglMakeCurrent"));
    if (make_cur == nullptr) {
        return;
    }
    if (get_ctx == nullptr || get_dc == nullptr || get_ctx() != static_cast<HGLRC>(primary_context) ||
        get_dc() != static_cast<HDC>(primary_display)) {
        make_cur(static_cast<HDC>(primary_display), static_cast<HGLRC>(primary_context));
    }
}

#elif defined(__APPLE__)

ScopedGlContextGuard::ScopedGlContextGuard() {
    id cls = reinterpret_cast<id>(objc_getClass("NSOpenGLContext"));
    if (cls == nullptr) {
        return;
    }
    id ctx = objc_send<id>(cls, "currentContext");
    if (ctx != nullptr) {
        objc_send<id>(ctx, "retain");
        primary_context = static_cast<void *>(ctx);
    }
}

ScopedGlContextGuard::~ScopedGlContextGuard() {
    if (primary_context == nullptr) {
        return;
    }
    id saved = static_cast<id>(primary_context);
    id cls = reinterpret_cast<id>(objc_getClass("NSOpenGLContext"));
    id cur = cls != nullptr ? objc_send<id>(cls, "currentContext") : nullptr;
    if (cur != saved) {
        objc_send<void>(saved, "makeCurrentContext");
    }
    objc_send<void>(saved, "release");
    primary_context = nullptr;
}

#else

namespace {

struct GlxApi {
    void *(*get_current_display)() = nullptr;
    void *(*get_current_context)() = nullptr;
    unsigned long (*get_current_drawable)() = nullptr;
    unsigned long (*get_current_read_drawable)() = nullptr;
    int (*make_context_current)(void *, unsigned long, unsigned long, void *) = nullptr;
    int (*make_current)(void *, unsigned long, void *) = nullptr;
    bool loaded = false;

    void try_load() {
        if (loaded) {
            return;
        }
        void *lib = dlopen("libGLX.so.0", RTLD_LAZY | RTLD_NOLOAD);
        if (lib == nullptr) {
            lib = dlopen("libGL.so.1", RTLD_LAZY | RTLD_NOLOAD);
        }
        auto resolve = [&](const char *sym) -> void * {
            void *fn = lib != nullptr ? dlsym(lib, sym) : nullptr;
            if (fn == nullptr) {
                fn = dlsym(RTLD_DEFAULT, sym);
            }
            return fn;
        };
        get_current_display = reinterpret_cast<void *(*)()>(resolve("glXGetCurrentDisplay"));
        get_current_context = reinterpret_cast<void *(*)()>(resolve("glXGetCurrentContext"));
        get_current_drawable = reinterpret_cast<unsigned long (*)()>(resolve("glXGetCurrentDrawable"));
        get_current_read_drawable = reinterpret_cast<unsigned long (*)()>(resolve("glXGetCurrentReadDrawable"));
        make_context_current =
            reinterpret_cast<int (*)(void *, unsigned long, unsigned long, void *)>(resolve("glXMakeContextCurrent"));
        make_current = reinterpret_cast<int (*)(void *, unsigned long, void *)>(resolve("glXMakeCurrent"));
        if (get_current_display && get_current_context && get_current_drawable &&
            (make_context_current || make_current)) {
            loaded = true;
        }
    }
};

struct EglApi {
    static constexpr int kEglDraw = 0x3059;
    static constexpr int kEglRead = 0x305A;

    void *(*get_current_display)() = nullptr;
    void *(*get_current_context)() = nullptr;
    void *(*get_current_surface)(int) = nullptr;
    unsigned int (*make_current)(void *, void *, void *, void *) = nullptr;
    bool loaded = false;

    void try_load() {
        if (loaded) {
            return;
        }
        void *lib = dlopen("libEGL.so.1", RTLD_LAZY | RTLD_NOLOAD);
        if (lib == nullptr) {
            return;
        }
        get_current_display = reinterpret_cast<void *(*)()>(dlsym(lib, "eglGetCurrentDisplay"));
        get_current_context = reinterpret_cast<void *(*)()>(dlsym(lib, "eglGetCurrentContext"));
        get_current_surface = reinterpret_cast<void *(*)(int)>(dlsym(lib, "eglGetCurrentSurface"));
        make_current = reinterpret_cast<unsigned int (*)(void *, void *, void *, void *)>(dlsym(lib, "eglMakeCurrent"));
        if (get_current_display && get_current_context && get_current_surface && make_current) {
            loaded = true;
        }
    }
};

GlxApi &get_glx() {
    static GlxApi api;
    api.try_load();
    return api;
}

EglApi &get_egl() {
    static EglApi api;
    api.try_load();
    return api;
}

} // namespace

ScopedGlContextGuard::ScopedGlContextGuard() {
    auto &glx = get_glx();
    if (glx.loaded) {
        void *ctx = glx.get_current_context();
        void *dpy = glx.get_current_display();
        if (ctx != nullptr && dpy != nullptr) {
            primary_display = dpy;
            primary_context = ctx;
            primary_draw = static_cast<uintptr_t>(glx.get_current_drawable());
            primary_read =
                glx.get_current_read_drawable ? static_cast<uintptr_t>(glx.get_current_read_drawable()) : primary_draw;
        }
    }

    auto &egl = get_egl();
    if (egl.loaded) {
        void *ctx = egl.get_current_context();
        void *dpy = egl.get_current_display();
        if (ctx != nullptr && dpy != nullptr) {
            secondary_display = dpy;
            secondary_context = ctx;
            secondary_draw = egl.get_current_surface(EglApi::kEglDraw);
            secondary_read = egl.get_current_surface(EglApi::kEglRead);
        }
    }
}

ScopedGlContextGuard::~ScopedGlContextGuard() {
    if (primary_context != nullptr && primary_display != nullptr) {
        auto &glx = get_glx();
        if (glx.loaded) {
            void *cur_ctx = glx.get_current_context();
            void *cur_dpy = glx.get_current_display();
            const uintptr_t cur_draw = static_cast<uintptr_t>(glx.get_current_drawable());
            if (cur_ctx != primary_context || cur_dpy != primary_display || cur_draw != primary_draw) {
                if (glx.make_context_current != nullptr) {
                    glx.make_context_current(primary_display, static_cast<unsigned long>(primary_draw),
                                             static_cast<unsigned long>(primary_read ? primary_read : primary_draw),
                                             primary_context);
                } else if (glx.make_current != nullptr) {
                    glx.make_current(primary_display, static_cast<unsigned long>(primary_draw), primary_context);
                }
            }
        }
    }

    if (secondary_context != nullptr && secondary_display != nullptr) {
        auto &egl = get_egl();
        if (egl.loaded) {
            void *cur_ctx = egl.get_current_context();
            void *cur_dpy = egl.get_current_display();
            void *cur_draw = egl.get_current_surface(EglApi::kEglDraw);
            if (cur_ctx != secondary_context || cur_dpy != secondary_display || cur_draw != secondary_draw) {
                egl.make_current(secondary_display, secondary_draw, secondary_read, secondary_context);
            }
        }
    }
}

#endif

} // namespace audio_plugin_host
