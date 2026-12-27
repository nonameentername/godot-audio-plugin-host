#ifndef GODOT_PLUGIN_HOST_SERVER_NODE_H
#define GODOT_PLUGIN_HOST_SERVER_NODE_H

#include <godot_cpp/classes/node.hpp>

namespace godot {

class PluginHostServerNode : public Node {
    GDCLASS(PluginHostServerNode, Node);

public:
    PluginHostServerNode();
    ~PluginHostServerNode();

    void _process(double p_delta) override;

    static void _bind_methods();
};

} // namespace godot

#endif /* GODOT_PLUGIN_HOST_SERVER_NODE_H */
