#include "DevToolkit/DevToolkit.h"

#include <cmath>
#include <memory>

#include "Data/GameManager.h"
#include "ui/CocosGUI.h"
#include "Layer/GameViewMenu.h"
#include "Layer/PlayerStateMenu.h"
#include "Map/BaseMap.h"
#include "Monster/Desert/Thug.h"

namespace
{
const int DEV_MIN_VALUE = 0;
const int DEV_MAX_GEMS = 999999;
const int DEV_MAX_STARS = 999;
const int DEV_MAX_GOLD = 999999;

int clampInt(int value, int minValue, int maxValue)
{
    return std::max(minValue, std::min(maxValue, value));
}

float clampFloat(float value, float minValue, float maxValue)
{
    return std::max(minValue, std::min(maxValue, value));
}

Node* makePanelBackground(const Size& size)
{
    auto panel = Node::create();
    panel->setContentSize(size);
    auto frame = Sprite::createWithSpriteFrameName("upgrades_info.png");
    frame->setAnchorPoint(Vec2::ZERO);
    frame->setPosition(Vec2::ZERO);
    frame->setScaleX(size.width / frame->getContentSize().width);
    frame->setScaleY(size.height / frame->getContentSize().height);
    frame->setOpacity(245);
    panel->addChild(frame, 0);
    return panel;
}

MenuItemLabel* makeEmbossedButton(const std::string& title, const std::function<void(Ref*)>& callback)
{
    auto label = Label::createWithTTF(title, "SohoGothicProMedium.ttf", 20);
    label->enableOutline(Color4B(70, 40, 20, 255), 2);
    auto item = MenuItemLabel::create(label, callback);
    return item;
}

MenuItemLabel* makeBattleCompactButton(const std::string& title, float fontSize, const std::function<void(Ref*)>& callback)
{
    auto label = Label::createWithTTF(title, "SohoGothicProMedium.ttf", fontSize);
    label->setColor(Color3B(255, 245, 220));
    label->enableOutline(Color4B(32, 18, 8, 255), 2);
    auto item = MenuItemLabel::create(label, callback);
    return item;
}

const Color4B kBattleParchment(248, 235, 210, 255);
const Color3B kBattleBodyText(38, 24, 10);
const Color3B kBattleSectionText(86, 54, 18);
const Color3B kBattleOn(28, 110, 36);
const Color3B kBattleOff(140, 42, 42);

MenuItemSprite* makeToolkitPlaqueItem(const std::string& text, float cellW, float cellH, const std::function<void(Ref*)>& cb)
{
    auto n = Sprite::createWithSpriteFrameName("upgrades_buttons_0001.png");
    auto s = Sprite::createWithSpriteFrameName("upgrades_buttons_0003.png");
    auto d = Sprite::createWithSpriteFrameName("upgrades_buttons_0002.png");
    if (n == nullptr || s == nullptr)
    {
        return nullptr;
    }
    if (d == nullptr)
    {
        d = Sprite::createWithSpriteFrameName("upgrades_buttons_0001.png");
    }
    const float bw = n->getContentSize().width;
    const float bh = n->getContentSize().height;
    const float sx = cellW / bw;
    const float sy = cellH / bh;
    n->setScale(sx, sy);
    s->setScale(sx, sy);
    d->setScale(sx, sy);
    auto item = MenuItemSprite::create(n, s, d, cb);
    auto lbl = Label::createWithTTF(text, "SohoGothicProMedium.ttf", 12);
    lbl->setColor(kBattleBodyText);
    lbl->enableOutline(Color4B(255, 248, 220, 160), 1);
    lbl->setDimensions(cellW - 8.f, cellH - 6.f);
    lbl->setHorizontalAlignment(TextHAlignment::CENTER);
    lbl->setVerticalAlignment(TextVAlignment::CENTER);
    lbl->setPosition(Vec2(cellW * 0.5f, cellH * 0.5f));
    item->addChild(lbl);
    return item;
}

Node* createBattleSectionHeader(float width, const std::string& title)
{
    const float h = 36.f;
    auto wrap = Node::create();
    wrap->setContentSize(Size(width, h));
    auto lab = Label::createWithTTF(title, "SohoGothicProMedium.ttf", 18);
    lab->setAnchorPoint(Vec2(0, 1));
    lab->setPosition(Vec2(0, h));
    lab->setColor(kBattleSectionText);
    lab->enableOutline(Color4B(255, 252, 240, 140), 1);
    wrap->addChild(lab);
    auto line = LayerColor::create(Color4B(120, 78, 36, 200), width, 2);
    line->setPosition(Vec2(0, 4));
    wrap->addChild(line);
    return wrap;
}

Node* createBattleToggleRow(float width, float rowH, const std::string& label, bool value, const std::function<void(bool)>& callback)
{
    auto row = Node::create();
    row->setContentSize(Size(width, rowH));
    auto stripe = LayerColor::create(Color4B(120, 90, 50, 35), width, rowH - 3);
    stripe->setPosition(Vec2(0, 2));
    row->addChild(stripe);

    auto lab = Label::createWithTTF(label, "SohoGothicProMedium.ttf", 14);
    lab->setAnchorPoint(Vec2(0, 0.5f));
    lab->setPosition(Vec2(10, rowH * 0.5f));
    lab->setColor(kBattleBodyText);
    row->addChild(lab);

    auto current = std::make_shared<bool>(value);
    auto state = Label::createWithTTF(*current ? "ON" : "OFF", "SohoGothicProMedium.ttf", 14);
    state->setAnchorPoint(Vec2(0.5f, 0.5f));
    state->setPosition(Vec2(width * 0.52f, rowH * 0.5f));
    state->setColor(*current ? kBattleOn : kBattleOff);
    state->enableOutline(Color4B(40, 40, 40, 90), 1);
    row->addChild(state);

    auto item = makeEmbossedButton("Toggle", [current, callback, state](Ref*) {
        *current = !*current;
        callback(*current);
        state->setString(*current ? "ON" : "OFF");
        state->setColor(*current ? kBattleOn : kBattleOff);
    });
    item->setScale(0.68f);
    auto menu = Menu::create(item, nullptr);
    menu->setPosition(Vec2::ZERO);
    item->setPosition(Vec2(width - 44.f, rowH * 0.5f));
    row->addChild(menu);
    return row;
}

Node* createBattleGoldRow(float width, float rowH, PlayerStateMenu* playerState)
{
    auto row = Node::create();
    row->setContentSize(Size(width, rowH));
    auto stripe = LayerColor::create(Color4B(120, 90, 50, 35), width, rowH - 3);
    stripe->setPosition(Vec2(0, 2));
    row->addChild(stripe);

    auto lab = Label::createWithTTF("Gold", "SohoGothicProMedium.ttf", 15);
    lab->setAnchorPoint(Vec2(0, 0.5f));
    lab->setPosition(Vec2(10, rowH * 0.5f));
    lab->setColor(kBattleBodyText);
    row->addChild(lab);

    auto val = Label::createWithTTF(__String::createWithFormat("%d", GameManager::getInstance()->MONEY)->getCString(), "SohoGothicProMedium.ttf", 15);
    val->setAnchorPoint(Vec2(0.5f, 0.5f));
    val->setPosition(Vec2(std::fmin(188.f, width * 0.38f), rowH * 0.5f));
    val->setColor(Color3B(62, 44, 20));
    val->enableOutline(Color4B(255, 250, 230, 100), 1);
    val->setTag(91002);
    row->addChild(val);

    auto apply = [playerState, val](int next) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        CurrencyDebugController::setGold(next);
        if (playerState != nullptr)
        {
            playerState->setGold(GameManager::getInstance()->MONEY);
        }
        val->setString(__String::createWithFormat("%d", GameManager::getInstance()->MONEY)->getCString());
    };

    auto m100 = makeBattleCompactButton("-100", 14, [apply](Ref*) {
        int n = clampInt(GameManager::getInstance()->MONEY - 100, DEV_MIN_VALUE, DEV_MAX_GOLD);
        apply(n);
    });
    auto p100 = makeBattleCompactButton("+100", 14, [apply](Ref*) {
        int n = clampInt(GameManager::getInstance()->MONEY + 100, DEV_MIN_VALUE, DEV_MAX_GOLD);
        apply(n);
    });
    auto p1k = makeBattleCompactButton("+1k", 14, [apply](Ref*) {
        int n = clampInt(GameManager::getInstance()->MONEY + 1000, DEV_MIN_VALUE, DEV_MAX_GOLD);
        apply(n);
    });
    auto set5k = makeBattleCompactButton("Set", 14, [apply](Ref*) { apply(5000); });
    const float bs = 0.78f;
    m100->setScale(bs);
    p100->setScale(bs);
    p1k->setScale(bs);
    set5k->setScale(bs);
    auto menu = Menu::create(m100, p100, p1k, set5k, nullptr);
    menu->setPosition(Vec2::ZERO);
    float bx = width - 22.f;
    set5k->setPosition(Vec2(bx, rowH * 0.5f));
    bx -= 54.f;
    p1k->setPosition(Vec2(bx, rowH * 0.5f));
    bx -= 54.f;
    p100->setPosition(Vec2(bx, rowH * 0.5f));
    bx -= 54.f;
    m100->setPosition(Vec2(bx, rowH * 0.5f));
    row->addChild(menu);
    return row;
}

