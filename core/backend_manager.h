#ifndef GODOT_AUDIO_PLUGIN_HOST_BACKEND_MANAGER_H
#define GODOT_AUDIO_PLUGIN_HOST_BACKEND_MANAGER_H

#include "audio_plugin_host_backend.h"
#include "native_window.h"

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace audio_plugin_host {

struct PluginRecord {
    std::string uri;
    std::string name;
    std::string format_id;
};

struct LoadedBackend {
    void *library_handle = nullptr;
    std::string library_path;
    AudioPluginHostBackend vtable{};
    std::string format_id;
    std::string display_name;

    LoadedBackend() = default;
    ~LoadedBackend();

    LoadedBackend(const LoadedBackend &) = delete;
    LoadedBackend &operator=(const LoadedBackend &) = delete;
};

struct InstanceHandle {
    AudioPluginHostBackendInstance vtable{};
    uint32_t abi_version = 1;
    std::string format_id;
    std::string uri;
    bool valid = false;

    std::unique_ptr<NativePluginWindow> ui_window;
    bool ui_open = false;
    std::atomic<bool> ui_close_requested{false};

    InstanceHandle() = default;
    ~InstanceHandle();

    InstanceHandle(const InstanceHandle &) = delete;
    InstanceHandle &operator=(const InstanceHandle &) = delete;

    int get_state(AudioPluginHostBlob *out_state);
    void free_state(AudioPluginHostBlob *state);
    int set_state(const uint8_t *data, size_t size);

    int has_ui() const;
    bool open_ui(const std::string &title);
    void close_ui();
    void poll_ui();
    bool is_ui_open() const;

private:
    static int s_request_resize(void *host_data, int32_t width, int32_t height);
    static void s_request_close(void *host_data);
};

class BackendManager {
private:
    mutable std::mutex mutex;
    std::vector<std::unique_ptr<LoadedBackend>> backends;

    LoadedBackend *find_backend_by_format_locked(const std::string &format_id) const;
    LoadedBackend *find_backend_for_uri_locked(const std::string &uri) const;

public:
    BackendManager() = default;
    ~BackendManager();

    BackendManager(const BackendManager &) = delete;
    BackendManager &operator=(const BackendManager &) = delete;

    /** Returns the directory containing the currently executing module (shared lib or executable). */
    static std::string get_current_module_dir();

    /** Load a single backend shared library. Returns true on success. */
    bool load_backend(const std::string &library_path);

    /** Scan dir_path for backend libraries matching platform naming conventions. Returns number newly loaded. */
    int load_backends_from_dir(const std::string &dir_path);

    void unload_all();

    int get_backend_count() const;
    std::string get_backend_format_id(int index) const;
    std::string get_backend_display_name(int index) const;

    void set_search_path(const std::string &format_id, const std::string &path);

    std::vector<PluginRecord> get_plugins(const std::string &format_id_filter = "", bool include_names = true) const;
    std::string get_plugin_name(const std::string &uri) const;
    std::string get_plugin_format(const std::string &uri) const;

    /**
     * Find a backend that can_load(uri), create an instance, and call load_plugin(uri).
     * Returns nullptr if no backend can load uri or if load_plugin fails.
     */
    std::unique_ptr<InstanceHandle> create_instance(const std::string &uri, double sample_rate,
                                                    int32_t block_size) const;
};

} // namespace audio_plugin_host

#endif /* GODOT_AUDIO_PLUGIN_HOST_BACKEND_MANAGER_H */
