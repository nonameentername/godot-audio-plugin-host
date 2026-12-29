#ifndef GODOT_AUDIO_PLUGIN_HOST_NATIVE_WINDOW_H
#define GODOT_AUDIO_PLUGIN_HOST_NATIVE_WINDOW_H

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace audio_plugin_host {

/**
 * Lightweight cross-platform floating OS window for hosting native audio plugin UIs.
 *   - Linux:   X11 top-level Window loaded dynamically via libX11.so.6 (works on X11 and Wayland/XWayland)
 *   - Windows: Win32 HWND
 *   - macOS:   Cocoa NSWindow + NSView
 *
 * All methods must be called on the main/UI thread.
 */
class NativePluginWindow {
public:
    using ResizeCallback = std::function<void(int32_t width, int32_t height)>;
    using CloseCallback = std::function<void()>;

    NativePluginWindow();
    ~NativePluginWindow();

    NativePluginWindow(const NativePluginWindow &) = delete;
    NativePluginWindow &operator=(const NativePluginWindow &) = delete;

    /** Create a hidden native top-level window. Returns false on headless systems or error. */
    bool create(const std::string &title, int32_t width, int32_t height, bool resizable);

    /** Show and raise the window. */
    void show();

    /** Resize the window client area (programmatic; does not re-trigger ResizeCallback). */
    void resize(int32_t width, int32_t height);

    /** Enable or disable user resizing of the window. */
    void set_resizable(bool resizable);

    /** Update the window title. */
    void set_title(const std::string &title);

    /** Poll pending OS events for this window (invoking resize/close callbacks as needed). */
    void poll();

    /** Destroy the native window. */
    void close();

    bool is_open() const;

    /** Returns "x11", "win32", or "cocoa". */
    const char *get_api() const;

    /** Returns X11 Window (cast to void*), HWND, or NSView*. */
    void *get_native_handle() const;

    void set_resize_callback(ResizeCallback cb);
    void set_close_callback(CloseCallback cb);

    /** Pump application-level OS events when running standalone (CLI without Godot's main loop). */
    static void pump_os_events();

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};

/**
 * RAII guard that saves and restores the calling thread's active OpenGL context
 * (GLX/EGL on Linux, WGL on Windows, NSOpenGLContext on macOS).
 *
 * OpenGL-based plugin UIs (DPF/Pugl, JUCE, NanoVG, etc.) call glXMakeCurrent /
 * wglMakeCurrent / makeCurrentContext when creating, drawing, or destroying their
 * windows on the main thread and often unbind the context afterward. Restoring the
 * host's context prevents crashes in OpenGL hosts like Godot's Compatibility renderer.
 */
class ScopedGlContextGuard {
public:
    ScopedGlContextGuard();
    ~ScopedGlContextGuard();

    ScopedGlContextGuard(const ScopedGlContextGuard &) = delete;
    ScopedGlContextGuard &operator=(const ScopedGlContextGuard &) = delete;

private:
    void *primary_display = nullptr;
    void *primary_context = nullptr;
    uintptr_t primary_draw = 0;
    uintptr_t primary_read = 0;

    void *secondary_display = nullptr;
    void *secondary_context = nullptr;
    void *secondary_draw = nullptr;
    void *secondary_read = nullptr;
};

} // namespace audio_plugin_host

#endif /* GODOT_AUDIO_PLUGIN_HOST_NATIVE_WINDOW_H */
