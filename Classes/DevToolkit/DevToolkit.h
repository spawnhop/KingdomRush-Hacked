#ifndef _DEV_TOOLKIT_H_
#define _DEV_TOOLKIT_H_

#include "cocos2d.h"
#include <functional>
#include <string>
#include <vector>

USING_NS_CC;

class BaseMap;
class PlayerStateMenu;
class GameViewMenu;

enum class DebugAction
{
    AddGems,
    SetGems,
    AddStarPoints,
    SetStarPoints,
    UnlockAllUpgrades,
    ResetAllUpgrades,
    UnlockAllTowersHeroes,
    RestoreDefaultProgression,
    AddGold,
    SetGold,
    ResetCooldowns,
    SpawnTestEnemies,
    ClearWave,
    NextWave
};

class DevToolkitState
{
public:
    struct MetaState
    {
        int gems = 0;
        int starPoints = 0;
        bool unlockAllUpgrades = false;
        bool freePurchases = false;
        bool ignoreCosts = false;
        bool unlockAllTowersHeroes = false;
        /// Map + global: engine FPS counter (does not block progression sync by itself).
        bool showFpsOverlay = false;
    };

    struct BattleState
    {
        float cooldownScale = 1.0f;
        bool infiniteSpellReuse = false;
        bool infiniteBaseHP = false;
        bool oneHitKill = false;
        bool freezeEnemies = false;
        bool invincibleHero = false;
        /// 1.0 = normal enemy speed; lower = slower (global dev slow).
        float enemyMoveScale = 1.0f;
        bool autoStartWaves = false;
        bool fullSellRefund = false;
        bool freeTowerBuild = false;
        float timeScale = 1.0f;
        /// Multiplier on tower build gold cost (clamped when applied).
        float towerCostMultiplier = 1.0f;
        bool showEntityStatsOverlay = false;
        bool pauseWhenToolkitOpen = true;
    };

    /// Effective skill cooldown scale (central hook for spell UI / timers).
    float getEffectiveCooldownScale() const;

    static DevToolkitState* getInstance();
    void load();
    void save() const;

    const MetaState& getMeta() const;
    const BattleState& getBattle() const;
    bool isDevModeEnabled() const;
    bool isAnyCheatActive() const;

    void setDevModeEnabled(bool enabled);
    void setMeta(const MetaState& meta);
    void setBattle(const BattleState& battle);
    void resetBattleNonPersistent();
    void markDevActionUsed();

    void notifyStateChanged() const;
    static const char* STATE_EVENT;

private:
    DevToolkitState();
    MetaState _meta;
    BattleState _battle;
    bool _devModeEnabled;
};

class DebugSaveManager
{
public:
    static void load(DevToolkitState::MetaState& meta, DevToolkitState::BattleState& battle, bool& enabled);
    static void save(const DevToolkitState::MetaState& meta, const DevToolkitState::BattleState& battle, bool enabled);
};

class CurrencyDebugController
{
public:
    static void addGems(int amount);
    static void setGems(int value);
    static void addStarPoints(int amount);
    static void setStarPoints(int value);
    static void addGold(int amount);
    static void setGold(int value);
};

class ProgressionDebugController
{
public:
    static void unlockAllUpgrades();
    static void resetAllUpgrades();
    static void unlockAllTowersAndHeroes();
    static void restoreDefaultProgression();
};

class CooldownDebugController
{
public:
    static void setScale(float scale);
    static void resetAllCooldowns(PlayerStateMenu* playerState);
};

class BattleDebugController
{
public:
    static void clearCurrentWave(PlayerStateMenu* playerState);
    static void startNextWave(BaseMap* map);
    static void spawnTestEnemies(BaseMap* map, int count);
    static void setFreezeEnemies(bool enabled, PlayerStateMenu* playerState);
    /// Reset gold/life to level defaults and clear living enemies (in-battle testing).
    static void resetBattleState(PlayerStateMenu* playerState);
};

/// Dev-only helpers: logging, overlays, re-syncing toolkit mirror from UserDefault.
class DebugToolsController
{
public:
    static void logSaveSnapshot();
    static void refreshToolkitMirrorFromDisk();
    static void setGlobalFpsOverlay(bool enabled);
};

class DebugActionButton : public Node
{
public:
    static DebugActionButton* create(const std::string& text, const std::function<void()>& callback);
};

class DebugToggle : public Node
{
public:
    static DebugToggle* create(const std::string& text, bool value, const std::function<void(bool)>& callback);
};

class DebugStepper : public Node
{
public:
    static DebugStepper* create(const std::string& text, int value, int step, int minValue, int maxValue, const std::function<void(int)>& callback);
};

class DebugDropdown : public Node
{
public:
    static DebugDropdown* create(const std::string& text, const std::vector<std::string>& options, int selectedIndex, const std::function<void(int)>& callback);
};

class DebugNumberInput : public Node
{
public:
    static DebugNumberInput* create(const std::string& text, int value, int minValue, int maxValue, int step, const std::function<void(int)>& callback);
};

class DebugMenuManager
{
public:
    static DebugMenuManager* getInstance();
    void attachMapEntryButton(GameViewMenu* mapMenu);
    void attachBattleToolbox(PlayerStateMenu* playerState);
    void onBattleFinished();
    void markBattleCheatUsed();
    bool isProgressionSyncAllowed() const;

private:
    DebugMenuManager();
    void ensureMapPanel(GameViewMenu* mapMenu);
    void ensureBattlePanel(PlayerStateMenu* playerState);
    void refreshBadge();
    void applyFpsOverlayFromMeta();
    Layer* createMapPanel(GameViewMenu* mapMenu);
    Layer* createBattlePanel(PlayerStateMenu* playerState);
    void showConfirmDialog(Node* parent, const std::string& message, const std::function<void()>& onConfirm);
    void setBattlePanelCollapsed(bool collapsed);

    Sprite* _mapBadge;
    Sprite* _battleBadge;
    /// Battle panel header chip (replaces floating battle DEV badge for cleaner HUD).
    Node* _battleDevHeaderChip;
    Layer* _mapPanel;
    Layer* _battlePanel;
    Node* _battlePanelBody;
    Node* _battleCompactBar;
    bool _battleCheatUsedInSession;
    bool _battlePanelCollapsed;
};

#endif
