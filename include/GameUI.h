#pragma once

#include "GameManager.h"
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <map>
#include <memory>
#include <string>
#include <vector>

// Identifiers for procedural SFML sound effects
enum class SoundEffect {
    Click,
    DiceRoll,
    StepHop,
    Coin,
    Key,
    Boost,
    Trap,
    Shield,
    Chest,
    Overshoot,
    Victory
};

// Lightweight visual particle for coin sparkles, chest unlocks, and victory confetti
struct SparkleParticle {
    float x;
    float y;
    float vx;
    float vy;
    float life;
    float maxLife;
    float size;
    sf::Color color;
};

// ============================================================================
// GameUI Class
// ============================================================================
// OOP Concepts Demonstrated:
// - Separation of Concerns (View vs. Logic): All SFML rendering, window
//   management, font/texture loading, particle effects, and input hit-testing
//   live inside GameUI while game rules remain in GameManager/Board/Tile/Player.
// - Composition & Association: Owns the SFML RenderWindow and visual assets,
//   and interacts with GameManager via reference.
// ============================================================================
class GameUI {
private:
    static constexpr unsigned int WINDOW_WIDTH = 1280;
    static constexpr unsigned int WINDOW_HEIGHT = 760;

    GameManager& m_game;
    sf::RenderWindow m_window;
    sf::View m_view;
    bool m_isFullscreen;
    sf::Font m_font;
    bool m_fontLoaded;

    // Optional external textures (gracefully falls back to procedural SFML art)
    sf::Texture m_bgTexture;
    bool m_hasBgTexture;
    sf::Texture m_chestTexture;
    bool m_hasChestTexture;

    // UI interaction & animation state
    sf::Vector2f m_mousePos;
    int m_focusedNameSlot;   // 0..3 on PlayerSetup screen, or -1 if none
    float m_animClock;       // Continuous clock for ripples, bobbing, & glows

    // Visual particle bursts & audio/state change-tracking
    std::vector<SparkleParticle> m_particles;
    std::string m_lastBannerObserved;
    std::string m_lastChestObserved;
    GameState m_lastStateObserved;
    int m_lastAnimTileObserved;

    // Procedural SFML sound effects & playback pool
    std::map<SoundEffect, sf::SoundBuffer> m_soundBuffers;
    std::vector<std::unique_ptr<sf::Sound>> m_activeSounds;
    bool m_soundEnabled;

    // Asset, audio, & window scaling helpers
    void loadAssets();
    void initSoundEffects();
    void playSound(SoundEffect effect, float volume = 75.0f);
    void cleanupStoppedSounds();
    void updateViewForWindowSize(unsigned int width, unsigned int height);
    void toggleFullscreen();
    static sf::Color toSfColor(const TokenColor& c, std::uint8_t alpha = 255);
    static sf::Color getTileFillColor(TileType type, bool isStart, bool isFinish);
    static sf::Color getTileOutlineColor(TileType type, bool isStart, bool isFinish);

    // Particle effect helpers
    void spawnBurst(float x, float y, const sf::Color& primary, const sf::Color& secondary, int count);
    void updateParticles(float dt);
    void drawParticles();

    // Reusable UI & vector icon drawing primitives
    void drawText(const std::string& str, float x, float y, unsigned int size,
                  const sf::Color& color, bool bold = false, bool centered = false);
    void drawButton(const sf::FloatRect& rect, const std::string& label,
                    const sf::Color& baseColor, bool enabled = true, unsigned int fontSize = 20);
    void drawPanel(float x, float y, float w, float h,
                   const sf::Color& fill, const sf::Color& outline,
                   float outlineThickness = 2.0f, bool brassRivets = false);

    // Crisp vector SFML icons for tiles & HUD
    void drawCoinIcon(float cx, float cy, float r);
    void drawKeyIcon(float cx, float cy, float r);
    void drawTrapIcon(float cx, float cy, float r);
    void drawBoostIcon(float cx, float cy, float r);
    void drawMysteryIcon(float cx, float cy, float r);
    void drawShieldIcon(float cx, float cy, float r);
    void drawCrownIcon(float cx, float cy, float r);
    void drawFlagIcon(float cx, float cy, float r);
    void drawTileTypeIcon(TileType type, float cx, float cy, float r);

    // Procedural island artwork, living atmosphere, & board components
    void drawIslandBackdrop();
    void drawLivingOceanOverlays();
    void drawSailboat(float x, float y, float scale);
    void drawPalmTree(float x, float y, float scale);
    void drawCompassRose(float x, float y, float radius);
    void drawWindingTrailPath();
    void drawTilesAndChests();
    void drawTreasureChestIcon(float x, float y, bool unlocked, bool isGrand);
    void drawPlayerTokens();
    void drawEventBanner();
    void drawSidebarHUD();
    void drawDiceVisual(float cx, float cy, float size, int face, bool rolling);
    std::string getTokenBadgeLabel(int playerIndex) const;

    // Screen renderers
    void renderMainMenu();
    void renderInstructions();
    void renderPlayerSetup();
    void renderGameBoard();
    void renderWinnerScreen();

    // Screen click & keyboard handlers
    void handleMouseClick(float x, float y);
    void handleKeyPressed(int keyCode);
    void handleTextEntered(std::uint32_t unicode);

    // Shared UI layout rectangles (ensures rendering & click hitboxes match 100%)
    sf::FloatRect getMenuPlayButtonRect() const;
    sf::FloatRect getMenuInstructionsButtonRect() const;
    sf::FloatRect getMenuExitButtonRect() const;
    sf::FloatRect getBackButtonRect() const;
    sf::FloatRect getSetupCountButtonRect(int count) const;
    sf::FloatRect getSetupNameBoxRect(int slot) const;
    sf::FloatRect getSetupColorSwatchRect(int slot, int colorIdx) const;
    sf::FloatRect getSetupStartButtonRect() const;
    sf::FloatRect getRollDiceButtonRect() const;
    sf::FloatRect getSoundToggleButtonRect() const;
    sf::FloatRect getHudRestartButtonRect() const;
    sf::FloatRect getHudMenuButtonRect() const;
    sf::FloatRect getWinnerPlayAgainRect() const;
    sf::FloatRect getWinnerMenuRect() const;

public:
    explicit GameUI(GameManager& gameManager);

    // Runs the main SFML event, update, and rendering loop
    void run();
};
