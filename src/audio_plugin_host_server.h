#ifndef GODOT_AUDIO_PLUGIN_HOST_SERVER_H
#define GODOT_AUDIO_PLUGIN_HOST_SERVER_H

#include "audio_plugin_host.h"
#include "audio_plugin_host_instance.h"
#include "audio_plugin_host_layout.h"

#include <godot_cpp/classes/mutex.hpp>
#include <godot_cpp/classes/object.hpp>
#include <godot_cpp/classes/thread.hpp>
#include <godot_cpp/templates/hash_map.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

namespace godot {

class AudioPluginHostServer : public Object {
    GDCLASS(AudioPluginHostServer, Object);

private:
    bool initialized = false;
    bool layout_loaded = false;
    bool edited = false;

    AudioPluginHostContext *host_context = nullptr;
    HashMap<String, AudioPluginHostInstance *> instance_map;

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
    Vector<AudioPluginHostInstance *> instances;
    static void _bind_methods();
    static AudioPluginHostServer *singleton;

public:
    AudioPluginHostServer();
    ~AudioPluginHostServer();

    AudioPluginHostContext *get_host_context() const;

    bool get_solo_mode() const;

    void set_edited(bool p_edited);
    bool get_edited() const;

    static AudioPluginHostServer *get_singleton();
    void initialize();
    void process();
    void thread_func();

    bool load_backend(const String &p_library_path);
    int load_backends_dir(const String &p_dir_path);
    void set_search_path(const String &p_format_id, const String &p_path);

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
    void set_layout(const Ref<AudioPluginHostLayout> &p_layout);
    Ref<AudioPluginHostLayout> generate_layout() const;
    void close_all_uis();

    Error start();
    void lock();
    void unlock();
    void finish();

    TypedArray<String> get_plugins(const String &p_format_id = String()) const;
    String get_plugin_name(const String &p_uri) const;
    String get_plugin_format(const String &p_uri) const;

    AudioPluginHostInstance *get_instance(const String &p_name);
    AudioPluginHostInstance *get_instance_by_index(int p_index);

    String get_version() const;
    String get_build() const;
};

} // namespace godot

#endif /* GODOT_AUDIO_PLUGIN_HOST_SERVER_H */