Node* createBattlePrevNextRow(float width, float rowH, const std::string& label, const std::vector<std::string>& options, int startIndex,
                              const std::function<void(int)>& onIndex)
{
    auto row = Node::create();
    row->setContentSize(Size(width, rowH));
    auto stripe = LayerColor::create(Color4B(120, 90, 50, 35), width, rowH - 3);
    stripe->setPosition(Vec2(0, 2));
    row->addChild(stripe);

    auto lab = Label::createWithTTF(label, "SohoGothicProMedium.ttf", 15);
    lab->setAnchorPoint(Vec2(0, 0.5f));
    lab->setPosition(Vec2(10, rowH * 0.5f));
    lab->setColor(kBattleBodyText);
    row->addChild(lab);

    const int nOpt = static_cast<int>(options.size());
    auto idx = std::make_shared<int>(clampInt(startIndex, 0, std::max(0, nOpt - 1)));
    auto val = Label::createWithTTF(options.at(*idx), "SohoGothicProMedium.ttf", 15);
    val->setAnchorPoint(Vec2(0.5f, 0.5f));
    val->setPosition(Vec2(width * 0.52f, rowH * 0.5f));
    val->setColor(Color3B(62, 44, 20));
    val->enableOutline(Color4B(255, 250, 230, 100), 1);
    row->addChild(val);

    auto prev = makeBattleCompactButton("Prev", 15, [idx, options, nOpt, val, onIndex](Ref*) {
        if (nOpt <= 0)
        {
            return;
        }
        *idx = (*idx + nOpt - 1) % nOpt;
        onIndex(*idx);
        val->setString(options.at(*idx));
    });
    auto next = makeBattleCompactButton("Next", 15, [idx, options, nOpt, val, onIndex](Ref*) {
        if (nOpt <= 0)
        {
            return;
        }
        *idx = (*idx + 1) % nOpt;
        onIndex(*idx);
        val->setString(options.at(*idx));
    });
    auto menu = Menu::create(prev, next, nullptr);
    menu->setPosition(Vec2::ZERO);
    prev->setPosition(Vec2(width * 0.78f, rowH * 0.5f));
    next->setPosition(Vec2(width - 36.f, rowH * 0.5f));
    row->addChild(menu);
    return row;
}
}

const char* DevToolkitState::STATE_EVENT = "dev_toolkit_state_changed";

DevToolkitState::DevToolkitState()
: _devModeEnabled(false)
{
}

DevToolkitState* DevToolkitState::getInstance()
{
    static DevToolkitState instance;
    return &instance;
}

void DevToolkitState::load()
{
    DebugSaveManager::load(_meta, _battle, _devModeEnabled);
    notifyStateChanged();
}

void DevToolkitState::save() const
{
    DebugSaveManager::save(_meta, _battle, _devModeEnabled);
}

const DevToolkitState::MetaState& DevToolkitState::getMeta() const
{
    return _meta;
}

const DevToolkitState::BattleState& DevToolkitState::getBattle() const
{
    return _battle;
}

bool DevToolkitState::isDevModeEnabled() const
{
    return _devModeEnabled;
}

bool DevToolkitState::isAnyCheatActive() const
{
    return _devModeEnabled || _meta.freePurchases || _meta.ignoreCosts || _meta.unlockAllUpgrades || _meta.unlockAllTowersHeroes ||
           _meta.showFpsOverlay ||
           _battle.cooldownScale < 1.0f || _battle.infiniteSpellReuse || _battle.infiniteBaseHP || _battle.oneHitKill ||
           _battle.freezeEnemies || _battle.invincibleHero || _battle.enemyMoveScale < 0.999f ||
           _battle.autoStartWaves || _battle.fullSellRefund || _battle.freeTowerBuild || _battle.timeScale != 1.0f ||
           std::fabs(_battle.towerCostMultiplier - 1.0f) > 0.001f || _battle.showEntityStatsOverlay;
}

void DevToolkitState::setDevModeEnabled(bool enabled)
{
    _devModeEnabled = enabled;
    save();
    notifyStateChanged();
}

void DevToolkitState::setMeta(const MetaState& meta)
{
    _meta = meta;
    save();
    notifyStateChanged();
}

void DevToolkitState::setBattle(const BattleState& battle)
{
    _battle = battle;
    save();
    notifyStateChanged();
}

void DevToolkitState::resetBattleNonPersistent()
{
    _battle.cooldownScale = 1.0f;
    _battle.infiniteSpellReuse = false;
    _battle.infiniteBaseHP = false;
    _battle.freezeEnemies = false;
    _battle.invincibleHero = false;
    _battle.enemyMoveScale = 1.0f;
    _battle.autoStartWaves = false;
    _battle.oneHitKill = false;
    _battle.fullSellRefund = false;
    _battle.freeTowerBuild = false;
    _battle.timeScale = 1.0f;
    _battle.towerCostMultiplier = 1.0f;
    _battle.showEntityStatsOverlay = false;
    _battle.pauseWhenToolkitOpen = true;
    save();
    notifyStateChanged();
}

void DevToolkitState::markDevActionUsed()
{
    _devModeEnabled = true;
    save();
    notifyStateChanged();
}

void DevToolkitState::notifyStateChanged() const
{
    Director::getInstance()->getEventDispatcher()->dispatchCustomEvent(STATE_EVENT);
}

float DevToolkitState::getEffectiveCooldownScale() const
{
    if (_battle.infiniteSpellReuse)
    {
        return 0.0f;
    }
    return _battle.cooldownScale;
}

void DebugSaveManager::load(DevToolkitState::MetaState& meta, DevToolkitState::BattleState& battle, bool& enabled)
{
    auto ud = UserDefault::getInstance();
    enabled = ud->getBoolForKey("devtk_enabled", false);

    meta.gems = ud->getIntegerForKey("devtk_meta_gems", 0);
    meta.starPoints = ud->getIntegerForKey("devtk_meta_stars", 0);
    meta.unlockAllUpgrades = ud->getBoolForKey("devtk_meta_unlock_all_upgrades", false);
    meta.freePurchases = ud->getBoolForKey("devtk_meta_free_purchases", false);
    meta.ignoreCosts = ud->getBoolForKey("devtk_meta_ignore_costs", false);
    meta.unlockAllTowersHeroes = ud->getBoolForKey("devtk_meta_unlock_towers_heroes", false);
    meta.showFpsOverlay = ud->getBoolForKey("devtk_meta_show_fps", false);

    battle.cooldownScale = ud->getFloatForKey("devtk_battle_cooldown_scale", 1.0f);
    battle.infiniteSpellReuse = ud->getBoolForKey("devtk_battle_infinite_spell", false);
    battle.infiniteBaseHP = ud->getBoolForKey("devtk_battle_infinite_hp", false);
    battle.oneHitKill = ud->getBoolForKey("devtk_battle_one_hit", false);
    battle.freezeEnemies = ud->getBoolForKey("devtk_battle_freeze_enemies", false);
    battle.invincibleHero = ud->getBoolForKey("devtk_battle_invuln_hero", false);
    battle.enemyMoveScale = ud->getFloatForKey("devtk_battle_enemy_move_scale", 1.0f);
    battle.autoStartWaves = ud->getBoolForKey("devtk_battle_auto_start", false);
    battle.fullSellRefund = ud->getBoolForKey("devtk_battle_full_refund", false);
    battle.freeTowerBuild = ud->getBoolForKey("devtk_battle_free_build", false);
    battle.timeScale = ud->getFloatForKey("devtk_battle_time_scale", 1.0f);
    battle.towerCostMultiplier = ud->getFloatForKey("devtk_battle_tower_cost_mult", 1.0f);
    battle.showEntityStatsOverlay = ud->getBoolForKey("devtk_battle_entity_overlay", false);
    battle.pauseWhenToolkitOpen = ud->getBoolForKey("devtk_battle_pause_toolkit", true);
}

void DebugSaveManager::save(const DevToolkitState::MetaState& meta, const DevToolkitState::BattleState& battle, bool enabled)
{
    auto ud = UserDefault::getInstance();
    ud->setBoolForKey("devtk_enabled", enabled);
    ud->setIntegerForKey("devtk_meta_gems", meta.gems);
    ud->setIntegerForKey("devtk_meta_stars", meta.starPoints);
    ud->setBoolForKey("devtk_meta_unlock_all_upgrades", meta.unlockAllUpgrades);
    ud->setBoolForKey("devtk_meta_free_purchases", meta.freePurchases);
    ud->setBoolForKey("devtk_meta_ignore_costs", meta.ignoreCosts);
    ud->setBoolForKey("devtk_meta_unlock_towers_heroes", meta.unlockAllTowersHeroes);
    ud->setBoolForKey("devtk_meta_show_fps", meta.showFpsOverlay);
    ud->setFloatForKey("devtk_battle_cooldown_scale", battle.cooldownScale);
    ud->setBoolForKey("devtk_battle_infinite_spell", battle.infiniteSpellReuse);
    ud->setBoolForKey("devtk_battle_infinite_hp", battle.infiniteBaseHP);
    ud->setBoolForKey("devtk_battle_one_hit", battle.oneHitKill);
    ud->setBoolForKey("devtk_battle_freeze_enemies", battle.freezeEnemies);
    ud->setBoolForKey("devtk_battle_invuln_hero", battle.invincibleHero);
    ud->setFloatForKey("devtk_battle_enemy_move_scale", battle.enemyMoveScale);
    ud->setBoolForKey("devtk_battle_auto_start", battle.autoStartWaves);
    ud->setBoolForKey("devtk_battle_full_refund", battle.fullSellRefund);
    ud->setBoolForKey("devtk_battle_free_build", battle.freeTowerBuild);
    ud->setFloatForKey("devtk_battle_time_scale", battle.timeScale);
    ud->setFloatForKey("devtk_battle_tower_cost_mult", battle.towerCostMultiplier);
    ud->setBoolForKey("devtk_battle_entity_overlay", battle.showEntityStatsOverlay);
    ud->setBoolForKey("devtk_battle_pause_toolkit", battle.pauseWhenToolkitOpen);
    ud->flush();
}

