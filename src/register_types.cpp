#include "register_types.h"

#include <gdextension_interface.h>

#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/core/defs.hpp>
#include <godot_cpp/godot.hpp>

#include "audio_effect_get_plugin_host_channel.h"
#include "audio_effect_set_plugin_host_channel.h"
#include "audio_stream_player_plugin_host.h"
#include "audio_stream_player_plugin_host_channel.h"
#include "audio_stream_plugin_host.h"
#include "audio_stream_plugin_host_channel.h"
#include "editor_audio_meter_notches_plugin_host.h"
#include "plugin_host_instance.h"
#include "plugin_host_layout.h"
#include "plugin_host_parameter.h"
#include "plugin_host_server.h"
#include "plugin_host_server_node.h"

namespace godot {

static PluginHostServer *plugin_host_server = nullptr;

void initialize_godot_plugin_host_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    ClassDB::register_class<EditorAudioMeterNotchesPluginHost>();
    ClassDB::register_class<AudioStreamPluginHost>();
    ClassDB::register_class<AudioStreamPlaybackPluginHost>();
    ClassDB::register_class<AudioStreamPluginHostChannel>();
    ClassDB::register_class<AudioStreamPlaybackPluginHostChannel>();
    ClassDB::register_class<AudioEffectSetPluginHostChannel>();
    ClassDB::register_class<AudioEffectSetPluginHostChannelInstance>();
    ClassDB::register_class<AudioEffectGetPluginHostChannel>();
    ClassDB::register_class<AudioEffectGetPluginHostChannelInstance>();
    ClassDB::register_class<PluginHostParameter>();
    ClassDB::register_class<PluginHostLayout>();
    ClassDB::register_class<PluginHostServerNode>();
    ClassDB::register_class<PluginHostInstance>();
    ClassDB::register_class<PluginHostServer>();

    plugin_host_server = memnew(PluginHostServer);
    Engine::get_singleton()->register_singleton("PluginHostServer", PluginHostServer::get_singleton());
}

void uninitialize_godot_plugin_host_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
        return;
    }

    Engine::get_singleton()->unregister_singleton("PluginHostServer");
    if (plugin_host_server != nullptr) {
        plugin_host_server->finish();
        memdelete(plugin_host_server);
        plugin_host_server = nullptr;
    }
}

extern "C" {
GDExtensionBool GDE_EXPORT godot_plugin_host_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address,
                                                          const GDExtensionClassLibraryPtr p_library,
                                                          GDExtensionInitialization *r_initialization) {
    godot::GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    init_obj.register_initializer(initialize_godot_plugin_host_module);
    init_obj.register_terminator(uninitialize_godot_plugin_host_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_SCENE);

    return init_obj.init();
}
}

} // namespace godot
