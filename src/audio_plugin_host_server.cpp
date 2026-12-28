#include "audio_plugin_host_server.h"
#include "audio_plugin_host_layout.h"
#include "audio_plugin_host_server_node.h"
#include "backend_manager.h"
#include "version_generated.gen.h"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/project_settings.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/scene_tree.hpp>
#include <godot_cpp/classes/window.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/callable_method_pointer.hpp>
#include <godot_cpp/variant/dictionary.hpp>

#include <filesystem>

namespace godot {

AudioPluginHostServer *AudioPluginHostServer::singleton = nullptr;

AudioPluginHostServer::AudioPluginHostServer() {
    host_context = audio_plugin_host_create();
    singleton = this;
    call_deferred("initialize");
}

AudioPluginHostServer::~AudioPluginHostServer() {
    finish();

    for (int i = 0; i < instances.size(); i++) {
        if (instances[i] != nullptr) {
            instances[i]->close_ui();
            instances[i]->stop();
            memdelete(instances[i]);
        }
    }

    instances.clear();
    instance_map.clear();

    if (host_context != nullptr) {
        audio_plugin_host_destroy(host_context);
        host_context = nullptr;
    }

    singleton = nullptr;
}

AudioPluginHostContext *AudioPluginHostServer::get_host_context() const {
    return host_context;
}

bool AudioPluginHostServer::get_solo_mode() const {
    return solo_mode;
}

void AudioPluginHostServer::set_edited(bool p_edited) {
    edited = p_edited;
}

bool AudioPluginHostServer::get_edited() const {
    return edited;
}

AudioPluginHostServer *AudioPluginHostServer::get_singleton() {
    return singleton;
}

void AudioPluginHostServer::add_property(const String &p_name, const Variant &p_default_value,
                                         GDExtensionVariantType p_extension_type, PropertyHint p_hint) {
    ProjectSettings *ps = ProjectSettings::get_singleton();
    if (ps == nullptr) {
        return;
    }

    if (Engine::get_singleton()->is_editor_hint() && !ps->has_setting(p_name)) {
        ps->set_setting(p_name, p_default_value);
        Dictionary property_info;
        property_info["name"] = p_name;
        property_info["type"] = p_extension_type;
        property_info["hint"] = p_hint;
        property_info["hint_string"] = "";
        ps->add_property_info(property_info);
        ps->set_initial_value(p_name, p_default_value);
        Error error = ps->save();
        ERR_FAIL_COND_MSG(error != OK, "Could not save project settings");
    }
}

static String resolve_host_dir_path(const String &p_path) {
    if (p_path.is_empty()) {
        return String();
    }

    ProjectSettings *ps = ProjectSettings::get_singleton();
    Engine *engine = Engine::get_singleton();
    if (engine != nullptr && !engine->is_editor_hint() && p_path.begins_with("res://")) {
        OS *os = OS::get_singleton();
        if (os != nullptr) {
            String exe_dir = os->get_executable_path().get_base_dir();
            String rel = p_path.trim_prefix("res://");
            String candidate = rel.is_empty() ? exe_dir : exe_dir.path_join(rel);
            if (DirAccess::dir_exists_absolute(candidate)) {
                return candidate;
            }
#if defined(__APPLE__)
            String bundle_res = exe_dir.path_join("../Resources");
            String mac_candidate = rel.is_empty() ? bundle_res : bundle_res.path_join(rel);
            if (DirAccess::dir_exists_absolute(mac_candidate)) {
                return mac_candidate;
            }
#endif
        }
    }

    return ps != nullptr ? ps->globalize_path(p_path) : p_path;
}

void AudioPluginHostServer::discover_backends() {
    if (host_context == nullptr) {
        return;
    }

    namespace fs = std::filesystem;

    // 1. Scan backends/ next to this GDExtension shared library (and parent dir for macOS .framework).
    const std::string module_dir = audio_plugin_host::BackendManager::get_current_module_dir();
    if (!module_dir.empty()) {
        fs::path mod_path(module_dir);
        audio_plugin_host_load_backends_dir(host_context, (mod_path / "backends").string().c_str());
        if (mod_path.extension() == ".framework") {
            audio_plugin_host_load_backends_dir(host_context, (mod_path.parent_path() / "backends").string().c_str());
        }
    }

    // 2. Scan custom backends_path from ProjectSettings if configured.
    ProjectSettings *ps = ProjectSettings::get_singleton();
    if (ps != nullptr && ps->has_setting("audio/audio-plugin-host/backends_path")) {
        String custom_dir = ps->get_setting("audio/audio-plugin-host/backends_path");
        if (!custom_dir.is_empty()) {
            String abs_dir = resolve_host_dir_path(custom_dir);
            CharString utf8 = abs_dir.utf8();
            audio_plugin_host_load_backends_dir(host_context, utf8.get_data());
        }
    }
}

void AudioPluginHostServer::apply_backend_search_paths() {
    if (host_context == nullptr) {
        return;
    }

    ProjectSettings *ps = ProjectSettings::get_singleton();
    const int32_t count = audio_plugin_host_get_backend_count(host_context);
    for (int32_t i = 0; i < count; ++i) {
        const char *fmt = audio_plugin_host_get_backend_format_id(host_context, i);
        if (fmt == nullptr || fmt[0] == '\0') {
            continue;
        }

        String setting_name = String("audio/audio-plugin-host/") + String::utf8(fmt) + String("_path");
        add_property(setting_name, String(""), GDEXTENSION_VARIANT_TYPE_STRING, PROPERTY_HINT_DIR);

        if (ps != nullptr && ps->has_setting(setting_name)) {
            String path = ps->get_setting(setting_name);
            if (!path.is_empty()) {
                String abs_path = resolve_host_dir_path(path);
                CharString utf8 = abs_path.utf8();
                audio_plugin_host_set_search_path(host_context, fmt, utf8.get_data());
            }
        }
    }
}

void AudioPluginHostServer::set_search_path(const String &p_format_id, const String &p_path) {
    if (host_context == nullptr || p_format_id.is_empty()) {
        return;
    }
    String abs_path = resolve_host_dir_path(p_path);
    CharString fmt_utf8 = p_format_id.utf8();
    CharString path_utf8 = abs_path.utf8();
    audio_plugin_host_set_search_path(host_context, fmt_utf8.get_data(), path_utf8.get_data());
}

void AudioPluginHostServer::initialize() {
    add_property("audio/audio-plugin-host/default_layout", String("res://default_plugin_layout.tres"),
                 GDEXTENSION_VARIANT_TYPE_STRING, PROPERTY_HINT_FILE);
    add_property("audio/audio-plugin-host/backends_path", String(""), GDEXTENSION_VARIANT_TYPE_STRING,
                 PROPERTY_HINT_DIR);
    add_property("audio/audio-plugin-host/hide_logs", true, GDEXTENSION_VARIANT_TYPE_BOOL, PROPERTY_HINT_NONE);

    discover_backends();
    apply_backend_search_paths();

    if (!load_default_layout()) {
        set_instance_count(1);
    }

    set_edited(false);

    if (!initialized) {
        SceneTree *tree = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
        if (tree != nullptr && tree->get_root() != nullptr) {
            Node *server_node = memnew(AudioPluginHostServerNode);
            tree->get_root()->add_child(server_node);
            server_node->set_process(true);
        }
    }

    start();
    initialized = true;
}

void AudioPluginHostServer::process() {
    for (int i = 0; i < instances.size(); i++) {
        AudioPluginHostInstance *inst = instances[i];
        if (inst == nullptr) {
            continue;
        }
        const bool was_open = inst->is_ui_open();
        inst->poll_ui();
        if (was_open && !inst->is_ui_open()) {
            edited = true;
        }
    }
}

void AudioPluginHostServer::close_all_uis() {
    for (int i = 0; i < instances.size(); i++) {
        if (instances[i] != nullptr) {
            instances[i]->close_ui();
        }
    }
}

void AudioPluginHostServer::thread_func() {
    int msdelay = 1000;
    while (!exit_thread) {
        if (!initialized) {
            OS::get_singleton()->delay_usec(10000);
            continue;
        }

        lock();

        bool use_solo = false;
        for (int i = 0; i < instances.size(); i++) {
            if (instances[i]->solo) {
                use_solo = true;
            }
        }

        if (use_solo != solo_mode) {
            solo_mode = use_solo;
        }

        unlock();
        OS::get_singleton()->delay_usec(msdelay * 1000);
    }
}

bool AudioPluginHostServer::load_backend(const String &p_library_path) {
    if (host_context == nullptr || p_library_path.is_empty()) {
        return false;
    }

    String abs_path = p_library_path;
    if (ProjectSettings::get_singleton() != nullptr) {
        abs_path = ProjectSettings::get_singleton()->globalize_path(p_library_path);
    }
    CharString utf8 = abs_path.utf8();
    const bool ok = audio_plugin_host_load_backend(host_context, utf8.get_data()) != 0;
    if (ok) {
        apply_backend_search_paths();
    }
    return ok;
}

int AudioPluginHostServer::load_backends_dir(const String &p_dir_path) {
    if (host_context == nullptr || p_dir_path.is_empty()) {
        return 0;
    }

    String abs_path = resolve_host_dir_path(p_dir_path);
    CharString utf8 = abs_path.utf8();
    const int loaded = audio_plugin_host_load_backends_dir(host_context, utf8.get_data());
    if (loaded > 0) {
        apply_backend_search_paths();
    }
    return loaded;
}

PackedStringArray AudioPluginHostServer::get_backends() const {
    PackedStringArray result;
    if (host_context == nullptr) {
        return result;
    }
    const int32_t count = audio_plugin_host_get_backend_count(host_context);
    for (int32_t i = 0; i < count; ++i) {
        const char *fmt = audio_plugin_host_get_backend_format_id(host_context, i);
        if (fmt != nullptr) {
            result.push_back(String::utf8(fmt));
        }
    }
    return result;
}

String AudioPluginHostServer::get_backend_display_name(const String &p_format_id) const {
    if (host_context == nullptr) {
        return String();
    }
    const int32_t count = audio_plugin_host_get_backend_count(host_context);
    for (int32_t i = 0; i < count; ++i) {
        const char *fmt = audio_plugin_host_get_backend_format_id(host_context, i);
        if (fmt != nullptr && String::utf8(fmt) == p_format_id) {
            const char *name = audio_plugin_host_get_backend_display_name(host_context, i);
            return name != nullptr ? String::utf8(name) : p_format_id;
        }
    }
    return String();
}

void AudioPluginHostServer::set_instance_count(int p_count) {
    ERR_FAIL_COND(p_count < 1);
    ERR_FAIL_INDEX(p_count, 256);

    edited = true;

    int cb = instances.size();

    if (p_count < instances.size()) {
        for (int i = p_count; i < instances.size(); i++) {
            instances[i]->stop();
            instance_map.erase(instances[i]->instance_name);
            memdelete(instances[i]);
        }
    }

    instances.resize(p_count);

    for (int i = cb; i < instances.size(); i++) {
        String attempt = "New Instance";
        int attempts = 1;
        while (true) {
            bool name_free = true;
            for (int j = 0; j < i; j++) {
                if (instances[j]->instance_name == attempt) {
                    name_free = false;
                    break;
                }
            }

            if (!name_free) {
                attempts++;
                attempt = "New Instance " + itos(attempts);
            } else {
                break;
            }
        }

        if (i == 0) {
            attempt = "Main";
        }

        instances.write[i] = memnew(AudioPluginHostInstance);
        instances[i]->instance_name = attempt;
        instances[i]->solo = false;
        instances[i]->mute = false;
        instances[i]->bypass = false;
        instances[i]->volume_db = 0.0f;
        instances[i]->uri = "";

        instance_map[attempt] = instances[i];

        if (!instances[i]->is_connected("plugin_ready", Callable(this, "on_ready"))) {
            instances[i]->connect("plugin_ready", Callable(this, "on_ready"), CONNECT_DEFERRED);
        }
    }

    emit_signal("layout_changed");
}

int AudioPluginHostServer::get_instance_count() const {
    if (!initialized) {
        return 0;
    }
    return instances.size();
}

void AudioPluginHostServer::remove_instance(int p_index) {
    ERR_FAIL_INDEX(p_index, instances.size());
    ERR_FAIL_COND(p_index == 0);

    edited = true;

    instances[p_index]->stop();
    instance_map.erase(instances[p_index]->instance_name);
    memdelete(instances[p_index]);
    instances.remove_at(p_index);

    emit_signal("layout_changed");
}

void AudioPluginHostServer::add_instance(int p_at_pos) {
    edited = true;

    if (p_at_pos >= instances.size()) {
        p_at_pos = -1;
    } else if (p_at_pos == 0) {
        if (instances.size() > 1) {
            p_at_pos = 1;
        } else {
            p_at_pos = -1;
        }
    }

    String attempt = "New Instance";
    int attempts = 1;
    while (true) {
        bool name_free = true;
        for (int j = 0; j < instances.size(); j++) {
            if (instances[j]->instance_name == attempt) {
                name_free = false;
                break;
            }
        }

        if (!name_free) {
            attempts++;
            attempt = "New Instance " + itos(attempts);
        } else {
            break;
        }
    }

    AudioPluginHostInstance *instance = memnew(AudioPluginHostInstance);
    instance->instance_name = attempt;
    instance->solo = false;
    instance->mute = false;
    instance->bypass = false;
    instance->volume_db = 0.0f;
    instance->uri = "";

    if (!instance->is_connected("plugin_ready", Callable(this, "on_ready"))) {
        instance->connect("plugin_ready", Callable(this, "on_ready"), CONNECT_DEFERRED);
    }

    instance_map[attempt] = instance;

    if (p_at_pos == -1) {
        instances.push_back(instance);
    } else {
        instances.insert(p_at_pos, instance);
    }

    emit_signal("layout_changed");
}

void AudioPluginHostServer::move_instance(int p_index, int p_to_pos) {
    ERR_FAIL_COND(p_index < 1 || p_index >= instances.size());
    ERR_FAIL_COND(p_to_pos != -1 && (p_to_pos < 1 || p_to_pos > instances.size()));

    edited = true;

    if (p_index == p_to_pos) {
        return;
    }

    AudioPluginHostInstance *instance = instances[p_index];
    instances.remove_at(p_index);

    if (p_to_pos == -1) {
        instances.push_back(instance);
    } else if (p_to_pos < p_index) {
        instances.insert(p_to_pos, instance);
    } else {
        instances.insert(p_to_pos - 1, instance);
    }

    emit_signal("layout_changed");
}

void AudioPluginHostServer::set_instance_name(int p_index, const String &p_name) {
    ERR_FAIL_INDEX(p_index, instances.size());
    if (p_index == 0 && p_name != "Main") {
        return;
    }

    edited = true;

    if (instances[p_index]->instance_name == p_name) {
        return;
    }

    String attempt = p_name;
    int attempts = 1;

    while (true) {
        bool name_free = true;
        for (int i = 0; i < instances.size(); i++) {
            if (instances[i]->instance_name == attempt) {
                name_free = false;
                break;
            }
        }

        if (name_free) {
            break;
        }

        attempts++;
        attempt = p_name + String(" ") + itos(attempts);
    }
    instance_map.erase(instances[p_index]->instance_name);
    instances[p_index]->instance_name = attempt;
    instance_map[attempt] = instances[p_index];

    emit_signal("layout_changed");
}

String AudioPluginHostServer::get_instance_name(int p_index) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), String());
    return instances[p_index]->instance_name;
}