void CurrencyDebugController::addGems(int amount)
{
    auto gm = GameManager::getInstance();
    auto ud = UserDefault::getInstance();
    int now = ud->getIntegerForKey(gm->SLOTX_GEM, 0);
    int next = clampInt(now + amount, DEV_MIN_VALUE, DEV_MAX_GEMS);
    ud->setIntegerForKey(gm->SLOTX_GEM, next);
    auto meta = DevToolkitState::getInstance()->getMeta();
    meta.gems = next;
    DevToolkitState::getInstance()->setMeta(meta);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void CurrencyDebugController::setGems(int value)
{
    auto gm = GameManager::getInstance();
    int next = clampInt(value, DEV_MIN_VALUE, DEV_MAX_GEMS);
    UserDefault::getInstance()->setIntegerForKey(gm->SLOTX_GEM, next);
    auto meta = DevToolkitState::getInstance()->getMeta();
    meta.gems = next;
    DevToolkitState::getInstance()->setMeta(meta);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void CurrencyDebugController::addStarPoints(int amount)
{
    auto gm = GameManager::getInstance();
    auto ud = UserDefault::getInstance();
    int total = ud->getIntegerForKey(gm->SLOTX_STAR, 0);
    int left = ud->getIntegerForKey(gm->SLOTX_STARLEFT, total);
    total = clampInt(total + amount, DEV_MIN_VALUE, DEV_MAX_STARS);
    left = clampInt(left + amount, DEV_MIN_VALUE, DEV_MAX_STARS);
    ud->setIntegerForKey(gm->SLOTX_STAR, total);
    ud->setIntegerForKey(gm->SLOTX_STARLEFT, left);
    auto meta = DevToolkitState::getInstance()->getMeta();
    meta.starPoints = total;
    DevToolkitState::getInstance()->setMeta(meta);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void CurrencyDebugController::setStarPoints(int value)
{
    auto gm = GameManager::getInstance();
    value = clampInt(value, DEV_MIN_VALUE, DEV_MAX_STARS);
    UserDefault::getInstance()->setIntegerForKey(gm->SLOTX_STAR, value);
    UserDefault::getInstance()->setIntegerForKey(gm->SLOTX_STARLEFT, value);
    auto meta = DevToolkitState::getInstance()->getMeta();
    meta.starPoints = value;
    DevToolkitState::getInstance()->setMeta(meta);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void CurrencyDebugController::addGold(int amount)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    auto gm = GameManager::getInstance();
    gm->MONEY = clampInt(gm->MONEY + amount, DEV_MIN_VALUE, DEV_MAX_GOLD);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void CurrencyDebugController::setGold(int value)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    GameManager::getInstance()->MONEY = clampInt(value, DEV_MIN_VALUE, DEV_MAX_GOLD);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void ProgressionDebugController::unlockAllUpgrades()
{
    for (int i = 0; i < 5; ++i)
    {
        for (int j = 0; j < 6; ++j)
        {
            UserDefault::getInstance()->setIntegerForKey(__String::createWithFormat("upgrades_icon_%d_%d", i, j)->getCString(), 1);
        }
    }
    auto gm = GameManager::getInstance();
    UserDefault::getInstance()->setIntegerForKey(gm->SLOTX_STARLEFT, 0);
    auto meta = DevToolkitState::getInstance()->getMeta();
    meta.unlockAllUpgrades = true;
    DevToolkitState::getInstance()->setMeta(meta);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void ProgressionDebugController::resetAllUpgrades()
{
    for (int i = 0; i < 5; ++i)
    {
        for (int j = 0; j < 6; ++j)
        {
            UserDefault::getInstance()->setIntegerForKey(__String::createWithFormat("upgrades_icon_%d_%d", i, j)->getCString(), 0);
        }
    }
    auto gm = GameManager::getInstance();
    int total = UserDefault::getInstance()->getIntegerForKey(gm->SLOTX_STAR, 0);
    UserDefault::getInstance()->setIntegerForKey(gm->SLOTX_STARLEFT, total);
    auto meta = DevToolkitState::getInstance()->getMeta();
    meta.unlockAllUpgrades = false;
    DevToolkitState::getInstance()->setMeta(meta);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void ProgressionDebugController::unlockAllTowersAndHeroes()
{
    UserDefault::getInstance()->setBoolForKey("devtk_unlock_all_towers_heroes_applied", true);
    auto meta = DevToolkitState::getInstance()->getMeta();
    meta.unlockAllTowersHeroes = true;
    DevToolkitState::getInstance()->setMeta(meta);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void ProgressionDebugController::restoreDefaultProgression()
{
    auto gm = GameManager::getInstance();
    auto ud = UserDefault::getInstance();
    ud->setIntegerForKey(gm->SLOTX_STAR, 0);
    ud->setIntegerForKey(gm->SLOTX_STARLEFT, 0);
    ud->setIntegerForKey(gm->SLOTX_GEM, 0);
    ud->setIntegerForKey(gm->SLOTX_DOWNCOUNT, 0);
    ud->setIntegerForKey(gm->LEVELX_NEWDOWN, 0);
    for (int i = 0; i < 13; ++i)
    {
        ud->setIntegerForKey(__String::createWithFormat(gm->LEVELX_STARNUM, i)->getCString(), 0);
    }
    for (int i = 0; i < 6; ++i)
    {
        ud->setIntegerForKey(__String::createWithFormat(gm->SLOTX_SHOP, i)->getCString(), 0);
    }
    resetAllUpgrades();
    auto meta = DevToolkitState::getInstance()->getMeta();
    meta.freePurchases = false;
    meta.ignoreCosts = false;
    meta.unlockAllTowersHeroes = false;
    DevToolkitState::getInstance()->setMeta(meta);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void CooldownDebugController::setScale(float scale)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    auto battle = DevToolkitState::getInstance()->getBattle();
    battle.cooldownScale = clampFloat(scale, 0.0f, 1.0f);
    DevToolkitState::getInstance()->setBattle(battle);
    DevToolkitState::getInstance()->markDevActionUsed();
}

void CooldownDebugController::resetAllCooldowns(PlayerStateMenu* playerState)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    if (playerState == nullptr)
    {
        return;
    }
    playerState->devResetCooldowns();
    DevToolkitState::getInstance()->markDevActionUsed();
}

void BattleDebugController::clearCurrentWave(PlayerStateMenu* playerState)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    if (playerState != nullptr)
    {
        playerState->devClearAllMonsters();
    }
    DevToolkitState::getInstance()->markDevActionUsed();
}

void BattleDebugController::startNextWave(BaseMap* map)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    if (map != nullptr)
    {
        map->devStartNextWave();
    }
    DevToolkitState::getInstance()->markDevActionUsed();
}

void BattleDebugController::spawnTestEnemies(BaseMap* map, int count)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    if (map != nullptr)
    {
        map->devSpawnTestEnemies(clampInt(count, 1, 20));
    }
    DevToolkitState::getInstance()->markDevActionUsed();
}

void BattleDebugController::setFreezeEnemies(bool enabled, PlayerStateMenu* playerState)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    auto battle = DevToolkitState::getInstance()->getBattle();
    battle.freezeEnemies = enabled;
    DevToolkitState::getInstance()->setBattle(battle);
    if (enabled && playerState != nullptr)
    {
        playerState->devFreezeEnemies();
    }
    DevToolkitState::getInstance()->markDevActionUsed();
}

void BattleDebugController::resetBattleState(PlayerStateMenu* playerState)
{
    DebugMenuManager::getInstance()->markBattleCheatUsed();
    if (playerState == nullptr || playerState->mTouchLayer == nullptr)
    {
        return;
    }
    auto map = dynamic_cast<BaseMap*>(playerState->mTouchLayer->getParent());
    if (map == nullptr)
    {
        return;
    }
    GameManager::getInstance()->MONEY = map->getStartGold();
    GameManager::getInstance()->LIFE = map->getMaxLife();
    playerState->setGold(GameManager::getInstance()->MONEY);
    playerState->setLife(GameManager::getInstance()->LIFE);
    playerState->devClearAllMonsters();
    DevToolkitState::getInstance()->markDevActionUsed();
}

void DebugToolsController::logSaveSnapshot()
{
    auto gm = GameManager::getInstance();
    auto ud = UserDefault::getInstance();
    CCLOG("[DevToolkit] slot=%d gems=%d stars=%d starLeft=%d downCount=%d",
          gm->SLOTNUM,
          ud->getIntegerForKey(gm->SLOTX_GEM, 0),
          ud->getIntegerForKey(gm->SLOTX_STAR, 0),
          ud->getIntegerForKey(gm->SLOTX_STARLEFT, 0),
          ud->getIntegerForKey(gm->SLOTX_DOWNCOUNT, 0));
}

void DebugToolsController::refreshToolkitMirrorFromDisk()
{
    DevToolkitState::getInstance()->load();
}

void DebugToolsController::setGlobalFpsOverlay(bool enabled)
{
    Director::getInstance()->setDisplayStats(enabled);
}

DebugActionButton* DebugActionButton::create(const std::string& text, const std::function<void()>& callback)
{
    auto node = new DebugActionButton();
    if (!node || !node->init())
    {
        CC_SAFE_DELETE(node);
        return nullptr;
    }
    node->autorelease();
    node->setContentSize(Size(250, 34));
    auto item = makeEmbossedButton(text, [callback](Ref*) { callback(); });
    item->setAnchorPoint(Vec2(0.0f, 0.5f));
    item->setPosition(Vec2(8, node->getContentSize().height * 0.5f));
    item->setScale(0.86f);
    auto menu = Menu::create(item, nullptr);
    menu->setPosition(Vec2::ZERO);
    node->addChild(menu);
    return node;
}

DebugToggle* DebugToggle::create(const std::string& text, bool value, const std::function<void(bool)>& callback)
{
    auto node = new DebugToggle();
    if (!node || !node->init())
    {
        CC_SAFE_DELETE(node);
        return nullptr;
    }
    node->autorelease();
    node->setContentSize(Size(420, 30));
    auto label = Label::createWithTTF(text, "SohoGothicProMedium.ttf", 16);
    label->setAnchorPoint(Vec2(0, 0.5f));
    label->setPosition(Vec2(0, 15));
    label->setDimensions(185, 28);
    label->setHorizontalAlignment(TextHAlignment::LEFT);
    node->addChild(label);
    auto stateLabel = Label::createWithTTF(value ? "ON" : "OFF", "SohoGothicProMedium.ttf", 16);
    stateLabel->setAnchorPoint(Vec2(0, 0.5f));
    stateLabel->setPosition(Vec2(200, 15));
    stateLabel->setColor(value ? Color3B(214, 255, 160) : Color3B(190, 190, 190));
    node->addChild(stateLabel);
    auto item = makeEmbossedButton("Toggle", [value, callback, stateLabel](Ref*) mutable {
        value = !value;
        callback(value);
        stateLabel->setString(value ? "ON" : "OFF");
        stateLabel->setColor(value ? Color3B(214, 255, 160) : Color3B(190, 190, 190));
    });
    item->setAnchorPoint(Vec2(0, 0.5f));
    item->setPosition(Vec2(280, 15));
    item->setScale(0.8f);
    auto menu = Menu::create(item, nullptr);
    menu->setPosition(Vec2::ZERO);
    node->addChild(menu);
    return node;
}

DebugStepper* DebugStepper::create(const std::string& text, int value, int step, int minValue, int maxValue, const std::function<void(int)>& callback)
{
    auto node = new DebugStepper();
    if (!node || !node->init())
    {
        CC_SAFE_DELETE(node);
        return nullptr;
    }
    node->autorelease();
    node->setContentSize(Size(420, 30));
    auto label = Label::createWithTTF(text, "SohoGothicProMedium.ttf", 16);
    label->setAnchorPoint(Vec2(0, 0.5f));
    label->setPosition(Vec2(0, 15));
    label->setDimensions(185, 28);
    label->setHorizontalAlignment(TextHAlignment::LEFT);
    node->addChild(label);
    auto valueLabel = Label::createWithTTF(__String::createWithFormat("%d", value)->getCString(), "SohoGothicProMedium.ttf", 16);
    valueLabel->setAnchorPoint(Vec2(0, 0.5f));
    valueLabel->setPosition(Vec2(200, 15));
    node->addChild(valueLabel);
    auto minus = makeEmbossedButton("-", [=](Ref*) mutable {
        value = clampInt(value - step, minValue, maxValue);
        callback(value);
        valueLabel->setString(__String::createWithFormat("%d", value)->getCString());
    });
    auto plus = makeEmbossedButton("+", [=](Ref*) mutable {
        value = clampInt(value + step, minValue, maxValue);
        callback(value);
        valueLabel->setString(__String::createWithFormat("%d", value)->getCString());
    });
    minus->setAnchorPoint(Vec2(0, 0.5f));
    plus->setAnchorPoint(Vec2(0, 0.5f));
    minus->setPosition(Vec2(280, 15));
    plus->setPosition(Vec2(320, 15));
    minus->setScale(0.8f);
    plus->setScale(0.8f);
    auto menu = Menu::create(minus, plus, nullptr);
    menu->setPosition(Vec2::ZERO);
    node->addChild(menu);
    return node;
}

DebugDropdown* DebugDropdown::create(const std::string& text, const std::vector<std::string>& options, int selectedIndex, const std::function<void(int)>& callback)
{
    auto node = new DebugDropdown();
    if (!node || !node->init())
    {
        CC_SAFE_DELETE(node);
        return nullptr;
    }
    node->autorelease();
    node->setContentSize(Size(420, 30));
    auto label = Label::createWithTTF(text, "SohoGothicProMedium.ttf", 16);
    label->setAnchorPoint(Vec2(0, 0.5f));
    label->setPosition(Vec2(0, 15));
    label->setDimensions(185, 28);
    label->setHorizontalAlignment(TextHAlignment::LEFT);
    node->addChild(label);
    auto index = clampInt(selectedIndex, 0, static_cast<int>(options.size()) - 1);
    auto valueLabel = Label::createWithTTF(options.at(index), "SohoGothicProMedium.ttf", 16);
    valueLabel->setAnchorPoint(Vec2(0, 0.5f));
    valueLabel->setPosition(Vec2(200, 15));
    node->addChild(valueLabel);
    auto cycle = makeEmbossedButton("Next", [=](Ref*) mutable {
        index = (index + 1) % static_cast<int>(options.size());
        callback(index);
        valueLabel->setString(options.at(index));
    });
    cycle->setAnchorPoint(Vec2(0, 0.5f));
    cycle->setPosition(Vec2(280, 15));
    cycle->setScale(0.8f);
    auto menu = Menu::create(cycle, nullptr);
    menu->setPosition(Vec2::ZERO);
    node->addChild(menu);
    return node;
}

DebugNumberInput* DebugNumberInput::create(const std::string& text, int value, int minValue, int maxValue, int step, const std::function<void(int)>& callback)
{
    auto node = new DebugNumberInput();
    if (!node || !node->init())
    {
        CC_SAFE_DELETE(node);
        return nullptr;
    }
    node->autorelease();
    node->setContentSize(Size(420, 30));
    auto stepper = DebugStepper::create(text, value, step, minValue, maxValue, callback);
    node->addChild(stepper);
    return node;
}

DebugMenuManager::DebugMenuManager()
: _mapBadge(nullptr)
, _battleBadge(nullptr)
, _battleDevHeaderChip(nullptr)
, _mapPanel(nullptr)
, _battlePanel(nullptr)
, _battlePanelBody(nullptr)
, _battleCompactBar(nullptr)
, _battleCheatUsedInSession(false)
, _battlePanelCollapsed(false)
{
    DevToolkitState::getInstance()->load();
    Director::getInstance()->getEventDispatcher()->addCustomEventListener(DevToolkitState::STATE_EVENT, [this](EventCustom*) {
        refreshBadge();
        applyFpsOverlayFromMeta();
    });
    applyFpsOverlayFromMeta();
}

void DebugMenuManager::applyFpsOverlayFromMeta()
{
    DebugToolsController::setGlobalFpsOverlay(DevToolkitState::getInstance()->getMeta().showFpsOverlay);
}

void DebugMenuManager::setBattlePanelCollapsed(bool collapsed)
{
    _battlePanelCollapsed = collapsed;
    if (_battlePanelBody != nullptr)
    {
        _battlePanelBody->setVisible(!collapsed);
    }
    if (_battleCompactBar != nullptr)
    {
        _battleCompactBar->setVisible(collapsed);
    }
}

DebugMenuManager* DebugMenuManager::getInstance()
{
    static DebugMenuManager manager;
    return &manager;
}

bool DebugMenuManager::isProgressionSyncAllowed() const
{
    const auto meta = DevToolkitState::getInstance()->getMeta();
    const auto battle = DevToolkitState::getInstance()->getBattle();
    const bool hasBlockingCheat =
        meta.freePurchases ||
        meta.ignoreCosts ||
        meta.unlockAllUpgrades ||
        meta.unlockAllTowersHeroes ||
        battle.cooldownScale < 1.0f ||
        battle.infiniteSpellReuse ||
        battle.infiniteBaseHP ||
        battle.oneHitKill ||
        battle.freezeEnemies ||
        battle.invincibleHero ||
        battle.enemyMoveScale < 0.999f ||
        battle.autoStartWaves ||
        battle.fullSellRefund ||
        battle.freeTowerBuild ||
        battle.timeScale != 1.0f ||
        std::fabs(battle.towerCostMultiplier - 1.0f) > 0.001f;
    return !hasBlockingCheat && !_battleCheatUsedInSession;
}

void DebugMenuManager::refreshBadge()
{
    bool visible = DevToolkitState::getInstance()->isAnyCheatActive();
    if (_mapBadge != nullptr)
    {
        _mapBadge->setVisible(visible);
    }
    if (_battleBadge != nullptr)
    {
        _battleBadge->setVisible(visible);
    }
    if (_battleDevHeaderChip != nullptr)
    {
        _battleDevHeaderChip->setVisible(visible);
    }
}

void DebugMenuManager::attachMapEntryButton(GameViewMenu* mapMenu)
{
    _mapPanel = nullptr;
    _mapBadge = nullptr;
    ensureMapPanel(mapMenu);
    refreshBadge();
}

void DebugMenuManager::attachBattleToolbox(PlayerStateMenu* playerState)
{
    _battlePanel = nullptr;
    _battleBadge = nullptr;
    _battleDevHeaderChip = nullptr;
    _mapPanel = nullptr;
    _mapBadge = nullptr;
    _battleCheatUsedInSession = false;
    ensureBattlePanel(playerState);
    refreshBadge();
}

void DebugMenuManager::onBattleFinished()
{
    _battlePanel = nullptr;
    _battleBadge = nullptr;
    _battleDevHeaderChip = nullptr;
    _battlePanelBody = nullptr;
    _battleCompactBar = nullptr;
    _battlePanelCollapsed = false;
    _battleCheatUsedInSession = false;
    DevToolkitState::getInstance()->resetBattleNonPersistent();
    Director::getInstance()->getScheduler()->setTimeScale(1.0f);
    refreshBadge();
}

void DebugMenuManager::markBattleCheatUsed()
{
    _battleCheatUsedInSession = true;
}

void DebugMenuManager::ensureMapPanel(GameViewMenu* mapMenu)
{
    if (mapMenu == nullptr)
    {
        return;
    }
    auto win = Director::getInstance()->getWinSize();
    auto entry = makeEmbossedButton("Commander Toolkit", [this](Ref*) {
        if (_mapPanel != nullptr)
        {
            _mapPanel->setVisible(true);
        }
    });
    entry->setAnchorPoint(Vec2(0, 0.5f));
    entry->setPosition(Vec2(18, win.height - 30));
    entry->setScale(0.9f);
    auto menu = Menu::create(entry, nullptr);
    menu->setPosition(Vec2::ZERO);
    mapMenu->addChild(menu, 30);
    _mapPanel = createMapPanel(mapMenu);
    _mapPanel->setVisible(false);
    mapMenu->addChild(_mapPanel, 40);

    _mapBadge = Sprite::createWithSpriteFrameName("mapStarsContainer.png");
    _mapBadge->setScale(0.55f);
    _mapBadge->setPosition(Vec2(120, win.height - 78));
    auto txt = Label::createWithTTF("DEV MODE", "SohoGothicProMedium.ttf", 16);
    txt->setPosition(_mapBadge->getContentSize() / 2);
    txt->setColor(Color3B(255, 225, 140));
    _mapBadge->addChild(txt);
    mapMenu->addChild(_mapBadge, 41);
}

Layer* DebugMenuManager::createMapPanel(GameViewMenu* mapMenu)
{
    (void)mapMenu;
    auto layer = Layer::create();
    const auto win = Director::getInstance()->getWinSize();
    auto shade = LayerColor::create(Color4B(0, 0, 0, 170), win.width, win.height);
    layer->addChild(shade, 0);
    auto swallow = EventListenerTouchOneByOne::create();
    swallow->setSwallowTouches(true);
    swallow->onTouchBegan = [layer](Touch*, Event*) { return layer->isVisible(); };
    layer->getEventDispatcher()->addEventListenerWithSceneGraphPriority(swallow, layer);

    const Size panelSize(960, 620);
    const Vec2 panelPos((win.width - panelSize.width) * 0.5f, (win.height - panelSize.height) * 0.5f - 8.0f);
    auto panel = makePanelBackground(panelSize);
    panel->setPosition(panelPos);
    layer->addChild(panel, 1);

    auto title = Label::createWithTTF("Commander Toolkit", "SohoGothicProMedium.ttf", 34);
    title->setPosition(Vec2(panelSize.width * 0.5f, panelSize.height - 44));
    title->setColor(Color3B(245, 224, 180));
    panel->addChild(title, 3);

    const float sidebarW = 200.0f;
    const float sidebarX = 24.0f;
    const float bodyY = 90.0f;
    const float bodyH = panelSize.height - 162.0f;
    auto sidebarBg = LayerColor::create(Color4B(86, 60, 32, 165), sidebarW, bodyH);
    sidebarBg->setPosition(Vec2(sidebarX, bodyY));
    panel->addChild(sidebarBg, 2);

    const float contentX = sidebarX + sidebarW + 20.0f;
    const float contentW = panelSize.width - contentX - 24.0f;
    const float contentH = bodyH;
    auto contentBg = LayerColor::create(Color4B(236, 220, 178, 238), contentW, contentH);
    contentBg->setPosition(Vec2(contentX, bodyY));
    panel->addChild(contentBg, 2);

    auto stencil = DrawNode::create();
    Vec2 clipRect[4] = {Vec2(0, 0), Vec2(contentW, 0), Vec2(contentW, contentH), Vec2(0, contentH)};
    stencil->drawSolidPoly(clipRect, 4, Color4F::WHITE);
    auto clip = ClippingNode::create(stencil);
    clip->setInverted(false);
    clip->setAlphaThreshold(0.0f);
    clip->setPosition(Vec2(contentX, bodyY));
    panel->addChild(clip, 3);
    auto contentRoot = Node::create();
    clip->addChild(contentRoot);

    std::vector<Node*> sections;
    std::vector<Label*> navLabels;
    const char* tabs[] = {"Currency", "Progression", "Cooldowns", "Combat", "Waves", "Economy", "Debug"};
    const int tabCount = 7;
    sections.resize(tabCount, nullptr);
    navLabels.resize(tabCount, nullptr);

    auto navMenu = Menu::create();
    navMenu->setPosition(Vec2::ZERO);
    panel->addChild(navMenu, 3);
    for (int i = 0; i < tabCount; ++i)
    {
        auto navText = Label::createWithTTF(tabs[i], "SohoGothicProMedium.ttf", 22);
        navText->setColor(i == 0 ? Color3B(255, 218, 120) : Color3B(208, 186, 140));
        navLabels[i] = navText;
        auto item = MenuItemLabel::create(navText);
        item->setAnchorPoint(Vec2(0.0f, 0.5f));
        item->setPosition(Vec2(sidebarX + 18, bodyY + bodyH - 34 - i * 58));
        navMenu->addChild(item);
    }

    auto addSectionTitle = [contentW](Node* section, const std::string& text) {
        auto t = Label::createWithTTF(text, "SohoGothicProMedium.ttf", 24);
        t->setAnchorPoint(Vec2(0, 0.5f));
        t->setPosition(Vec2(16, 390));
        t->setColor(Color3B(120, 82, 32));
        section->addChild(t);
        auto line = LayerColor::create(Color4B(170, 138, 82, 150), contentW - 32, 2);
        line->setPosition(Vec2(16, 374));
        section->addChild(line);
    };

    auto gm = GameManager::getInstance();
    auto ud = UserDefault::getInstance();
    int gems = ud->getIntegerForKey(gm->SLOTX_GEM, 0);
    int stars = ud->getIntegerForKey(gm->SLOTX_STAR, 0);
    auto meta = DevToolkitState::getInstance()->getMeta();
    auto battle = DevToolkitState::getInstance()->getBattle();

    sections[0] = Node::create();
    addSectionTitle(sections[0], "Currency");
    {
        auto r1 = DebugNumberInput::create("Gems", gems, DEV_MIN_VALUE, DEV_MAX_GEMS, 100, [](int value) { CurrencyDebugController::setGems(value); });
        r1->setPosition(Vec2(20, 320));
        sections[0]->addChild(r1);
        auto r2 = DebugNumberInput::create("Star points", stars, DEV_MIN_VALUE, DEV_MAX_STARS, 1, [](int value) { CurrencyDebugController::setStarPoints(value); });
        r2->setPosition(Vec2(20, 286));
        sections[0]->addChild(r2);
        auto a1 = DebugActionButton::create("+100 Gems", []() { CurrencyDebugController::addGems(100); });
        a1->setPosition(Vec2(20, 240));
        sections[0]->addChild(a1);
        auto a1k = DebugActionButton::create("+1000 Gems", []() { CurrencyDebugController::addGems(1000); });
        a1k->setPosition(Vec2(20, 206));
        sections[0]->addChild(a1k);
        auto ast1 = DebugActionButton::create("+1 Star point", []() { CurrencyDebugController::addStarPoints(1); });
        ast1->setPosition(Vec2(20, 172));
        sections[0]->addChild(ast1);
        auto a2 = DebugActionButton::create("+5 Star points", []() { CurrencyDebugController::addStarPoints(5); });
        a2->setPosition(Vec2(20, 138));
        sections[0]->addChild(a2);
        auto hint = Label::createWithTTF("Battle gold: use Battle Toolbox during a level.", "SohoGothicProMedium.ttf", 15);
        hint->setAnchorPoint(Vec2(0, 0.5f));
        hint->setPosition(Vec2(20, 100));
        hint->setColor(Color3B(100, 72, 40));
        sections[0]->addChild(hint);
    }

    sections[1] = Node::create();
    addSectionTitle(sections[1], "Progression");
    {
        auto a1 = DebugActionButton::create("Unlock All Upgrades", []() { ProgressionDebugController::unlockAllUpgrades(); });
        a1->setPosition(Vec2(20, 320)); sections[1]->addChild(a1);
        auto a2 = DebugActionButton::create("Reset Upgrades", [this, panel]() {
            showConfirmDialog(panel, "Reset all upgrades?", []() { ProgressionDebugController::resetAllUpgrades(); });
        });
        a2->setPosition(Vec2(20, 284)); sections[1]->addChild(a2);
        auto a3 = DebugActionButton::create("Unlock Towers/Heroes", []() { ProgressionDebugController::unlockAllTowersAndHeroes(); });
        a3->setPosition(Vec2(20, 248)); sections[1]->addChild(a3);
        auto a4 = DebugActionButton::create("Restore Default Progression", [this, panel]() {
            showConfirmDialog(panel, "Restore default progression?", []() { ProgressionDebugController::restoreDefaultProgression(); });
        });
        a4->setPosition(Vec2(20, 212)); sections[1]->addChild(a4);
    }

    sections[2] = Node::create();
    addSectionTitle(sections[2], "Cooldowns");
    {
        std::vector<std::string> cooldownOptions;
        cooldownOptions.push_back("1.0x");
        cooldownOptions.push_back("0.5x");
        cooldownOptions.push_back("0.25x");
        cooldownOptions.push_back("0.0x");
        int idx = 0;
        if (battle.cooldownScale <= 0.0f) idx = 3;
        else if (battle.cooldownScale <= 0.25f) idx = 2;
        else if (battle.cooldownScale <= 0.5f) idx = 1;
        auto d = DebugDropdown::create("Cooldown scale", cooldownOptions, idx, [](int index) {
            const float options[] = {1.0f, 0.5f, 0.25f, 0.0f};
            CooldownDebugController::setScale(options[index]);
        });
        d->setPosition(Vec2(20, 320));
        sections[2]->addChild(d);
        auto sp = DebugToggle::create("Infinite spell reuse", battle.infiniteSpellReuse, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.infiniteSpellReuse = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        sp->setPosition(Vec2(20, 278));
        sections[2]->addChild(sp);
        auto cdNote = Label::createWithTTF("Instant cooldown reset: Battle Toolbox while in a level.", "SohoGothicProMedium.ttf", 15);
        cdNote->setAnchorPoint(Vec2(0, 0.5f));
        cdNote->setPosition(Vec2(20, 232));
        cdNote->setColor(Color3B(100, 72, 40));
        sections[2]->addChild(cdNote);
    }

    sections[3] = Node::create();
    addSectionTitle(sections[3], "Combat");
    {
        auto t1 = DebugToggle::create("Infinite base HP", battle.infiniteBaseHP, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.infiniteBaseHP = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t1->setPosition(Vec2(20, 320));
        sections[3]->addChild(t1);
        auto t2 = DebugToggle::create("Freeze enemies", battle.freezeEnemies, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.freezeEnemies = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t2->setPosition(Vec2(20, 286));
        sections[3]->addChild(t2);
        auto t3 = DebugToggle::create("One-hit kill (enemies)", battle.oneHitKill, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.oneHitKill = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t3->setPosition(Vec2(20, 252));
        sections[3]->addChild(t3);
        auto t4 = DebugToggle::create("Invincible soldiers / melee heroes", battle.invincibleHero, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.invincibleHero = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t4->setPosition(Vec2(20, 218));
        sections[3]->addChild(t4);
        std::vector<std::string> slowLabels = {"Enemy speed 100%", "75%", "50%", "25%"};
        const float slowVals[] = {1.0f, 0.75f, 0.5f, 0.25f};
        int slowIdx = 0;
        for (int si = 0; si < 4; ++si)
        {
            if (std::fabs(battle.enemyMoveScale - slowVals[si]) < 0.02f)
            {
                slowIdx = si;
                break;
            }
        }
        auto slowDd = DebugDropdown::create("Global enemy speed", slowLabels, slowIdx, [](int index) {
            const float vals[] = {1.0f, 0.75f, 0.5f, 0.25f};
            auto b = DevToolkitState::getInstance()->getBattle();
            b.enemyMoveScale = vals[index];
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        slowDd->setPosition(Vec2(20, 178));
        sections[3]->addChild(slowDd);
    }

    sections[4] = Node::create();
    addSectionTitle(sections[4], "Waves");
    {
        auto t = DebugToggle::create("Auto-start all waves", battle.autoStartWaves, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.autoStartWaves = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t->setPosition(Vec2(20, 320));
        sections[4]->addChild(t);
        auto wnote = Label::createWithTTF("Next wave, clear, and spawn packs are on the Battle Toolbox during play.", "SohoGothicProMedium.ttf", 15);
        wnote->setAnchorPoint(Vec2(0, 0.5f));
        wnote->setPosition(Vec2(20, 270));
        wnote->setDimensions(contentW - 40, 0);
        wnote->setColor(Color3B(100, 72, 40));
        sections[4]->addChild(wnote);
    }

    sections[5] = Node::create();
    addSectionTitle(sections[5], "Economy");
    {
        auto t1 = DebugToggle::create("Free shop purchases", meta.freePurchases, [](bool enabled) {
            auto m = DevToolkitState::getInstance()->getMeta();
            m.freePurchases = enabled;
            DevToolkitState::getInstance()->setMeta(m);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t1->setPosition(Vec2(20, 320));
        sections[5]->addChild(t1);
        auto t2 = DebugToggle::create("Ignore upgrade costs", meta.ignoreCosts, [](bool enabled) {
            auto m = DevToolkitState::getInstance()->getMeta();
            m.ignoreCosts = enabled;
            DevToolkitState::getInstance()->setMeta(m);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t2->setPosition(Vec2(20, 286));
        sections[5]->addChild(t2);
        auto t3 = DebugToggle::create("Free tower build (battle)", battle.freeTowerBuild, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.freeTowerBuild = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t3->setPosition(Vec2(20, 252));
        sections[5]->addChild(t3);
        auto t4 = DebugToggle::create("Full sell refund", battle.fullSellRefund, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.fullSellRefund = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        t4->setPosition(Vec2(20, 218));
        sections[5]->addChild(t4);
        std::vector<std::string> costLabs = {"Tower cost x0 (free)", "x0.5", "x1", "x2"};
        const float costVals[] = {0.0f, 0.5f, 1.0f, 2.0f};
        int cidx = 2;
        for (int ci = 0; ci < 4; ++ci)
        {
            if (std::fabs(battle.towerCostMultiplier - costVals[ci]) < 0.02f)
            {
                cidx = ci;
                break;
            }
        }
        auto costDd = DebugDropdown::create("Tower build cost mult.", costLabs, cidx, [](int index) {
            const float vals[] = {0.0f, 0.5f, 1.0f, 2.0f};
            auto b = DevToolkitState::getInstance()->getBattle();
            b.towerCostMultiplier = vals[index];
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        costDd->setPosition(Vec2(20, 178));
        sections[5]->addChild(costDd);
    }

    sections[6] = Node::create();
    addSectionTitle(sections[6], "Debug tools");
    {
        auto info = Label::createWithTTF("When cheats are active, progression sync and fair achievements are disabled.", "SohoGothicProMedium.ttf", 16);
        info->setAnchorPoint(Vec2(0, 0.5f));
        info->setPosition(Vec2(20, 322));
        info->setColor(Color3B(115, 84, 44));
        sections[6]->addChild(info);
        auto fps = DebugToggle::create("Show FPS counter", meta.showFpsOverlay, [](bool enabled) {
            auto m = DevToolkitState::getInstance()->getMeta();
            m.showFpsOverlay = enabled;
            DevToolkitState::getInstance()->setMeta(m);
            DebugToolsController::setGlobalFpsOverlay(enabled);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        fps->setPosition(Vec2(20, 278));
        sections[6]->addChild(fps);
        auto ent = DebugToggle::create("Entity stats overlay (in battle)", battle.showEntityStatsOverlay, [](bool enabled) {
            auto b = DevToolkitState::getInstance()->getBattle();
            b.showEntityStatsOverlay = enabled;
            DevToolkitState::getInstance()->setBattle(b);
            DevToolkitState::getInstance()->markDevActionUsed();
        });
        ent->setPosition(Vec2(20, 244));
        sections[6]->addChild(ent);
        auto logBtn = DebugActionButton::create("Log save snapshot (console)", []() { DebugToolsController::logSaveSnapshot(); });
        logBtn->setPosition(Vec2(20, 198));
        sections[6]->addChild(logBtn);
        auto relBtn = DebugActionButton::create("Reload dev toolkit profile", []() { DebugToolsController::refreshToolkitMirrorFromDisk(); });
        relBtn->setPosition(Vec2(20, 162));
        sections[6]->addChild(relBtn);
        auto ext = Label::createWithTTF("Extend: add keys in DebugSaveManager and new toggles here.", "SohoGothicProMedium.ttf", 14);
        ext->setAnchorPoint(Vec2(0, 0.5f));
        ext->setPosition(Vec2(20, 118));
        ext->setColor(Color3B(130, 100, 60));
        sections[6]->addChild(ext);
    }

    for (int i = 0; i < tabCount; ++i)
    {
        sections[i]->setPosition(Vec2(0, 0));
        sections[i]->setVisible(i == 0);
        contentRoot->addChild(sections[i]);
    }

    for (int i = 0; i < tabCount; ++i)
    {
        auto item = dynamic_cast<MenuItemLabel*>(navMenu->getChildren().at(i));
        if (item != nullptr)
        {
            item->setCallback([i, sections, navLabels, tabCount](Ref*) {
                for (int s = 0; s < tabCount; ++s)
                {
                    sections[s]->setVisible(s == i);
                    navLabels[s]->setColor(s == i ? Color3B(255, 218, 120) : Color3B(208, 186, 140));
                }
            });
        }
    }

    auto apply = makeEmbossedButton("Apply", [](Ref*) { DevToolkitState::getInstance()->markDevActionUsed(); });
    auto reset = makeEmbossedButton("Reset", [this, panel](Ref*) {
        showConfirmDialog(panel, "Restore default progression?", []() { ProgressionDebugController::restoreDefaultProgression(); });
    });
    auto close = makeEmbossedButton("Close", [layer](Ref*) { layer->setVisible(false); });
    apply->setPosition(Vec2(panelSize.width * 0.5f - 130, 42));
    reset->setPosition(Vec2(panelSize.width * 0.5f, 42));
    close->setPosition(Vec2(panelSize.width * 0.5f + 130, 42));
    auto actionMenu = Menu::create(apply, reset, close, nullptr);
    actionMenu->setPosition(Vec2::ZERO);
    panel->addChild(actionMenu, 4);

    return layer;
}

void DebugMenuManager::ensureBattlePanel(PlayerStateMenu* playerState)
{
    if (playerState == nullptr)
    {
        return;
    }
    auto win = Director::getInstance()->getWinSize();
    auto entry = makeEmbossedButton("Toolkit", [this](Ref*) {
        if (_battlePanel == nullptr)
        {
            return;
        }
        const bool nowVisible = !_battlePanel->isVisible();
        _battlePanel->setVisible(nowVisible);
        if (nowVisible)
        {
            if (DevToolkitState::getInstance()->getBattle().pauseWhenToolkitOpen)
            {
                Director::getInstance()->pause();
            }
            else
            {
                Director::getInstance()->resume();
            }
        }
        else
        {
            Director::getInstance()->resume();
        }
    });
    entry->setAnchorPoint(Vec2(1, 1));
    entry->setPosition(Vec2(win.width - 88, win.height - 16));
    entry->setScale(0.85f);
    auto menu = Menu::create(entry, nullptr);
    menu->setPosition(Vec2::ZERO);
    playerState->addChild(menu, 200);

    _battlePanel = createBattlePanel(playerState);
    _battlePanel->setVisible(false);
    playerState->addChild(_battlePanel, 201);
}

Layer* DebugMenuManager::createBattlePanel(PlayerStateMenu* playerState)
{
    _battleDevHeaderChip = nullptr;
    auto layer = Layer::create();
    auto win = Director::getInstance()->getWinSize();
    auto blocker = LayerColor::create(Color4B(0, 0, 0, 1), win.width, win.height);
    layer->addChild(blocker, 0);
    auto swallow = EventListenerTouchOneByOne::create();
    swallow->setSwallowTouches(true);
    swallow->onTouchBegan = [layer](Touch*, Event*) {
        return layer->isVisible();
    };
    layer->getEventDispatcher()->addEventListenerWithSceneGraphPriority(swallow, blocker);

    const float sideInset = 18.f;
    const float kHeaderH = 54.f;
    const float kFooterH = 56.f;
    const float topGap = 12.f;
    const float betweenHeaderScroll = 6.f;
    const float betweenScrollFooter = 10.f;
    const float bottomGap = 14.f;
    const float viewportH = std::fmax(300.f, std::fmin(470.f, win.height - 208.f));
    const float panelH = topGap + kHeaderH + betweenHeaderScroll + viewportH + betweenScrollFooter + kFooterH + bottomGap;
    const float panelW = 498.f;
    const Size panelSize(panelW, panelH);
    const Vec2 panelPos(win.width - panelW - 16.f, win.height - panelH - 102.f);

    auto panel = makePanelBackground(panelSize);
    panel->setPosition(panelPos);
    layer->addChild(panel, 1);

    const float yFooter = bottomGap;
    const float yScroll = yFooter + kFooterH + betweenScrollFooter;
    const float yHeader = panelH - topGap - kHeaderH;
    const float scrollW = panelW - 2.f * sideInset;

    auto headerBg = LayerColor::create(Color4B(62, 42, 24, 255), panelW - 32.f, kHeaderH + 4.f);
    headerBg->setPosition(Vec2(16.f, yHeader - 2.f));
    panel->addChild(headerBg, 2);

    auto footerBg = LayerColor::create(Color4B(52, 34, 20, 255), panelW - 32.f, kFooterH + 6.f);
    footerBg->setPosition(Vec2(16.f, yFooter - 2.f));
    panel->addChild(footerBg, 2);

    auto parchment = LayerColor::create(kBattleParchment, scrollW, viewportH);
    parchment->setPosition(Vec2(sideInset, yScroll));
    panel->addChild(parchment, 2);

    auto decorStar = Sprite::createWithSpriteFrameName("mapStarsContainer.png");
    if (decorStar != nullptr)
    {
        decorStar->setOpacity(40);
        decorStar->setScale(0.38f);
        decorStar->setPosition(Vec2(panelW * 0.5f + 6.f, yHeader + kHeaderH * 0.5f + 3.f));
        panel->addChild(decorStar, 3);
    }

    auto title = Label::createWithTTF("Battle Toolbox", "SohoGothicProMedium.ttf", 24);
    title->setPosition(Vec2(panelW * 0.5f, yHeader + kHeaderH * 0.5f + 2.f));
    title->setColor(Color3B(255, 236, 200));
    title->enableOutline(Color4B(28, 14, 6, 255), 2);
    panel->addChild(title, 5);

    auto devChip = Node::create();
    devChip->setContentSize(Size(102.f, 24.f));
    auto devBg = LayerColor::create(Color4B(110, 32, 28, 240), 102.f, 24.f);
    devBg->setPosition(Vec2::ZERO);
    devChip->addChild(devBg);
    auto devTxt = Label::createWithTTF("DEV MODE", "SohoGothicProMedium.ttf", 12);
    devTxt->setPosition(Vec2(51.f, 12.f));
    devTxt->setColor(Color3B(255, 228, 160));
    devTxt->enableOutline(Color4B(20, 8, 4, 255), 1);
    devChip->addChild(devTxt);
    devChip->setPosition(Vec2(28.f, yHeader + kHeaderH * 0.5f + 2.f));
    panel->addChild(devChip, 6);
    _battleDevHeaderChip = devChip;
    _battleDevHeaderChip->setVisible(DevToolkitState::getInstance()->isAnyCheatActive());

    auto pin = makeBattleCompactButton("Min", 17, [this](Ref*) { setBattlePanelCollapsed(true); });
    pin->setScale(0.88f);
    auto pinMenu = Menu::create(pin, nullptr);
    pinMenu->setPosition(Vec2::ZERO);
    pin->setPosition(Vec2(panelW - 40.f, yHeader + kHeaderH * 0.5f + 2.f));
    panel->addChild(pinMenu, 7);

    auto scroll = cocos2d::ui::ScrollView::create();
    scroll->setDirection(cocos2d::ui::ScrollView::Direction::VERTICAL);
    scroll->setScrollBarEnabled(true);
    scroll->setBounceEnabled(true);
    scroll->setInertiaScrollEnabled(true);
    scroll->setAnchorPoint(Vec2::ZERO);
    scroll->setContentSize(Size(scrollW, viewportH));
    scroll->setPosition(Vec2(sideInset, yScroll));
    panel->addChild(scroll, 4);

    auto map = dynamic_cast<BaseMap*>(playerState->mTouchLayer->getParent());
    auto battle = DevToolkitState::getInstance()->getBattle();

    const float innerPadX = 12.f;
    const float innerPadTop = 10.f;
    const float innerPadBottom = 14.f;
    const float contentInnerW = scrollW - 2.f * innerPadX;
    const float rowQuickH = 40.f;
    const float rowQuickGap = 8.f;
    const float quickGridH = 4.f * rowQuickH + 3.f * rowQuickGap;
    const float toggleRowH = 38.f;
    const float toggleGap = 6.f;
    const int toggleCount = 10;
    const float toggleBlockH = toggleCount * toggleRowH + static_cast<float>(toggleCount - 1) * toggleGap;
    const float numRowH = 44.f;
    const float numGap = 8.f;
    const float secTitleH = 36.f;
    const float afterTitleGap = 12.f;
    const float secSpacing = 20.f;

    float innerContentH = innerPadTop;
    innerContentH += secTitleH + afterTitleGap + quickGridH;
    innerContentH += secSpacing + secTitleH + afterTitleGap + toggleBlockH;
    innerContentH += secSpacing + secTitleH + afterTitleGap + (3.f * numRowH + 2.f * numGap);
    innerContentH += innerPadBottom;

    const float innerH = std::fmax(innerContentH, viewportH + 1.f);
    scroll->setInnerContainerSize(Size(scrollW, innerH));
    auto inner = scroll->getInnerContainer();

    float cursorY = innerH - innerPadTop;
    auto placeTop = [&inner, &cursorY, innerPadX](Node* node, float nodeH, float gapBelow) {
        node->setAnchorPoint(Vec2(0, 1));
        node->setPosition(Vec2(innerPadX, cursorY));
        inner->addChild(node);
        cursorY -= nodeH + gapBelow;
    };

    placeTop(createBattleSectionHeader(contentInnerW, "Quick Actions"), secTitleH, afterTitleGap);

    const float colGap = 10.f;
    const float cellW = (contentInnerW - colGap) * 0.5f;
    const float cellH = rowQuickH;
    auto quickGrid = Node::create();
    quickGrid->setContentSize(Size(contentInnerW, quickGridH));
    quickGrid->setAnchorPoint(Vec2(0, 1));

    auto mkQuick = [cellW, cellH](const std::string& text, const std::function<void(Ref*)>& cb) -> MenuItem* {
        auto pi = makeToolkitPlaqueItem(text, cellW - 4.f, cellH - 3.f, cb);
        if (pi != nullptr)
        {
            return pi;
        }
        return makeBattleCompactButton(text, 12, cb);
    };

    auto syncGoldHud = [playerState]() {
        if (playerState != nullptr)
        {
            playerState->setGold(GameManager::getInstance()->MONEY);
        }
    };

    MenuItem* qa0 = mkQuick("+100 Gems", [](Ref*) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        CurrencyDebugController::addGems(100);
    });
    MenuItem* qa1 = mkQuick("+100 Gold", [syncGoldHud](Ref*) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        CurrencyDebugController::addGold(100);
        syncGoldHud();
    });
    MenuItem* qa2 = mkQuick("+1000 Gold", [syncGoldHud](Ref*) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        CurrencyDebugController::addGold(1000);
        syncGoldHud();
    });
    MenuItem* qa3 = mkQuick("Reset Cooldowns", [playerState](Ref*) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        CooldownDebugController::resetAllCooldowns(playerState);
    });
    MenuItem* qa4 = mkQuick("Clear Wave", [playerState](Ref*) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        BattleDebugController::clearCurrentWave(playerState);
    });
    MenuItem* qa5 = mkQuick("Next Wave", [map](Ref*) {
        if (map == nullptr)
        {
            return;
        }
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        BattleDebugController::startNextWave(map);
    });
    MenuItem* qa6 = mkQuick("Spawn Test Pack", [map](Ref*) {
        if (map == nullptr)
        {
            return;
        }
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        BattleDebugController::spawnTestEnemies(map, 5);
    });
    MenuItem* qa7 = mkQuick("Reset Battle State", [playerState](Ref*) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        BattleDebugController::resetBattleState(playerState);
    });

    MenuItem* qItems[] = {qa0, qa1, qa2, qa3, qa4, qa5, qa6, qa7};
    auto quickMenu = Menu::create(qItems[0], qItems[1], qItems[2], qItems[3], qItems[4], qItems[5], qItems[6], qItems[7], nullptr);
    quickMenu->setPosition(Vec2::ZERO);
    for (int i = 0; i < 8; ++i)
    {
        const int row = i / 2;
        const int col = i % 2;
        const float cx = col * (cellW + colGap) + cellW * 0.5f;
        const float cy = quickGridH - (row * (cellH + rowQuickGap) + cellH * 0.5f);
        qItems[i]->setPosition(Vec2(cx, cy));
    }
    quickGrid->addChild(quickMenu);
    placeTop(quickGrid, quickGridH, secSpacing);

    placeTop(createBattleSectionHeader(contentInnerW, "Live Toggles"), secTitleH, afterTitleGap);

    auto addToggle = [&](const std::string& lab, bool v, const std::function<void(bool)>& cb) {
        auto row = createBattleToggleRow(contentInnerW, toggleRowH, lab, v, cb);
        placeTop(row, toggleRowH, toggleGap);
    };

    addToggle("Infinite HP", battle.infiniteBaseHP, [](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        auto b = DevToolkitState::getInstance()->getBattle();
        b.infiniteBaseHP = enabled;
        DevToolkitState::getInstance()->setBattle(b);
        DevToolkitState::getInstance()->markDevActionUsed();
    });
    addToggle("Freeze Enemies", battle.freezeEnemies, [playerState](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        BattleDebugController::setFreezeEnemies(enabled, playerState);
    });
    addToggle("One-Hit Kill", battle.oneHitKill, [](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        auto b = DevToolkitState::getInstance()->getBattle();
        b.oneHitKill = enabled;
        DevToolkitState::getInstance()->setBattle(b);
        DevToolkitState::getInstance()->markDevActionUsed();
    });
    addToggle("Free Build", battle.freeTowerBuild, [](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        auto b = DevToolkitState::getInstance()->getBattle();
        b.freeTowerBuild = enabled;
        DevToolkitState::getInstance()->setBattle(b);
        DevToolkitState::getInstance()->markDevActionUsed();
    });
    addToggle("Full Refund", battle.fullSellRefund, [](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        auto b = DevToolkitState::getInstance()->getBattle();
        b.fullSellRefund = enabled;
        DevToolkitState::getInstance()->setBattle(b);
        DevToolkitState::getInstance()->markDevActionUsed();
    });
    addToggle("Auto Waves", battle.autoStartWaves, [](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        auto b = DevToolkitState::getInstance()->getBattle();
        b.autoStartWaves = enabled;
        DevToolkitState::getInstance()->setBattle(b);
        DevToolkitState::getInstance()->markDevActionUsed();
    });
    addToggle("Invincible Soldiers", battle.invincibleHero, [](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        auto b = DevToolkitState::getInstance()->getBattle();
        b.invincibleHero = enabled;
        DevToolkitState::getInstance()->setBattle(b);
        DevToolkitState::getInstance()->markDevActionUsed();
    });
    addToggle("Pause When Toolkit", battle.pauseWhenToolkitOpen, [](bool enabled) {
        auto b = DevToolkitState::getInstance()->getBattle();
        b.pauseWhenToolkitOpen = enabled;
        DevToolkitState::getInstance()->setBattle(b);
    });
    addToggle("Infinite Spell Reuse", battle.infiniteSpellReuse, [](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        auto b = DevToolkitState::getInstance()->getBattle();
        b.infiniteSpellReuse = enabled;
        DevToolkitState::getInstance()->setBattle(b);
        DevToolkitState::getInstance()->markDevActionUsed();
    });
    addToggle("Entity / Monster Count HUD", battle.showEntityStatsOverlay, [](bool enabled) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        auto b = DevToolkitState::getInstance()->getBattle();
        b.showEntityStatsOverlay = enabled;
        DevToolkitState::getInstance()->setBattle(b);
        DevToolkitState::getInstance()->markDevActionUsed();
    });
    cursorY -= secSpacing - toggleGap;

    placeTop(createBattleSectionHeader(contentInnerW, "Numeric / Speed"), secTitleH, afterTitleGap);

    auto goldRow = createBattleGoldRow(contentInnerW, numRowH, playerState);
    placeTop(goldRow, numRowH, numGap);
    auto goldLbl = dynamic_cast<Label*>(goldRow->getChildByTag(91002));
    if (goldLbl != nullptr)
    {
        layer->schedule(
            [goldLbl](float) {
                goldLbl->setString(__String::createWithFormat("%d", GameManager::getInstance()->MONEY)->getCString());
            },
            0.25f,
            "dev_battle_toolbox_gold_sync");
    }

    std::vector<std::string> cooldownOptions;
    cooldownOptions.push_back("1.0x");
    cooldownOptions.push_back("0.5x");
    cooldownOptions.push_back("0.25x");
    cooldownOptions.push_back("0.0x");
    int cooldownIndex = 0;
    if (battle.cooldownScale <= 0.0f)
    {
        cooldownIndex = 3;
    }
    else if (battle.cooldownScale <= 0.25f)
    {
        cooldownIndex = 2;
    }
    else if (battle.cooldownScale <= 0.5f)
    {
        cooldownIndex = 1;
    }
    auto cdRow = createBattlePrevNextRow(contentInnerW, numRowH, "Cooldown Scale", cooldownOptions, cooldownIndex, [](int index) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        const float options[] = {1.0f, 0.5f, 0.25f, 0.0f};
        CooldownDebugController::setScale(options[index]);
    });
    placeTop(cdRow, numRowH, numGap);

    int speedIdx = 1;
    if (battle.timeScale <= 0.26f)
    {
        speedIdx = 0;
    }
    else if (battle.timeScale >= 1.9f)
    {
        speedIdx = 3;
    }
    else if (battle.timeScale >= 1.4f)
    {
        speedIdx = 2;
    }
    const std::vector<std::string> speedOpts = {"0.25x", "0.5x", "1.0x", "2.0x"};
    auto spRow = createBattlePrevNextRow(contentInnerW, numRowH, "Game Speed", speedOpts, speedIdx, [](int index) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        const float speeds[] = {0.25f, 0.5f, 1.0f, 2.0f};
        auto b = DevToolkitState::getInstance()->getBattle();
        b.timeScale = speeds[index];
        DevToolkitState::getInstance()->setBattle(b);
        Director::getInstance()->getScheduler()->setTimeScale(b.timeScale);
    });
    placeTop(spRow, numRowH, 0.f);

    _battlePanelBody = scroll;
    _battleCompactBar = LayerColor::create(Color4B(92, 68, 38, 245), scrollW, 42.f);
    _battleCompactBar->setPosition(Vec2(sideInset, yScroll + (viewportH - 42.f) * 0.5f));
    panel->addChild(_battleCompactBar, 8);
    auto cGold = makeBattleCompactButton("+1k G", 16, [playerState](Ref*) {
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        CurrencyDebugController::addGold(1000);
        if (playerState != nullptr)
        {
            playerState->setGold(GameManager::getInstance()->MONEY);
        }
    });
    cGold->setScale(0.82f);
    cGold->setPosition(Vec2(72.f, 21.f));
    auto cNext = makeBattleCompactButton("Next", 16, [map](Ref*) {
        if (map == nullptr)
        {
            return;
        }
        DebugMenuManager::getInstance()->markBattleCheatUsed();
        BattleDebugController::startNextWave(map);
    });
    cNext->setScale(0.82f);
    cNext->setPosition(Vec2(200.f, 21.f));
    auto cFull = makeBattleCompactButton("Full", 16, [this](Ref*) { setBattlePanelCollapsed(false); });
    cFull->setScale(0.82f);
    cFull->setPosition(Vec2(328.f, 21.f));
    auto compactMenu = Menu::create(cGold, cNext, cFull, nullptr);
    compactMenu->setPosition(Vec2::ZERO);
    _battleCompactBar->addChild(compactMenu);
    _battleCompactBar->setVisible(false);

    auto close = makeBattleCompactButton("Close", 20, [this, layer](Ref*) {
        layer->setVisible(false);
        Director::getInstance()->resume();
        setBattlePanelCollapsed(false);
    });
    close->setScale(0.92f);
    auto footerMenu = Menu::create(close, nullptr);
    footerMenu->setPosition(Vec2::ZERO);
    close->setPosition(Vec2(panelW * 0.5f, yFooter + kFooterH * 0.5f + 3.f));
    panel->addChild(footerMenu, 9);

    return layer;
}

void DebugMenuManager::showConfirmDialog(Node* parent, const std::string& message, const std::function<void()>& onConfirm)
{
    auto shade = LayerColor::create(Color4B(0, 0, 0, 160), 400, 180);
    shade->setPosition(Vec2(-200, -90));
    parent->addChild(shade, 100);
    auto text = Label::createWithTTF(message, "SohoGothicProMedium.ttf", 18);
    text->setPosition(Vec2(200, 120));
    shade->addChild(text);
    auto yes = makeEmbossedButton("Yes", [shade, onConfirm](Ref*) {
        onConfirm();
        shade->removeFromParent();
    });
    auto no = makeEmbossedButton("No", [shade](Ref*) { shade->removeFromParent(); });
    yes->setPosition(Vec2(140, 50));
    no->setPosition(Vec2(260, 50));
    auto menu = Menu::create(yes, no, nullptr);
    menu->setPosition(Vec2::ZERO);
    shade->addChild(menu);
}
