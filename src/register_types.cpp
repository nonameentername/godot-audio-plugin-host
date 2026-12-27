#include "register_types.h"

#include <gdextension_interface.h>

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "audio_effect_get_audio_plugin_host_channel.h"
#include "audio_effect_set_audio_plugin_host_channel.h"
#include "audio_plugin_host_instance.h"
#include "audio_plugin_host_layout.h"
#include "audio_plugin_host_parameter.h"
#include "audio_plugin_host_server.h"
#include "audio_plugin_host_server_node.h"
#include "audio_stream_audio_plugin_host.h"
#include "audio_stream_audio_plugin_host_channel.h"
#include "audio_stream_player_audio_plugin_host.h"
#include "audio_stream_player_audio_plugin_host_channel.h"
#include "editor_audio_meter_notches_audio_plugin_host.h"

namespace godot {

static AudioPluginHostServer *audio_plugin_host_server = nullptr;

void initialize_godot_audio_plugin_host_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    ClassDB::register_class<EditorAudioMeterNotchesAudioPluginHost>();
    ClassDB::register_class<AudioStreamAudioPluginHost>();
    ClassDB::register_class<AudioStreamPlaybackAudioPluginHost>();
    ClassDB::register_class<AudioStreamAudioPluginHostChannel>();
    ClassDB::register_class<AudioStreamPlaybackAudioPluginHostChannel>();
    ClassDB::register_class<AudioEffectSetAudioPluginHostChannel>();
    ClassDB::register_class<AudioEffectSetAudioPluginHostChannelInstance>();
    ClassDB::register_class<AudioEffectGetAudioPluginHostChannel>();
    ClassDB::register_class<AudioEffectGetAudioPluginHostChannelInstance>();
    ClassDB::register_class<AudioPluginHostParameter>();
    ClassDB::register_class<AudioPluginHostLayout>();
    ClassDB::register_class<AudioPluginHostServerNode>();
    ClassDB::register_class<AudioPluginHostInstance>();
    ClassDB::register_class<AudioPluginHostServer>();

    audio_plugin_host_server = memnew(AudioPluginHostServer);
    Engine::get_singleton()->register_singleton("AudioPluginHostServer", AudioPluginHostServer::get_singleton());
}

void uninitialize_godot_audio_plugin_host_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    Engine::get_singleton()->unregister_singleton("AudioPluginHostServer");
    if (audio_plugin_host_server != nullptr) {
        audio_plugin_host_server->finish();
        memdelete(audio_plugin_host_server);
        audio_plugin_host_server = nullptr;
    }
}

extern "C" {
GDExtensionBool GDE_EXPORT godot_audio_plugin_host_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address,
                                                                const GDExtensionClassLibraryPtr p_library,
                                                                GDExtensionInitialization *r_initialization) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    init_obj.register_initializer(initialize_godot_audio_plugin_host_module);
    init_obj.register_terminator(uninitialize_godot_audio_plugin_host_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}
}

} // namespace godot
