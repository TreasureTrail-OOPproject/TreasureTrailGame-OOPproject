#include "GameUI.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <random>
#include <vector>

namespace {
constexpr float PI = 3.14159265359f;

// ============================================================================
// SFML 2.6 / SFML 3.0 Compatibility Helpers
// ============================================================================
sf::FloatRect makeRect(float x, float y, float w, float h) {
#if SFML_VERSION_MAJOR >= 3
    return sf::FloatRect({x, y}, {w, h});
#else
    return sf::FloatRect(x, y, w, h);
#endif
}

float rectLeft(const sf::FloatRect& r) {
#if SFML_VERSION_MAJOR >= 3
    return r.position.x;
#else
    return r.left;
#endif
}

float rectTop(const sf::FloatRect& r) {
#if SFML_VERSION_MAJOR >= 3
    return r.position.y;
#else
    return r.top;
#endif
}

float rectWidth(const sf::FloatRect& r) {
#if SFML_VERSION_MAJOR >= 3
    return r.size.x;
#else
    return r.width;
#endif
}

float rectHeight(const sf::FloatRect& r) {
#if SFML_VERSION_MAJOR >= 3
    return r.size.y;
#else
    return r.height;
#endif
}

void configureWindow(sf::RenderWindow& window, unsigned int width, unsigned int height,
                     const std::string& title, bool fullscreen) {
    sf::ContextSettings settings;
#if SFML_VERSION_MAJOR >= 3
    settings.antiAliasingLevel = 4;
    if (fullscreen) {
        window.create(
            sf::VideoMode::getDesktopMode(),
            title,
            sf::Style::Default,
            sf::State::Fullscreen,
            settings
        );
    } else {
        window.create(
            sf::VideoMode({width, height}),
            title,
            sf::Style::Default,
            sf::State::Windowed,
            settings
        );
    }
#else
    settings.antialiasingLevel = 4;
    if (fullscreen) {
        window.create(
            sf::VideoMode::getDesktopMode(),
            title,
            sf::Style::Fullscreen,
            settings
        );
    } else {
        window.create(
            sf::VideoMode(width, height),
            title,
            sf::Style::Default,
            settings
        );
    }
#endif
    window.setFramerateLimit(60);
}

bool loadFontSafe(sf::Font& font, const std::string& path) {
#if SFML_VERSION_MAJOR >= 3
    return font.openFromFile(path);
#else
    return font.loadFromFile(path);
#endif
}

template <typename TransformableT>
void setRotationDegrees(TransformableT& obj, float degrees) {
#if SFML_VERSION_MAJOR >= 3
    obj.setRotation(sf::degrees(degrees));
#else
    obj.setRotation(degrees);
#endif
}

sf::Vertex makeVertex(float x, float y, const sf::Color& color) {
    sf::Vertex v;
    v.position = sf::Vector2f(x, y);
    v.color = color;
    return v;
}

std::string findFirstExisting(const std::vector<std::string>& paths) {
    namespace fs = std::filesystem;
    for (const auto& p : paths) {
        if (fs::exists(p)) {
            return p;
        }
    }
    return "";
}

bool loadMonoSamples(sf::SoundBuffer& buf, const std::vector<std::int16_t>& samples,
                     unsigned int sampleRate) {
#if SFML_VERSION_MAJOR >= 3
    return buf.loadFromSamples(samples.data(), samples.size(), 1, sampleRate,
                               {sf::SoundChannel::Mono});
#else
    return buf.loadFromSamples(samples.data(), samples.size(), 1, sampleRate);
#endif
}

bool isSoundStopped(const sf::Sound& sound) {
#if SFML_VERSION_MAJOR >= 3
    return sound.getStatus() == sf::SoundSource::Status::Stopped;
#else
    return sound.getStatus() == sf::Sound::Stopped;
#endif
}

// Appends a smooth musical tone (with optional pitch glide & warm overtone)
void appendTone(std::vector<std::int16_t>& out, float startFreq, float endFreq,
                float durationSec, float amplitude = 0.40f, float overtoneMix = 0.25f,
                unsigned int sampleRate = 44100) {
    std::size_t count = static_cast<std::size_t>(durationSec * static_cast<float>(sampleRate));
    float phase = 0.0f;
    for (std::size_t i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(count);
        float freq = startFreq + (endFreq - startFreq) * t;
        phase += 2.0f * PI * freq / static_cast<float>(sampleRate);

        // Smooth 5ms attack and exponential release envelope (prevents clicks)
        float attack = std::min(1.0f, static_cast<float>(i) / (0.005f * static_cast<float>(sampleRate)));
        float decay = std::exp(-3.4f * t);
        float wave = std::sin(phase) * (1.0f - overtoneMix) +
                     std::sin(phase * 2.0f) * overtoneMix;

        float sample = wave * amplitude * attack * decay;
        sample = std::clamp(sample, -0.95f, 0.95f);
        out.push_back(static_cast<std::int16_t>(sample * 32000.0f));
    }
}

void appendSilence(std::vector<std::int16_t>& out, float durationSec,
                   unsigned int sampleRate = 44100) {
    std::size_t count = static_cast<std::size_t>(durationSec * static_cast<float>(sampleRate));
    out.insert(out.end(), count, 0);
}

// Neutral cross-version key constants used by GameUI::handleKeyPressed
constexpr int KEY_SPACE = 1;
constexpr int KEY_ENTER = 2;
constexpr int KEY_ESCAPE = 3;
constexpr int KEY_BACKSPACE = 4;
constexpr int KEY_F11 = 5;
constexpr int KEY_M = 6;
} // namespace

// ============================================================================
// Construction & Asset Loading
// ============================================================================
GameUI::GameUI(GameManager& gameManager)
    : m_game(gameManager),
      m_view(makeRect(0.0f, 0.0f, static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT))),
      m_isFullscreen(false),
      m_fontLoaded(false),
      m_hasBgTexture(false),
      m_hasChestTexture(false),
      m_mousePos(0.0f, 0.0f),
      m_focusedNameSlot(0),
      m_animClock(0.0f),
      m_lastStateObserved(GameState::MainMenu),
      m_lastAnimTileObserved(-1),
      m_soundEnabled(true) {

    configureWindow(m_window, WINDOW_WIDTH, WINDOW_HEIGHT,
                    "Treasure Trail - The Ultimate Treasure Hunt", false);
    updateViewForWindowSize(m_window.getSize().x, m_window.getSize().y);
    loadAssets();
    initSoundEffects();
}

void GameUI::initSoundEffects() {
    constexpr unsigned int rate = 44100;

    // 1. Crisp wooden button click
    {
        std::vector<std::int16_t> s;
        appendTone(s, 720.0f, 480.0f, 0.045f, 0.30f, 0.15f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Click], s, rate);
    }

    // 2. Dice roll rattle (series of light percussive wooden taps)
    {
        std::vector<std::int16_t> s;
        const float pitches[6] = {420.0f, 560.0f, 390.0f, 620.0f, 470.0f, 680.0f};
        for (float p : pitches) {
            appendTone(s, p, p * 0.72f, 0.045f, 0.28f, 0.35f, rate);
            appendSilence(s, 0.042f, rate);
        }
        loadMonoSamples(m_soundBuffers[SoundEffect::DiceRoll], s, rate);
    }

    // 3. Cute upward pawn step hop bloop
    {
        std::vector<std::int16_t> s;
        appendTone(s, 360.0f, 610.0f, 0.075f, 0.28f, 0.18f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::StepHop], s, rate);
    }

    // 4. Classic bright golden Coin chime (B5 -> E6)
    {
        std::vector<std::int16_t> s;
        appendTone(s, 987.77f, 987.77f, 0.085f, 0.36f, 0.30f, rate);
        appendTone(s, 1318.51f, 1318.51f, 0.26f, 0.38f, 0.30f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Coin], s, rate);
    }

    // 5. Sparkling Golden Key pickup arpeggio (G5 -> B5 -> D6 -> G6)
    {
        std::vector<std::int16_t> s;
        appendTone(s, 783.99f, 783.99f, 0.07f, 0.32f, 0.35f, rate);
        appendTone(s, 987.77f, 987.77f, 0.07f, 0.32f, 0.35f, rate);
        appendTone(s, 1174.66f, 1174.66f, 0.07f, 0.34f, 0.35f, rate);
        appendTone(s, 1567.98f, 1567.98f, 0.24f, 0.36f, 0.35f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Key], s, rate);
    }

    // 6. Exciting Boost forward whoosh sweep
    {
        std::vector<std::int16_t> s;
        appendTone(s, 340.0f, 1080.0f, 0.24f, 0.36f, 0.28f, rate);
        appendTone(s, 1046.50f, 1318.51f, 0.14f, 0.30f, 0.25f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Boost], s, rate);
    }

    // 7. Trap / hazard descending slide warning
    {
        std::vector<std::int16_t> s;
        appendTone(s, 440.0f, 310.0f, 0.14f, 0.36f, 0.35f, rate);
        appendTone(s, 300.0f, 165.0f, 0.26f, 0.38f, 0.35f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Trap], s, rate);
    }

    // 8. Safe Shield shimmering chime
    {
        std::vector<std::int16_t> s;
        appendTone(s, 523.25f, 523.25f, 0.09f, 0.30f, 0.25f, rate);
        appendTone(s, 783.99f, 783.99f, 0.09f, 0.32f, 0.25f, rate);
        appendTone(s, 1046.50f, 1046.50f, 0.24f, 0.34f, 0.20f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Shield], s, rate);
    }

    // 9. Treasure Chest unlock triumphant fanfare (C5 -> E5 -> G5 -> C6 -> E6)
    {
        std::vector<std::int16_t> s;
        appendTone(s, 523.25f, 523.25f, 0.08f, 0.34f, 0.30f, rate);
        appendTone(s, 659.25f, 659.25f, 0.08f, 0.34f, 0.30f, rate);
        appendTone(s, 783.99f, 783.99f, 0.08f, 0.36f, 0.30f, rate);
        appendTone(s, 1046.50f, 1046.50f, 0.12f, 0.38f, 0.32f, rate);
        appendTone(s, 1318.51f, 1318.51f, 0.32f, 0.40f, 0.32f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Chest], s, rate);
    }

    // 10. Soft wooden bonk for Exact-Roll overshoot
    {
        std::vector<std::int16_t> s;
        appendTone(s, 330.0f, 260.0f, 0.11f, 0.32f, 0.20f, rate);
        appendSilence(s, 0.03f, rate);
        appendTone(s, 240.0f, 195.0f, 0.14f, 0.32f, 0.20f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Overshoot], s, rate);
    }

    // 11. Victory island fanfare!
    {
        std::vector<std::int16_t> s;
        appendTone(s, 523.25f, 523.25f, 0.10f, 0.36f, 0.30f, rate);
        appendTone(s, 659.25f, 659.25f, 0.10f, 0.36f, 0.30f, rate);
        appendTone(s, 783.99f, 783.99f, 0.10f, 0.38f, 0.30f, rate);
        appendTone(s, 1046.50f, 1046.50f, 0.18f, 0.40f, 0.32f, rate);
        appendSilence(s, 0.03f, rate);
        appendTone(s, 783.99f, 783.99f, 0.10f, 0.36f, 0.30f, rate);
        appendTone(s, 1046.50f, 1046.50f, 0.42f, 0.42f, 0.32f, rate);
        loadMonoSamples(m_soundBuffers[SoundEffect::Victory], s, rate);
    }
}

void GameUI::playSound(SoundEffect effect, float volume) {
    if (!m_soundEnabled) {
        return;
    }
    auto it = m_soundBuffers.find(effect);
    if (it == m_soundBuffers.end()) {
        return;
    }
    auto sound = std::make_unique<sf::Sound>(it->second);
    sound->setVolume(volume);
    sound->play();
    m_activeSounds.push_back(std::move(sound));
}

void GameUI::cleanupStoppedSounds() {
    m_activeSounds.erase(
        std::remove_if(m_activeSounds.begin(), m_activeSounds.end(),
                       [](const std::unique_ptr<sf::Sound>& s) {
                           return !s || isSoundStopped(*s);
                       }),
        m_activeSounds.end()
    );
}

void GameUI::updateViewForWindowSize(unsigned int width, unsigned int height) {
    if (width == 0 || height == 0) {
        return;
    }

    float windowRatio = static_cast<float>(width) / static_cast<float>(height);
    float viewRatio = static_cast<float>(WINDOW_WIDTH) / static_cast<float>(WINDOW_HEIGHT);
    float sizeX = 1.0f;
    float sizeY = 1.0f;
    float posX = 0.0f;
    float posY = 0.0f;

    if (windowRatio > viewRatio) {
        sizeX = viewRatio / windowRatio;
        posX = (1.0f - sizeX) * 0.5f;
    } else {
        sizeY = windowRatio / viewRatio;
        posY = (1.0f - sizeY) * 0.5f;
    }

    m_view.setViewport(makeRect(posX, posY, sizeX, sizeY));
    m_window.setView(m_view);
}

void GameUI::toggleFullscreen() {
    m_isFullscreen = !m_isFullscreen;
    configureWindow(m_window, WINDOW_WIDTH, WINDOW_HEIGHT,
                    "Treasure Trail - The Ultimate Treasure Hunt",
                    m_isFullscreen);
    updateViewForWindowSize(m_window.getSize().x, m_window.getSize().y);
}

void GameUI::loadAssets() {
    // Check local assets (works both from project root and from out/build/*),
    // falling back smoothly to OS fonts so SFML never prints console warnings.
    const std::vector<std::string> fontCandidates = {
        "assets/font.ttf",
        "../../../assets/font.ttf",
        "assets/arial.ttf",
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/calibri.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/verdana.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    };

    for (const auto& path : fontCandidates) {
        if (std::filesystem::exists(path) && loadFontSafe(m_font, path)) {
            m_fontLoaded = true;
            break;
        }
    }

    std::string bgPath = findFirstExisting({
        "assets/island_bg.png",
        "assets/island_bg.jpg",
        "../../../assets/island_bg.png",
        "../../../assets/island_bg.jpg"
    });
    if (!bgPath.empty()) {
        m_hasBgTexture = m_bgTexture.loadFromFile(bgPath);
        if (m_hasBgTexture) {
            m_bgTexture.setSmooth(true);
        }
    }

    std::string chestPath = findFirstExisting({
        "assets/chest.png",
        "../../../assets/chest.png"
    });
    if (!chestPath.empty()) {
        m_hasChestTexture = m_chestTexture.loadFromFile(chestPath);
        if (m_hasChestTexture) {
            m_chestTexture.setSmooth(true);
        }
    }
}

