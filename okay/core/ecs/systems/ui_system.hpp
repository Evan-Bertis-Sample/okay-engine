// Copyright (c) 2026 Okay Engine contributors
// SPDX-License-Identifier: MIT
//
// ui_system.hpp - Okay Engine

#pragma once

#include <okay/core/ecs/components/transform_component.hpp>
#include <okay/core/ecs/components/ui_component.hpp>
#include <okay/core/ecs/ecs.hpp>
#include <okay/core/engine/engine.hpp>
#include <okay/core/renderer/render_world.hpp>
#include <okay/core/renderer/renderer.hpp>
#include <okay/core/ui/builder.hpp>

namespace okay {

class UISystem : public ECSSystem<query::Get<TransformComponent, UIComponent>> {
   public:
    void onEntityAdded(QueryT::Item& item) override {
        auto& [transform, ui] = item.components;
        _uis.try_emplace(item.entity);
    };

    void onPreTick(QueryT::Item& item) override {
        auto& [transform, ui] = item.components;
        if (!ui.uiBuilder) {
            Engine.logger.debug(
                "UISystem::onPretick: Entity {} does not have a builder function for the UI!",
                item.entity.id());
            return;
        }

        Renderer* renderer = Engine.systems.getSystemChecked<Renderer>();
        UIElement root = ui::flexbox()(ui.uiBuilder());
        _uis[item.entity].update(root);
        _uis[item.entity].render(transform->position, ui.uiLayer, renderer);
    };

    void onEntityRemoved(QueryT::Item& item) override {
        auto& [transform, ui] = item.components;
        _uis[item.entity].cleanup();
        _uis.erase(item.entity);
    };

    std::map<ECSEntity, UI> _uis;
};

}  // namespace okay
