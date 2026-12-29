#include "audio_plugin_host.h"
#include "backend_manager.h"

#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

struct AudioPluginHostContext {
    audio_plugin_host::BackendManager manager;
    // Cached strings returned as const char* to callers
    mutable std::vector<std::string> cached_format_ids;
    mutable std::vector<std::string> cached_display_names;
    mutable std::string last_format_query;
};

struct AudioPluginHostHandle {
    std::unique_ptr<audio_plugin_host::InstanceHandle> inst;
};

namespace {

char *dup_cstr(const std::string &s) {
    char *copy = static_cast<char *>(std::malloc(s.size() + 1));
    if (copy != nullptr) {
        std::memcpy(copy, s.c_str(), s.size() + 1);
    }
    return copy;
}

} // namespace

extern "C" {

AudioPluginHostContext *audio_plugin_host_create(void) {
    return new AudioPluginHostContext();
}

void audio_plugin_host_destroy(AudioPluginHostContext *ctx) {
    delete ctx;
}

int audio_plugin_host_load_backend(AudioPluginHostContext *ctx, const char *library_path) {
    if (ctx == nullptr || library_path == nullptr) {
        return 0;
    }
    return ctx->manager.load_backend(library_path) ? 1 : 0;
}

int audio_plugin_host_load_backends_dir(AudioPluginHostContext *ctx, const char *dir_path) {
    if (ctx == nullptr || dir_path == nullptr) {
        return 0;
    }
    return ctx->manager.load_backends_from_dir(dir_path);
}

int32_t audio_plugin_host_get_backend_count(const AudioPluginHostContext *ctx) {
    if (ctx == nullptr) {
        return 0;
    }
    return ctx->manager.get_backend_count();
}

const char *audio_plugin_host_get_backend_format_id(const AudioPluginHostContext *ctx, int32_t index) {
    if (ctx == nullptr || index < 0) {
        return nullptr;
    }
    std::string id = ctx->manager.get_backend_format_id(index);
    if (id.empty()) {
        return nullptr;
    }
    if (static_cast<size_t>(index) >= ctx->cached_format_ids.size()) {
        ctx->cached_format_ids.resize(static_cast<size_t>(index) + 1);
    }
    ctx->cached_format_ids[static_cast<size_t>(index)] = std::move(id);
    return ctx->cached_format_ids[static_cast<size_t>(index)].c_str();
}

const char *audio_plugin_host_get_backend_display_name(const AudioPluginHostContext *ctx, int32_t index) {
    if (ctx == nullptr || index < 0) {
        return nullptr;
    }
    std::string name = ctx->manager.get_backend_display_name(index);
    if (name.empty()) {
        return nullptr;
    }
    if (static_cast<size_t>(index) >= ctx->cached_display_names.size()) {
        ctx->cached_display_names.resize(static_cast<size_t>(index) + 1);
    }
    ctx->cached_display_names[static_cast<size_t>(index)] = std::move(name);
    return ctx->cached_display_names[static_cast<size_t>(index)].c_str();
}

void audio_plugin_host_set_search_path(AudioPluginHostContext *ctx, const char *format_id, const char *path) {
    if (ctx == nullptr || format_id == nullptr || path == nullptr) {
        return;
    }
    ctx->manager.set_search_path(format_id, path);
}

int audio_plugin_host_get_plugins(AudioPluginHostContext *ctx, const char *format_id, int include_names,
                                  AudioPluginHostPluginList *out_list) {
    if (ctx == nullptr || out_list == nullptr) {
        return 0;
    }
    out_list->items = nullptr;
    out_list->count = 0;

    std::string filter = (format_id != nullptr) ? format_id : "";
    auto records = ctx->manager.get_plugins(filter, include_names != 0);
    if (records.empty()) {
        return 1;
    }

    auto *items =
        static_cast<AudioPluginHostPluginInfo *>(std::calloc(records.size(), sizeof(AudioPluginHostPluginInfo)));
    if (items == nullptr) {
        return 0;
    }

    for (size_t i = 0; i < records.size(); ++i) {
        items[i].uri = dup_cstr(records[i].uri);
        items[i].name = dup_cstr(records[i].name);
        items[i].format_id = dup_cstr(records[i].format_id);
    }

    out_list->items = items;
    out_list->count = records.size();
    return 1;
}

void audio_plugin_host_free_plugin_list(AudioPluginHostPluginList *list) {
    if (list == nullptr || list->items == nullptr) {
        return;
    }
    for (size_t i = 0; i < list->count; ++i) {
        std::free(const_cast<char *>(list->items[i].uri));
        std::free(const_cast<char *>(list->items[i].name));
        std::free(const_cast<char *>(list->items[i].format_id));
    }
    std::free(list->items);
    list->items = nullptr;
    list->count = 0;
}

int audio_plugin_host_get_plugin_name(AudioPluginHostContext *ctx, const char *uri, char *out_buf, size_t buf_size) {
    if (ctx == nullptr || uri == nullptr || out_buf == nullptr || buf_size == 0) {
        return 0;
    }
    std::string name = ctx->manager.get_plugin_name(uri);
    if (name.empty()) {
        out_buf[0] = '\0';
        return 0;
    }
    size_t n = std::min(name.size(), buf_size - 1);
    std::memcpy(out_buf, name.c_str(), n);
    out_buf[n] = '\0';
    return 1;
}

const char *audio_plugin_host_get_plugin_format(AudioPluginHostContext *ctx, const char *uri) {
    if (ctx == nullptr || uri == nullptr) {
        return nullptr;
    }
    ctx->last_format_query = ctx->manager.get_plugin_format(uri);
    if (ctx->last_format_query.empty()) {
        return nullptr;
    }
    return ctx->last_format_query.c_str();
}

AudioPluginHostHandle *audio_plugin_host_create_instance(AudioPluginHostContext *ctx, const char *uri,
                                                         double sample_rate, int32_t block_size) {
    if (ctx == nullptr || uri == nullptr) {
        return nullptr;
    }
    auto inst = ctx->manager.create_instance(uri, sample_rate, block_size);
    if (!inst) {
        return nullptr;
    }
    auto *handle = new AudioPluginHostHandle();
    handle->inst = std::move(inst);
    return handle;
}

void audio_plugin_host_destroy_instance(AudioPluginHostHandle *handle) {
    delete handle;
}

int audio_plugin_host_instance_prepare(AudioPluginHostHandle *handle, int32_t max_frames) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.prepare(handle->inst->vtable.user_data, max_frames);
}

