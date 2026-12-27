#include "audio_plugin_host_server_node.h"
#include "audio_plugin_host_server.h"

using namespace godot;

AudioPluginHostServerNode::AudioPluginHostServerNode() {
}

AudioPluginHostServerNode::~AudioPluginHostServerNode() {
}

void AudioPluginHostServerNode::_process(double p_delta) {
    if (AudioPluginHostServer::get_singleton() != nullptr) {
        AudioPluginHostServer::get_singleton()->process();
    }
}

void AudioPluginHostServerNode::_bind_methods() {
}