int AudioPluginHostServer::get_instance_index(const StringName &p_name) const {
    for (int i = 0; i < instances.size(); ++i) {
        if (instances[i]->instance_name == p_name) {
            return i;
        }
    }
    return -1;
}

String AudioPluginHostServer::get_name_options() const {
    String options;
    for (int i = 0; i < get_instance_count(); i++) {
        if (i > 0) {
            options += ",";
        }
        options += get_instance_name(i);
    }
    return options;
}

int AudioPluginHostServer::get_channel_count(int p_index) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), 0);
    return instances[p_index]->get_output_channel_count();
}

void AudioPluginHostServer::set_volume_db(int p_index, float p_volume_db) {
    ERR_FAIL_INDEX(p_index, instances.size());
    edited = true;
    instances[p_index]->volume_db = p_volume_db;
}

float AudioPluginHostServer::get_volume_db(int p_index) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), 0.0f);
    return instances[p_index]->volume_db;
}

void AudioPluginHostServer::set_uri(int p_index, const String &p_uri) {
    ERR_FAIL_INDEX(p_index, instances.size());
    edited = true;
    instances[p_index]->set_uri(p_uri);
}

String AudioPluginHostServer::get_uri(int p_index) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), String());
    return instances[p_index]->uri;
}

void AudioPluginHostServer::set_solo(int p_index, bool p_enable) {
    ERR_FAIL_INDEX(p_index, instances.size());
    edited = true;
    instances[p_index]->solo = p_enable;
}

