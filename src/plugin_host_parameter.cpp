#include "plugin_host_parameter.h"

#include <godot_cpp/core/class_db.hpp>

using namespace godot;

PluginHostParameter::PluginHostParameter() {
}

PluginHostParameter::~PluginHostParameter() {
}

void PluginHostParameter::set_index(int p_index) {
    index = p_index;
}

int PluginHostParameter::get_index() const {
    return index;
}

void PluginHostParameter::set_id(int p_id) {
    id = p_id;
}

int PluginHostParameter::get_id() const {
    return id;
}

void PluginHostParameter::set_symbol(const String &p_symbol) {
    symbol = p_symbol;
}

String PluginHostParameter::get_symbol() const {
    return symbol;
}

void PluginHostParameter::set_name(const String &p_name) {
    name = p_name;
}

String PluginHostParameter::get_name() const {
    return name;
}

void PluginHostParameter::set_module(const String &p_module) {
    module = p_module;
}

String PluginHostParameter::get_module() const {
    return module;
}

void PluginHostParameter::set_unit(const String &p_unit) {
    unit = p_unit;
}

String PluginHostParameter::get_unit() const {
    return unit;
}

void PluginHostParameter::set_min_value(float p_min) {
    min_value = p_min;
}

float PluginHostParameter::get_min_value() const {
    return min_value;
}

void PluginHostParameter::set_max_value(float p_max) {
    max_value = p_max;
}

float PluginHostParameter::get_max_value() const {
    return max_value;
}

void PluginHostParameter::set_default_value(float p_default) {
    default_value = p_default;
}

float PluginHostParameter::get_default_value() const {
    return default_value;
}

void PluginHostParameter::set_step_count(int p_step_count) {
    step_count = p_step_count;
}

int PluginHostParameter::get_step_count() const {
    return step_count;
}

void PluginHostParameter::set_logarithmic(bool p_value) {
    logarithmic = p_value;
}

bool PluginHostParameter::is_logarithmic() const {
    return logarithmic;
}

void PluginHostParameter::set_stepped(bool p_value) {
    stepped = p_value;
}

bool PluginHostParameter::is_stepped() const {
    return stepped;
}

void PluginHostParameter::set_enumeration(bool p_value) {
    enumeration = p_value;
}

bool PluginHostParameter::is_enumeration() const {
    return enumeration;
}

void PluginHostParameter::set_toggle(bool p_value) {
    toggle = p_value;
}

bool PluginHostParameter::is_toggle() const {
    return toggle;
}

void PluginHostParameter::set_automatable(bool p_value) {
    automatable = p_value;
}

bool PluginHostParameter::is_automatable() const {
    return automatable;
}

void PluginHostParameter::set_read_only(bool p_value) {
    read_only = p_value;
}

bool PluginHostParameter::is_read_only() const {
    return read_only;
}

void PluginHostParameter::set_hidden(bool p_value) {
    hidden = p_value;
}

bool PluginHostParameter::is_hidden() const {
    return hidden;
}

void PluginHostParameter::set_bypass(bool p_value) {
    bypass = p_value;
}

bool PluginHostParameter::is_bypass() const {
    return bypass;
}

void PluginHostParameter::set_wrap_around(bool p_value) {
    wrap_around = p_value;
}

bool PluginHostParameter::is_wrap_around() const {
    return wrap_around;
}

void PluginHostParameter::set_normalized(bool p_value) {
    normalized = p_value;
}

bool PluginHostParameter::is_normalized() const {
    return normalized;
}

int PluginHostParameter::get_choice_count() const {
    return choices.size();
}

void PluginHostParameter::set_choice(const String &p_label, float p_value) {
    choices[p_label] = p_value;
}

float PluginHostParameter::get_choice(const String &p_label) const {
    if (!choices.has(p_label)) {
        return 0.0f;
    }
    return choices[p_label];
}

Dictionary PluginHostParameter::get_choices() const {
    return choices;
}