sf::Color GameUI::toSfColor(const TokenColor& c, std::uint8_t alpha) {
    return sf::Color(c.r, c.g, c.b, alpha);
}

sf::Color GameUI::getTileFillColor(TileType type, bool isStart, bool isFinish) {
    if (isStart)  return sf::Color(218, 162,  86);  // Warm harbor dock sand
    if (isFinish) return sf::Color(255, 206,  42);  // Radiant treasure gold

    switch (type) {
        case TileType::Normal:  return sf::Color(246, 229, 190); // Warm parchment stone
        case TileType::Coin:    return sf::Color(246, 184,  34); // Rich coin gold
        case TileType::Key:     return sf::Color( 34, 188, 178); // Lagoon turquoise
        case TileType::Trap:    return sf::Color(218,  66,  66); // Volcanic crimson
        case TileType::Boost:   return sf::Color( 46, 184,  98); // Emerald breeze
        case TileType::Mystery: return sf::Color(152,  84, 212); // Mystic amethyst
        case TileType::Safe:    return sf::Color( 58, 154, 232); // Sanctuary sapphire
    }
    return sf::Color(238, 222, 186);
}

sf::Color GameUI::getTileOutlineColor(TileType type, bool isStart, bool isFinish) {
    if (isStart)  return sf::Color(115,  68, 22);
    if (isFinish) return sf::Color(168,  98,  6);

    switch (type) {
        case TileType::Normal:  return sf::Color(148, 114,  66);
        case TileType::Coin:    return sf::Color(158, 102,   8);
        case TileType::Key:     return sf::Color( 16, 108, 104);
        case TileType::Trap:    return sf::Color(124,  22,  22);
        case TileType::Boost:   return sf::Color( 20, 108,  48);
        case TileType::Mystery: return sf::Color( 84,  34, 128);
        case TileType::Safe:    return sf::Color( 22,  84, 146);
    }
    return sf::Color(120, 96, 62);
}

// ============================================================================
// Particle Effects System
// ============================================================================
void GameUI::spawnBurst(float x, float y, const sf::Color& primary,
                        const sf::Color& secondary, int count) {
    static thread_local std::mt19937 rng(std::random_device{}());
    std::uniform_real_distribution<float> angleDist(0.0f, 2.0f * PI);
    std::uniform_real_distribution<float> speedDist(45.0f, 165.0f);
    std::uniform_real_distribution<float> lifeDist(0.45f, 1.05f);
    std::uniform_real_distribution<float> sizeDist(2.5f, 5.5f);

    for (int i = 0; i < count; ++i) {
        float angle = angleDist(rng);
        float speed = speedDist(rng);
        float life = lifeDist(rng);
        SparkleParticle p;
        p.x = x;
        p.y = y;
        p.vx = std::cos(angle) * speed;
        p.vy = std::sin(angle) * speed - 35.0f;
        p.life = life;
        p.maxLife = life;
        p.size = sizeDist(rng);
        p.color = (i % 2 == 0) ? primary : secondary;
        m_particles.push_back(p);
    }
}

void GameUI::updateParticles(float dt) {
    cleanupStoppedSounds();

    // Watch GameManager state & banner updates to trigger SFX and particle bursts
    GameState st = m_game.getState();

    if (st != m_lastStateObserved) {
        if (st == GameState::RollingDice) {
            playSound(SoundEffect::DiceRoll, 72.0f);
        } else if (st == GameState::GameOver) {
            playSound(SoundEffect::Victory, 85.0f);
        }
        m_lastStateObserved = st;
        m_lastAnimTileObserved = -1;
    }

    if (st == GameState::MovingToken || st == GameState::MovingEffect) {
        int curAnimTile = m_game.getAnimCurrentTile();
        if (curAnimTile != m_lastAnimTileObserved) {
            m_lastAnimTileObserved = curAnimTile;
            playSound(SoundEffect::StepHop, 62.0f);
        }
    }

    bool inBoard = (st == GameState::Playing || st == GameState::RollingDice ||
                    st == GameState::MovingToken || st == GameState::MovingEffect ||
                    st == GameState::TurnTransition);

    if (inBoard && !m_game.getPlayers().empty()) {
        const std::string& msg = m_game.getBannerMessage();
        if (msg != m_lastBannerObserved) {
            m_lastBannerObserved = msg;
            Point2D pos = m_game.getPlayerVisualPosition(m_game.getCurrentPlayerIndex());

            if (msg.find("claimed ") != std::string::npos) {
                spawnBurst(pos.x, pos.y, sf::Color(255, 224, 62), sf::Color(255, 255, 210), 36);
                playSound(SoundEffect::Victory, 82.0f);
            } else if (msg.find("Exact roll required") != std::string::npos) {
                playSound(SoundEffect::Overshoot, 75.0f);
            } else if (msg.find("Coin") != std::string::npos || msg.find("coins") != std::string::npos) {
                spawnBurst(pos.x, pos.y, sf::Color(255, 224, 72), sf::Color(255, 248, 175), 18);
                playSound(SoundEffect::Coin, 80.0f);
            } else if (msg.find("Key") != std::string::npos) {
                spawnBurst(pos.x, pos.y, sf::Color(72, 238, 224), sf::Color(255, 234, 110), 18);
                playSound(SoundEffect::Key, 80.0f);
            } else if (msg.find("Boost") != std::string::npos || msg.find("Shortcut") != std::string::npos) {
                spawnBurst(pos.x, pos.y, sf::Color(86, 238, 134), sf::Color(220, 255, 195), 20);
                playSound(SoundEffect::Boost, 80.0f);
            } else if (msg.find("Trap") != std::string::npos || msg.find("Whirlwind") != std::string::npos) {
                spawnBurst(pos.x, pos.y, sf::Color(255, 92, 82), sf::Color(255, 194, 92), 16);
                playSound(SoundEffect::Trap, 80.0f);
            } else if (msg.find("Safe") != std::string::npos || msg.find("Shield") != std::string::npos) {
                spawnBurst(pos.x, pos.y, sf::Color(102, 206, 255), sf::Color(220, 246, 255), 18);
                playSound(SoundEffect::Shield, 78.0f);
            }
        }

        const std::string& chestMsg = m_game.getChestMessage();
        if (!chestMsg.empty() && chestMsg != m_lastChestObserved) {
            m_lastChestObserved = chestMsg;
            if (chestMsg.find("unlock") != std::string::npos) {
                Point2D pos = m_game.getPlayerVisualPosition(m_game.getCurrentPlayerIndex());
                spawnBurst(pos.x, pos.y - 12.0f, sf::Color(255, 218, 56), sf::Color(255, 255, 210), 32);
                playSound(SoundEffect::Chest, 88.0f);
            }
        }
    }

    // Gentle celebratory confetti rain on Winner Screen
    if (st == GameState::GameOver && m_particles.size() < 90) {
        static float confettiTimer = 0.0f;
        confettiTimer += dt;
        if (confettiTimer >= 0.08f) {
            confettiTimer = 0.0f;
            static thread_local std::mt19937 rng(std::random_device{}());
            std::uniform_real_distribution<float> xDist(220.0f, 1060.0f);
            std::uniform_real_distribution<float> vxDist(-25.0f, 25.0f);
            const sf::Color confettiColors[5] = {
                sf::Color(255, 216, 62),
                sf::Color(238, 76, 86),
                sf::Color(68, 206, 132),
                sf::Color(76, 178, 246),
                sf::Color(202, 118, 248)
            };
            SparkleParticle p;
            p.x = xDist(rng);
            p.y = 60.0f;
            p.vx = vxDist(rng);
            p.vy = 75.0f;
            p.life = 4.2f;
            p.maxLife = 4.2f;
            p.size = 4.5f;
            p.color = confettiColors[rng() % 5];
            m_particles.push_back(p);
        }
    }

    // Advance & expire particles
    for (auto& p : m_particles) {
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.vy += 120.0f * dt; // Soft gravity
        p.life -= dt;
    }

    m_particles.erase(
        std::remove_if(m_particles.begin(), m_particles.end(),
                       [](const SparkleParticle& p) { return p.life <= 0.0f; }),
        m_particles.end()
    );
}

void GameUI::drawParticles() {
    for (const auto& p : m_particles) {
        float alphaRatio = std::clamp(p.life / p.maxLife, 0.0f, 1.0f);
        sf::Color c = p.color;
        c.a = static_cast<std::uint8_t>(alphaRatio * 245.0f);

        sf::CircleShape dot(p.size);
        dot.setOrigin(sf::Vector2f(p.size, p.size));
        dot.setPosition(sf::Vector2f(p.x, p.y));
        dot.setFillColor(c);
        m_window.draw(dot);
    }
}

// ============================================================================
// Main SFML Loop
// ============================================================================
void GameUI::run() {
    sf::Clock frameClock;

    while (m_window.isOpen()) {
        float dt = std::min(frameClock.restart().asSeconds(), 0.05f);
        m_animClock += dt;

        // Poll all window & input events (compatible with SFML 2.6 and SFML 3.0)
#if SFML_VERSION_MAJOR >= 3
        while (const std::optional event = m_window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                m_window.close();
            } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                updateViewForWindowSize(resized->size.x, resized->size.y);
            } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
                m_mousePos = m_window.mapPixelToCoords(moved->position);
            } else if (const auto* clicked = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (clicked->button == sf::Mouse::Button::Left) {
                    sf::Vector2f worldPt = m_window.mapPixelToCoords(clicked->position);
                    handleMouseClick(worldPt.x, worldPt.y);
                }
            } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Space)          handleKeyPressed(KEY_SPACE);
                else if (key->code == sf::Keyboard::Key::Enter)     handleKeyPressed(KEY_ENTER);
                else if (key->code == sf::Keyboard::Key::Escape)    handleKeyPressed(KEY_ESCAPE);
                else if (key->code == sf::Keyboard::Key::Backspace) handleKeyPressed(KEY_BACKSPACE);
                else if (key->code == sf::Keyboard::Key::F11)       handleKeyPressed(KEY_F11);
                else if (key->code == sf::Keyboard::Key::M)         handleKeyPressed(KEY_M);
            } else if (const auto* text = event->getIf<sf::Event::TextEntered>()) {
                handleTextEntered(text->unicode);
            }
        }
#else
        sf::Event event;
        while (m_window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                m_window.close();
            } else if (event.type == sf::Event::Resized) {
                updateViewForWindowSize(event.size.width, event.size.height);
            } else if (event.type == sf::Event::MouseMoved) {
                m_mousePos = m_window.mapPixelToCoords(
                    sf::Vector2i(event.mouseMove.x, event.mouseMove.y)
                );
            } else if (event.type == sf::Event::MouseButtonPressed &&
                       event.mouseButton.button == sf::Mouse::Left) {
                sf::Vector2f worldPt = m_window.mapPixelToCoords(
                    sf::Vector2i(event.mouseButton.x, event.mouseButton.y)
                );
                handleMouseClick(worldPt.x, worldPt.y);
            } else if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Space)          handleKeyPressed(KEY_SPACE);
                else if (event.key.code == sf::Keyboard::Enter)     handleKeyPressed(KEY_ENTER);
                else if (event.key.code == sf::Keyboard::Escape)    handleKeyPressed(KEY_ESCAPE);
                else if (event.key.code == sf::Keyboard::Backspace) handleKeyPressed(KEY_BACKSPACE);
                else if (event.key.code == sf::Keyboard::F11)       handleKeyPressed(KEY_F11);
                else if (event.key.code == sf::Keyboard::M)         handleKeyPressed(KEY_M);
            } else if (event.type == sf::Event::TextEntered) {
                handleTextEntered(event.text.unicode);
            }
        }
#endif

        m_game.update(dt);
        updateParticles(dt);

        m_window.clear(sf::Color(10, 42, 74));
        switch (m_game.getState()) {
            case GameState::MainMenu:
                renderMainMenu();
                break;
            case GameState::Instructions:
                renderInstructions();
                break;
            case GameState::PlayerSetup:
                renderPlayerSetup();
                break;
            case GameState::Playing:
            case GameState::RollingDice:
            case GameState::MovingToken:
            case GameState::MovingEffect:
            case GameState::TurnTransition:
                renderGameBoard();
                break;
            case GameState::GameOver:
                renderWinnerScreen();
                break;
        }
        drawParticles();
        m_window.display();
    }
}

// ============================================================================
// Reusable UI Drawing Primitives
// ============================================================================
void GameUI::drawText(const std::string& str, float x, float y, unsigned int size,
                      const sf::Color& color, bool bold, bool centered) {
    if (!m_fontLoaded) {
        return;
    }

#if SFML_VERSION_MAJOR >= 3
    sf::Text text(m_font, str, size);
#else
    sf::Text text(str, m_font, size);
#endif

    text.setFillColor(color);
    if (bold) {
        text.setStyle(sf::Text::Bold);
    }

    if (centered) {
        sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(sf::Vector2f(
            rectLeft(bounds) + rectWidth(bounds) * 0.5f,
            rectTop(bounds) + rectHeight(bounds) * 0.5f
        ));
    }
    text.setPosition(sf::Vector2f(x, y));
    m_window.draw(text);
}

void GameUI::drawPanel(float x, float y, float w, float h,
                       const sf::Color& fill, const sf::Color& outline,
                       float outlineThickness, bool brassRivets) {
    // Soft drop shadow
    sf::RectangleShape shadow(sf::Vector2f(w, h));
    shadow.setPosition(sf::Vector2f(x + 4.0f, y + 5.0f));
    shadow.setFillColor(sf::Color(6, 16, 30, 105));
    m_window.draw(shadow);

    // Main panel body
    sf::RectangleShape rect(sf::Vector2f(w, h));
    rect.setPosition(sf::Vector2f(x, y));
    rect.setFillColor(fill);
    rect.setOutlineColor(outline);
    rect.setOutlineThickness(outlineThickness);
    m_window.draw(rect);

    // Subtle decorative inner highlight frame
    if (w > 40.0f && h > 40.0f) {
        sf::RectangleShape inner(sf::Vector2f(w - 8.0f, h - 8.0f));
        inner.setPosition(sf::Vector2f(x + 4.0f, y + 4.0f));
        inner.setFillColor(sf::Color::Transparent);
        inner.setOutlineColor(sf::Color(255, 245, 210, 32));
        inner.setOutlineThickness(1.0f);
        m_window.draw(inner);
    }

    // Optional brass corner rivets for captain's wooden/nautical frames
    if (brassRivets) {
        const sf::Vector2f corners[4] = {
            {x + 10.0f, y + 10.0f},
            {x + w - 10.0f, y + 10.0f},
            {x + 10.0f, y + h - 10.0f},
            {x + w - 10.0f, y + h - 10.0f}
        };
        for (const auto& c : corners) {
            sf::CircleShape rivet(3.5f);
            rivet.setOrigin(sf::Vector2f(3.5f, 3.5f));
            rivet.setPosition(c);
            rivet.setFillColor(sf::Color(236, 194, 92));
            rivet.setOutlineColor(sf::Color(115, 76, 22));
            rivet.setOutlineThickness(1.0f);
            m_window.draw(rivet);
        }
    }
}

