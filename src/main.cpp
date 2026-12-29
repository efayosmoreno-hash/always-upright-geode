#include <Geode/Geode.hpp>
#include <Geode/modify/CCCircleWave.hpp>
#include <Geode/modify/CCMotionStreak.hpp>
#include <Geode/modify/CCParticleSystem.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// Settings are cached so hooks that run every frame don't do a lookup each time.
namespace cfg {
    int particles = 100;
    bool noShaders, noGlow, forceLDM, noCircles, noShine, noTrail;
}

static void bindSetting(char const* key, bool& target) {
    target = Mod::get()->getSettingValue<bool>(key);
    listenForSettingChanges<bool>(key, [&target](bool value) {
        target = value;
    });
}

static void bindSetting(char const* key, int& target) {
    target = static_cast<int>(Mod::get()->getSettingValue<int64_t>(key));
    listenForSettingChanges<int64_t>(key, [&target](int64_t value) {
        target = static_cast<int>(value);
    });
}

$on_mod(Loaded) {
    bindSetting("particles", cfg::particles);
    bindSetting("no-shaders", cfg::noShaders);
    bindSetting("no-glow", cfg::noGlow);
    bindSetting("force-ldm", cfg::forceLDM);
    bindSetting("no-circles", cfg::noCircles);
    bindSetting("no-shine", cfg::noShine);
    bindSetting("no-trail", cfg::noTrail);
}

// The editor is left untouched so creators see their levels as they are.
static bool inEditor() {
    return LevelEditorLayer::get() != nullptr;
}

class $modify(CCParticleSystem) {
    bool initWithTotalParticles(unsigned int count, bool unk) {
        if (cfg::particles < 100 && count > 0 && !inEditor()) {
            count = std::max(1u, count * static_cast<unsigned int>(cfg::particles) / 100u);
        }
        return CCParticleSystem::initWithTotalParticles(count, unk);
    }
};

class $modify(CCParticleSystemQuad) {
    void draw() {
        if (cfg::particles == 0 && !inEditor()) return;
        CCParticleSystemQuad::draw();
    }
};

class $modify(CCMotionStreak) {
    void draw() {
        if (cfg::noTrail) return;
        CCMotionStreak::draw();
    }
};

class $modify(CCCircleWave) {
    void draw() {
        if (cfg::noCircles) return;
        CCCircleWave::draw();
    }
};

class $modify(GameObject) {
    void addGlow(std::string frame) {
        if (cfg::noGlow && !inEditor()) return;
        GameObject::addGlow(frame);
    }

    void playShineEffect() {
        if (cfg::noShine) return;
        GameObject::playShineEffect();
    }
};

class $modify(GJBaseGameLayer) {
    void triggerShaderCommand(ShaderGameObject* object) {
        if (cfg::noShaders && !inEditor()) return;
        GJBaseGameLayer::triggerShaderCommand(object);
    }
};

// Low Detail Mode is only forced while the level loads, then the player's own
// choice is put back so it isn't saved as changed.
class $modify(BoostPlayLayer, PlayLayer) {
    struct Fields {
        Ref<GJGameLevel> level;
        bool forced = false;

        void restore() {
            if (forced && level) level->m_lowDetailModeToggled = false;
            forced = false;
        }

        ~Fields() {
            restore();
        }
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (cfg::forceLDM && level && level->m_lowDetailMode && !level->m_lowDetailModeToggled) {
            m_fields->level = level;
            m_fields->forced = true;
            level->m_lowDetailModeToggled = true;
        }
        return PlayLayer::init(level, dontCreateObjects);
    }

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();
        m_fields->restore();
    }
};