bool AudioPluginHostServer::is_solo(int p_index) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), false);
    return instances[p_index]->solo;
}

void AudioPluginHostServer::set_mute(int p_index, bool p_enable) {
    ERR_FAIL_INDEX(p_index, instances.size());
    edited = true;
    instances[p_index]->mute = p_enable;
}

bool AudioPluginHostServer::is_mute(int p_index) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), false);
    return instances[p_index]->mute;
}

void AudioPluginHostServer::set_bypass(int p_index, bool p_enable) {
    ERR_FAIL_INDEX(p_index, instances.size());
    edited = true;
    instances[p_index]->bypass = p_enable;
}

bool AudioPluginHostServer::is_bypassing(int p_index) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), false);
    return instances[p_index]->bypass;
}

float AudioPluginHostServer::get_channel_peak_volume_db(int p_index, int p_channel) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), AUDIO_PLUGIN_HOST_AUDIO_MIN_PEAK_DB);
    ERR_FAIL_INDEX_V(p_channel, static_cast<int>(instances[p_index]->output_channels.size()),
                     AUDIO_PLUGIN_HOST_AUDIO_MIN_PEAK_DB);
    return instances[p_index]->output_channels[static_cast<size_t>(p_channel)].peak_volume;
}

bool AudioPluginHostServer::is_channel_active(int p_index, int p_channel) const {
    ERR_FAIL_INDEX_V(p_index, instances.size(), false);
    if (p_channel < 0 || static_cast<size_t>(p_channel) >= instances[p_index]->output_channels.size()) {
        return false;
    }
    return instances[p_index]->output_channels[static_cast<size_t>(p_channel)].active;
}