void GameUI::drawButton(const sf::FloatRect& rect, const std::string& label,
                        const sf::Color& baseColor, bool enabled, unsigned int fontSize) {
    bool hovered = enabled && rect.contains(m_mousePos);

    sf::Color fill = baseColor;
    if (!enabled) {
        fill = sf::Color(110, 118, 128);
    } else if (hovered) {
        fill = sf::Color(
            static_cast<std::uint8_t>(std::min(255, baseColor.r + 24)),
            static_cast<std::uint8_t>(std::min(255, baseColor.g + 24)),
            static_cast<std::uint8_t>(std::min(255, baseColor.b + 24))
        );
    }

    float x = rectLeft(rect);
    float y = rectTop(rect);
    float w = rectWidth(rect);
    float h = rectHeight(rect);

    // Soft drop shadow
    sf::RectangleShape shadow(sf::Vector2f(w, h));
    shadow.setPosition(sf::Vector2f(x + 3.0f, y + 5.0f));
    shadow.setFillColor(sf::Color(6, 14, 26, 130));
    m_window.draw(shadow);

    // 3D bottom bevel
    sf::Color darkBevel(
        static_cast<std::uint8_t>(std::max(0, fill.r - 42)),
        static_cast<std::uint8_t>(std::max(0, fill.g - 42)),
        static_cast<std::uint8_t>(std::max(0, fill.b - 42))
    );
    sf::RectangleShape bevel(sf::Vector2f(w, h));
    bevel.setPosition(sf::Vector2f(x, y + 3.0f));
    bevel.setFillColor(darkBevel);
    m_window.draw(bevel);

    // Main button face
    sf::RectangleShape box(sf::Vector2f(w, h));
    box.setPosition(sf::Vector2f(x, y));
    box.setFillColor(fill);
    box.setOutlineColor(hovered ? sf::Color(255, 242, 165) : sf::Color(244, 214, 138));
    box.setOutlineThickness(hovered ? 3.0f : 2.0f);
    m_window.draw(box);

    // Glossy upper shine strip
    sf::RectangleShape gloss(sf::Vector2f(w - 6.0f, h * 0.42f));
    gloss.setPosition(sf::Vector2f(x + 3.0f, y + 2.0f));
    gloss.setFillColor(sf::Color(255, 255, 255, hovered ? 52 : 34));
    m_window.draw(gloss);

    // Drop-shadowed label text
    drawText(label, x + w * 0.5f + 1.0f, y + h * 0.5f + 1.5f, fontSize,
             sf::Color(12, 18, 26, 140), true, true);
    drawText(label, x + w * 0.5f, y + h * 0.5f, fontSize,
             enabled ? sf::Color::White : sf::Color(215, 215, 215), true, true);
}

// ============================================================================
// Crisp Procedural SFML Vector Icons (Tiles & HUD)
// ============================================================================
void GameUI::drawCoinIcon(float cx, float cy, float r) {
    sf::CircleShape outer(r);
    outer.setOrigin(sf::Vector2f(r, r));
    outer.setPosition(sf::Vector2f(cx, cy));
    outer.setFillColor(sf::Color(255, 224, 76));
    outer.setOutlineColor(sf::Color(152, 92, 6));
    outer.setOutlineThickness(1.6f);
    m_window.draw(outer);

    sf::CircleShape inner(r * 0.68f);
    inner.setOrigin(sf::Vector2f(r * 0.68f, r * 0.68f));
    inner.setPosition(sf::Vector2f(cx, cy));
    inner.setFillColor(sf::Color(242, 178, 22));
    inner.setOutlineColor(sf::Color(255, 244, 172));
    inner.setOutlineThickness(1.0f);
    m_window.draw(inner);

    // Embossed gold glint bar
    sf::RectangleShape bar(sf::Vector2f(r * 0.28f, r * 0.85f));
    bar.setOrigin(sf::Vector2f(r * 0.14f, r * 0.425f));
    bar.setPosition(sf::Vector2f(cx, cy));
    bar.setFillColor(sf::Color(255, 245, 175));
    m_window.draw(bar);
}

void GameUI::drawKeyIcon(float cx, float cy, float r) {
    // Key bow (ring on left)
    sf::CircleShape bow(r * 0.45f);
    bow.setOrigin(sf::Vector2f(r * 0.45f, r * 0.45f));
    bow.setPosition(sf::Vector2f(cx - r * 0.45f, cy));
    bow.setFillColor(sf::Color::Transparent);
    bow.setOutlineColor(sf::Color(255, 232, 102));
    bow.setOutlineThickness(std::max(2.0f, r * 0.25f));
    m_window.draw(bow);

    // Key shaft
    sf::RectangleShape shaft(sf::Vector2f(r * 1.05f, std::max(2.2f, r * 0.26f)));
    shaft.setOrigin(sf::Vector2f(0.0f, shaft.getSize().y * 0.5f));
    shaft.setPosition(sf::Vector2f(cx - r * 0.05f, cy));
    shaft.setFillColor(sf::Color(255, 232, 102));
    m_window.draw(shaft);

    // Key teeth
    sf::RectangleShape tooth1(sf::Vector2f(std::max(2.0f, r * 0.22f), r * 0.42f));
    tooth1.setPosition(sf::Vector2f(cx + r * 0.45f, cy));
    tooth1.setFillColor(sf::Color(255, 232, 102));
    m_window.draw(tooth1);

    sf::RectangleShape tooth2(sf::Vector2f(std::max(2.0f, r * 0.22f), r * 0.30f));
    tooth2.setPosition(sf::Vector2f(cx + r * 0.78f, cy));
    tooth2.setFillColor(sf::Color(255, 232, 102));
    m_window.draw(tooth2);
}

void GameUI::drawTrapIcon(float cx, float cy, float r) {
    // Crisp bold hazard X with gold outline accents
    for (float angle : {45.0f, -45.0f}) {
        sf::RectangleShape bar(sf::Vector2f(r * 1.65f, std::max(2.6f, r * 0.36f)));
        bar.setOrigin(sf::Vector2f(bar.getSize().x * 0.5f, bar.getSize().y * 0.5f));
        bar.setPosition(sf::Vector2f(cx, cy));
        setRotationDegrees(bar, angle);
        bar.setFillColor(sf::Color(255, 240, 210));
        m_window.draw(bar);
    }
}

void GameUI::drawBoostIcon(float cx, float cy, float r) {
    // Sleek double forward chevrons (>>)
    for (int idx = 0; idx < 2; ++idx) {
        float ox = cx + (idx == 0 ? -r * 0.32f : r * 0.26f);
        sf::ConvexShape arrow;
        arrow.setPointCount(6);
        arrow.setPoint(0, sf::Vector2f(ox - r * 0.38f, cy - r * 0.58f));
        arrow.setPoint(1, sf::Vector2f(ox - r * 0.05f, cy - r * 0.58f));
        arrow.setPoint(2, sf::Vector2f(ox + r * 0.42f, cy));
        arrow.setPoint(3, sf::Vector2f(ox - r * 0.05f, cy + r * 0.58f));
        arrow.setPoint(4, sf::Vector2f(ox - r * 0.38f, cy + r * 0.58f));
        arrow.setPoint(5, sf::Vector2f(ox + r * 0.08f, cy));
        arrow.setFillColor(sf::Color(255, 246, 178));
        m_window.draw(arrow);
    }
}

void GameUI::drawMysteryIcon(float cx, float cy, float r) {
    // Subtle four-point sparkle diamond behind '?'
    sf::ConvexShape star;
    star.setPointCount(4);
    star.setPoint(0, sf::Vector2f(cx, cy - r * 0.95f));
    star.setPoint(1, sf::Vector2f(cx + r * 0.55f, cy));
    star.setPoint(2, sf::Vector2f(cx, cy + r * 0.95f));
    star.setPoint(3, sf::Vector2f(cx - r * 0.55f, cy));
    star.setFillColor(sf::Color(255, 232, 130, 85));
    m_window.draw(star);

    drawText("?", cx, cy - 1.0f, static_cast<unsigned int>(std::max(11.0f, r * 1.75f)),
             sf::Color(255, 248, 210), true, true);
}

void GameUI::drawShieldIcon(float cx, float cy, float r) {
    // Classic 5-point heraldic knight shield
    sf::ConvexShape shield;
    shield.setPointCount(5);
    shield.setPoint(0, sf::Vector2f(cx - r * 0.72f, cy - r * 0.68f));
    shield.setPoint(1, sf::Vector2f(cx + r * 0.72f, cy - r * 0.68f));
    shield.setPoint(2, sf::Vector2f(cx + r * 0.65f, cy + r * 0.12f));
    shield.setPoint(3, sf::Vector2f(cx, cy + r * 0.85f));
    shield.setPoint(4, sf::Vector2f(cx - r * 0.65f, cy + r * 0.12f));
    shield.setFillColor(sf::Color(218, 245, 255));
    shield.setOutlineColor(sf::Color(18, 72, 128));
    shield.setOutlineThickness(1.4f);
    m_window.draw(shield);

    // Inner cross highlight
    sf::RectangleShape vBar(sf::Vector2f(r * 0.22f, r * 1.0f));
    vBar.setOrigin(sf::Vector2f(vBar.getSize().x * 0.5f, vBar.getSize().y * 0.5f));
    vBar.setPosition(sf::Vector2f(cx, cy));
    vBar.setFillColor(sf::Color(58, 154, 232));
    m_window.draw(vBar);
}

void GameUI::drawCrownIcon(float cx, float cy, float r) {
    // 3-point royal golden crown for the Goal Tile (Tile 50)
    sf::ConvexShape crown;
    crown.setPointCount(7);
    crown.setPoint(0, sf::Vector2f(cx - r * 0.85f, cy + r * 0.55f));
    crown.setPoint(1, sf::Vector2f(cx - r * 0.92f, cy - r * 0.45f));
    crown.setPoint(2, sf::Vector2f(cx - r * 0.36f, cy + r * 0.05f));
    crown.setPoint(3, sf::Vector2f(cx, cy - r * 0.72f));
    crown.setPoint(4, sf::Vector2f(cx + r * 0.36f, cy + r * 0.05f));
    crown.setPoint(5, sf::Vector2f(cx + r * 0.92f, cy - r * 0.45f));
    crown.setPoint(6, sf::Vector2f(cx + r * 0.85f, cy + r * 0.55f));
    crown.setFillColor(sf::Color(255, 238, 118));
    crown.setOutlineColor(sf::Color(156, 86, 6));
    crown.setOutlineThickness(1.6f);
    m_window.draw(crown);

    // Ruby gem in crown center
    sf::CircleShape gem(r * 0.18f);
    gem.setOrigin(sf::Vector2f(gem.getRadius(), gem.getRadius()));
    gem.setPosition(sf::Vector2f(cx, cy + r * 0.22f));
    gem.setFillColor(sf::Color(224, 42, 54));
    m_window.draw(gem);
}

void GameUI::drawFlagIcon(float cx, float cy, float r) {
    sf::RectangleShape pole(sf::Vector2f(2.4f, r * 1.6f));
    pole.setPosition(sf::Vector2f(cx - r * 0.45f, cy - r * 0.8f));
    pole.setFillColor(sf::Color(92, 50, 16));
    m_window.draw(pole);

    sf::ConvexShape pennant;
    pennant.setPointCount(3);
    pennant.setPoint(0, sf::Vector2f(cx - r * 0.35f, cy - r * 0.78f));
    pennant.setPoint(1, sf::Vector2f(cx + r * 0.82f, cy - r * 0.35f));
    pennant.setPoint(2, sf::Vector2f(cx - r * 0.35f, cy + r * 0.08f));
    pennant.setFillColor(sf::Color(220, 52, 52));
    m_window.draw(pennant);
}

void GameUI::drawTileTypeIcon(TileType type, float cx, float cy, float r) {
    switch (type) {
        case TileType::Coin:    drawCoinIcon(cx, cy, r); break;
        case TileType::Key:     drawKeyIcon(cx, cy, r); break;
        case TileType::Trap:    drawTrapIcon(cx, cy, r); break;
        case TileType::Boost:   drawBoostIcon(cx, cy, r); break;
        case TileType::Mystery: drawMysteryIcon(cx, cy, r); break;
        case TileType::Safe:    drawShieldIcon(cx, cy, r); break;
        case TileType::Normal:  break;
    }
}

