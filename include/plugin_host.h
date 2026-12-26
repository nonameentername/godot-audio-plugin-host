#ifndef GODOT_PLUGIN_HOST_H
#define GODOT_PLUGIN_HOST_H

#include "plugin_host_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(PLUGIN_HOST_STATIC)
#define PLUGIN_HOST_API
#elif defined(_WIN32)
#if defined(PLUGIN_HOST_EXPORTS)
#define PLUGIN_HOST_API __declspec(dllexport)
#else
#define PLUGIN_HOST_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define PLUGIN_HOST_API __attribute__((visibility("default")))
#else
#define PLUGIN_HOST_API
#endif

typedef struct PluginHostContext PluginHostContext;
typedef struct PluginHostHandle PluginHostHandle;

/* Context lifecycle */
PLUGIN_HOST_API PluginHostContext *plugin_host_create(void);
PLUGIN_HOST_API void plugin_host_destroy(PluginHostContext *ctx);

/* Backend loading & discovery */
PLUGIN_HOST_API int plugin_host_load_backend(PluginHostContext *ctx, const char *library_path);
PLUGIN_HOST_API int plugin_host_load_backends_dir(PluginHostContext *ctx, const char *dir_path);

PLUGIN_HOST_API int32_t plugin_host_get_backend_count(const PluginHostContext *ctx);
PLUGIN_HOST_API const char *plugin_host_get_backend_format_id(const PluginHostContext *ctx, int32_t index);
PLUGIN_HOST_API const char *plugin_host_get_backend_display_name(const PluginHostContext *ctx, int32_t index);

PLUGIN_HOST_API void plugin_host_set_search_path(PluginHostContext *ctx, const char *format_id, const char *path);

/* Plugin enumeration & routing */
PLUGIN_HOST_API int plugin_host_get_plugins(PluginHostContext *ctx, const char *format_id, int include_names,
                                            PluginHostPluginList *out_list);
PLUGIN_HOST_API void plugin_host_free_plugin_list(PluginHostPluginList *list);

PLUGIN_HOST_API int plugin_host_get_plugin_name(PluginHostContext *ctx, const char *uri, char *out_buf,
                                                size_t buf_size);
PLUGIN_HOST_API const char *plugin_host_get_plugin_format(PluginHostContext *ctx, const char *uri);

/* Plugin instance lifecycle */
PLUGIN_HOST_API PluginHostHandle *plugin_host_create_instance(PluginHostContext *ctx, const char *uri,
                                                              double sample_rate, int32_t block_size);
PLUGIN_HOST_API void plugin_host_destroy_instance(PluginHostHandle *handle);

PLUGIN_HOST_API int plugin_host_instance_prepare(PluginHostHandle *handle, int32_t max_frames);
PLUGIN_HOST_API int plugin_host_instance_activate(PluginHostHandle *handle);
PLUGIN_HOST_API void plugin_host_instance_deactivate(PluginHostHandle *handle);
PLUGIN_HOST_API int plugin_host_instance_perform(PluginHostHandle *handle, int32_t frames);

/* Audio I/O */
PLUGIN_HOST_API int32_t plugin_host_instance_get_input_channel_count(PluginHostHandle *handle);
PLUGIN_HOST_API int32_t plugin_host_instance_get_output_channel_count(PluginHostHandle *handle);
PLUGIN_HOST_API float *plugin_host_instance_get_input_channel_buffer(PluginHostHandle *handle, int32_t channel);
PLUGIN_HOST_API float *plugin_host_instance_get_output_channel_buffer(PluginHostHandle *handle, int32_t channel);

/* MIDI I/O */
PLUGIN_HOST_API int32_t plugin_host_instance_get_input_midi_count(PluginHostHandle *handle);
PLUGIN_HOST_API int32_t plugin_host_instance_get_output_midi_count(PluginHostHandle *handle);
PLUGIN_HOST_API void plugin_host_instance_write_midi_in(PluginHostHandle *handle, int32_t bus,
                                                        const PluginHostMidiEvent *event);
PLUGIN_HOST_API int plugin_host_instance_read_midi_out(PluginHostHandle *handle, int32_t bus,
                                                       PluginHostMidiEvent *out_event);

/* Parameters */
PLUGIN_HOST_API int32_t plugin_host_instance_get_input_parameter_count(PluginHostHandle *handle);
PLUGIN_HOST_API int32_t plugin_host_instance_get_output_parameter_count(PluginHostHandle *handle);
PLUGIN_HOST_API int plugin_host_instance_get_input_parameter_info(PluginHostHandle *handle, int32_t index,
                                                                  PluginHostParamInfo *out_info);
PLUGIN_HOST_API int plugin_host_instance_get_output_parameter_info(PluginHostHandle *handle, int32_t index,
                                                                   PluginHostParamInfo *out_info);
PLUGIN_HOST_API void plugin_host_instance_free_parameter_info(PluginHostHandle *handle, PluginHostParamInfo *info);

PLUGIN_HOST_API float plugin_host_instance_get_input_parameter_value(PluginHostHandle *handle, int32_t index);
PLUGIN_HOST_API void plugin_host_instance_set_input_parameter_value(PluginHostHandle *handle, int32_t index,
                                                                    float value);
PLUGIN_HOST_API float plugin_host_instance_get_output_parameter_value(PluginHostHandle *handle, int32_t index);
PLUGIN_HOST_API void plugin_host_instance_set_output_parameter_value(PluginHostHandle *handle, int32_t index,
                                                                     float value);

/* Presets */
PLUGIN_HOST_API int plugin_host_instance_get_presets(PluginHostHandle *handle, PluginHostStringList *out_presets);
PLUGIN_HOST_API void plugin_host_instance_free_string_list(PluginHostHandle *handle, PluginHostStringList *list);
PLUGIN_HOST_API int plugin_host_instance_load_preset(PluginHostHandle *handle, const char *preset);

/* Diagnostics */
PLUGIN_HOST_API void plugin_host_instance_dump_info(PluginHostHandle *handle);

#ifdef __cplusplus
}
#endif

#endif /* GODOT_PLUGIN_HOST_H */
