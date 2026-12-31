#include "ui/hud_state.hpp"

namespace aqua::ui {

void HudState::sync_gallery(const SceneManager& scene_manager) {
    m_gallery_cards.clear();
    const auto& scenes = scene_manager.scenes();
    m_gallery_cards.reserve(scenes.size());

    const usize current = scene_manager.current_index();
    for (usize i = 0; i < scenes.size(); ++i) {
        const auto& s = scenes[i];
        m_gallery_cards.push_back(SceneCardState{
            .id = s.id,
            .code = s.code,
            .name = s.name,
            .subtitle = s.subtitle,
            .thumbnail_key = s.thumbnail_key,
            .selected = (i == current)
        });
    }
}

} // namespace aqua::ui
