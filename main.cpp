#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <random>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr int kGlowObjectID = 1011; // Gradient object used as a glow layer
    constexpr int kGlowColorChannel = 900;
    constexpr ccColor3B kGlowColor = { 80, 220, 255 };
}

class GlowBombTask : public CCNode {
protected:
    LevelEditorLayer* m_editor = nullptr;
    std::vector<CCPoint> m_anchors;
    size_t m_created = 0;
    size_t m_target = 0;
    size_t m_batch = 250;
    std::mt19937 m_rng { std::random_device{}() };

    void finish() {
        Notification::create(
            fmt::format("BOOM complete: {} glow objects", m_created),
            NotificationIcon::Success
        )->show();
        this->unscheduleUpdate();
        this->removeFromParentAndCleanup(true);
    }

public:
    static GlowBombTask* create(LevelEditorLayer* editor, std::vector<CCPoint> anchors,
                                size_t target, size_t batch) {
        auto ret = new GlowBombTask();
        if (ret && ret->init()) {
            ret->m_editor = editor;
            ret->m_anchors = std::move(anchors);
            ret->m_target = target;
            ret->m_batch = std::max<size_t>(1, batch);
            ret->autorelease();
            ret->scheduleUpdate();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void update(float) override {
        if (!m_editor || m_anchors.empty()) {
            finish();
            return;
        }

        std::uniform_int_distribution<size_t> pick(0, m_anchors.size() - 1);
        std::uniform_real_distribution<float> offset(-22.f, 22.f);
        size_t stop = std::min(m_target, m_created + m_batch);

        while (m_created < stop) {
            CCPoint anchor = m_anchors[pick(m_rng)];
            CCPoint position = ccp(anchor.x + offset(m_rng), anchor.y + offset(m_rng));

            auto glow = m_editor->createObject(kGlowObjectID, position, true);
            if (glow) {
                glow->setScale(0.65f);
                glow->m_zLayer = ZLayer::B2;
                glow->m_zOrder = -10;
                if (glow->m_baseColor) {
                    glow->m_baseColor->m_colorID = kGlowColorChannel;
                }
                ++m_created;
            } else {
                // Avoid an endless loop if the object ID cannot be created.
                ++m_created;
            }
        }

        if (m_created >= m_target) {
            finish();
        }
    }
};

class $modify(GlowBombEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;

        auto menu = CCMenu::create();
        menu->setID("glowbomb-menu"_spr);

        auto winSize = CCDirector::get()->getWinSize();
        menu->setPosition({ winSize.width / 2.f, winSize.height - 48.f });

        auto sprite = ButtonSprite::create("BOOM");
        sprite->setScale(0.72f);
        auto button = CCMenuItemExt::createSpriteExtra(sprite, [this](auto) {
            this->createGlowBomb();
        });
        menu->addChild(button);
        this->addChild(menu, 1000);
        return true;
    }

    void createGlowBomb() {
        std::vector<CCPoint> anchors;
        if (auto selected = this->getSelectedObjects()) {
            for (auto object : CCArrayExt<GameObject*>(selected)) {
                if (object) anchors.push_back(object->getPosition());
            }
        }

        if (anchors.empty()) {
            Notification::create(
                "Select objects first (Select All works), then press BOOM.",
                NotificationIcon::Error
            )->show();
            return;
        }

        // Give the generated glow objects their own bright blended color channel.
        auto manager = m_editorLayer->m_effectManager;
        if (manager) {
            if (auto action = manager->getColorAction(kGlowColorChannel)) {
                action->m_color = kGlowColor;
                action->m_fromColor = kGlowColor;
                action->m_toColor = kGlowColor;
                action->m_blending = true;
            }
        }

        size_t count = static_cast<size_t>(
            Mod::get()->getSettingValue<int64_t>("object-count")
        );
        size_t batch = static_cast<size_t>(
            Mod::get()->getSettingValue<int64_t>("batch-size")
        );

        auto task = GlowBombTask::create(m_editorLayer, std::move(anchors), count, batch);
        if (!task) {
            Notification::create("Could not start BOOM.", NotificationIcon::Error)->show();
            return;
        }

        this->addChild(task, 999);
        Notification::create(
            fmt::format("BOOM started: generating {} glow objects...", count)
        )->show();
    }
};