// ============================================================================
// Island Backdrop & Living Ocean / Cloud Overlays
// ============================================================================
void GameUI::drawIslandBackdrop() {
    if (m_hasBgTexture) {
        sf::Sprite bgSprite(m_bgTexture);
        sf::Vector2u texSize = m_bgTexture.getSize();
        if (texSize.x > 0 && texSize.y > 0) {
            bgSprite.setScale(sf::Vector2f(
                static_cast<float>(WINDOW_WIDTH) / static_cast<float>(texSize.x),
                static_cast<float>(WINDOW_HEIGHT) / static_cast<float>(texSize.y)
            ));
        }
        m_window.draw(bgSprite);
        drawLivingOceanOverlays();
        return;
    }

    // Procedural fallback: rich ocean gradient + organic curved island + landmarks
    sf::VertexArray ocean(sf::PrimitiveType::TriangleStrip, 4);
    ocean[0] = makeVertex(0.0f, 0.0f, sf::Color(14, 86, 142));
    ocean[1] = makeVertex(static_cast<float>(WINDOW_WIDTH), 0.0f, sf::Color(10, 62, 114));
    ocean[2] = makeVertex(0.0f, static_cast<float>(WINDOW_HEIGHT), sf::Color(22, 134, 168));
    ocean[3] = makeVertex(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT), sf::Color(14, 98, 138));
    m_window.draw(ocean);

    // Build smooth 36-vertex organic island shape helper
    auto drawOrganicLayer = [&](float cx, float cy, float rx, float ry,
                                const sf::Color& fill, const sf::Color& outline, float thick) {
        constexpr std::size_t pts = 36;
        sf::ConvexShape shape(pts);
        for (std::size_t i = 0; i < pts; ++i) {
            float a = static_cast<float>(i) / static_cast<float>(pts) * 2.0f * PI;
            float wobble = 1.0f + 0.045f * std::sin(a * 3.0f + 0.5f)
                                + 0.025f * std::cos(a * 5.0f - 0.8f);
            float px = cx + std::cos(a) * rx * wobble;
            float py = cy + std::sin(a) * ry * wobble;
            shape.setPoint(i, sf::Vector2f(px, py));
        }
        shape.setFillColor(fill);
        shape.setOutlineColor(outline);
        shape.setOutlineThickness(thick);
        m_window.draw(shape);
    };

    // Turquoise reef lagoon, foamy surf, golden beach, lush emerald meadow
    drawOrganicLayer(468.0f, 405.0f, 452.0f, 336.0f, sf::Color(52, 188, 198, 135), sf::Color::Transparent, 0.0f);
    drawOrganicLayer(468.0f, 405.0f, 434.0f, 320.0f, sf::Color(218, 246, 250, 140), sf::Color::Transparent, 0.0f);
    drawOrganicLayer(468.0f, 405.0f, 424.0f, 310.0f, sf::Color(242, 214, 148), sf::Color(210, 174, 102), 3.0f);
    drawOrganicLayer(468.0f, 405.0f, 386.0f, 274.0f, sf::Color(106, 176, 86), sf::Color(86, 152, 70), 2.0f);

    // Rolling sunlit highland groves
    drawOrganicLayer(295.0f, 290.0f, 155.0f, 74.0f, sf::Color(92, 160, 74, 155), sf::Color::Transparent, 0.0f);
    drawOrganicLayer(625.0f, 520.0f, 165.0f, 78.0f, sf::Color(90, 156, 72, 155), sf::Color::Transparent, 0.0f);

    // Decorative palm clusters around island perimeter
    drawPalmTree( 74.0f, 232.0f, 0.90f);
    drawPalmTree( 96.0f, 252.0f, 0.72f);
    drawPalmTree(858.0f, 244.0f, 0.88f);
    drawPalmTree( 76.0f, 560.0f, 0.88f);
    drawPalmTree(854.0f, 588.0f, 0.86f);
    drawPalmTree(836.0f, 608.0f, 0.68f);

    drawLivingOceanOverlays();
}

void GameUI::drawLivingOceanOverlays() {
    // 1. Subtle animated ocean wave glints
    for (int i = 0; i < 14; ++i) {
        float wx = std::fmod(i * 112.0f + m_animClock * 11.0f, 920.0f);
        float wy = (i % 2 == 0)
            ? 18.0f + static_cast<float>((i * 19) % 62)
            : 696.0f + static_cast<float>((i * 17) % 48);
        sf::RectangleShape glint(sf::Vector2f(34.0f, 2.5f));
        glint.setPosition(sf::Vector2f(wx, wy));
        glint.setFillColor(sf::Color(215, 246, 255, 72));
        m_window.draw(glint);
    }

    // 2. Soft drifting translucent tropical cloud shadow across the map
    float cloudX = std::fmod(m_animClock * 14.0f, 1180.0f) - 180.0f;
    for (int puff = 0; puff < 3; ++puff) {
        sf::CircleShape c(48.0f + puff * 10.0f);
        c.setScale(sf::Vector2f(1.5f, 0.72f));
        c.setPosition(sf::Vector2f(cloudX + puff * 44.0f, 260.0f + (puff % 2) * 16.0f));
        c.setFillColor(sf::Color(255, 255, 255, 22));
        m_window.draw(c);
    }

    // 3. Cute bobbing pirate sailboat in procedural fallback mode
    if (!m_hasBgTexture) {
        float boatBob = std::sin(m_animClock * 2.4f) * 3.0f;
        drawSailboat(48.0f, 622.0f + boatBob, 0.85f);
    }

    // 4. Ornate nautical compass rose in the lower-left corner
    drawCompassRose(52.0f, 708.0f, 25.0f);
}

void GameUI::drawSailboat(float x, float y, float scale) {
    // Water ripple under hull
    sf::CircleShape ripple(22.0f * scale);
    ripple.setScale(sf::Vector2f(1.3f, 0.32f));
    ripple.setOrigin(sf::Vector2f(22.0f * scale, 22.0f * scale));
    ripple.setPosition(sf::Vector2f(x, y + 11.0f * scale));
    ripple.setFillColor(sf::Color(200, 245, 255, 90));
    m_window.draw(ripple);

    // Wooden hull
    sf::ConvexShape hull;
    hull.setPointCount(4);
    hull.setPoint(0, sf::Vector2f(x - 20.0f * scale, y));
    hull.setPoint(1, sf::Vector2f(x + 20.0f * scale, y));
    hull.setPoint(2, sf::Vector2f(x + 13.0f * scale, y + 10.0f * scale));
    hull.setPoint(3, sf::Vector2f(x - 13.0f * scale, y + 10.0f * scale));
    hull.setFillColor(sf::Color(124, 68, 28));
    hull.setOutlineColor(sf::Color(72, 36, 12));
    hull.setOutlineThickness(1.5f);
    m_window.draw(hull);

    // Mast
    sf::RectangleShape mast(sf::Vector2f(2.5f * scale, 26.0f * scale));
    mast.setPosition(sf::Vector2f(x - 1.0f * scale, y - 26.0f * scale));
    mast.setFillColor(sf::Color(86, 48, 20));
    m_window.draw(mast);

    // Billowing cream sail
    sf::ConvexShape sail;
    sail.setPointCount(3);
    sail.setPoint(0, sf::Vector2f(x + 1.5f * scale, y - 24.0f * scale));
    sail.setPoint(1, sf::Vector2f(x + 18.0f * scale, y - 6.0f * scale));
    sail.setPoint(2, sf::Vector2f(x + 1.5f * scale, y - 3.0f * scale));
    sail.setFillColor(sf::Color(252, 244, 220));
    sail.setOutlineColor(sf::Color(196, 174, 134));
    sail.setOutlineThickness(1.0f);
    m_window.draw(sail);

    // Tiny crimson pirate pennant at mast top
    sf::ConvexShape flag;
    flag.setPointCount(3);
    flag.setPoint(0, sf::Vector2f(x + 1.0f * scale, y - 26.0f * scale));
    flag.setPoint(1, sf::Vector2f(x + 10.0f * scale, y - 23.0f * scale));
    flag.setPoint(2, sf::Vector2f(x + 1.0f * scale, y - 20.0f * scale));
    flag.setFillColor(sf::Color(218, 48, 52));
    m_window.draw(flag);
}

void GameUI::drawPalmTree(float x, float y, float scale) {
    float sway = std::sin(m_animClock * 1.8f + x * 0.05f) * 3.0f;

    sf::RectangleShape trunk(sf::Vector2f(7.0f * scale, 34.0f * scale));
    trunk.setOrigin(sf::Vector2f(3.5f * scale, 34.0f * scale));
    trunk.setPosition(sf::Vector2f(x, y));
    setRotationDegrees(trunk, -10.0f + sway * 0.4f);
    trunk.setFillColor(sf::Color(138, 86, 44));
    m_window.draw(trunk);

    const float frondAngles[5] = {-150.0f, -110.0f, -45.0f, 10.0f, 55.0f};
    for (float angle : frondAngles) {
        sf::CircleShape frond(13.0f * scale);
        frond.setScale(sf::Vector2f(1.5f, 0.48f));
        frond.setOrigin(sf::Vector2f(0.0f, 13.0f * scale));
        frond.setPosition(sf::Vector2f(x - 4.0f * scale, y - 31.0f * scale));
        setRotationDegrees(frond, angle + sway);
        frond.setFillColor(sf::Color(44, 136, 52));
        m_window.draw(frond);
    }
}

void GameUI::drawCompassRose(float x, float y, float radius) {
    sf::CircleShape outer(radius + 3.0f);
    outer.setOrigin(sf::Vector2f(radius + 3.0f, radius + 3.0f));
    outer.setPosition(sf::Vector2f(x, y));
    outer.setFillColor(sf::Color(12, 34, 58, 195));
    outer.setOutlineColor(sf::Color(242, 204, 114));
    outer.setOutlineThickness(2.2f);
    m_window.draw(outer);

    sf::ConvexShape ns;
    ns.setPointCount(4);
    ns.setPoint(0, sf::Vector2f(x, y - radius * 0.88f));
    ns.setPoint(1, sf::Vector2f(x + 4.8f, y));
    ns.setPoint(2, sf::Vector2f(x, y + radius * 0.88f));
    ns.setPoint(3, sf::Vector2f(x - 4.8f, y));
    ns.setFillColor(sf::Color(250, 212, 108));
    m_window.draw(ns);

    sf::ConvexShape ew;
    ew.setPointCount(4);
    ew.setPoint(0, sf::Vector2f(x - radius * 0.88f, y));
    ew.setPoint(1, sf::Vector2f(x, y - 4.8f));
    ew.setPoint(2, sf::Vector2f(x + radius * 0.88f, y));
    ew.setPoint(3, sf::Vector2f(x, y + 4.8f));
    ew.setFillColor(sf::Color(214, 174, 88));
    m_window.draw(ew);

    drawText("N", x, y - radius - 10.0f, 12, sf::Color(255, 236, 165), true, true);
}

// ============================================================================
// Winding Trail Path, 3D Medallion Tiles, Chests, and Explorer Tokens
// ============================================================================
void GameUI::drawWindingTrailPath() {
    const Board& board = m_game.getBoard();
    int total = board.getTileCount();

    // Pass 1: Soft dark-brown path border shadow for crisp contrast against terrain
    for (int i = 0; i < total - 1; ++i) {
        Point2D p0 = board.getTilePosition(i);
        Point2D p1 = board.getTilePosition(i + 1);
        float midX = (p0.x + p1.x) * 0.5f;
        float midY = (p0.y + p1.y) * 0.5f;

        bool isRowTurn = ((i + 1) % 10 == 0);
        if (isRowTurn) {
            int row = i / 10;
            midX += (row % 2 == 0) ? 46.0f : -46.0f;
        } else {
            midY += (i % 2 == 0 ? -7.0f : 7.0f);
        }

        const int samples = isRowTurn ? 14 : 9;
        for (int s = 0; s <= samples; ++s) {
            float t = static_cast<float>(s) / static_cast<float>(samples);
            float inv = 1.0f - t;
            float bx = inv * inv * p0.x + 2.0f * inv * t * midX + t * t * p1.x;
            float by = inv * inv * p0.y + 2.0f * inv * t * midY + t * t * p1.y;

            sf::CircleShape border(isRowTurn ? 12.0f : 11.0f);
            border.setOrigin(sf::Vector2f(border.getRadius(), border.getRadius()));
            border.setPosition(sf::Vector2f(bx, by + 2.0f));
            border.setFillColor(sf::Color(98, 66, 30, 145));
            m_window.draw(border);
        }
    }

    // Pass 2: Warm sandy adventure trail + stepping-stone beads
    for (int i = 0; i < total - 1; ++i) {
        Point2D p0 = board.getTilePosition(i);
        Point2D p1 = board.getTilePosition(i + 1);
        float midX = (p0.x + p1.x) * 0.5f;
        float midY = (p0.y + p1.y) * 0.5f;

        bool isRowTurn = ((i + 1) % 10 == 0);
        if (isRowTurn) {
            int row = i / 10;
            midX += (row % 2 == 0) ? 46.0f : -46.0f;
        } else {
            midY += (i % 2 == 0 ? -7.0f : 7.0f);
        }

        const int samples = isRowTurn ? 14 : 9;
        for (int s = 0; s <= samples; ++s) {
            float t = static_cast<float>(s) / static_cast<float>(samples);
            float inv = 1.0f - t;
            float bx = inv * inv * p0.x + 2.0f * inv * t * midX + t * t * p1.x;
            float by = inv * inv * p0.y + 2.0f * inv * t * midY + t * t * p1.y;

            sf::CircleShape road(isRowTurn ? 9.5f : 8.8f);
            road.setOrigin(sf::Vector2f(road.getRadius(), road.getRadius()));
            road.setPosition(sf::Vector2f(bx, by));
            road.setFillColor(sf::Color(238, 212, 152, 238));
            m_window.draw(road);

            if (s % 2 == 0) {
                sf::CircleShape bead(2.5f);
                bead.setOrigin(sf::Vector2f(2.5f, 2.5f));
                bead.setPosition(sf::Vector2f(bx, by));
                bead.setFillColor(sf::Color(152, 104, 48, 210));
                m_window.draw(bead);
            }
        }
    }
}

