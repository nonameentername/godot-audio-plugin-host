#ifndef GODOT_AUDIO_PLUGIN_HOST_SERVER_NODE_H
#define GODOT_AUDIO_PLUGIN_HOST_SERVER_NODE_H

#include <godot_cpp/classes/node.hpp>

namespace godot {

class AudioPluginHostServerNode : public Node {
    GDCLASS(AudioPluginHostServerNode, Node);

public:
    AudioPluginHostServerNode();
    ~AudioPluginHostServerNode();

    void _process(double p_delta) override;

    static void _bind_methods();
};

} // namespace godot

#endif /* GODOT_AUDIO_PLUGIN_HOST_SERVER_NODE_H */