int audio_plugin_host_instance_activate(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.activate(handle->inst->vtable.user_data);
}

void audio_plugin_host_instance_deactivate(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return;
    }
    handle->inst->vtable.deactivate(handle->inst->vtable.user_data);
}

int audio_plugin_host_instance_perform(AudioPluginHostHandle *handle, int32_t frames) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.perform(handle->inst->vtable.user_data, frames);
}

int32_t audio_plugin_host_instance_get_input_channel_count(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.get_input_channel_count(handle->inst->vtable.user_data);
}

int32_t audio_plugin_host_instance_get_output_channel_count(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.get_output_channel_count(handle->inst->vtable.user_data);
}

float *audio_plugin_host_instance_get_input_channel_buffer(AudioPluginHostHandle *handle, int32_t channel) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return nullptr;
    }
    return handle->inst->vtable.get_input_channel_buffer(handle->inst->vtable.user_data, channel);
}

float *audio_plugin_host_instance_get_output_channel_buffer(AudioPluginHostHandle *handle, int32_t channel) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return nullptr;
    }
    return handle->inst->vtable.get_output_channel_buffer(handle->inst->vtable.user_data, channel);
}

int32_t audio_plugin_host_instance_get_input_midi_count(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.get_input_midi_count(handle->inst->vtable.user_data);
}

int32_t audio_plugin_host_instance_get_output_midi_count(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.get_output_midi_count(handle->inst->vtable.user_data);
}

void audio_plugin_host_instance_write_midi_in(AudioPluginHostHandle *handle, int32_t bus,
                                              const AudioPluginHostMidiEvent *event) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid || event == nullptr) {
        return;
    }
    handle->inst->vtable.write_midi_in(handle->inst->vtable.user_data, bus, event);
}

int audio_plugin_host_instance_read_midi_out(AudioPluginHostHandle *handle, int32_t bus,
                                             AudioPluginHostMidiEvent *out_event) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid || out_event == nullptr) {
        return 0;
    }
    return handle->inst->vtable.read_midi_out(handle->inst->vtable.user_data, bus, out_event);
}

int32_t audio_plugin_host_instance_get_input_parameter_count(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.get_input_parameter_count(handle->inst->vtable.user_data);
}

int32_t audio_plugin_host_instance_get_output_parameter_count(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0;
    }
    return handle->inst->vtable.get_output_parameter_count(handle->inst->vtable.user_data);
}

int audio_plugin_host_instance_get_input_parameter_info(AudioPluginHostHandle *handle, int32_t index,
                                                        AudioPluginHostParamInfo *out_info) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid || out_info == nullptr) {
        return 0;
    }
    return handle->inst->vtable.get_input_parameter_info(handle->inst->vtable.user_data, index, out_info);
}

