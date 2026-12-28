#ifndef GODOT_AUDIO_PLUGIN_HOST_BACKEND_H
#define GODOT_AUDIO_PLUGIN_HOST_BACKEND_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AUDIO_PLUGIN_HOST_BACKEND_ABI_VERSION 2u
#define AUDIO_PLUGIN_HOST_BACKEND_ABI_VERSION_MIN 1u
#define AUDIO_PLUGIN_HOST_BACKEND_ENTRY_SYMBOL "audio_plugin_host_create_backend"

#if defined(_WIN32)
#define AUDIO_PLUGIN_HOST_BACKEND_EXPORT __declspec(dllexport)
#elif defined(__GNUC__) || defined(__clang__)
#define AUDIO_PLUGIN_HOST_BACKEND_EXPORT __attribute__((visibility("default")))
#else
#define AUDIO_PLUGIN_HOST_BACKEND_EXPORT
#endif

/**
 * Short MIDI 1.0 message (note on/off, CC, pitch bend, program change, etc.)
 * stamped with its sample frame offset within the current audio block.
 */
typedef struct AudioPluginHostMidiEvent {
    int32_t frame;
    uint8_t data[3];
    int32_t size;
} AudioPluginHostMidiEvent;

/**
 * Metadata describing a discoverable plugin provided by a backend.
 */
typedef struct AudioPluginHostPluginInfo {
    const char *uri;       /* Format-specific URI/path (LV2 URI, VST3 path, CLAP path#id, AU au://...) */
    const char *name;      /* Human-readable display name (may be empty if include_names == 0) */
    const char *format_id; /* Format identifier matching backend->format_id ("lv2", "vst3", "clap", "au") */
} AudioPluginHostPluginInfo;

typedef struct AudioPluginHostPluginList {
    AudioPluginHostPluginInfo *items;
    size_t count;
} AudioPluginHostPluginList;

typedef struct AudioPluginHostStringList {
    const char **items;
    size_t count;
} AudioPluginHostStringList;

/**
 * Opaque binary state buffer returned by get_state() and released via free_state().
 */
typedef struct AudioPluginHostBlob {
    uint8_t *data;
    size_t size;
} AudioPluginHostBlob;

/**
 * Return value of AudioPluginHostBackendInstance::has_ui().
 */
enum AudioPluginHostUiType {
    AUDIO_PLUGIN_HOST_UI_NONE = 0,     /* Plugin has no native graphical UI */
    AUDIO_PLUGIN_HOST_UI_EMBEDDED = 1, /* Host creates a native window and passes its handle into open_ui() */
    AUDIO_PLUGIN_HOST_UI_FLOATING = 2, /* Plugin creates and owns its own top-level floating window */
};

/**
 * Host callbacks passed into open_ui() so the plugin UI can request window resize or close.
 */
typedef struct AudioPluginHostUiHostCallbacks {
    void *host_data;
    /** Request that the host resize the containing window to (width, height). Returns non-zero on success. */
    int (*request_resize)(void *host_data, int32_t width, int32_t height);
    /** Notify the host that the plugin wants its UI window closed. */
    void (*request_close)(void *host_data);
} AudioPluginHostUiHostCallbacks;

typedef struct AudioPluginHostParamChoice {
    const char *label;
    float value;
} AudioPluginHostParamChoice;

enum AudioPluginHostParamFlags {
    AUDIO_PLUGIN_HOST_PARAM_FLAG_NONE = 0u,
    AUDIO_PLUGIN_HOST_PARAM_FLAG_LOGARITHMIC = 1u << 0,
    AUDIO_PLUGIN_HOST_PARAM_FLAG_STEPPED = 1u << 1,     /* Integer or discrete stepped values */
    AUDIO_PLUGIN_HOST_PARAM_FLAG_ENUMERATION = 1u << 2, /* Has discrete named choices */
    AUDIO_PLUGIN_HOST_PARAM_FLAG_TOGGLE = 1u << 3,      /* Boolean on/off switch */
    AUDIO_PLUGIN_HOST_PARAM_FLAG_AUTOMATABLE = 1u << 4, /* Parameter supports automation */
    AUDIO_PLUGIN_HOST_PARAM_FLAG_READ_ONLY = 1u << 5,   /* Output/metering or read-only parameter */
    AUDIO_PLUGIN_HOST_PARAM_FLAG_HIDDEN = 1u << 6,      /* Should be hidden from generic UI */
    AUDIO_PLUGIN_HOST_PARAM_FLAG_BYPASS = 1u << 7,      /* Plugin bypass parameter */
    AUDIO_PLUGIN_HOST_PARAM_FLAG_WRAP_AROUND = 1u << 8, /* Periodic / wrap-around value */
    AUDIO_PLUGIN_HOST_PARAM_FLAG_NORMALIZED = 1u << 9,  /* Values are normalized [0..1] (e.g. VST3) */
};

