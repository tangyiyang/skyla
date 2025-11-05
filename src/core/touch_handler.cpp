#include "touch_handler.h"

#include "skyla_context.h"

NS_SKYLA

uint64_t touch_handler::_touch_id_counter = 0;

void touch_handler::init()
{
    _touchable_nodes.reserve(SKYLA_INITIAL_TOUCHABLE_NODES);
}

const std::vector<node*> touch_handler::touch_event_test(touch_event* event)
{
    _touchable_nodes.clear();

    node* root = context::C()->get_root();
    root->hit_test(this, event);

    std::vector<node*> copy(_touchable_nodes);
    _touchable_nodes.clear();
    return copy;
}

void touch_handler::handle_touch_event(touch_event* event)
{
    node* root = context::C()->get_root();
    switch (event->_phase) {
        case touch_event::TOUCH_BEGIN: {
            // TOOD: Do this way have performance issue?
            // test all the children in the scene.
            root->hit_test(this, event);
            this->send_touch_events(event);
            break;
        }

        case touch_event::TOUCH_MOVED: {
            this->send_touch_events(event);
            break;
        }
        case touch_event::TOUCH_ENDED:
        case touch_event::TOUCH_CANCEL:
        {
            this->send_touch_events(event);
            _touchable_nodes.clear();
            break;
        }
    }
}

void touch_handler::send_touch_events(touch_event* event)
{
    _dispatching = true;

    // remove nodes during callbacks
    int i = static_cast<int>(_touchable_nodes.size()) - 1;
    while (i >= 0) {
        if (i >= static_cast<int>(_touchable_nodes.size())) {
            i = static_cast<int>(_touchable_nodes.size()) - 1;
            continue;
        }

        node* n = _touchable_nodes[i];
        if (n && n->is_touch_enabled()) {
            n->on_touch(event);
            if (n->is_swallow_touches()) {
                break;
            }
        }
        --i;
    }

    _dispatching = false;

    // delayed removal of nodes during dispatching
    if (!_pending_remove_nodes.empty()) {
        for (node* r : _pending_remove_nodes) {
            auto it = std::remove(_touchable_nodes.begin(), _touchable_nodes.end(), r);
            _touchable_nodes.erase(it, _touchable_nodes.end());
        }
        _pending_remove_nodes.clear();
    }
}

NS_SKYLA_END
