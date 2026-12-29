#include "backend_manager.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace audio_plugin_host {

namespace {

void close_library(void *handle) {
    if (handle == nullptr) {
        return;
    }
#if defined(_WIN32)
    FreeLibrary(static_cast<HMODULE>(handle));
#else
    dlclose(handle);
#endif
}

bool validate_backend_vtable(const AudioPluginHostBackend &b) {
    if (b.abi_version < AUDIO_PLUGIN_HOST_BACKEND_ABI_VERSION_MIN ||
        b.abi_version > AUDIO_PLUGIN_HOST_BACKEND_ABI_VERSION) {
        return false;
    }
    if (b.format_id == nullptr || b.format_id[0] == '\0' || b.display_name == nullptr) {
        return false;
    }
    return b.can_load != nullptr && b.get_plugins != nullptr && b.free_plugin_list != nullptr &&
           b.get_plugin_name != nullptr && b.create_instance != nullptr && b.destroy != nullptr;
}

bool validate_instance_vtable(const AudioPluginHostBackendInstance &inst) {
    return inst.load_plugin != nullptr && inst.prepare != nullptr && inst.activate != nullptr &&
           inst.deactivate != nullptr && inst.perform != nullptr && inst.get_input_channel_count != nullptr &&
           inst.get_output_channel_count != nullptr && inst.get_input_channel_buffer != nullptr &&
           inst.get_output_channel_buffer != nullptr && inst.get_input_midi_count != nullptr &&
           inst.get_output_midi_count != nullptr && inst.write_midi_in != nullptr && inst.read_midi_out != nullptr &&
           inst.get_input_parameter_count != nullptr && inst.get_output_parameter_count != nullptr &&
           inst.get_input_parameter_info != nullptr && inst.get_output_parameter_info != nullptr &&
           inst.get_input_parameter_value != nullptr && inst.set_input_parameter_value != nullptr &&
           inst.get_output_parameter_value != nullptr && inst.set_output_parameter_value != nullptr &&
           inst.destroy != nullptr;
}

bool matches_backend_filename(const std::string &filename) {
#if defined(_WIN32)
    const std::string ext = ".dll";
    const bool has_prefix =
        filename.rfind("audio_plugin_host_", 0) == 0 || filename.rfind("libaudio_plugin_host_", 0) == 0;
#elif defined(__APPLE__)
    const std::string ext = ".dylib";
    const bool has_prefix =
        filename.rfind("libaudio_plugin_host_", 0) == 0 || filename.rfind("audio_plugin_host_", 0) == 0;
#else
    const std::string ext = ".so";
    const bool has_prefix =
        filename.rfind("libaudio_plugin_host_", 0) == 0 || filename.rfind("audio_plugin_host_", 0) == 0;
#endif
    if (!has_prefix || filename.size() <= ext.size()) {
        return false;
    }
    return filename.compare(filename.size() - ext.size(), ext.size(), ext) == 0;
}

void anchor_symbol() {
}

} // namespace

LoadedBackend::~LoadedBackend() {
    if (vtable.destroy != nullptr) {
        vtable.destroy(vtable.user_data);
    }
    vtable = AudioPluginHostBackend{};
    close_library(library_handle);
    library_handle = nullptr;
}

InstanceHandle::~InstanceHandle() {
    close_ui();
    if (valid && vtable.destroy != nullptr) {
        vtable.destroy(vtable.user_data);
    }
    vtable = AudioPluginHostBackendInstance{};
    valid = false;
}

int InstanceHandle::s_request_resize(void *host_data, int32_t width, int32_t height) {
    auto *self = static_cast<InstanceHandle *>(host_data);
    if (self == nullptr || !self->ui_window || width <= 0 || height <= 0) {
        return 0;
    }
    self->ui_window->resize(width, height);
    return 1;
}

void InstanceHandle::s_request_close(void *host_data) {
    auto *self = static_cast<InstanceHandle *>(host_data);
    if (self != nullptr) {
        self->ui_close_requested.store(true);
    }
}

int InstanceHandle::get_state(AudioPluginHostBlob *out_state) {
    if (!valid || out_state == nullptr) {
        return 0;
    }
    out_state->data = nullptr;
    out_state->size = 0;
    if (abi_version < 2 || vtable.get_state == nullptr) {
        return 0;
    }
    return vtable.get_state(vtable.user_data, out_state);
}

void InstanceHandle::free_state(AudioPluginHostBlob *state) {
    if (!valid || state == nullptr) {
        return;
    }
    if (abi_version >= 2 && vtable.free_state != nullptr) {
        vtable.free_state(vtable.user_data, state);
    } else {
        state->data = nullptr;
        state->size = 0;
    }
}