void PluginHostParameter::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_index", "index"), &PluginHostParameter::set_index);
    ClassDB::bind_method(D_METHOD("get_index"), &PluginHostParameter::get_index);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::INT, "index"), "set_index", "get_index");

    ClassDB::bind_method(D_METHOD("set_id", "id"), &PluginHostParameter::set_id);
    ClassDB::bind_method(D_METHOD("get_id"), &PluginHostParameter::get_id);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::INT, "id"), "set_id", "get_id");

    ClassDB::bind_method(D_METHOD("set_symbol", "symbol"), &PluginHostParameter::set_symbol);
    ClassDB::bind_method(D_METHOD("get_symbol"), &PluginHostParameter::get_symbol);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::STRING, "symbol"), "set_symbol", "get_symbol");

    ClassDB::bind_method(D_METHOD("set_name", "name"), &PluginHostParameter::set_name);
    ClassDB::bind_method(D_METHOD("get_name"), &PluginHostParameter::get_name);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::STRING, "name"), "set_name", "get_name");

    ClassDB::bind_method(D_METHOD("set_module", "module"), &PluginHostParameter::set_module);
    ClassDB::bind_method(D_METHOD("get_module"), &PluginHostParameter::get_module);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::STRING, "module"), "set_module", "get_module");

    ClassDB::bind_method(D_METHOD("set_unit", "unit"), &PluginHostParameter::set_unit);
    ClassDB::bind_method(D_METHOD("get_unit"), &PluginHostParameter::get_unit);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::STRING, "unit"), "set_unit", "get_unit");

    ClassDB::bind_method(D_METHOD("set_min_value", "min_value"), &PluginHostParameter::set_min_value);
    ClassDB::bind_method(D_METHOD("get_min_value"), &PluginHostParameter::get_min_value);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::FLOAT, "min_value"), "set_min_value",
                          "get_min_value");

    ClassDB::bind_method(D_METHOD("set_max_value", "max_value"), &PluginHostParameter::set_max_value);
    ClassDB::bind_method(D_METHOD("get_max_value"), &PluginHostParameter::get_max_value);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::FLOAT, "max_value"), "set_max_value",
                          "get_max_value");

    ClassDB::bind_method(D_METHOD("set_default_value", "default_value"), &PluginHostParameter::set_default_value);
    ClassDB::bind_method(D_METHOD("get_default_value"), &PluginHostParameter::get_default_value);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::FLOAT, "default_value"), "set_default_value",
                          "get_default_value");

    ClassDB::bind_method(D_METHOD("set_step_count", "step_count"), &PluginHostParameter::set_step_count);
    ClassDB::bind_method(D_METHOD("get_step_count"), &PluginHostParameter::get_step_count);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::INT, "step_count"), "set_step_count",
                          "get_step_count");

    ClassDB::bind_method(D_METHOD("set_logarithmic", "logarithmic"), &PluginHostParameter::set_logarithmic);
    ClassDB::bind_method(D_METHOD("is_logarithmic"), &PluginHostParameter::is_logarithmic);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "logarithmic"), "set_logarithmic",
                          "is_logarithmic");

    ClassDB::bind_method(D_METHOD("set_stepped", "stepped"), &PluginHostParameter::set_stepped);
    ClassDB::bind_method(D_METHOD("is_stepped"), &PluginHostParameter::is_stepped);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "stepped"), "set_stepped", "is_stepped");

    ClassDB::bind_method(D_METHOD("set_enumeration", "enumeration"), &PluginHostParameter::set_enumeration);
    ClassDB::bind_method(D_METHOD("is_enumeration"), &PluginHostParameter::is_enumeration);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "enumeration"), "set_enumeration",
                          "is_enumeration");

    ClassDB::bind_method(D_METHOD("set_toggle", "toggle"), &PluginHostParameter::set_toggle);
    ClassDB::bind_method(D_METHOD("is_toggle"), &PluginHostParameter::is_toggle);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "toggle"), "set_toggle", "is_toggle");

    ClassDB::bind_method(D_METHOD("set_automatable", "automatable"), &PluginHostParameter::set_automatable);
    ClassDB::bind_method(D_METHOD("is_automatable"), &PluginHostParameter::is_automatable);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "automatable"), "set_automatable",
                          "is_automatable");

    ClassDB::bind_method(D_METHOD("set_read_only", "read_only"), &PluginHostParameter::set_read_only);
    ClassDB::bind_method(D_METHOD("is_read_only"), &PluginHostParameter::is_read_only);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "read_only"), "set_read_only",
                          "is_read_only");

    ClassDB::bind_method(D_METHOD("set_hidden", "hidden"), &PluginHostParameter::set_hidden);
    ClassDB::bind_method(D_METHOD("is_hidden"), &PluginHostParameter::is_hidden);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "hidden"), "set_hidden", "is_hidden");

    ClassDB::bind_method(D_METHOD("set_bypass", "bypass"), &PluginHostParameter::set_bypass);
    ClassDB::bind_method(D_METHOD("is_bypass"), &PluginHostParameter::is_bypass);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "bypass"), "set_bypass", "is_bypass");

    ClassDB::bind_method(D_METHOD("set_wrap_around", "wrap_around"), &PluginHostParameter::set_wrap_around);
    ClassDB::bind_method(D_METHOD("is_wrap_around"), &PluginHostParameter::is_wrap_around);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "wrap_around"), "set_wrap_around",
                          "is_wrap_around");

    ClassDB::bind_method(D_METHOD("set_normalized", "normalized"), &PluginHostParameter::set_normalized);
    ClassDB::bind_method(D_METHOD("is_normalized"), &PluginHostParameter::is_normalized);
    ClassDB::add_property("PluginHostParameter", PropertyInfo(Variant::BOOL, "normalized"), "set_normalized",
                          "is_normalized");

    ClassDB::bind_method(D_METHOD("get_choice_count"), &PluginHostParameter::get_choice_count);
    ClassDB::bind_method(D_METHOD("set_choice", "label", "value"), &PluginHostParameter::set_choice);
    ClassDB::bind_method(D_METHOD("get_choice", "label"), &PluginHostParameter::get_choice);
    ClassDB::bind_method(D_METHOD("get_choices"), &PluginHostParameter::get_choices);
}