void GameUI::drawTilesAndChests() {
    const Board& board = m_game.getBoard();
    int total = board.getTileCount();

    for (int i = 0; i < total; ++i) {
        const Tile& tile = board.getTile(i);
        Point2D pos = tile.getPosition();
        bool isStart = (i == 0);
        bool isFinish = (i == total - 1);
        float radius = isFinish ? 29.0f : (isStart ? 26.0f : 23.0f);

        // Radiant pulsing sunbeam aura on the Final Treasure Tile (Tile 50)
        if (isFinish) {
            float pulse = 1.0f + 0.14f * std::sin(m_animClock * 4.0f);
            sf::CircleShape outerGlow(radius * 1.52f * pulse);
            outerGlow.setOrigin(sf::Vector2f(outerGlow.getRadius(), outerGlow.getRadius()));
            outerGlow.setPosition(sf::Vector2f(pos.x, pos.y));
            outerGlow.setFillColor(sf::Color(255, 224, 72, 70));
            m_window.draw(outerGlow);

            sf::CircleShape innerGlow(radius * 1.24f * pulse);
            innerGlow.setOrigin(sf::Vector2f(innerGlow.getRadius(), innerGlow.getRadius()));
            innerGlow.setPosition(sf::Vector2f(pos.x, pos.y));
            innerGlow.setFillColor(sf::Color(255, 240, 140, 95));
            m_window.draw(innerGlow);
        }

        // Ground shadow
        sf::CircleShape shadow(radius);
        shadow.setOrigin(sf::Vector2f(radius, radius));
        shadow.setPosition(sf::Vector2f(pos.x + 2.5f, pos.y + 5.5f));
        shadow.setFillColor(sf::Color(16, 28, 16, 125));
        m_window.draw(shadow);

        // 3D medallion thickness rim (bottom bevel)
        sf::CircleShape bevel(radius);
        bevel.setOrigin(sf::Vector2f(radius, radius));
        bevel.setPosition(sf::Vector2f(pos.x, pos.y + 3.2f));
        bevel.setFillColor(getTileOutlineColor(tile.getType(), isStart, isFinish));
        m_window.draw(bevel);

        // Tile top face
        sf::CircleShape disc(radius);
        disc.setOrigin(sf::Vector2f(radius, radius));
        disc.setPosition(sf::Vector2f(pos.x, pos.y));
        disc.setFillColor(getTileFillColor(tile.getType(), isStart, isFinish));
        disc.setOutlineColor(getTileOutlineColor(tile.getType(), isStart, isFinish));
        disc.setOutlineThickness(isFinish ? 3.0f : 2.2f);
        m_window.draw(disc);

        // Top glossy specular crescent highlight
        sf::CircleShape shine(radius * 0.78f);
        shine.setScale(sf::Vector2f(1.0f, 0.45f));
        shine.setOrigin(sf::Vector2f(shine.getRadius(), shine.getRadius()));
        shine.setPosition(sf::Vector2f(pos.x, pos.y - radius * 0.36f));
        shine.setFillColor(sf::Color(255, 255, 255, 58));
        m_window.draw(shine);

        // Subtle inner ring
        sf::CircleShape innerRim(radius - 3.8f);
        innerRim.setOrigin(sf::Vector2f(radius - 3.8f, radius - 3.8f));
        innerRim.setPosition(sf::Vector2f(pos.x, pos.y));
        innerRim.setFillColor(sf::Color::Transparent);
        innerRim.setOutlineColor(sf::Color(255, 255, 255, 110));
        innerRim.setOutlineThickness(1.2f);
        m_window.draw(innerRim);

        // Tile numbers & vector icons
        std::string numStr = std::to_string(tile.getDisplayNumber());
        bool darkText = (tile.getType() == TileType::Normal && !isFinish && !isStart) ||
                        (tile.getType() == TileType::Coin) || isFinish || isStart;
        sf::Color textColor = darkText ? sf::Color(58, 32, 10) : sf::Color::White;

        if (isStart) {
            drawFlagIcon(pos.x, pos.y - 3.0f, 10.0f);
            drawText("1", pos.x, pos.y + 11.0f, 12, sf::Color(62, 32, 10), true, true);
            // Neat wooden START banner below Tile 1 so tokens never cover it
            drawPanel(pos.x - 27.0f, pos.y + 27.0f, 54.0f, 18.0f,
                      sf::Color(118, 66, 26), sf::Color(246, 206, 108), 1.5f);
            drawText("START", pos.x, pos.y + 36.0f, 10, sf::Color(255, 240, 188), true, true);
        } else if (isFinish) {
            drawCrownIcon(pos.x, pos.y - 5.0f, 11.5f);
            drawText("50", pos.x, pos.y + 12.0f, 13, sf::Color(92, 42, 4), true, true);
            drawPanel(pos.x - 36.0f, pos.y + 29.0f, 72.0f, 18.0f,
                      sf::Color(156, 78, 12), sf::Color(255, 224, 96), 1.5f);
            drawText("TREASURE", pos.x, pos.y + 38.0f, 10, sf::Color(255, 246, 198), true, true);
        } else if (tile.getType() == TileType::Normal) {
            drawText(numStr, pos.x, pos.y, 15, textColor, true, true);
        } else {
            drawText(numStr, pos.x, pos.y - 10.5f, 11, textColor, true, true);
            drawTileTypeIcon(tile.getType(), pos.x, pos.y + 6.5f, 8.2f);
        }

        // Draw TreasureChest badge if a chest sits at this tile
        const TreasureChest* chest = board.findChestAtTile(i);
        if (chest != nullptr) {
            float offsetY = isFinish ? -37.0f : -29.0f;
            float bob = chest->isUnlocked() ? 0.0f : std::sin(m_animClock * 3.5f + i) * 2.2f;
            drawTreasureChestIcon(pos.x + 17.0f, pos.y + offsetY + bob, chest->isUnlocked(), isFinish);
        }
    }
}

void GameUI::drawTreasureChestIcon(float x, float y, bool unlocked, bool isGrand) {
    if (m_hasChestTexture) {
        sf::Sprite sprite(m_chestTexture);
        sf::Vector2u sz = m_chestTexture.getSize();
        if (sz.x > 0 && sz.y > 0) {
            float target = isGrand ? 30.0f : 24.0f;
            sprite.setScale(sf::Vector2f(target / static_cast<float>(sz.x),
                                         target / static_cast<float>(sz.y)));
            sprite.setOrigin(sf::Vector2f(sz.x * 0.5f, sz.y * 0.5f));
            sprite.setPosition(sf::Vector2f(x, y));
            if (unlocked) {
                sprite.setColor(sf::Color(185, 185, 185, 175));
            }
            m_window.draw(sprite);
            return;
        }
    }

    float w = isGrand ? 28.0f : 23.0f;
    float h = isGrand ? 19.0f : 16.0f;

    // Pulsing golden treasure aura when locked
    if (!unlocked) {
        float pulse = 1.0f + 0.14f * std::sin(m_animClock * 5.0f + x * 0.1f);
        sf::CircleShape aura(w * 0.72f * pulse);
        aura.setOrigin(sf::Vector2f(aura.getRadius(), aura.getRadius()));
        aura.setPosition(sf::Vector2f(x, y));
        aura.setFillColor(sf::Color(255, 224, 82, 95));
        m_window.draw(aura);
    }

    // Chest shadow
    sf::RectangleShape shadow(sf::Vector2f(w, h));
    shadow.setOrigin(sf::Vector2f(w * 0.5f, h * 0.5f));
    shadow.setPosition(sf::Vector2f(x + 2.0f, y + 3.0f));
    shadow.setFillColor(sf::Color(10, 18, 12, 110));
    m_window.draw(shadow);

    // Chest wooden base
    sf::RectangleShape body(sf::Vector2f(w, h));
    body.setOrigin(sf::Vector2f(w * 0.5f, h * 0.5f));
    body.setPosition(sf::Vector2f(x, y));
    body.setFillColor(unlocked ? sf::Color(115, 86, 56, 185) : sf::Color(152, 82, 28));
    body.setOutlineColor(unlocked ? sf::Color(175, 160, 125) : sf::Color(255, 212, 68));
    body.setOutlineThickness(2.0f);
    m_window.draw(body);

    // Curved arched lid highlight
    sf::RectangleShape lid(sf::Vector2f(w - 2.0f, h * 0.38f));
    lid.setOrigin(sf::Vector2f(lid.getSize().x * 0.5f, 0.0f));
    lid.setPosition(sf::Vector2f(x, y - h * 0.48f));
    lid.setFillColor(unlocked ? sf::Color(140, 108, 72, 180) : sf::Color(186, 104, 38));
    m_window.draw(lid);

    // Golden horizontal & vertical straps
    sf::RectangleShape band(sf::Vector2f(w, 3.0f));
    band.setOrigin(sf::Vector2f(w * 0.5f, 1.5f));
    band.setPosition(sf::Vector2f(x, y - 1.0f));
    band.setFillColor(unlocked ? sf::Color(180, 165, 125) : sf::Color(255, 218, 76));
    m_window.draw(band);

    // Keyhole clasp / open emerald gem
    sf::CircleShape clasp(3.4f);
    clasp.setOrigin(sf::Vector2f(3.4f, 3.4f));
    clasp.setPosition(sf::Vector2f(x, y));
    clasp.setFillColor(unlocked ? sf::Color(92, 238, 168) : sf::Color(255, 246, 156));
    clasp.setOutlineColor(sf::Color(118, 66, 12));
    clasp.setOutlineThickness(1.0f);
    m_window.draw(clasp);
}

std::string GameUI::getTokenBadgeLabel(int playerIndex) const {
    const auto& players = m_game.getPlayers();
    const std::string& name = players[static_cast<std::size_t>(playerIndex)].getName();
    char first = static_cast<char>(std::toupper(static_cast<unsigned char>(name[0])));

    // If multiple players share the same initial (e.g., "Player 1" & "Player 2"),
    // show "P1", "P2", etc. so tokens are unmistakable at a glance!
    bool duplicateInitial = false;
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        if (i != playerIndex) {
            char other = static_cast<char>(std::toupper(static_cast<unsigned char>(
                players[static_cast<std::size_t>(i)].getName()[0])));
            if (other == first) {
                duplicateInitial = true;
                break;
            }
        }
    }

    if (duplicateInitial) {
        return std::string(1, first) + std::to_string(playerIndex + 1);
    }
    return std::string(1, first);
}

void GameUI::drawPlayerTokens() {
    const auto& players = m_game.getPlayers();
    int activeIdx = m_game.getCurrentPlayerIndex();

    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        const Player& p = players[static_cast<std::size_t>(i)];
        Point2D pos = m_game.getPlayerVisualPosition(i);
        bool isActive = (i == activeIdx);

        float bob = isActive ? std::sin(m_animClock * 6.0f) * 3.2f : 0.0f;
        float drawX = pos.x;
        float drawY = pos.y - bob;
        float r = isActive ? 15.0f : 13.0f;

        // SafeTile protection shield halo
        if (p.isProtected()) {
            sf::CircleShape shieldHalo(r + 6.5f);
            shieldHalo.setOrigin(sf::Vector2f(r + 6.5f, r + 6.5f));
            shieldHalo.setPosition(sf::Vector2f(drawX, drawY));
            shieldHalo.setFillColor(sf::Color(86, 206, 255, 82));
            shieldHalo.setOutlineColor(sf::Color(152, 232, 255, 235));
            shieldHalo.setOutlineThickness(2.2f);
            m_window.draw(shieldHalo);
        }

        // Active player pulsing golden ring + floating pointer arrow above token
        if (isActive) {
            float ringR = r + 3.8f + 1.8f * std::sin(m_animClock * 5.2f);
            sf::CircleShape turnRing(ringR);
            turnRing.setOrigin(sf::Vector2f(ringR, ringR));
            turnRing.setPosition(sf::Vector2f(drawX, drawY));
            turnRing.setFillColor(sf::Color::Transparent);
            turnRing.setOutlineColor(sf::Color(255, 240, 120));
            turnRing.setOutlineThickness(2.6f);
            m_window.draw(turnRing);

            // Floating downward gold turn pointer
            float ptrY = drawY - r - 10.0f - std::abs(std::sin(m_animClock * 5.0f)) * 5.0f;
            sf::ConvexShape pointer;
            pointer.setPointCount(3);
            pointer.setPoint(0, sf::Vector2f(drawX - 6.5f, ptrY - 7.5f));
            pointer.setPoint(1, sf::Vector2f(drawX + 6.5f, ptrY - 7.5f));
            pointer.setPoint(2, sf::Vector2f(drawX, ptrY + 1.0f));
            pointer.setFillColor(sf::Color(255, 224, 68));
            pointer.setOutlineColor(sf::Color(115, 62, 8));
            pointer.setOutlineThickness(1.4f);
            m_window.draw(pointer);
        }

        // Ground shadow
        sf::CircleShape shadow(r);
        shadow.setOrigin(sf::Vector2f(r, r));
        shadow.setPosition(sf::Vector2f(pos.x + 2.0f, pos.y + 4.5f));
        shadow.setFillColor(sf::Color(0, 0, 0, 128));
        m_window.draw(shadow);

        // 3D metallic rim under token
        sf::CircleShape baseRim(r);
        baseRim.setOrigin(sf::Vector2f(r, r));
        baseRim.setPosition(sf::Vector2f(drawX, drawY + 2.5f));
        baseRim.setFillColor(sf::Color(38, 28, 18));
        m_window.draw(baseRim);

        // Token glossy medallion body
        sf::CircleShape token(r);
        token.setOrigin(sf::Vector2f(r, r));
        token.setPosition(sf::Vector2f(drawX, drawY));
        token.setFillColor(toSfColor(p.getColor()));
        token.setOutlineColor(isActive ? sf::Color(255, 242, 165) : sf::Color::White);
        token.setOutlineThickness(2.6f);
        m_window.draw(token);

        // Specular highlight crescent
        sf::CircleShape shine(r * 0.42f);
        shine.setOrigin(sf::Vector2f(shine.getRadius(), shine.getRadius()));
        shine.setPosition(sf::Vector2f(drawX - r * 0.28f, drawY - r * 0.30f));
        shine.setFillColor(sf::Color(255, 255, 255, 115));
        m_window.draw(shine);

        // Smart distinct badge label (e.g., "P1"/"P2" or "A"/"I")
        std::string label = getTokenBadgeLabel(i);
        unsigned int fontSize = (label.size() > 1) ? 11 : (isActive ? 14 : 12);
        drawText(label, drawX, drawY - 1.0f, fontSize, sf::Color::White, true, true);
    }
}

// ============================================================================
// Parchment Scroll Quest Banner & Captain's Sidebar HUD
// ============================================================================
void GameUI::drawEventBanner() {
    // Aged parchment scroll body
    drawPanel(32.0f, 12.0f, 866.0f, 68.0f,
              sf::Color(250, 238, 204, 248), sf::Color(156, 106, 40), 2.5f);

    // Rolled wooden scroll rods on left & right ends
    for (float rodX : {22.0f, 892.0f}) {
        sf::RectangleShape rod(sf::Vector2f(14.0f, 76.0f));
        rod.setPosition(sf::Vector2f(rodX, 8.0f));
        rod.setFillColor(sf::Color(136, 78, 32));
        rod.setOutlineColor(sf::Color(238, 194, 96));
        rod.setOutlineThickness(1.6f);
        m_window.draw(rod);
    }

    // Golden wax quest seal on left
    sf::CircleShape seal(19.0f);
    seal.setOrigin(sf::Vector2f(19.0f, 19.0f));
    seal.setPosition(sf::Vector2f(64.0f, 46.0f));
    seal.setFillColor(sf::Color(186, 48, 44));
    seal.setOutlineColor(sf::Color(246, 206, 102));
    seal.setOutlineThickness(2.2f);
    m_window.draw(seal);
    drawCrownIcon(64.0f, 45.0f, 9.0f);

    drawText(m_game.getBannerTitle(), 96.0f, 18.0f, 16, sf::Color(126, 58, 14), true, false);
    drawText(m_game.getBannerMessage(), 96.0f, 40.0f, 14, sf::Color(46, 36, 24), false, false);

    if (!m_game.getChestMessage().empty()) {
        drawText(m_game.getChestMessage(), 96.0f, 59.0f, 13, sf::Color(168, 92, 6), true, false);
    }
}