int InstanceHandle::set_state(const uint8_t *data, size_t size) {
    if (!valid || abi_version < 2 || vtable.set_state == nullptr) {
        return 0;
    }
    if (data == nullptr && size > 0) {
        return 0;
    }
    return vtable.set_state(vtable.user_data, data, size);
}

int InstanceHandle::has_ui() const {
    if (!valid || abi_version < 2 || vtable.has_ui == nullptr || vtable.open_ui == nullptr) {
        return AUDIO_PLUGIN_HOST_UI_NONE;
    }
    return vtable.has_ui(vtable.user_data);
}

bool InstanceHandle::open_ui(const std::string &title) {
    if (!valid || abi_version < 2 || vtable.has_ui == nullptr || vtable.open_ui == nullptr) {
        return false;
    }
    if (ui_open) {
        if (ui_window) {
            ui_window->show();
        }
        return true;
    }

    const int ui_type = vtable.has_ui(vtable.user_data);
    if (ui_type == AUDIO_PLUGIN_HOST_UI_NONE) {
        return false;
    }

    AudioPluginHostUiHostCallbacks callbacks{};
    callbacks.host_data = this;
    callbacks.request_resize = &InstanceHandle::s_request_resize;
    callbacks.request_close = &InstanceHandle::s_request_close;

    int32_t width = 640;
    int32_t height = 480;
    int resizable = 1;
    ui_close_requested.store(false);

    ScopedGlContextGuard gl_guard;

    if (ui_type == AUDIO_PLUGIN_HOST_UI_EMBEDDED) {
        auto win = std::make_unique<NativePluginWindow>();
        if (!win->create(title.empty() ? uri : title, width, height, true)) {
            return false;
        }
        win->set_close_callback([this]() { ui_close_requested.store(true); });
        win->set_resize_callback([this](int32_t w, int32_t h) {
            if (ui_open && abi_version >= 2 && vtable.resize_ui != nullptr) {
                ScopedGlContextGuard resize_gl_guard;
                vtable.resize_ui(vtable.user_data, w, h);
            }
        });

        ui_window = std::move(win);
        if (vtable.open_ui(vtable.user_data, ui_window->get_api(), ui_window->get_native_handle(), &callbacks, &width,
                           &height, &resizable) == 0) {
            ui_window->close();
            ui_window.reset();
            return false;
        }

        if (width > 0 && height > 0) {
            ui_window->resize(width, height);
        }
        ui_window->set_resizable(resizable != 0);
        ui_window->show();
        ui_open = true;
        return true;
    }

    if (ui_type == AUDIO_PLUGIN_HOST_UI_FLOATING) {
        if (vtable.open_ui(vtable.user_data, nullptr, nullptr, &callbacks, &width, &height, &resizable) == 0) {
            return false;
        }
        ui_open = true;
        return true;
    }

    return false;
}

void InstanceHandle::close_ui() {
    if (!ui_open && !ui_window) {
        return;
    }
    ScopedGlContextGuard gl_guard;
    const bool was_open = ui_open;
    ui_open = false;
    ui_close_requested.store(false);

    if (was_open && valid && abi_version >= 2 && vtable.close_ui != nullptr) {
        vtable.close_ui(vtable.user_data);
    }
    if (ui_window) {
        ui_window->close();
        ui_window.reset();
    }
}

void InstanceHandle::poll_ui() {
    if (!ui_open) {
        return;
    }
    ScopedGlContextGuard gl_guard;
    if (ui_window) {
        ui_window->poll();
    }
    if (ui_close_requested.exchange(false)) {
        close_ui();
        return;
    }
    if (valid && abi_version >= 2 && vtable.poll_ui != nullptr) {
        vtable.poll_ui(vtable.user_data);
    }
    if (ui_close_requested.exchange(false)) {
        close_ui();
    }
}

bool InstanceHandle::is_ui_open() const {
    return ui_open;
}

BackendManager::~BackendManager() {
    unload_all();
}

std::string BackendManager::get_current_module_dir() {
    namespace fs = std::filesystem;
#if defined(_WIN32)
    HMODULE module = nullptr;
    if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCSTR>(&anchor_symbol), &module)) {
        return {};
    }
    char path_buf[MAX_PATH];
    DWORD len = GetModuleFileNameA(module, path_buf, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) {
        return {};
    }
    return fs::path(path_buf).parent_path().string();
