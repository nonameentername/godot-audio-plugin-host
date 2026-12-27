#ifndef GODOT_PLUGIN_HOST_SERVER_H
#define GODOT_PLUGIN_HOST_SERVER_H

#include "plugin_host.h"
#include "plugin_host_instance.h"
#include "plugin_host_layout.h"

#include <godot_cpp/classes/mutex.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/thread.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {

class PluginHostServer : public Object {
    GDCLASS(PluginHostServer, Object);

private:
    bool initialized = false;
    bool layout_loaded = false;
    bool edited = false;

    PluginHostContext *host_context = nullptr;
    HashMap<String, PluginHostInstance *> instance_map;

    bool thread_exited = true;
    mutable bool exit_thread = false;
    Ref<Thread> thread;
    Ref<CoreBind::Mutex> mutex;

    void on_ready(const String &p_instance_name);
    void add_property(const String &p_name, const Variant &p_default_value, GDExtensionVariantType p_extension_type,
                      PropertyHint p_hint);
    void discover_backends();
    void apply_backend_search_paths();

protected:
    bool solo_mode = false;
    Vector<PluginHostInstance *> instances;
    static void _bind_methods();
    static PluginHostServer *singleton;

public:
    PluginHostServer();
    ~PluginHostServer();

    PluginHostContext *get_host_context() const;

    bool get_solo_mode() const;

    void set_edited(bool p_edited);
    bool get_edited() const;

    static PluginHostServer *get_singleton();
    void initialize();
    void process();
    void thread_func();

    bool load_backend(const String &p_library_path);
    int load_backends_dir(const String &p_dir_path);

    PackedStringArray get_backends() const;
    String get_backend_display_name(const String &p_format_id) const;

    void set_instance_count(int p_count);
    int get_instance_count() const;

    void remove_instance(int p_index);
    void add_instance(int p_at_pos = -1);

    void move_instance(int p_index, int p_to_pos);

    void set_instance_name(int p_index, const String &p_name);
    String get_instance_name(int p_index) const;
    int get_instance_index(const StringName &p_name) const;

    String get_name_options() const;

    int get_channel_count(int p_index) const;

    void set_volume_db(int p_index, float p_volume_db);
    float get_volume_db(int p_index) const;

    void set_uri(int p_index, const String &p_uri);
    String get_uri(int p_index) const;

    void set_solo(int p_index, bool p_enable);
    bool is_solo(int p_index) const;

    void set_mute(int p_index, bool p_enable);
    bool is_mute(int p_index) const;

    void set_bypass(int p_index, bool p_enable);
    bool is_bypassing(int p_index) const;

    float get_channel_peak_volume_db(int p_index, int p_channel) const;
    bool is_channel_active(int p_index, int p_channel) const;

    bool load_default_layout();
    void set_layout(const Ref<PluginHostLayout> &p_layout);
    Ref<PluginHostLayout> generate_layout() const;

    Error start();
    void lock();
    void unlock();
    void finish();

    TypedArray<String> get_plugins(const String &p_format_id = String()) const;
    String get_plugin_name(const String &p_uri) const;
    String get_plugin_format(const String &p_uri) const;

    PluginHostInstance *get_instance(const String &p_name);
    PluginHostInstance *get_instance_by_index(int p_index);

    String get_version() const;
    String get_build() const;
};

} // namespace godot

#endif /* GODOT_PLUGIN_HOST_SERVER_H */