void GameUI::drawDiceVisual(float cx, float cy, float size, int face, bool rolling) {
    float wobble = rolling ? std::sin(m_animClock * 38.0f) * 16.0f : 0.0f;
    float bounce = rolling ? std::abs(std::sin(m_animClock * 26.0f)) * 8.0f : 0.0f;

    // Recessed wooden dice tray behind die
    sf::RectangleShape tray(sf::Vector2f(size + 18.0f, size + 18.0f));
    tray.setOrigin(sf::Vector2f((size + 18.0f) * 0.5f, (size + 18.0f) * 0.5f));
    tray.setPosition(sf::Vector2f(cx, cy));
    tray.setFillColor(sf::Color(18, 34, 54));
    tray.setOutlineColor(sf::Color(138, 108, 62));
    tray.setOutlineThickness(2.0f);
    m_window.draw(tray);

    // Die drop shadow
    sf::RectangleShape shadow(sf::Vector2f(size, size));
    shadow.setOrigin(sf::Vector2f(size * 0.5f, size * 0.5f));
    shadow.setPosition(sf::Vector2f(cx + 3.0f, cy + 4.5f));
    setRotationDegrees(shadow, wobble);
    shadow.setFillColor(sf::Color(0, 0, 0, 125));
    m_window.draw(shadow);

    // 3D ivory die body
    sf::RectangleShape die(sf::Vector2f(size, size));
    die.setOrigin(sf::Vector2f(size * 0.5f, size * 0.5f));
    die.setPosition(sf::Vector2f(cx, cy - bounce));
    setRotationDegrees(die, wobble);
    die.setFillColor(sf::Color(253, 248, 234));
    die.setOutlineColor(rolling ? sf::Color(255, 212, 64) : sf::Color(148, 106, 48));
    die.setOutlineThickness(3.0f);
    m_window.draw(die);

    // Pips rotated smoothly with die
    float rad = wobble * PI / 180.0f;
    float cosA = std::cos(rad);
    float sinA = std::sin(rad);
    float o = size * 0.27f;

    auto drawPip = [&](float lx, float ly) {
        float rx = lx * cosA - ly * sinA;
        float ry = lx * sinA + ly * cosA;
        sf::CircleShape pip(size * 0.088f);
        pip.setOrigin(sf::Vector2f(pip.getRadius(), pip.getRadius()));
        pip.setPosition(sf::Vector2f(cx + rx, cy - bounce + ry));
        pip.setFillColor(face == 1 ? sf::Color(204, 38, 42) : sf::Color(34, 30, 28));
        m_window.draw(pip);
    };

    if (face == 1 || face == 3 || face == 5) drawPip(0.0f, 0.0f);
    if (face >= 2) { drawPip(-o, -o); drawPip(o, o); }
    if (face >= 4) { drawPip(o, -o);  drawPip(-o, o); }
    if (face == 6) { drawPip(-o, 0.0f); drawPip(o, 0.0f); }
}

void GameUI::drawSidebarHUD() {
    // Captain's Nautical Map Sidebar with brass corner rivets
    drawPanel(924.0f, 12.0f, 340.0f, 736.0f,
              sf::Color(22, 38, 60, 246), sf::Color(226, 184, 96), 3.0f, true);

    const Player& current = m_game.getCurrentPlayer();

    // 1. Active Turn Indicator Banner
    drawPanel(940.0f, 26.0f, 308.0f, 64.0f,
              toSfColor(current.getColor(), 235), sf::Color(255, 240, 178), 2.0f);
    // Top gloss strip on turn banner
    sf::RectangleShape turnGloss(sf::Vector2f(304.0f, 24.0f));
    turnGloss.setPosition(sf::Vector2f(942.0f, 28.0f));
    turnGloss.setFillColor(sf::Color(255, 255, 255, 34));
    m_window.draw(turnGloss);

    drawText("TURN " + std::to_string(m_game.getTurnNumber()), 1094.0f, 41.0f, 13,
             sf::Color(255, 246, 206), true, true);
    drawText(current.getName() + "'s Turn", 1094.0f, 65.0f, 21, sf::Color::White, true, true);

    // 2. Dice Pedestal + Roll Button
    drawPanel(940.0f, 102.0f, 308.0f, 108.0f,
              sf::Color(32, 54, 82), sf::Color(138, 166, 196), 1.8f);

    drawDiceVisual(996.0f, 156.0f, 60.0f, m_game.getDisplayedDiceFace(), m_game.isDiceRolling());

    drawButton(getRollDiceButtonRect(),
               m_game.isDiceRolling() ? "ROLLING..." : "ROLL DICE",
               sf::Color(222, 138, 22), m_game.canRollDice(), 19);
    drawText("or press SPACE", 1144.0f, 190.0f, 12, sf::Color(204, 224, 242), false, true);

    // 3. Players Status Cards with Progress Bars & Mini Icons
    drawText("EXPLORERS", 944.0f, 220.0f, 14, sf::Color(252, 218, 122), true, false);

    const auto& players = m_game.getPlayers();
    float cardY = 242.0f;
    float cardH = 76.0f;
    for (int i = 0; i < static_cast<int>(players.size()); ++i) {
        const Player& p = players[static_cast<std::size_t>(i)];
        int finishRank = m_game.getPlayerFinishRank(i);
        bool isTurn = (i == m_game.getCurrentPlayerIndex()) && (finishRank == 0);

        sf::Color cardFill = isTurn ? sf::Color(44, 76, 112)
                                    : (finishRank > 0 ? sf::Color(42, 62, 56) : sf::Color(30, 50, 74));
        sf::Color cardOutline = isTurn ? sf::Color(255, 224, 96)
                                       : (finishRank > 0 ? sf::Color(126, 226, 162) : sf::Color(86, 115, 148));
        drawPanel(940.0f, cardY, 308.0f, cardH, cardFill, cardOutline, (isTurn || finishRank > 0) ? 2.5f : 1.5f);

        // Player token badge
        sf::CircleShape dot(11.0f);
        dot.setOrigin(sf::Vector2f(11.0f, 11.0f));
        dot.setPosition(sf::Vector2f(962.0f, cardY + 21.0f));
        dot.setFillColor(toSfColor(p.getColor()));
        dot.setOutlineColor(sf::Color::White);
        dot.setOutlineThickness(2.0f);
        m_window.draw(dot);
        drawText(getTokenBadgeLabel(i), 962.0f, cardY + 20.0f, 10, sf::Color::White, true, true);

        drawText(p.getName(), 982.0f, cardY + 10.0f, 16, sf::Color::White, true, false);
        if (finishRank > 0) {
            drawText("#" + std::to_string(finishRank) + " DONE!",
                     1168.0f, cardY + 11.0f, 14, sf::Color(135, 242, 172), true, false);
        } else {
            drawText("Tile " + std::to_string(p.getPosition() + 1) + "/50",
                     1172.0f, cardY + 11.0f, 14, sf::Color(255, 226, 130), true, false);
        }

        // Progress bar toward Tile 50
        float progress = static_cast<float>(p.getPosition()) / 49.0f;
        sf::RectangleShape barBg(sf::Vector2f(282.0f, 6.0f));
        barBg.setPosition(sf::Vector2f(953.0f, cardY + 37.0f));
        barBg.setFillColor(sf::Color(16, 28, 44));
        m_window.draw(barBg);

        sf::RectangleShape barFill(sf::Vector2f(std::max(6.0f, 282.0f * progress), 6.0f));
        barFill.setPosition(sf::Vector2f(953.0f, cardY + 37.0f));
        barFill.setFillColor(toSfColor(p.getColor()));
        m_window.draw(barFill);

        // Drawn Mini Icons + Counters (Coins | Keys | Chests | Shield)
        drawCoinIcon(961.0f, cardY + 58.0f, 6.2f);
        drawText(std::to_string(p.getCoins()), 973.0f, cardY + 50.0f, 13, sf::Color(255, 234, 152), true, false);

        drawKeyIcon(1030.0f, cardY + 58.0f, 6.5f);
        drawText(std::to_string(p.getKeyCount()), 1044.0f, cardY + 50.0f, 13, sf::Color(145, 240, 234), true, false);

        // Mini chest icon
        sf::RectangleShape miniChest(sf::Vector2f(12.0f, 9.0f));
        miniChest.setPosition(sf::Vector2f(1086.0f, cardY + 53.0f));
        miniChest.setFillColor(sf::Color(164, 92, 32));
        miniChest.setOutlineColor(sf::Color(255, 214, 72));
        miniChest.setOutlineThickness(1.2f);
        m_window.draw(miniChest);
        drawText(std::to_string(p.getChestsOpened()), 1104.0f, cardY + 50.0f, 13, sf::Color(246, 224, 188), true, false);

        if (p.isProtected()) {
            drawShieldIcon(1166.0f, cardY + 58.0f, 6.5f);
            drawText("SHIELD", 1178.0f, cardY + 50.0f, 11, sf::Color(122, 224, 255), true, false);
        }

        cardY += cardH + 7.0f;
    }

    // 3b. Live Island Chests & Race Leader Panel (fills open space cleanly for 2-3 players)
    if (players.size() <= 3) {
        const auto& chests = m_game.getBoard().getChests();
        int unlockedCount = 0;
        for (const auto& c : chests) {
            if (c.isUnlocked()) ++unlockedCount;
        }

        bool roomy = (players.size() == 2);
        float panelY = roomy ? 414.0f : 496.0f;
        float panelH = roomy ? 156.0f : 74.0f;

        drawPanel(940.0f, panelY, 308.0f, panelH,
                  sf::Color(26, 44, 68), sf::Color(224, 182, 94, 150), 1.6f);

        drawText("ISLAND CHESTS", 954.0f, panelY + 8.0f, 12, sf::Color(252, 218, 122), true, false);
        drawText(std::to_string(unlockedCount) + "/" + std::to_string(chests.size()) + " Open",
                 1182.0f, panelY + 8.0f, 12, sf::Color(168, 232, 192), true, false);

        float chestY = roomy ? (panelY + 54.0f) : (panelY + 40.0f);
        for (std::size_t k = 0; k < chests.size() && k < 5; ++k) {
            const auto& c = chests[k];
            float cx = 972.0f + static_cast<float>(k) * 61.0f;

            sf::CircleShape halo(17.0f);
            halo.setOrigin(sf::Vector2f(17.0f, 17.0f));
            halo.setPosition(sf::Vector2f(cx, chestY));
            halo.setFillColor(c.isUnlocked()
                ? sf::Color(52, 96, 82, 120)
                : sf::Color(40, 66, 98, 180));
            halo.setOutlineColor(c.isUnlocked()
                ? sf::Color(110, 224, 168, 160)
                : sf::Color(246, 206, 102, 130));
            halo.setOutlineThickness(1.2f);
            m_window.draw(halo);

            float bob = c.isUnlocked() ? 0.0f : std::sin(m_animClock * 3.2f + static_cast<float>(k)) * 1.6f;
            drawTreasureChestIcon(cx, chestY + bob, c.isUnlocked(), k == 4);

            drawText("T" + std::to_string(c.getTileIndex() + 1),
                     cx, chestY + (roomy ? 25.0f : 23.0f), 11, sf::Color(228, 238, 248), true, true);

            if (roomy) {
                std::string rewardLabel = c.isUnlocked()
                    ? "OPEN"
                    : ("+" + std::to_string(c.getCoinReward()));
                drawText(rewardLabel, cx, chestY + 40.0f, 10,
                         c.isUnlocked() ? sf::Color(122, 236, 172) : sf::Color(255, 222, 104),
                         true, true);
            }
        }

        // Extra Race Leader & Goal Distance strip when 2 players are active
        if (roomy && !players.empty()) {
            sf::RectangleShape divider(sf::Vector2f(282.0f, 1.2f));
            divider.setPosition(sf::Vector2f(953.0f, panelY + 110.0f));
            divider.setFillColor(sf::Color(224, 182, 94, 90));
            m_window.draw(divider);

            std::vector<int> ranked = m_game.getRankedPlayerIndices();
            const Player& leader = players[static_cast<std::size_t>(ranked[0])];
            int tilesLeft = std::max(0, 49 - leader.getPosition());
            bool allTied = (players.size() > 1 &&
                            leader.getPosition() == players[static_cast<std::size_t>(ranked[1])].getPosition());

            drawCrownIcon(966.0f, panelY + 133.0f, 9.5f);
            std::string leadText = allTied
                ? ("Neck & neck!  (" + std::to_string(tilesLeft) + " tiles to Goal)")
                : ("Lead: " + leader.getName() + "  (" + std::to_string(tilesLeft) + " to Goal)");
            drawText(leadText, 984.0f, panelY + 124.0f, 13, sf::Color(246, 232, 188), true, false);
        }
    }

    // 4. Visual Tile Legend (using the exact vector icons!)
    float legendY = 580.0f;
    drawPanel(940.0f, legendY, 308.0f, 106.0f,
              sf::Color(28, 46, 70), sf::Color(112, 144, 178), 1.6f);
    drawText("TILE LEGEND", 954.0f, legendY + 6.0f, 12, sf::Color(252, 218, 122), true, false);

    struct LegendItem {
        TileType type;
        std::string label;
    };
    const std::vector<LegendItem> items = {
        {TileType::Coin,    "Coin (+gold)"},
        {TileType::Key,     "Key (chest)"},
        {TileType::Boost,   "Boost (+3)"},
        {TileType::Trap,    "Trap (-2/-3)"},
        {TileType::Mystery, "Mystery (?)"},
        {TileType::Safe,    "Safe Shield"}
    };

    for (std::size_t idx = 0; idx < items.size(); ++idx) {
        int col = static_cast<int>(idx % 2);
        int row = static_cast<int>(idx / 2);
        float lx = 960.0f + col * 148.0f;
        float ly = legendY + 34.0f + row * 25.0f;

        sf::CircleShape sw(10.0f);
        sw.setOrigin(sf::Vector2f(10.0f, 10.0f));
        sw.setPosition(sf::Vector2f(lx, ly));
        sw.setFillColor(getTileFillColor(items[idx].type, false, false));
        sw.setOutlineColor(sf::Color::White);
        sw.setOutlineThickness(1.3f);
        m_window.draw(sw);

        drawTileTypeIcon(items[idx].type, lx, ly, 5.5f);
        drawText(items[idx].label, lx + 17.0f, ly - 8.0f, 12, sf::Color(228, 238, 248), false, false);
    }

    // 5. Bottom Control Buttons (SFX Toggle / Restart / Main Menu)
    drawButton(getSoundToggleButtonRect(),
               m_soundEnabled ? "SFX: ON" : "SFX: OFF",
               m_soundEnabled ? sf::Color(42, 118, 176) : sf::Color(92, 98, 108),
               true, 13);
    drawButton(getHudRestartButtonRect(), "Restart", sf::Color(46, 142, 92), true, 14);
    drawButton(getHudMenuButtonRect(), "Menu", sf::Color(164, 62, 62), true, 14);
}

