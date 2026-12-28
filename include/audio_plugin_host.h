#ifndef GODOT_AUDIO_PLUGIN_HOST_H
#define GODOT_AUDIO_PLUGIN_HOST_H

#include "audio_plugin_host_backend.h"

#ifdef __cplusplus
extern "C" {
#endif

#if defined(AUDIO_PLUGIN_HOST_STATIC)
#define AUDIO_PLUGIN_HOST_API
#elif defined(_WIN32)
#if defined(AUDIO_PLUGIN_HOST_EXPORTS)
#define AUDIO_PLUGIN_HOST_API __declspec(dllexport)
#else
#define AUDIO_PLUGIN_HOST_API __declspec(dllimport)
#endif
#elif defined(__GNUC__) || defined(__clang__)
#define AUDIO_PLUGIN_HOST_API __attribute__((visibility("default")))
#else
#define AUDIO_PLUGIN_HOST_API
#endif

typedef struct AudioPluginHostContext AudioPluginHostContext;
typedef struct AudioPluginHostHandle AudioPluginHostHandle;

/* Context lifecycle */
AUDIO_PLUGIN_HOST_API AudioPluginHostContext *audio_plugin_host_create(void);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_destroy(AudioPluginHostContext *ctx);

/* Backend loading & discovery */
AUDIO_PLUGIN_HOST_API int audio_plugin_host_load_backend(AudioPluginHostContext *ctx, const char *library_path);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_load_backends_dir(AudioPluginHostContext *ctx, const char *dir_path);

AUDIO_PLUGIN_HOST_API int32_t audio_plugin_host_get_backend_count(const AudioPluginHostContext *ctx);
AUDIO_PLUGIN_HOST_API const char *audio_plugin_host_get_backend_format_id(const AudioPluginHostContext *ctx,
                                                                          int32_t index);
AUDIO_PLUGIN_HOST_API const char *audio_plugin_host_get_backend_display_name(const AudioPluginHostContext *ctx,
                                                                             int32_t index);

AUDIO_PLUGIN_HOST_API void audio_plugin_host_set_search_path(AudioPluginHostContext *ctx, const char *format_id,
                                                             const char *path);

/* Plugin enumeration & routing */
AUDIO_PLUGIN_HOST_API int audio_plugin_host_get_plugins(AudioPluginHostContext *ctx, const char *format_id,
                                                        int include_names, AudioPluginHostPluginList *out_list);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_free_plugin_list(AudioPluginHostPluginList *list);

AUDIO_PLUGIN_HOST_API int audio_plugin_host_get_plugin_name(AudioPluginHostContext *ctx, const char *uri, char *out_buf,
                                                            size_t buf_size);
AUDIO_PLUGIN_HOST_API const char *audio_plugin_host_get_plugin_format(AudioPluginHostContext *ctx, const char *uri);

/* Plugin instance lifecycle */
AUDIO_PLUGIN_HOST_API AudioPluginHostHandle *audio_plugin_host_create_instance(AudioPluginHostContext *ctx,
                                                                               const char *uri, double sample_rate,
                                                                               int32_t block_size);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_destroy_instance(AudioPluginHostHandle *handle);

AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_prepare(AudioPluginHostHandle *handle, int32_t max_frames);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_activate(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_deactivate(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_perform(AudioPluginHostHandle *handle, int32_t frames);

/* Audio I/O */
AUDIO_PLUGIN_HOST_API int32_t audio_plugin_host_instance_get_input_channel_count(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API int32_t audio_plugin_host_instance_get_output_channel_count(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API float *audio_plugin_host_instance_get_input_channel_buffer(AudioPluginHostHandle *handle,
                                                                                 int32_t channel);
AUDIO_PLUGIN_HOST_API float *audio_plugin_host_instance_get_output_channel_buffer(AudioPluginHostHandle *handle,
                                                                                  int32_t channel);

/* MIDI I/O */
AUDIO_PLUGIN_HOST_API int32_t audio_plugin_host_instance_get_input_midi_count(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API int32_t audio_plugin_host_instance_get_output_midi_count(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_write_midi_in(AudioPluginHostHandle *handle, int32_t bus,
                                                                    const AudioPluginHostMidiEvent *event);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_read_midi_out(AudioPluginHostHandle *handle, int32_t bus,
                                                                   AudioPluginHostMidiEvent *out_event);

/* Parameters */
AUDIO_PLUGIN_HOST_API int32_t audio_plugin_host_instance_get_input_parameter_count(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API int32_t audio_plugin_host_instance_get_output_parameter_count(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_get_input_parameter_info(AudioPluginHostHandle *handle,
                                                                              int32_t index,
                                                                              AudioPluginHostParamInfo *out_info);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_get_output_parameter_info(AudioPluginHostHandle *handle,
                                                                               int32_t index,
                                                                               AudioPluginHostParamInfo *out_info);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_free_parameter_info(AudioPluginHostHandle *handle,
                                                                          AudioPluginHostParamInfo *info);

AUDIO_PLUGIN_HOST_API float audio_plugin_host_instance_get_input_parameter_value(AudioPluginHostHandle *handle,
                                                                                 int32_t index);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_set_input_parameter_value(AudioPluginHostHandle *handle,
                                                                                int32_t index, float value);
AUDIO_PLUGIN_HOST_API float audio_plugin_host_instance_get_output_parameter_value(AudioPluginHostHandle *handle,
                                                                                  int32_t index);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_set_output_parameter_value(AudioPluginHostHandle *handle,
                                                                                 int32_t index, float value);

/* Presets */
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_get_presets(AudioPluginHostHandle *handle,
                                                                 AudioPluginHostStringList *out_presets);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_free_string_list(AudioPluginHostHandle *handle,
                                                                       AudioPluginHostStringList *list);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_load_preset(AudioPluginHostHandle *handle, const char *preset);

/* State serialization (ABI v2 backends) */
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_get_state(AudioPluginHostHandle *handle,
                                                               AudioPluginHostBlob *out_state);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_free_state(AudioPluginHostHandle *handle,
                                                                 AudioPluginHostBlob *state);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_set_state(AudioPluginHostHandle *handle, const uint8_t *data,
                                                               size_t size);

/* Native UI (ABI v2 backends; call on the main/UI thread) */
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_has_ui(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_open_ui(AudioPluginHostHandle *handle, const char *title);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_close_ui(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_poll_ui(AudioPluginHostHandle *handle);
AUDIO_PLUGIN_HOST_API int audio_plugin_host_instance_is_ui_open(AudioPluginHostHandle *handle);

/* Pump platform application events when running without an external GUI framework (e.g. standalone CLI). */
AUDIO_PLUGIN_HOST_API void audio_plugin_host_pump_os_events(void);

/* Diagnostics */
AUDIO_PLUGIN_HOST_API void audio_plugin_host_instance_dump_info(AudioPluginHostHandle *handle);

#ifdef __cplusplus
}
#endif

#endif /* GODOT_AUDIO_PLUGIN_HOST_H */
