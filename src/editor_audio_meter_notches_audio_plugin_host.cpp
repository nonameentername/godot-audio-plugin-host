#include "editor_audio_meter_notches_audio_plugin_host.h"

#include <godot_cpp/classes/editor_plugin.hpp>

using namespace godot;

EditorAudioMeterNotchesAudioPluginHost::EditorAudioMeterNotchesAudioPluginHost() {
    for (float db = 6.0f; db >= -80.0f; db -= 6.0f) {
        bool render_notch = (db >= -6.0f || db == -24.0f || db == -72.0f);
        add_notch(_scaled_db_to_normalized_volume(db), db, render_notch);
    }
    set_mouse_filter(MOUSE_FILTER_PASS);
}

float EditorAudioMeterNotchesAudioPluginHost::_scaled_db_to_normalized_volume(float p_db) {
    if (p_db > -2.88f) {
        return (p_db + 16.2f) / 22.22f;
    } else if (p_db < -38.602f) {
        return (p_db + 80.00f) / 830.72f;
    } else {
        if (p_db < 0.0f) {
            float positive_x = Math::pow(Math::abs(p_db) / 45.0f, 1.0f / 3.0f) + 1.0f;
            Vector2 translation = Vector2(1.0f, 0.0f) - Vector2(positive_x, Math::abs(p_db));
            Vector2 reflected_position = Vector2(1.0f, 0.0f) + translation;
            return reflected_position.x;
        } else {
            return Math::pow(p_db / 45.0f, 1.0f / 3.0f) + 1.0f;
        }
    }
}

void EditorAudioMeterNotchesAudioPluginHost::add_notch(float p_normalized_offset, float p_db_value,
                                                       bool p_render_value) {
    notches.push_back(AudioNotch(p_normalized_offset, p_db_value, p_render_value));
}

Vector2 EditorAudioMeterNotchesAudioPluginHost::_get_minimum_size() const {
    Ref<Font> font = get_theme_font("font", "Label");
    int font_size = get_theme_font_size("font_size", "Label");
    float font_height = font.is_valid() ? font->get_height(font_size) : 14.0f;

    float width = 0.0f;
    float height = top_padding + btm_padding;

    for (const AudioNotch &notch : notches) {
        if (notch.render_db_value) {
            if (font.is_valid()) {
                width = MAX(width, font->get_string_size(String::num(Math::abs(notch.db_value)) + "dB",
                                                         HORIZONTAL_ALIGNMENT_LEFT, -1, font_size)
                                       .x);
            }
            height += font_height;
        }
    }
    width += line_length + label_space;

    return Size2(width, height);
}

void EditorAudioMeterNotchesAudioPluginHost::_update_theme_item_cache() {
    theme_cache.notch_color = get_theme_color("font_color", "Editor");
    theme_cache.font = get_theme_font("font", "Label");
    theme_cache.font_size = get_theme_font_size("font_size", "Label");
}

void EditorAudioMeterNotchesAudioPluginHost::set_editor_scale(float p_editor_scale) {
    editor_scale = p_editor_scale;
}

float EditorAudioMeterNotchesAudioPluginHost::get_editor_scale() const {
    return editor_scale;
}

void EditorAudioMeterNotchesAudioPluginHost::_notification(int p_what) {
    switch (p_what) {
    case NOTIFICATION_DRAW: {
        _draw_audio_notches();
    } break;
    case NOTIFICATION_THEME_CHANGED: {
        _update_theme_item_cache();
    } break;
    }
}

void EditorAudioMeterNotchesAudioPluginHost::_draw_audio_notches() {
    if (theme_cache.font.is_null()) {
        return;
    }
    float font_height = theme_cache.font->get_height(theme_cache.font_size);

    for (const AudioNotch &n : notches) {
        float y = (1.0f - n.relative_position) * (get_size().y - btm_padding - top_padding) + top_padding;
        draw_line(Vector2(0.0f, y), Vector2(line_length * editor_scale, y), theme_cache.notch_color,
                  Math::round(editor_scale));

        if (n.render_db_value) {
            draw_string(theme_cache.font, Vector2((line_length + label_space) * editor_scale, y + (font_height / 4.0f)),
                        String::num(Math::abs(n.db_value)) + "dB", HORIZONTAL_ALIGNMENT_LEFT, -1, theme_cache.font_size,
                        theme_cache.notch_color);
        }
    }
}

void EditorAudioMeterNotchesAudioPluginHost::_bind_methods() {
    ClassDB::bind_method(D_METHOD("add_notch", "normalized_offset", "db_value", "render_value"),
                         &EditorAudioMeterNotchesAudioPluginHost::add_notch, DEFVAL(false));
    ClassDB::bind_method(D_METHOD("_draw_audio_notches"), &EditorAudioMeterNotchesAudioPluginHost::_draw_audio_notches);

    ClassDB::bind_method(D_METHOD("get_editor_scale"), &EditorAudioMeterNotchesAudioPluginHost::get_editor_scale);
    ClassDB::bind_method(D_METHOD("set_editor_scale", "editor_scale"),
                         &EditorAudioMeterNotchesAudioPluginHost::set_editor_scale);

    ClassDB::add_property("EditorAudioMeterNotchesAudioPluginHost", PropertyInfo(Variant::FLOAT, "editor_scale"),
                          "set_editor_scale", "get_editor_scale");
}
