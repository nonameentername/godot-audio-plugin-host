#include "audio_plugin_host_layout.h"

using namespace godot;

bool AudioPluginHostLayout::_set(const StringName &p_name, const Variant &p_value) {
    String s = p_name;
    if (s.begins_with("plugin/")) {
        int index = s.get_slice("/", 1).to_int();
        if (index < 0) {
            return false;
        }
        if (instances.size() <= index) {
            instances.resize(index + 1);
        }

        PluginEntry &entry = instances.write[index];
        String what = s.get_slice("/", 2);

        if (what == "name") {
            entry.name = p_value;
        } else if (what == "solo") {
            entry.solo = p_value;
        } else if (what == "mute") {
            entry.mute = p_value;
        } else if (what == "bypass") {
            entry.bypass = p_value;
        } else if (what == "volume_db") {
            entry.volume_db = p_value;
        } else if (what == "uri") {
            entry.uri = p_value;
        } else if (what == "state") {
            entry.state = p_value;
        } else {
            return false;
        }

        return true;
    }

    return false;
}

bool AudioPluginHostLayout::_get(const StringName &p_name, Variant &r_ret) const {
    String s = p_name;
    if (s.begins_with("plugin/")) {
        int index = s.get_slice("/", 1).to_int();
        if (index < 0 || index >= instances.size()) {
            return false;
        }

        const PluginEntry &entry = instances[index];
        String what = s.get_slice("/", 2);

        if (what == "name") {
            r_ret = entry.name;
        } else if (what == "solo") {
            r_ret = entry.solo;
        } else if (what == "mute") {
            r_ret = entry.mute;
        } else if (what == "bypass") {
            r_ret = entry.bypass;
        } else if (what == "volume_db") {
            r_ret = entry.volume_db;
        } else if (what == "uri") {
            r_ret = entry.uri;
        } else if (what == "state") {
            r_ret = entry.state;
        } else {
            return false;
        }

        return true;
    }

    return false;
}

void AudioPluginHostLayout::_get_property_list(List<PropertyInfo> *p_list) const {
    for (int i = 0; i < instances.size(); i++) {
        p_list->push_back(PropertyInfo(Variant::STRING, "plugin/" + itos(i) + "/name", PROPERTY_HINT_NONE, "",
                                       PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
        p_list->push_back(PropertyInfo(Variant::BOOL, "plugin/" + itos(i) + "/solo", PROPERTY_HINT_NONE, "",
                                       PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
        p_list->push_back(PropertyInfo(Variant::BOOL, "plugin/" + itos(i) + "/mute", PROPERTY_HINT_NONE, "",
                                       PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
        p_list->push_back(PropertyInfo(Variant::BOOL, "plugin/" + itos(i) + "/bypass", PROPERTY_HINT_NONE, "",
                                       PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
        p_list->push_back(PropertyInfo(Variant::FLOAT, "plugin/" + itos(i) + "/volume_db", PROPERTY_HINT_NONE, "",
                                       PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
        p_list->push_back(PropertyInfo(Variant::STRING, "plugin/" + itos(i) + "/uri", PROPERTY_HINT_NONE, "",
                                       PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
        if (!instances[i].state.is_empty()) {
            p_list->push_back(PropertyInfo(Variant::PACKED_BYTE_ARRAY, "plugin/" + itos(i) + "/state",
                                           PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
        }
    }
}

AudioPluginHostLayout::AudioPluginHostLayout() {
    instances.resize(1);
    instances.write[0].name = "Main";
}

void AudioPluginHostLayout::_bind_methods() {
}
