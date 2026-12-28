#ifndef GODOT_AUDIO_PLUGIN_HOST_LAYOUT_H
#define GODOT_AUDIO_PLUGIN_HOST_LAYOUT_H

#include <godot_cpp/classes/resource.hpp>
#include <godot_cpp/templates/vector.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>

namespace godot {

class AudioPluginHostLayout : public Resource {
    GDCLASS(AudioPluginHostLayout, Resource);
    friend class AudioPluginHostServer;

    struct PluginEntry {
        String name;
        bool solo = false;
        bool mute = false;
        bool bypass = false;
        float volume_db = 0.0f;
        String uri;
        PackedByteArray state;

        PluginEntry() {
        }
    };

    Vector<PluginEntry> instances;

protected:
    static void _bind_methods();

    bool _set(const StringName &p_name, const Variant &p_value);
    bool _get(const StringName &p_name, Variant &r_ret) const;
    void _get_property_list(List<PropertyInfo> *p_list) const;

public:
    AudioPluginHostLayout();
};

} // namespace godot

#endif /* GODOT_AUDIO_PLUGIN_HOST_LAYOUT_H */