/**
 * Unified parameter metadata covering LV2 controls, VST3 parameters, CLAP parameters, and AU parameters.
 * Memory owned by the backend and released via free_parameter_info().
 */
typedef struct AudioPluginHostParamInfo {
    int32_t index;
    uint32_t id;        /* Native backend ID (LV2 port index, VST3 ParamID, CLAP clap_id, AU param ID) */
    const char *symbol; /* Short machine-friendly identifier (LV2 symbol, VST3 short_title, CLAP id/key) */
    const char *name;   /* Human-readable parameter name */
    const char *module; /* Optional group/module path (e.g. CLAP module "Filter/Cutoff") */
    const char *unit;   /* Optional unit string ("Hz", "dB", "%", etc.) */
    float min_value;
    float max_value;
    float default_value;
    int32_t step_count; /* 0 = continuous, 1 = toggle, >1 = discrete steps */
    uint32_t flags;     /* Bitmask of AudioPluginHostParamFlags */
    AudioPluginHostParamChoice *choices;
    size_t choice_count;
} AudioPluginHostParamInfo;

/**
 * Per-slot plugin instance vtable created by AudioPluginHostBackend::create_instance().
 * Each instance owns its loaded plugin DSP, audio buffers, MIDI queues, parameter state, and presets.
 */
typedef struct AudioPluginHostBackendInstance {
    void *user_data;

    /** Required: locate and instantiate the plugin identified by uri. Returns non-zero on success. */
    int (*load_plugin)(void *user_data, const char *uri);

    /** Required: allocate and wire audio/MIDI/parameter buffers for blocks up to max_frames. */
    int (*prepare)(void *user_data, int32_t max_frames);

    /** Required: activate plugin DSP prior to perform(). Returns non-zero on success. */
    int (*activate)(void *user_data);

    /** Required: deactivate plugin DSP. */
    void (*deactivate)(void *user_data);

    /**
     * Required: process frames samples using the input/output channel buffers and queued MIDI/parameters.
     * Returns non-zero (typically frames processed) on success, 0 on error or end-of-stream.
     */
    int (*perform)(void *user_data, int32_t frames);

    /** Required: audio channel counts and per-channel float sample buffers of length >= max_frames. */
    int32_t (*get_input_channel_count)(void *user_data);
    int32_t (*get_output_channel_count)(void *user_data);
    float *(*get_input_channel_buffer)(void *user_data, int32_t channel);
    float *(*get_output_channel_buffer)(void *user_data, int32_t channel);

    /** Required: MIDI bus counts and event queues. */
    int32_t (*get_input_midi_count)(void *user_data);
    int32_t (*get_output_midi_count)(void *user_data);
    void (*write_midi_in)(void *user_data, int32_t bus, const AudioPluginHostMidiEvent *event);
    int (*read_midi_out)(void *user_data, int32_t bus, AudioPluginHostMidiEvent *out_event);

    /** Required: parameter metadata and value access. */
    int32_t (*get_input_parameter_count)(void *user_data);
    int32_t (*get_output_parameter_count)(void *user_data);
    int (*get_input_parameter_info)(void *user_data, int32_t index, AudioPluginHostParamInfo *out_info);
    int (*get_output_parameter_info)(void *user_data, int32_t index, AudioPluginHostParamInfo *out_info);
    void (*free_parameter_info)(void *user_data, AudioPluginHostParamInfo *info);

    float (*get_input_parameter_value)(void *user_data, int32_t index);
    void (*set_input_parameter_value)(void *user_data, int32_t index, float value);
    float (*get_output_parameter_value)(void *user_data, int32_t index);
    void (*set_output_parameter_value)(void *user_data, int32_t index, float value);

    /** Optional (nullable): preset enumeration and loading. */
    int (*get_presets)(void *user_data, AudioPluginHostStringList *out_presets);
    void (*free_string_list)(void *user_data, AudioPluginHostStringList *list);
    int (*load_preset)(void *user_data, const char *preset);

    /** Optional (nullable): print backend-specific diagnostics (features, ports, etc.) to stdout. */
    void (*dump_info)(void *user_data);

    /** Required: release all resources owned by this plugin instance. */
    void (*destroy)(void *user_data);

    /* --- ABI v2 optional extensions (all nullable; only read when backend->abi_version >= 2) --- */

    /** Optional (nullable): serialize full plugin state into out_state. Free with free_state(). */
    int (*get_state)(void *user_data, AudioPluginHostBlob *out_state);
    void (*free_state)(void *user_data, AudioPluginHostBlob *state);

    /** Optional (nullable): restore plugin state previously returned by get_state(). */
    int (*set_state)(void *user_data, const uint8_t *data, size_t size);

    /** Optional (nullable): returns an AudioPluginHostUiType (0=none, 1=embedded, 2=floating). */
    int (*has_ui)(void *user_data);

    /**
     * Optional (nullable): attach or open the plugin's native UI.
     * For embedded UIs: window_api is "x11", "win32", or "cocoa" and parent_window is the native handle
     * (X11 Window cast to void*, HWND, or NSView*).
     * For floating UIs: window_api and parent_window are NULL.
     * Populates *out_width, *out_height, and *out_resizable (non-zero if resizable). Returns non-zero on success.
     */
    int (*open_ui)(void *user_data, const char *window_api, void *parent_window,
                   const AudioPluginHostUiHostCallbacks *callbacks, int32_t *out_width, int32_t *out_height,
                   int *out_resizable);

    /** Optional (nullable): notify the plugin UI that the host window was resized by the user. */
    void (*resize_ui)(void *user_data, int32_t width, int32_t height);

    /** Optional (nullable): pump plugin UI timers/events on the main thread (~60 Hz). */
    void (*poll_ui)(void *user_data);

    /** Optional (nullable): detach and destroy the plugin UI before the host destroys parent_window. */
    void (*close_ui)(void *user_data);
} AudioPluginHostBackendInstance;