// ============================================================================
// Five Complete Game Screens
// ============================================================================
void GameUI::renderMainMenu() {
    drawIslandBackdrop();

    sf::RectangleShape scrim(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    scrim.setFillColor(sf::Color(8, 24, 42, 130));
    m_window.draw(scrim);

    // Ornate Adventure Title Plaque with brass rivets & flanking chests
    drawPanel(240.0f, 56.0f, 800.0f, 156.0f,
              sf::Color(250, 234, 190, 248), sf::Color(196, 136, 38), 4.0f, true);

    drawCrownIcon(640.0f, 84.0f, 16.0f);
    drawTreasureChestIcon(316.0f, 138.0f, false, true);
    drawTreasureChestIcon(964.0f, 138.0f, false, true);

    // Drop-shadowed adventure logo
    drawText("TREASURE TRAIL", 642.0f, 132.0f, 54, sf::Color(92, 42, 8, 95), true, true);
    drawText("TREASURE TRAIL", 640.0f, 130.0f, 54, sf::Color(142, 62, 12), true, true);
    drawText("The Ultimate Treasure Hunt  |  2 to 4 Players", 640.0f, 184.0f, 20,
             sf::Color(72, 44, 18), true, true);

    // Main Menu action buttons
    drawButton(getMenuPlayButtonRect(), "PLAY GAME", sf::Color(44, 156, 86), true, 24);
    drawButton(getMenuInstructionsButtonRect(), "INSTRUCTIONS", sf::Color(42, 124, 192), true, 22);
    drawButton(getMenuExitButtonRect(), "EXIT", sf::Color(186, 58, 58), true, 22);

    // Recent Match History panel
    drawPanel(240.0f, 496.0f, 800.0f, 196.0f,
              sf::Color(18, 36, 58, 238), sf::Color(224, 182, 94), 2.5f, true);
    drawText("RECENT ADVENTURE RECORDS", 640.0f, 522.0f, 16,
             sf::Color(255, 220, 118), true, true);

    const auto& history = m_game.getMatchHistory();
    if (history.empty()) {
        drawText("No completed matches recorded yet. Start a game to claim the first trophy!",
                 640.0f, 594.0f, 16, sf::Color(202, 220, 236), false, true);
    } else {
        float y = 550.0f;
        for (const auto& entry : history) {
            drawText(entry, 276.0f, y, 14, sf::Color(235, 242, 250), false, false);
            y += 26.0f;
        }
    }
}

void GameUI::renderInstructions() {
    drawIslandBackdrop();

    sf::RectangleShape scrim(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    scrim.setFillColor(sf::Color(8, 24, 42, 155));
    m_window.draw(scrim);

    drawText("HOW TO PLAY TREASURE TRAIL", 640.0f, 50.0f, 38, sf::Color(255, 226, 122), true, true);

    // Left Card: Core Rules & Winning Condition
    drawPanel(68.0f, 102.0f, 548.0f, 546.0f,
              sf::Color(20, 38, 62, 245), sf::Color(224, 182, 94), 2.5f, true);

    drawText("GAMEPLAY & RULES", 96.0f, 126.0f, 22, sf::Color(255, 218, 108), true, false);

    const std::vector<std::string> rules = {
        "1. 2 to 4 players compete on one computer along a",
        "   winding 50-tile tropical treasure island trail.",
        "",
        "2. All explorers start at Tile 1 (START) and take turns",
        "   rolling a 6-sided die (click ROLL DICE or press SPACE).",
        "",
        "3. After your token hops to the destination tile, that",
        "   tile's special effect is automatically triggered.",
        "",
        "4. KEYS & TREASURE CHESTS:",
        "   Collect Keys from Key Tiles into your Inventory.",
        "   Land on any Golden Chest tile (Tiles 11, 22, 34, 44,",
        "   or 50) while holding a Key to unlock big bonus coins!",
        "",
        "5. WINNING CONDITION (EXACT ROLL & PODIUM):",
        "   Land EXACTLY on Tile 50 (e.g., roll 1 from Tile 49);",
        "   overshooting keeps you on your current tile.",
        "   Play continues until #1, #2, and #3 reach Tile 50!",
        "   Coins and unlocked chests earn bonus score."
    };

    float ry = 166.0f;
    for (const auto& line : rules) {
        bool highlight = (line.find("WINNING") != std::string::npos ||
                          line.find("KEYS &") != std::string::npos);
        drawText(line, 96.0f, ry, 16,
                 highlight ? sf::Color(255, 224, 118) : sf::Color(232, 240, 248),
                 highlight, false);
        ry += 23.0f;
    }

    // Right Card: Tile Types Visual Guide with drawn vector icons
    drawPanel(644.0f, 102.0f, 568.0f, 546.0f,
              sf::Color(20, 38, 62, 245), sf::Color(224, 182, 94), 2.5f, true);

    drawText("SPECIAL TILE TYPES", 672.0f, 126.0f, 22, sf::Color(255, 218, 108), true, false);

    struct TileGuide {
        TileType type;
        std::string name;
        std::string desc;
    };
    const std::vector<TileGuide> guides = {
        {TileType::Normal,  "Normal Tile",  "Calm island trail. No special effect."},
        {TileType::Coin,    "Coin Tile",    "Awards +15 to +30 gold coins to your total."},
        {TileType::Key,     "Key Tile",     "Adds 1 Golden Key to your Inventory."},
        {TileType::Boost,   "Boost Tile",   "Gust of wind pushes you forward +3 spaces!"},
        {TileType::Trap,    "Trap Tile",    "Sends you backward 2-3 spaces (unless shielded)."},
        {TileType::Mystery, "Mystery Tile", "Random outcome: +25 coins, +2 steps, or -2 steps."},
        {TileType::Safe,    "Safe Tile",    "Grants a Shield blocking your next negative effect."}
    };

    float gy = 186.0f;
    for (const auto& g : guides) {
        sf::CircleShape disc(21.0f);
        disc.setOrigin(sf::Vector2f(21.0f, 21.0f));
        disc.setPosition(sf::Vector2f(698.0f, gy));
        disc.setFillColor(getTileFillColor(g.type, false, false));
        disc.setOutlineColor(getTileOutlineColor(g.type, false, false));
        disc.setOutlineThickness(2.5f);
        m_window.draw(disc);

        if (g.type == TileType::Normal) {
            drawText("12", 698.0f, gy - 1.0f, 15, sf::Color(58, 32, 10), true, true);
        } else {
            drawTileTypeIcon(g.type, 698.0f, gy, 10.5f);
        }

        drawText(g.name, 736.0f, gy - 18.0f, 17, sf::Color(255, 232, 154), true, false);
        drawText(g.desc, 736.0f, gy + 4.0f, 14, sf::Color(222, 236, 246), false, false);
        gy += 64.0f;
    }

    drawButton(getBackButtonRect(), "BACK TO MENU", sf::Color(42, 124, 192), true, 20);
}

void GameUI::renderPlayerSetup() {
    drawIslandBackdrop();

    sf::RectangleShape scrim(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    scrim.setFillColor(sf::Color(8, 24, 42, 155));
    m_window.draw(scrim);

    drawPanel(180.0f, 44.0f, 920.0f, 670.0f,
              sf::Color(20, 38, 62, 246), sf::Color(224, 182, 94), 3.0f, true);

    // Minimal nautical header emblems flanking title
    drawCompassRose(248.0f, 94.0f, 19.0f);
    float chestBob = std::sin(m_animClock * 3.0f) * 2.0f;
    drawTreasureChestIcon(1032.0f, 94.0f + chestBob, false, true);

    drawText("EXPEDITION SETUP", 640.0f, 84.0f, 34, sf::Color(255, 224, 120), true, true);
    drawText("Select number of explorers, enter names, and pick token colors",
             640.0f, 120.0f, 16, sf::Color(210, 228, 242), false, true);

    // Subtle golden divider line under header
    sf::RectangleShape topRule(sf::Vector2f(780.0f, 1.5f));
    topRule.setPosition(sf::Vector2f(250.0f, 140.0f));
    topRule.setFillColor(sf::Color(224, 182, 94, 95));
    m_window.draw(topRule);

    drawText("Number of Players:", 245.0f, 168.0f, 19, sf::Color::White, true, false);
    for (int count = 2; count <= 4; ++count) {
        bool selected = (m_game.getSelectedPlayerCount() == count);
        drawButton(getSetupCountButtonRect(count),
                   std::to_string(count) + " Players",
                   selected ? sf::Color(222, 142, 24) : sf::Color(50, 80, 114),
                   true, 17);
    }

    const auto& entries = m_game.getSetupEntries();
    const auto& palette = m_game.getColorPalette();
    int playerCount = m_game.getSelectedPlayerCount();

    for (int slot = 0; slot < playerCount; ++slot) {
        const auto& entry = entries[static_cast<std::size_t>(slot)];
        sf::FloatRect nameRect = getSetupNameBoxRect(slot);
        float rowY = rectTop(nameRect) - 10.0f;

        drawPanel(225.0f, rowY, 830.0f, 76.0f,
                  sf::Color(30, 54, 82), sf::Color(96, 128, 162), 1.6f);

        // Live glossy explorer pawn preview beside each player row
        float px = 256.0f;
        float py = rowY + 38.0f;
        sf::CircleShape pawnShadow(15.0f);
        pawnShadow.setOrigin(sf::Vector2f(15.0f, 15.0f));
        pawnShadow.setPosition(sf::Vector2f(px + 2.0f, py + 3.0f));
        pawnShadow.setFillColor(sf::Color(0, 0, 0, 110));
        m_window.draw(pawnShadow);

        sf::CircleShape pawn(15.0f);
        pawn.setOrigin(sf::Vector2f(15.0f, 15.0f));
        pawn.setPosition(sf::Vector2f(px, py));
        pawn.setFillColor(toSfColor(palette[static_cast<std::size_t>(entry.colorIndex)]));
        pawn.setOutlineColor(sf::Color(255, 240, 175));
        pawn.setOutlineThickness(2.2f);
        m_window.draw(pawn);

        sf::CircleShape pawnShine(5.0f);
        pawnShine.setOrigin(sf::Vector2f(5.0f, 5.0f));
        pawnShine.setPosition(sf::Vector2f(px - 4.5f, py - 4.5f));
        pawnShine.setFillColor(sf::Color(255, 255, 255, 110));
        m_window.draw(pawnShine);

        std::string badge = entry.name.empty()
            ? std::to_string(slot + 1)
            : std::string(1, static_cast<char>(std::toupper(static_cast<unsigned char>(entry.name[0]))));
        drawText(badge, px, py - 1.0f, 13, sf::Color::White, true, true);

        drawText("Explorer " + std::to_string(slot + 1), 282.0f, rowY + 26.0f, 16,
                 sf::Color(252, 224, 130), true, false);

        bool focused = (m_focusedNameSlot == slot);
        sf::RectangleShape inputBox(sf::Vector2f(rectWidth(nameRect), rectHeight(nameRect)));
        inputBox.setPosition(sf::Vector2f(rectLeft(nameRect), rectTop(nameRect)));
        inputBox.setFillColor(focused ? sf::Color(255, 250, 232) : sf::Color(236, 240, 246));
        inputBox.setOutlineColor(focused ? sf::Color(255, 196, 48) : sf::Color(125, 148, 172));
        inputBox.setOutlineThickness(focused ? 3.0f : 1.5f);
        m_window.draw(inputBox);

        std::string displayName = entry.name;
        if (focused && (static_cast<int>(m_animClock * 2.5f) % 2 == 0)) {
            displayName += "|";
        }
        drawText(displayName, rectLeft(nameRect) + 12.0f, rectTop(nameRect) + 12.0f, 18,
                 sf::Color(28, 36, 48), true, false);

        drawText("Token:", 658.0f, rowY + 26.0f, 15, sf::Color(214, 230, 244), false, false);
        for (int cIdx = 0; cIdx < static_cast<int>(palette.size()); ++cIdx) {
            sf::FloatRect swRect = getSetupColorSwatchRect(slot, cIdx);
            float cx = rectLeft(swRect) + rectWidth(swRect) * 0.5f;
            float cy = rectTop(swRect) + rectHeight(swRect) * 0.5f;
            bool chosen = (entry.colorIndex == cIdx);

            sf::CircleShape circle(chosen ? 17.5f : 14.0f);
            circle.setOrigin(sf::Vector2f(circle.getRadius(), circle.getRadius()));
            circle.setPosition(sf::Vector2f(cx, cy));
            circle.setFillColor(toSfColor(palette[static_cast<std::size_t>(cIdx)]));
            circle.setOutlineColor(chosen ? sf::Color(255, 244, 146) : sf::Color(220, 230, 240));
            circle.setOutlineThickness(chosen ? 3.5f : 1.5f);
            m_window.draw(circle);

            if (chosen) {
                sf::CircleShape dot(4.0f);
                dot.setOrigin(sf::Vector2f(4.0f, 4.0f));
                dot.setPosition(sf::Vector2f(cx, cy));
                dot.setFillColor(sf::Color(255, 255, 255, 220));
                m_window.draw(dot);
            }
        }
    }

    // Minimal visual adventure route illustration filling lower space cleanly
    if (playerCount <= 3) {
        float boxY = (playerCount == 2) ? 430.0f : 504.0f;
        float boxH = (playerCount == 2) ? 132.0f : 74.0f;
        float midY = (playerCount == 2) ? (boxY + 58.0f) : (boxY + 37.0f);

        drawPanel(225.0f, boxY, 830.0f, boxH,
                  sf::Color(24, 46, 72, 210), sf::Color(224, 182, 94, 110), 1.5f);

        // Dotted golden trail connecting 5 iconic adventure milestones
        const float stops[5] = {305.0f, 472.0f, 640.0f, 808.0f, 975.0f};
        for (int s = 0; s < 4; ++s) {
            for (int d = 1; d <= 6; ++d) {
                float t = static_cast<float>(d) / 7.0f;
                float dx = stops[s] + (stops[s + 1] - stops[s]) * t;
                float dy = midY + std::sin(t * PI) * (s % 2 == 0 ? -9.0f : 9.0f);
                sf::CircleShape bead(2.6f);
                bead.setOrigin(sf::Vector2f(2.6f, 2.6f));
                bead.setPosition(sf::Vector2f(dx, dy));
                bead.setFillColor(sf::Color(238, 200, 112, 165));
                m_window.draw(bead);
            }
        }

        const char* labels[5] = {"Start Camp", "Collect Coins", "Find Keys", "Unlock Chests", "Tile 50 Goal"};
        const sf::Color nodeFills[5] = {
            sf::Color(218, 162, 86),
            sf::Color(246, 184, 34),
            sf::Color( 34, 188, 178),
            sf::Color(152,  82, 28),
            sf::Color(255, 206, 42)
        };

        for (int s = 0; s < 5; ++s) {
            sf::CircleShape node(20.0f);
            node.setOrigin(sf::Vector2f(20.0f, 20.0f));
            node.setPosition(sf::Vector2f(stops[s], midY));
            node.setFillColor(nodeFills[s]);
            node.setOutlineColor(sf::Color(255, 232, 148));
            node.setOutlineThickness(2.0f);
            m_window.draw(node);

            if (s == 0)      drawFlagIcon(stops[s], midY, 9.5f);
            else if (s == 1) drawCoinIcon(stops[s], midY, 9.5f);
            else if (s == 2) drawKeyIcon(stops[s], midY, 9.5f);
            else if (s == 3) drawTreasureChestIcon(stops[s], midY, false, false);
            else             drawCrownIcon(stops[s], midY, 10.0f);

            if (playerCount == 2) {
                drawText(labels[s], stops[s], midY + 36.0f, 13, sf::Color(225, 236, 246), true, true);
            }
        }
    }

    drawText("Tip: Click any name box to type a custom name. Duplicate colors auto-swap!",
             640.0f, 608.0f, 14, sf::Color(188, 214, 236), false, true);

    drawButton(getBackButtonRect(), "BACK", sf::Color(156, 62, 62), true, 19);
    drawButton(getSetupStartButtonRect(), "START ADVENTURE", sf::Color(44, 156, 86), true, 21);
}

void GameUI::renderGameBoard() {
    drawIslandBackdrop();
    drawWindingTrailPath();
    drawTilesAndChests();
    drawPlayerTokens();
    drawEventBanner();
    drawSidebarHUD();
}

void GameUI::renderWinnerScreen() {
    drawIslandBackdrop();

    sf::RectangleShape scrim(sf::Vector2f(static_cast<float>(WINDOW_WIDTH), static_cast<float>(WINDOW_HEIGHT)));
    scrim.setFillColor(sf::Color(8, 22, 40, 165));
    m_window.draw(scrim);

    drawPanel(200.0f, 54.0f, 880.0f, 648.0f,
              sf::Color(20, 38, 62, 248), sf::Color(250, 202, 72), 4.0f, true);

    int winnerIdx = m_game.getWinnerIndex();
    const auto& players = m_game.getPlayers();
    const Player& winner = players[static_cast<std::size_t>(std::max(0, winnerIdx))];

    drawCrownIcon(640.0f, 96.0f, 20.0f);
    drawTreasureChestIcon(560.0f, 108.0f, false, true);
    drawTreasureChestIcon(720.0f, 108.0f, false, true);

    drawText("TREASURE CLAIMED!", 640.0f, 156.0f, 40, sf::Color(255, 220, 92), true, true);
    drawText(winner.getName() + " Wins the Ultimate Treasure Hunt!", 640.0f, 208.0f, 26,
             toSfColor(winner.getColor()), true, true);

    drawText("Finished on Tile 50 in " + std::to_string(m_game.getTurnNumber()) + " turns",
             640.0f, 242.0f, 16, sf::Color(216, 232, 246), false, true);

    drawPanel(250.0f, 276.0f, 780.0f, 286.0f,
              sf::Color(28, 52, 80), sf::Color(132, 162, 192), 2.0f);

    drawText("RANK",   278.0f, 292.0f, 15, sf::Color(255, 220, 118), true, false);
    drawText("PLAYER", 358.0f, 292.0f, 15, sf::Color(255, 220, 118), true, false);
    drawText("TILE",   565.0f, 292.0f, 15, sf::Color(255, 220, 118), true, false);
    drawText("COINS",  665.0f, 292.0f, 15, sf::Color(255, 220, 118), true, false);
    drawText("KEYS",   768.0f, 292.0f, 15, sf::Color(255, 220, 118), true, false);
    drawText("CHESTS", 848.0f, 292.0f, 15, sf::Color(255, 220, 118), true, false);
    drawText("SCORE",  948.0f, 292.0f, 15, sf::Color(255, 220, 118), true, false);

    std::vector<int> ranked = m_game.getRankedPlayerIndices();
    float rowY = 332.0f;
    for (std::size_t rank = 0; rank < ranked.size(); ++rank) {
        const Player& p = players[static_cast<std::size_t>(ranked[rank])];
        bool isFirst = (rank == 0);

        if (isFirst) {
            sf::RectangleShape highlight(sf::Vector2f(756.0f, 44.0f));
            highlight.setPosition(sf::Vector2f(262.0f, rowY - 8.0f));
            highlight.setFillColor(sf::Color(255, 206, 62, 52));
            m_window.draw(highlight);
        }

        sf::CircleShape badge(9.5f);
        badge.setOrigin(sf::Vector2f(9.5f, 9.5f));
        badge.setPosition(sf::Vector2f(340.0f, rowY + 12.0f));
        badge.setFillColor(toSfColor(p.getColor()));
        badge.setOutlineColor(sf::Color::White);
        badge.setOutlineThickness(1.5f);
        m_window.draw(badge);

        sf::Color rowColor = isFirst ? sf::Color(255, 236, 152) : sf::Color::White;
        drawText("#" + std::to_string(rank + 1),               286.0f, rowY, 17, rowColor, true, false);
        drawText(p.getName(),                                   358.0f, rowY, 17, rowColor, isFirst, false);
        drawText(std::to_string(p.getPosition() + 1) + "/50",   565.0f, rowY, 16, rowColor, false, false);
        drawText(std::to_string(p.getCoins()),                  675.0f, rowY, 16, rowColor, false, false);
        drawText(std::to_string(p.getKeyCount()),               782.0f, rowY, 16, rowColor, false, false);
        drawText(std::to_string(p.getChestsOpened()),           870.0f, rowY, 16, rowColor, false, false);
        drawText(std::to_string(p.getTotalScore()),             956.0f, rowY, 17, sf::Color(135, 238, 168), true, false);

        rowY += 54.0f;
    }

    drawText("Match result saved to adventure records!", 640.0f, 584.0f, 14,
             sf::Color(168, 228, 188), false, true);

    drawButton(getWinnerPlayAgainRect(), "PLAY AGAIN", sf::Color(44, 156, 86), true, 20);
    drawButton(getWinnerMenuRect(), "MAIN MENU", sf::Color(42, 124, 192), true, 20);
}

// ============================================================================
// Input Handling (Mouse & Keyboard)
// ============================================================================
void GameUI::handleMouseClick(float x, float y) {
    sf::Vector2f pt(x, y);
    GameState state = m_game.getState();

    if (state == GameState::MainMenu) {
        if (getMenuPlayButtonRect().contains(pt)) {
            playSound(SoundEffect::Click, 68.0f);
            m_focusedNameSlot = 0;
            m_game.openPlayerSetup();
        } else if (getMenuInstructionsButtonRect().contains(pt)) {
            playSound(SoundEffect::Click, 68.0f);
            m_game.openInstructions();
        } else if (getMenuExitButtonRect().contains(pt)) {
            m_window.close();
        }
        return;
    }

    if (state == GameState::Instructions) {
        if (getBackButtonRect().contains(pt)) {
            playSound(SoundEffect::Click, 68.0f);
            m_game.openMainMenu();
        }
        return;
    }

    if (state == GameState::PlayerSetup) {
        for (int count = 2; count <= 4; ++count) {
            if (getSetupCountButtonRect(count).contains(pt)) {
                playSound(SoundEffect::Click, 68.0f);
                m_game.setSelectedPlayerCount(count);
                if (m_focusedNameSlot >= count) {
                    m_focusedNameSlot = count - 1;
                }
                return;
            }
        }

        m_focusedNameSlot = -1;
        for (int slot = 0; slot < m_game.getSelectedPlayerCount(); ++slot) {
            if (getSetupNameBoxRect(slot).contains(pt)) {
                m_focusedNameSlot = slot;
                return;
            }
            for (int cIdx = 0; cIdx < static_cast<int>(m_game.getColorPalette().size()); ++cIdx) {
                if (getSetupColorSwatchRect(slot, cIdx).contains(pt)) {
                    playSound(SoundEffect::Click, 62.0f);
                    m_game.setSetupPlayerColor(slot, cIdx);
                    return;
                }
            }
        }

        if (getBackButtonRect().contains(pt)) {
            playSound(SoundEffect::Click, 68.0f);
            m_game.openMainMenu();
        } else if (getSetupStartButtonRect().contains(pt)) {
            playSound(SoundEffect::Click, 72.0f);
            m_particles.clear();
            m_game.startNewMatch();
        }
        return;
    }

    if (state == GameState::GameOver) {
        if (getWinnerPlayAgainRect().contains(pt)) {
            playSound(SoundEffect::Click, 70.0f);
            m_particles.clear();
            m_game.restartCurrentMatch();
        } else if (getWinnerMenuRect().contains(pt)) {
            playSound(SoundEffect::Click, 70.0f);
            m_particles.clear();
            m_game.openMainMenu();
        }
        return;
    }

    if (getSoundToggleButtonRect().contains(pt)) {
        m_soundEnabled = !m_soundEnabled;
        if (m_soundEnabled) {
            playSound(SoundEffect::Click, 68.0f);
        }
    } else if (getRollDiceButtonRect().contains(pt) && m_game.canRollDice()) {
        m_game.triggerDiceRoll();
    } else if (getHudRestartButtonRect().contains(pt)) {
        playSound(SoundEffect::Click, 68.0f);
        m_particles.clear();
        m_game.restartCurrentMatch();
    } else if (getHudMenuButtonRect().contains(pt)) {
        playSound(SoundEffect::Click, 68.0f);
        m_particles.clear();
        m_game.openMainMenu();
    }
}

void GameUI::handleKeyPressed(int keyCode) {
    GameState state = m_game.getState();

    if (keyCode == KEY_F11) {
        toggleFullscreen();
        return;
    }

    if (keyCode == KEY_M && state != GameState::PlayerSetup) {
        m_soundEnabled = !m_soundEnabled;
        if (m_soundEnabled) {
            playSound(SoundEffect::Click, 68.0f);
        }
        return;
    }

    if (keyCode == KEY_ESCAPE) {
        if (m_isFullscreen) {
            toggleFullscreen();
            return;
        }
        if (state == GameState::Instructions || state == GameState::PlayerSetup) {
            m_game.openMainMenu();
        }
        return;
    }

    if (state == GameState::Playing && keyCode == KEY_SPACE) {
        m_game.triggerDiceRoll();
        return;
    }

    if (state == GameState::PlayerSetup) {
        if (keyCode == KEY_ENTER) {
            m_particles.clear();
            m_game.startNewMatch();
            return;
        }
        if (keyCode == KEY_BACKSPACE && m_focusedNameSlot >= 0 &&
            m_focusedNameSlot < m_game.getSelectedPlayerCount()) {
            std::string current = m_game.getSetupEntries()[static_cast<std::size_t>(m_focusedNameSlot)].name;
            if (!current.empty()) {
                current.pop_back();
                m_game.setSetupPlayerName(m_focusedNameSlot, current);
            }
        }
    }
}

void GameUI::handleTextEntered(std::uint32_t unicode) {
    if (m_game.getState() != GameState::PlayerSetup) {
        return;
    }
    if (m_focusedNameSlot < 0 || m_focusedNameSlot >= m_game.getSelectedPlayerCount()) {
        return;
    }

    if (unicode >= 32 && unicode < 127) {
        std::string current = m_game.getSetupEntries()[static_cast<std::size_t>(m_focusedNameSlot)].name;
        if (current.size() < 14) {
            current.push_back(static_cast<char>(unicode));
            m_game.setSetupPlayerName(m_focusedNameSlot, current);
        }
    }
}

// ============================================================================
// Shared UI Layout Rectangles
// ============================================================================
sf::FloatRect GameUI::getMenuPlayButtonRect() const {
    return makeRect(490.0f, 256.0f, 300.0f, 58.0f);
}

sf::FloatRect GameUI::getMenuInstructionsButtonRect() const {
    return makeRect(490.0f, 330.0f, 300.0f, 54.0f);
}

sf::FloatRect GameUI::getMenuExitButtonRect() const {
    return makeRect(490.0f, 400.0f, 300.0f, 54.0f);
}

sf::FloatRect GameUI::getBackButtonRect() const {
    if (m_game.getState() == GameState::PlayerSetup) {
        return makeRect(250.0f, 642.0f, 200.0f, 48.0f);
    }
    return makeRect(520.0f, 676.0f, 240.0f, 50.0f);
}

sf::FloatRect GameUI::getSetupCountButtonRect(int count) const {
    float x = 470.0f + static_cast<float>(count - 2) * 165.0f;
    return makeRect(x, 158.0f, 145.0f, 44.0f);
}

sf::FloatRect GameUI::getSetupNameBoxRect(int slot) const {
    float y = 240.0f + static_cast<float>(slot) * 88.0f;
    return makeRect(375.0f, y, 255.0f, 46.0f);
}

sf::FloatRect GameUI::getSetupColorSwatchRect(int slot, int colorIdx) const {
    float y = 246.0f + static_cast<float>(slot) * 88.0f;
    float x = 724.0f + static_cast<float>(colorIdx) * 52.0f;
    return makeRect(x, y, 36.0f, 36.0f);
}

sf::FloatRect GameUI::getSetupStartButtonRect() const {
    return makeRect(770.0f, 642.0f, 260.0f, 48.0f);
}

sf::FloatRect GameUI::getRollDiceButtonRect() const {
    return makeRect(1056.0f, 122.0f, 176.0f, 52.0f);
}

sf::FloatRect GameUI::getSoundToggleButtonRect() const {
    return makeRect(940.0f, 698.0f, 96.0f, 36.0f);
}

sf::FloatRect GameUI::getHudRestartButtonRect() const {
    return makeRect(1044.0f, 698.0f, 98.0f, 36.0f);
}

sf::FloatRect GameUI::getHudMenuButtonRect() const {
    return makeRect(1150.0f, 698.0f, 98.0f, 36.0f);
}

sf::FloatRect GameUI::getWinnerPlayAgainRect() const {
    return makeRect(360.0f, 622.0f, 240.0f, 52.0f);
}

sf::FloatRect GameUI::getWinnerMenuRect() const {
    return makeRect(680.0f, 622.0f, 240.0f, 52.0f);
}
