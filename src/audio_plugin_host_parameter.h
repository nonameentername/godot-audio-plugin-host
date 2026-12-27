#ifndef GODOT_AUDIO_PLUGIN_HOST_PARAMETER_H
#define GODOT_AUDIO_PLUGIN_HOST_PARAMETER_H

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/string.hpp>

namespace godot {

class AudioPluginHostParameter : public RefCounted {
    GDCLASS(AudioPluginHostParameter, RefCounted);

private:
    int index = 0;
    int id = 0;
    String symbol;
    String name;
    String module;
    String unit;
    float min_value = 0.0f;
    float max_value = 1.0f;
    float default_value = 0.0f;
    int step_count = 0;

    bool logarithmic = false;
    bool stepped = false;
    bool enumeration = false;
    bool toggle = false;
    bool automatable = true;
    bool read_only = false;
    bool hidden = false;
    bool bypass = false;
    bool wrap_around = false;
    bool normalized = false;

    Dictionary choices;

protected:
    static void _bind_methods();

public:
    AudioPluginHostParameter();
    ~AudioPluginHostParameter();

    void set_index(int p_index);
    int get_index() const;

    void set_id(int p_id);
    int get_id() const;

    void set_symbol(const String &p_symbol);
    String get_symbol() const;

    void set_name(const String &p_name);
    String get_name() const;

    void set_module(const String &p_module);
    String get_module() const;

    void set_unit(const String &p_unit);
    String get_unit() const;

    void set_min_value(float p_min);
    float get_min_value() const;

    void set_max_value(float p_max);
    float get_max_value() const;

    void set_default_value(float p_default);
    float get_default_value() const;

    void set_step_count(int p_step_count);
    int get_step_count() const;

    void set_logarithmic(bool p_value);
    bool is_logarithmic() const;

    void set_stepped(bool p_value);
    bool is_stepped() const;

    void set_enumeration(bool p_value);
    bool is_enumeration() const;

    void set_toggle(bool p_value);
    bool is_toggle() const;

    void set_automatable(bool p_value);
    bool is_automatable() const;

    void set_read_only(bool p_value);
    bool is_read_only() const;

    void set_hidden(bool p_value);
    bool is_hidden() const;

    void set_bypass(bool p_value);
    bool is_bypass() const;

    void set_wrap_around(bool p_value);
    bool is_wrap_around() const;

    void set_normalized(bool p_value);
    bool is_normalized() const;

    int get_choice_count() const;
    void set_choice(const String &p_label, float p_value);
    float get_choice(const String &p_label) const;
    Dictionary get_choices() const;
};

} // namespace godot

#endif /* GODOT_AUDIO_PLUGIN_HOST_PARAMETER_H */