/**
 * Format-level backend vtable populated by audio_plugin_host_create_backend().
 * One backend is loaded per format shared library:
 *   Linux:   libaudio_plugin_host_<format>.so
 *   macOS:   libaudio_plugin_host_<format>.dylib
 *   Windows: audio_plugin_host_<format>.dll (or libaudio_plugin_host_<format>.dll)
 */
typedef struct AudioPluginHostBackend {
    uint32_t abi_version;
    const char *format_id;    /* Required: lowercase format identifier, e.g. "lv2", "vst3", "clap", "au" */
    const char *display_name; /* Required: human-readable label, e.g. "LV2", "VST3", "CLAP", "AU" */
    void *user_data;

    /** Optional (nullable): configure an additional or custom plugin search path for this format. */
    void (*set_search_path)(void *user_data, const char *path);

    /** Required: returns non-zero if this backend can load the given plugin URI/path. */
    int (*can_load)(void *user_data, const char *uri);

    /** Required: enumerate plugins available through this backend. Free with free_plugin_list(). */
    int (*get_plugins)(void *user_data, int include_names, AudioPluginHostPluginList *out_list);

    /** Required: release memory allocated by get_plugins(). */
    void (*free_plugin_list)(void *user_data, AudioPluginHostPluginList *list);

    /**
     * Required: copy the human-readable display name for uri into out_buf (NUL-terminated).
     * Returns non-zero on success, 0 if not found.
     */
    int (*get_plugin_name)(void *user_data, const char *uri, char *out_buf, size_t buf_size);

    /**
     * Required: create a new plugin instance bound to this backend for the given sample_rate and block_size.
     * Returns non-zero on success after populating *out_instance.
     */
    int (*create_instance)(void *user_data, double sample_rate, int32_t block_size,
                           AudioPluginHostBackendInstance *out_instance);

    /** Required: destroy backend-level resources when unloading the shared library. */
    void (*destroy)(void *user_data);
} AudioPluginHostBackend;

/**
 * Entry point exported by every backend shared library.
 * Returns non-zero on success after populating *out_backend.
 */
typedef int (*AudioPluginHostBackendCreateFn)(AudioPluginHostBackend *out_backend);

#ifdef __cplusplus
}
#endif

#endif /* GODOT_AUDIO_PLUGIN_HOST_BACKEND_H */