#else
    Dl_info info{};
    if (dladdr(reinterpret_cast<void *>(&anchor_symbol), &info) == 0 || info.dli_fname == nullptr) {
        return {};
    }
    std::error_code ec;
    fs::path p = fs::weakly_canonical(fs::path(info.dli_fname), ec);
    if (ec) {
        p = fs::path(info.dli_fname);
    }
    return p.parent_path().string();
#endif
}

LoadedBackend *BackendManager::find_backend_by_format_locked(const std::string &format_id) const {
    for (const auto &backend : backends) {
        if (backend->format_id == format_id) {
            return backend.get();
        }
    }
    return nullptr;
}

LoadedBackend *BackendManager::find_backend_for_uri_locked(const std::string &uri) const {
    if (uri.empty()) {
        return nullptr;
    }
    for (const auto &backend : backends) {
        if (backend->vtable.can_load(backend->vtable.user_data, uri.c_str()) != 0) {
            return backend.get();
        }
    }
    return nullptr;
}

bool BackendManager::load_backend(const std::string &library_path) {
    if (library_path.empty()) {
        return false;
    }

    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path canonical = fs::weakly_canonical(fs::path(library_path), ec);
    const std::string resolved_path = ec ? library_path : canonical.string();

    if (!fs::is_regular_file(fs::path(resolved_path), ec)) {
        std::fprintf(stderr, "audio-plugin-host: backend library not found: '%s'\n", resolved_path.c_str());
        return false;
    }

#if defined(_WIN32)
    HMODULE handle = LoadLibraryExA(resolved_path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (handle == nullptr) {
        std::fprintf(stderr, "audio-plugin-host: failed to load backend '%s' (Win32 error %lu)\n",
                     resolved_path.c_str(), static_cast<unsigned long>(GetLastError()));
        return false;
    }
    auto create_fn = reinterpret_cast<AudioPluginHostBackendCreateFn>(
        GetProcAddress(handle, AUDIO_PLUGIN_HOST_BACKEND_ENTRY_SYMBOL));
#else
    void *handle = dlopen(resolved_path.c_str(), RTLD_LOCAL | RTLD_NOW);
    if (handle == nullptr) {
        std::fprintf(stderr, "audio-plugin-host: failed to load backend '%s': %s\n", resolved_path.c_str(), dlerror());
        return false;
    }
    auto create_fn =
        reinterpret_cast<AudioPluginHostBackendCreateFn>(dlsym(handle, AUDIO_PLUGIN_HOST_BACKEND_ENTRY_SYMBOL));
#endif

    if (create_fn == nullptr) {
        std::fprintf(stderr, "audio-plugin-host: backend '%s' missing symbol '%s'\n", resolved_path.c_str(),
                     AUDIO_PLUGIN_HOST_BACKEND_ENTRY_SYMBOL);
        close_library(handle);
        return false;
    }

    AudioPluginHostBackend candidate{};
    if (create_fn(&candidate) == 0) {
        std::fprintf(stderr, "audio-plugin-host: backend '%s' creation returned failure\n", resolved_path.c_str());
        close_library(handle);
        return false;
    }

    if (!validate_backend_vtable(candidate)) {
        std::fprintf(stderr, "audio-plugin-host: backend '%s' has incompatible ABI (%u) or missing callbacks\n",
                     resolved_path.c_str(), candidate.abi_version);
        if (candidate.destroy != nullptr) {
            candidate.destroy(candidate.user_data);
        }
        close_library(handle);
        return false;
    }

    std::lock_guard<std::mutex> lock(mutex);
    if (find_backend_by_format_locked(candidate.format_id) != nullptr) {
        // Already loaded a backend for this format_id.
        candidate.destroy(candidate.user_data);
        close_library(handle);
        return true;
    }

    auto loaded = std::make_unique<LoadedBackend>();
    loaded->library_handle = handle;
    loaded->library_path = resolved_path;
    loaded->vtable = candidate;
    loaded->format_id = candidate.format_id;
    loaded->display_name = candidate.display_name;
    backends.push_back(std::move(loaded));
    return true;
}

int BackendManager::load_backends_from_dir(const std::string &dir_path) {
    if (dir_path.empty()) {
        return 0;
    }

    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::is_directory(fs::path(dir_path), ec)) {
        return 0;
    }

    std::vector<fs::path> candidates;
    for (const auto &entry : fs::directory_iterator(fs::path(dir_path), ec)) {
        if (ec) {
            break;
        }
        if (!entry.is_regular_file(ec)) {
            continue;
        }
        const std::string name = entry.path().filename().string();
        if (matches_backend_filename(name)) {
            candidates.push_back(entry.path());
        }
    }

    std::sort(candidates.begin(), candidates.end());

    int loaded_count = 0;
    for (const auto &path : candidates) {
        if (load_backend(path.string())) {
            loaded_count++;
        }
    }
    return loaded_count;
}

