
#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <random>
#include <vector>
#include <algorithm>

using namespace geode::prelude;

class $modify(GlowBombEditor, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto menu = CCMenu::create();
        menu->setID("glowbomb-menu"_spr);

        auto button = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("BOOM"),
            [this](auto) {
                boom();
            }
        );

        menu->addChild(button);
        menu->setPosition({100.f, 80.f});
        this->addChild(menu, 1000);

        return true;
    }

    void boom() {
        auto selected = this->getSelectedObjects();

        if (!selected || selected->count() == 0) {
            Notification::create(
                "Select objects first!",
                NotificationIcon::Error
            )->show();
            return;
        }

        std::vector<CCPoint> positions;

        for (auto object : CCArrayExt<GameObject*>(selected)) {
            if (object) positions.push_back(object->getPosition());
        }

        std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<size_t> pick(
            0, positions.size() - 1
        );
        std::uniform_real_distribution<float> offset(-20.f, 20.f);

        int created = 0;

        while (created < 50000) {
            auto anchor = positions[pick(rng)];

            auto glow = m_editorLayer->createObject(
                1011,
                ccp(anchor.x + offset(rng),
                    anchor.y + offset(rng)),
                true
            );

            if (glow) {
                glow->setScale(0.65f);
                created++;
            } else {
                break;
            }
        }

        Notification::create(
            fmt::format("BOOM! Created {} glow objects!", created),
            NotificationIcon::Success
        )->show();
    }
};