bool AudioPluginHostServer::load_default_layout() {
    if (layout_loaded) {
        return true;
    }

    String layout_path;
    ProjectSettings *ps = ProjectSettings::get_singleton();
    if (ps != nullptr && ps->has_setting("audio/audio-plugin-host/default_layout")) {
        layout_path = ps->get_setting("audio/audio-plugin-host/default_layout");
    }

    if (layout_path.is_empty() || layout_path.get_file() == "<null>") {
        layout_path = "res://default_plugin_layout.tres";
    }

    if (ResourceLoader::get_singleton()->exists(layout_path)) {
        Ref<AudioPluginHostLayout> default_layout = ResourceLoader::get_singleton()->load(layout_path);
        if (default_layout.is_valid()) {
            set_layout(default_layout);
            emit_signal("layout_changed");
            return true;
        }
    }

    return false;
}

void AudioPluginHostServer::set_layout(const Ref<AudioPluginHostLayout> &p_layout) {
    ERR_FAIL_COND(p_layout.is_null() || p_layout->instances.size() == 0);

    int prev_size = instances.size();
    int new_size = p_layout->instances.size();

    if (new_size < prev_size) {
        for (int i = new_size; i < prev_size; i++) {
            instances[i]->stop();
            memdelete(instances[i]);
        }
    }

    instances.resize(new_size);
    instance_map.clear();

    for (int i = 0; i < new_size; i++) {
        AudioPluginHostInstance *instance;
        if (i >= prev_size) {
            instance = memnew(AudioPluginHostInstance);
        } else {
            instance = instances[i];
            instance->reset();
        }

        if (i == 0) {
            instance->instance_name = "Main";
        } else {
            instance->instance_name = p_layout->instances[i].name;
        }

        instance->solo = p_layout->instances[i].solo;
        instance->mute = p_layout->instances[i].mute;
        instance->bypass = p_layout->instances[i].bypass;
        instance->volume_db = p_layout->instances[i].volume_db;
        instance->uri = p_layout->instances[i].uri;
        instance->pending_state = p_layout->instances[i].state;
        instance_map[instance->instance_name] = instance;
        instances.write[i] = instance;

        instance->call_deferred("initialize");
        if (!instance->is_connected("plugin_ready", Callable(this, "on_ready"))) {
            instance->connect("plugin_ready", Callable(this, "on_ready"), CONNECT_DEFERRED);
        }
    }
    edited = false;
    layout_loaded = true;
}

