#include "plugin_host_server_node.h"
#include "plugin_host_server.h"

using namespace godot;

PluginHostServerNode::PluginHostServerNode() {
}

PluginHostServerNode::~PluginHostServerNode() {
}

void PluginHostServerNode::_process(double p_delta) {
    if (PluginHostServer::get_singleton() != nullptr) {
        PluginHostServer::get_singleton()->process();
    }
}

void PluginHostServerNode::_bind_methods() {
}
