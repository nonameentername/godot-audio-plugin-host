#include "audio_plugin_host_parameter.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

AudioPluginHostParameter::AudioPluginHostParameter() {
}

AudioPluginHostParameter::~AudioPluginHostParameter() {
}

void AudioPluginHostParameter::set_index(int p_index) {
    index = p_index;
}

int AudioPluginHostParameter::get_index() const {
    return index;
}

void AudioPluginHostParameter::set_id(int p_id) {
    id = p_id;
}

int AudioPluginHostParameter::get_id() const {
    return id;
}

void AudioPluginHostParameter::set_symbol(const String &p_symbol) {
    symbol = p_symbol;
}

String AudioPluginHostParameter::get_symbol() const {
    return symbol;
}

void AudioPluginHostParameter::set_name(const String &p_name) {
    name = p_name;
}

String AudioPluginHostParameter::get_name() const {
    return name;
}

void AudioPluginHostParameter::set_module(const String &p_module) {
    module = p_module;
}

String AudioPluginHostParameter::get_module() const {
    return module;
}

void AudioPluginHostParameter::set_unit(const String &p_unit) {
    unit = p_unit;
}

String AudioPluginHostParameter::get_unit() const {
    return unit;
}

void AudioPluginHostParameter::set_min_value(float p_min) {
    min_value = p_min;
}

float AudioPluginHostParameter::get_min_value() const {
    return min_value;
}

void AudioPluginHostParameter::set_max_value(float p_max) {
    max_value = p_max;
}

float AudioPluginHostParameter::get_max_value() const {
    return max_value;
}

void AudioPluginHostParameter::set_default_value(float p_default) {
    default_value = p_default;
}

float AudioPluginHostParameter::get_default_value() const {
    return default_value;
}

void AudioPluginHostParameter::set_step_count(int p_step_count) {
    step_count = p_step_count;
}

int AudioPluginHostParameter::get_step_count() const {
    return step_count;
}

void AudioPluginHostParameter::set_logarithmic(bool p_value) {
    logarithmic = p_value;
}

bool AudioPluginHostParameter::is_logarithmic() const {
    return logarithmic;
}

void AudioPluginHostParameter::set_stepped(bool p_value) {
    stepped = p_value;
}

bool AudioPluginHostParameter::is_stepped() const {
    return stepped;
}

void AudioPluginHostParameter::set_enumeration(bool p_value) {
    enumeration = p_value;
}

bool AudioPluginHostParameter::is_enumeration() const {
    return enumeration;
}

void AudioPluginHostParameter::set_toggle(bool p_value) {
    toggle = p_value;
}

bool AudioPluginHostParameter::is_toggle() const {
    return toggle;
}

void AudioPluginHostParameter::set_automatable(bool p_value) {
    automatable = p_value;
}

bool AudioPluginHostParameter::is_automatable() const {
    return automatable;
}

void AudioPluginHostParameter::set_read_only(bool p_value) {
    read_only = p_value;
}

bool AudioPluginHostParameter::is_read_only() const {
    return read_only;
}

void AudioPluginHostParameter::set_hidden(bool p_value) {
    hidden = p_value;
}

bool AudioPluginHostParameter::is_hidden() const {
    return hidden;
}

void AudioPluginHostParameter::set_bypass(bool p_value) {
    bypass = p_value;
}

bool AudioPluginHostParameter::is_bypass() const {
    return bypass;
}

void AudioPluginHostParameter::set_wrap_around(bool p_value) {
    wrap_around = p_value;
}

bool AudioPluginHostParameter::is_wrap_around() const {
    return wrap_around;
}

void AudioPluginHostParameter::set_normalized(bool p_value) {
    normalized = p_value;
}

bool AudioPluginHostParameter::is_normalized() const {
    return normalized;
}

int AudioPluginHostParameter::get_choice_count() const {
    return choices.size();
}

void AudioPluginHostParameter::set_choice(const String &p_label, float p_value) {
    choices[p_label] = p_value;
}

float AudioPluginHostParameter::get_choice(const String &p_label) const {
    if (!choices.has(p_label)) {
        return 0.0f;
    }
    return choices[p_label];
}

Dictionary AudioPluginHostParameter::get_choices() const {
    return choices;
}