void AudioPluginHostServer::on_ready(const String &p_instance_name) {
    emit_signal("plugin_ready", p_instance_name);
}

Ref<AudioPluginHostLayout> AudioPluginHostServer::generate_layout() const {
    Ref<AudioPluginHostLayout> state;
    state.instantiate();

    state->instances.resize(instances.size());

    for (int i = 0; i < instances.size(); i++) {
        state->instances.write[i].name = instances[i]->instance_name;
        state->instances.write[i].mute = instances[i]->mute;
        state->instances.write[i].solo = instances[i]->solo;
        state->instances.write[i].bypass = instances[i]->bypass;
        state->instances.write[i].volume_db = instances[i]->volume_db;
        state->instances.write[i].uri = instances[i]->uri;
        state->instances.write[i].state = instances[i]->get_state();
    }

    return state;
}

Error AudioPluginHostServer::start() {
    thread_exited = false;
    exit_thread = false;
    thread.instantiate();
    mutex.instantiate();
    thread->start(callable_mp(this, &AudioPluginHostServer::thread_func), Thread::PRIORITY_NORMAL);
    return OK;
}

void AudioPluginHostServer::lock() {
    if (thread.is_null() || mutex.is_null()) {
        return;
    }
    mutex->lock();
}

void AudioPluginHostServer::unlock() {
    if (thread.is_null() || mutex.is_null()) {
        return;
    }
    mutex->unlock();
}