int audio_plugin_host_instance_get_output_parameter_info(AudioPluginHostHandle *handle, int32_t index,
                                                         AudioPluginHostParamInfo *out_info) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid || out_info == nullptr) {
        return 0;
    }
    return handle->inst->vtable.get_output_parameter_info(handle->inst->vtable.user_data, index, out_info);
}

void audio_plugin_host_instance_free_parameter_info(AudioPluginHostHandle *handle, AudioPluginHostParamInfo *info) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid || info == nullptr) {
        return;
    }
    if (handle->inst->vtable.free_parameter_info != nullptr) {
        handle->inst->vtable.free_parameter_info(handle->inst->vtable.user_data, info);
    }
}

float audio_plugin_host_instance_get_input_parameter_value(AudioPluginHostHandle *handle, int32_t index) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0.0f;
    }
    return handle->inst->vtable.get_input_parameter_value(handle->inst->vtable.user_data, index);
}

void audio_plugin_host_instance_set_input_parameter_value(AudioPluginHostHandle *handle, int32_t index, float value) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return;
    }
    handle->inst->vtable.set_input_parameter_value(handle->inst->vtable.user_data, index, value);
}

float audio_plugin_host_instance_get_output_parameter_value(AudioPluginHostHandle *handle, int32_t index) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return 0.0f;
    }
    return handle->inst->vtable.get_output_parameter_value(handle->inst->vtable.user_data, index);
}

void audio_plugin_host_instance_set_output_parameter_value(AudioPluginHostHandle *handle, int32_t index, float value) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return;
    }
    handle->inst->vtable.set_output_parameter_value(handle->inst->vtable.user_data, index, value);
}

int audio_plugin_host_instance_get_presets(AudioPluginHostHandle *handle, AudioPluginHostStringList *out_presets) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid || out_presets == nullptr) {
        return 0;
    }
    out_presets->items = nullptr;
    out_presets->count = 0;
    if (handle->inst->vtable.get_presets == nullptr) {
        return 1;
    }
    return handle->inst->vtable.get_presets(handle->inst->vtable.user_data, out_presets);
}

void audio_plugin_host_instance_free_string_list(AudioPluginHostHandle *handle, AudioPluginHostStringList *list) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid || list == nullptr) {
        return;
    }
    if (handle->inst->vtable.free_string_list != nullptr) {
        handle->inst->vtable.free_string_list(handle->inst->vtable.user_data, list);
    }
}

int audio_plugin_host_instance_load_preset(AudioPluginHostHandle *handle, const char *preset) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid || preset == nullptr) {
        return 0;
    }
    if (handle->inst->vtable.load_preset == nullptr) {
        return 0;
    }
    return handle->inst->vtable.load_preset(handle->inst->vtable.user_data, preset);
}

int audio_plugin_host_instance_get_state(AudioPluginHostHandle *handle, AudioPluginHostBlob *out_state) {
    if (handle == nullptr || !handle->inst) {
        return 0;
    }
    return handle->inst->get_state(out_state);
}

void audio_plugin_host_instance_free_state(AudioPluginHostHandle *handle, AudioPluginHostBlob *state) {
    if (handle == nullptr || !handle->inst) {
        return;
    }
    handle->inst->free_state(state);
}

int audio_plugin_host_instance_set_state(AudioPluginHostHandle *handle, const uint8_t *data, size_t size) {
    if (handle == nullptr || !handle->inst) {
        return 0;
    }
    return handle->inst->set_state(data, size);
}

int audio_plugin_host_instance_has_ui(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst) {
        return AUDIO_PLUGIN_HOST_UI_NONE;
    }
    return handle->inst->has_ui();
}

int audio_plugin_host_instance_open_ui(AudioPluginHostHandle *handle, const char *title) {
    if (handle == nullptr || !handle->inst) {
        return 0;
    }
    return handle->inst->open_ui(title ? title : "") ? 1 : 0;
}

void audio_plugin_host_instance_close_ui(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst) {
        return;
    }
    handle->inst->close_ui();
}

void audio_plugin_host_instance_poll_ui(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst) {
        return;
    }
    handle->inst->poll_ui();
}

int audio_plugin_host_instance_is_ui_open(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst) {
        return 0;
    }
    return handle->inst->is_ui_open() ? 1 : 0;
}

void audio_plugin_host_pump_os_events(void) {
    audio_plugin_host::NativePluginWindow::pump_os_events();
}

void audio_plugin_host_instance_dump_info(AudioPluginHostHandle *handle) {
    if (handle == nullptr || !handle->inst || !handle->inst->valid) {
        return;
    }
    if (handle->inst->vtable.dump_info != nullptr) {
        handle->inst->vtable.dump_info(handle->inst->vtable.user_data);
    }
}

} // extern "C"