void AudioPluginHostParameter::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_index", "index"), &AudioPluginHostParameter::set_index);
    ClassDB::bind_method(D_METHOD("get_index"), &AudioPluginHostParameter::get_index);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::INT, "index"), "set_index", "get_index");

    ClassDB::bind_method(D_METHOD("set_id", "id"), &AudioPluginHostParameter::set_id);
    ClassDB::bind_method(D_METHOD("get_id"), &AudioPluginHostParameter::get_id);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::INT, "id"), "set_id", "get_id");

    ClassDB::bind_method(D_METHOD("set_symbol", "symbol"), &AudioPluginHostParameter::set_symbol);
    ClassDB::bind_method(D_METHOD("get_symbol"), &AudioPluginHostParameter::get_symbol);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::STRING, "symbol"), "set_symbol",
                          "get_symbol");

    ClassDB::bind_method(D_METHOD("set_name", "name"), &AudioPluginHostParameter::set_name);
    ClassDB::bind_method(D_METHOD("get_name"), &AudioPluginHostParameter::get_name);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::STRING, "name"), "set_name", "get_name");

    ClassDB::bind_method(D_METHOD("set_module", "module"), &AudioPluginHostParameter::set_module);
    ClassDB::bind_method(D_METHOD("get_module"), &AudioPluginHostParameter::get_module);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::STRING, "module"), "set_module",
                          "get_module");

    ClassDB::bind_method(D_METHOD("set_unit", "unit"), &AudioPluginHostParameter::set_unit);
    ClassDB::bind_method(D_METHOD("get_unit"), &AudioPluginHostParameter::get_unit);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::STRING, "unit"), "set_unit", "get_unit");

    ClassDB::bind_method(D_METHOD("set_min_value", "min_value"), &AudioPluginHostParameter::set_min_value);
    ClassDB::bind_method(D_METHOD("get_min_value"), &AudioPluginHostParameter::get_min_value);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::FLOAT, "min_value"), "set_min_value",
                          "get_min_value");

    ClassDB::bind_method(D_METHOD("set_max_value", "max_value"), &AudioPluginHostParameter::set_max_value);
    ClassDB::bind_method(D_METHOD("get_max_value"), &AudioPluginHostParameter::get_max_value);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::FLOAT, "max_value"), "set_max_value",
                          "get_max_value");

    ClassDB::bind_method(D_METHOD("set_default_value", "default_value"), &AudioPluginHostParameter::set_default_value);
    ClassDB::bind_method(D_METHOD("get_default_value"), &AudioPluginHostParameter::get_default_value);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::FLOAT, "default_value"),
                          "set_default_value", "get_default_value");

    ClassDB::bind_method(D_METHOD("set_step_count", "step_count"), &AudioPluginHostParameter::set_step_count);
    ClassDB::bind_method(D_METHOD("get_step_count"), &AudioPluginHostParameter::get_step_count);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::INT, "step_count"), "set_step_count",
                          "get_step_count");

    ClassDB::bind_method(D_METHOD("set_logarithmic", "logarithmic"), &AudioPluginHostParameter::set_logarithmic);
    ClassDB::bind_method(D_METHOD("is_logarithmic"), &AudioPluginHostParameter::is_logarithmic);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "logarithmic"), "set_logarithmic",
                          "is_logarithmic");

    ClassDB::bind_method(D_METHOD("set_stepped", "stepped"), &AudioPluginHostParameter::set_stepped);
    ClassDB::bind_method(D_METHOD("is_stepped"), &AudioPluginHostParameter::is_stepped);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "stepped"), "set_stepped",
                          "is_stepped");

    ClassDB::bind_method(D_METHOD("set_enumeration", "enumeration"), &AudioPluginHostParameter::set_enumeration);
    ClassDB::bind_method(D_METHOD("is_enumeration"), &AudioPluginHostParameter::is_enumeration);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "enumeration"), "set_enumeration",
                          "is_enumeration");

    ClassDB::bind_method(D_METHOD("set_toggle", "toggle"), &AudioPluginHostParameter::set_toggle);
    ClassDB::bind_method(D_METHOD("is_toggle"), &AudioPluginHostParameter::is_toggle);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "toggle"), "set_toggle", "is_toggle");

    ClassDB::bind_method(D_METHOD("set_automatable", "automatable"), &AudioPluginHostParameter::set_automatable);
    ClassDB::bind_method(D_METHOD("is_automatable"), &AudioPluginHostParameter::is_automatable);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "automatable"), "set_automatable",
                          "is_automatable");

    ClassDB::bind_method(D_METHOD("set_read_only", "read_only"), &AudioPluginHostParameter::set_read_only);
    ClassDB::bind_method(D_METHOD("is_read_only"), &AudioPluginHostParameter::is_read_only);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "read_only"), "set_read_only",
                          "is_read_only");

    ClassDB::bind_method(D_METHOD("set_hidden", "hidden"), &AudioPluginHostParameter::set_hidden);
    ClassDB::bind_method(D_METHOD("is_hidden"), &AudioPluginHostParameter::is_hidden);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "hidden"), "set_hidden", "is_hidden");

    ClassDB::bind_method(D_METHOD("set_bypass", "bypass"), &AudioPluginHostParameter::set_bypass);
    ClassDB::bind_method(D_METHOD("is_bypass"), &AudioPluginHostParameter::is_bypass);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "bypass"), "set_bypass", "is_bypass");

    ClassDB::bind_method(D_METHOD("set_wrap_around", "wrap_around"), &AudioPluginHostParameter::set_wrap_around);
    ClassDB::bind_method(D_METHOD("is_wrap_around"), &AudioPluginHostParameter::is_wrap_around);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "wrap_around"), "set_wrap_around",
                          "is_wrap_around");

    ClassDB::bind_method(D_METHOD("set_normalized", "normalized"), &AudioPluginHostParameter::set_normalized);
    ClassDB::bind_method(D_METHOD("is_normalized"), &AudioPluginHostParameter::is_normalized);
    ClassDB::add_property("AudioPluginHostParameter", PropertyInfo(Variant::BOOL, "normalized"), "set_normalized",
                          "is_normalized");

    ClassDB::bind_method(D_METHOD("get_choice_count"), &AudioPluginHostParameter::get_choice_count);
    ClassDB::bind_method(D_METHOD("set_choice", "label", "value"), &AudioPluginHostParameter::set_choice);
    ClassDB::bind_method(D_METHOD("get_choice", "label"), &AudioPluginHostParameter::get_choice);
    ClassDB::bind_method(D_METHOD("get_choices"), &AudioPluginHostParameter::get_choices);
}