void AudioPluginHostServer::finish() {
    exit_thread = true;
    if (thread.is_valid() && thread->is_started()) {
        thread->wait_to_finish();
    }
}

TypedArray<String> AudioPluginHostServer::get_plugins(const String &p_format_id) const {
    TypedArray<String> result;
    if (host_context == nullptr) {
        return result;
    }

    CharString fmt_utf8 = p_format_id.utf8();
    const char *fmt_ptr = p_format_id.is_empty() ? nullptr : fmt_utf8.get_data();

    AudioPluginHostPluginList list{};
    if (audio_plugin_host_get_plugins(host_context, fmt_ptr, 0, &list) != 0) {
        for (size_t i = 0; i < list.count; ++i) {
            if (list.items[i].uri != nullptr) {
                result.push_back(String::utf8(list.items[i].uri));
            }
        }
        audio_plugin_host_free_plugin_list(&list);
    }

    return result;
}

String AudioPluginHostServer::get_plugin_name(const String &p_uri) const {
    if (host_context == nullptr || p_uri.is_empty()) {
        return String();
    }

    CharString uri_utf8 = p_uri.utf8();
    char buf[512];
    buf[0] = '\0';
    if (audio_plugin_host_get_plugin_name(host_context, uri_utf8.get_data(), buf, sizeof(buf)) != 0) {
        return String::utf8(buf);
    }
    return String();
}