void BackendManager::unload_all() {
    std::lock_guard<std::mutex> lock(mutex);
    backends.clear();
}

int BackendManager::get_backend_count() const {
    std::lock_guard<std::mutex> lock(mutex);
    return static_cast<int>(backends.size());
}

std::string BackendManager::get_backend_format_id(int index) const {
    std::lock_guard<std::mutex> lock(mutex);
    if (index < 0 || static_cast<size_t>(index) >= backends.size()) {
        return {};
    }
    return backends[static_cast<size_t>(index)]->format_id;
}

std::string BackendManager::get_backend_display_name(int index) const {
    std::lock_guard<std::mutex> lock(mutex);
    if (index < 0 || static_cast<size_t>(index) >= backends.size()) {
        return {};
    }
    return backends[static_cast<size_t>(index)]->display_name;
}

void BackendManager::set_search_path(const std::string &format_id, const std::string &path) {
    std::lock_guard<std::mutex> lock(mutex);
    LoadedBackend *backend = find_backend_by_format_locked(format_id);
    if (backend != nullptr && backend->vtable.set_search_path != nullptr) {
        backend->vtable.set_search_path(backend->vtable.user_data, path.c_str());
    }
}

std::vector<PluginRecord> BackendManager::get_plugins(const std::string &format_id_filter, bool include_names) const {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<PluginRecord> results;

    for (const auto &backend : backends) {
        if (!format_id_filter.empty() && backend->format_id != format_id_filter) {
            continue;
        }

        AudioPluginHostPluginList list{};
        if (backend->vtable.get_plugins(backend->vtable.user_data, include_names ? 1 : 0, &list) != 0) {
            for (size_t i = 0; i < list.count; ++i) {
                PluginRecord rec;
                rec.uri = list.items[i].uri ? list.items[i].uri : "";
                rec.name = list.items[i].name ? list.items[i].name : "";
                rec.format_id = (list.items[i].format_id && list.items[i].format_id[0] != '\0')
                                    ? list.items[i].format_id
                                    : backend->format_id;
                results.push_back(std::move(rec));
            }
            backend->vtable.free_plugin_list(backend->vtable.user_data, &list);
        }
    }

    return results;
}

std::string BackendManager::get_plugin_name(const std::string &uri) const {
    std::lock_guard<std::mutex> lock(mutex);
    LoadedBackend *backend = find_backend_for_uri_locked(uri);
    if (backend == nullptr) {
        return {};
    }
    char buf[512];
    buf[0] = '\0';
    if (backend->vtable.get_plugin_name(backend->vtable.user_data, uri.c_str(), buf, sizeof(buf)) != 0) {
        return std::string(buf);
    }
    return {};
}

std::string BackendManager::get_plugin_format(const std::string &uri) const {
    std::lock_guard<std::mutex> lock(mutex);
    LoadedBackend *backend = find_backend_for_uri_locked(uri);
    if (backend == nullptr) {
        return {};
    }
    return backend->format_id;
}

std::unique_ptr<InstanceHandle> BackendManager::create_instance(const std::string &uri, double sample_rate,
                                                                int32_t block_size) const {
    std::lock_guard<std::mutex> lock(mutex);
    LoadedBackend *backend = find_backend_for_uri_locked(uri);
    if (backend == nullptr) {
        return nullptr;
    }

    AudioPluginHostBackendInstance inst{};
    if (backend->vtable.create_instance(backend->vtable.user_data, sample_rate, block_size, &inst) == 0) {
        return nullptr;
    }

    if (!validate_instance_vtable(inst)) {
        std::fprintf(stderr, "audio-plugin-host: backend '%s' returned incomplete instance vtable\n",
                     backend->format_id.c_str());
        if (inst.destroy != nullptr) {
            inst.destroy(inst.user_data);
        }
        return nullptr;
    }

    auto handle = std::make_unique<InstanceHandle>();
    handle->vtable = inst;
    handle->abi_version = backend->vtable.abi_version;
    handle->format_id = backend->format_id;
    handle->uri = uri;
    handle->valid = true;

    if (handle->vtable.load_plugin(handle->vtable.user_data, uri.c_str()) == 0) {
        return nullptr;
    }

    return handle;
}

} // namespace audio_plugin_host