String AudioPluginHostServer::get_plugin_format(const String &p_uri) const {
    if (host_context == nullptr || p_uri.is_empty()) {
        return String();
    }

    CharString uri_utf8 = p_uri.utf8();
    const char *fmt = audio_plugin_host_get_plugin_format(host_context, uri_utf8.get_data());
    return fmt != nullptr ? String::utf8(fmt) : String();
}

AudioPluginHostInstance *AudioPluginHostServer::get_instance(const String &p_name) {
    if (instance_map.has(p_name)) {
        return instance_map.get(p_name);
    }
    return nullptr;
}

AudioPluginHostInstance *AudioPluginHostServer::get_instance_by_index(int p_index) {
    ERR_FAIL_INDEX_V(p_index, instances.size(), nullptr);
    return instances.get(p_index);
}

String AudioPluginHostServer::get_version() const {
    return GODOT_AUDIO_PLUGIN_HOST_VERSION;
}

String AudioPluginHostServer::get_build() const {
    return GODOT_AUDIO_PLUGIN_HOST_BUILD;
}

void AudioPluginHostServer::_bind_methods() {
    ClassDB::bind_method(D_METHOD("initialize"), &AudioPluginHostServer::initialize);

    ClassDB::bind_method(D_METHOD("get_version"), &AudioPluginHostServer::get_version);
    ClassDB::bind_method(D_METHOD("get_build"), &AudioPluginHostServer::get_build);

    ClassDB::bind_method(D_METHOD("load_backend", "library_path"), &AudioPluginHostServer::load_backend);
    ClassDB::bind_method(D_METHOD("load_backends_dir", "dir_path"), &AudioPluginHostServer::load_backends_dir);
    ClassDB::bind_method(D_METHOD("set_search_path", "format_id", "path"), &AudioPluginHostServer::set_search_path);
    ClassDB::bind_method(D_METHOD("get_backends"), &AudioPluginHostServer::get_backends);
    ClassDB::bind_method(D_METHOD("get_backend_display_name", "format_id"),
                         &AudioPluginHostServer::get_backend_display_name);

    ClassDB::bind_method(D_METHOD("set_edited", "edited"), &AudioPluginHostServer::set_edited);
    ClassDB::bind_method(D_METHOD("get_edited"), &AudioPluginHostServer::get_edited);

    ClassDB::bind_method(D_METHOD("set_instance_count", "amount"), &AudioPluginHostServer::set_instance_count);
    ClassDB::bind_method(D_METHOD("get_instance_count"), &AudioPluginHostServer::get_instance_count);

    ClassDB::bind_method(D_METHOD("remove_instance", "index"), &AudioPluginHostServer::remove_instance);
    ClassDB::bind_method(D_METHOD("add_instance", "at_position"), &AudioPluginHostServer::add_instance, DEFVAL(-1));
    ClassDB::bind_method(D_METHOD("move_instance", "index", "to_index"), &AudioPluginHostServer::move_instance);

    ClassDB::bind_method(D_METHOD("set_instance_name", "index", "name"), &AudioPluginHostServer::set_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_name", "index"), &AudioPluginHostServer::get_instance_name);
    ClassDB::bind_method(D_METHOD("get_instance_index", "name"), &AudioPluginHostServer::get_instance_index);

    ClassDB::bind_method(D_METHOD("get_name_options"), &AudioPluginHostServer::get_name_options);

    ClassDB::bind_method(D_METHOD("get_channel_count", "index"), &AudioPluginHostServer::get_channel_count);

    ClassDB::bind_method(D_METHOD("set_volume_db", "index", "volume_db"), &AudioPluginHostServer::set_volume_db);
    ClassDB::bind_method(D_METHOD("get_volume_db", "index"), &AudioPluginHostServer::get_volume_db);

    ClassDB::bind_method(D_METHOD("set_uri", "index", "uri"), &AudioPluginHostServer::set_uri);
    ClassDB::bind_method(D_METHOD("get_uri", "index"), &AudioPluginHostServer::get_uri);

    ClassDB::bind_method(D_METHOD("set_solo", "index", "enable"), &AudioPluginHostServer::set_solo);
    ClassDB::bind_method(D_METHOD("is_solo", "index"), &AudioPluginHostServer::is_solo);

    ClassDB::bind_method(D_METHOD("set_mute", "index", "enable"), &AudioPluginHostServer::set_mute);
    ClassDB::bind_method(D_METHOD("is_mute", "index"), &AudioPluginHostServer::is_mute);

    ClassDB::bind_method(D_METHOD("set_bypass", "index", "enable"), &AudioPluginHostServer::set_bypass);
    ClassDB::bind_method(D_METHOD("is_bypassing", "index"), &AudioPluginHostServer::is_bypassing);

    ClassDB::bind_method(D_METHOD("get_channel_peak_volume_db", "index", "channel"),
                         &AudioPluginHostServer::get_channel_peak_volume_db);
    ClassDB::bind_method(D_METHOD("is_channel_active", "index", "channel"), &AudioPluginHostServer::is_channel_active);

    ClassDB::bind_method(D_METHOD("lock"), &AudioPluginHostServer::lock);
    ClassDB::bind_method(D_METHOD("unlock"), &AudioPluginHostServer::unlock);

    ClassDB::bind_method(D_METHOD("set_layout", "layout"), &AudioPluginHostServer::set_layout);
    ClassDB::bind_method(D_METHOD("generate_layout"), &AudioPluginHostServer::generate_layout);
    ClassDB::bind_method(D_METHOD("close_all_uis"), &AudioPluginHostServer::close_all_uis);

    ClassDB::bind_method(D_METHOD("get_instance", "name"), &AudioPluginHostServer::get_instance);
    ClassDB::bind_method(D_METHOD("get_instance_by_index", "index"), &AudioPluginHostServer::get_instance_by_index);

    ClassDB::bind_method(D_METHOD("on_ready", "name"), &AudioPluginHostServer::on_ready);

    ClassDB::bind_method(D_METHOD("get_plugins", "format_id"), &AudioPluginHostServer::get_plugins, DEFVAL(String()));
    ClassDB::bind_method(D_METHOD("get_plugin_name", "uri"), &AudioPluginHostServer::get_plugin_name);
    ClassDB::bind_method(D_METHOD("get_plugin_format", "uri"), &AudioPluginHostServer::get_plugin_format);

    ADD_PROPERTY(PropertyInfo(Variant::INT, "instance_count"), "set_instance_count", "get_instance_count");

    ADD_SIGNAL(MethodInfo("layout_changed"));
    ADD_SIGNAL(MethodInfo("plugin_ready", PropertyInfo(Variant::STRING, "name")));
}

} // namespace godot
