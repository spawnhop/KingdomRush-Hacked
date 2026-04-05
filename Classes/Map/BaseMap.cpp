#include "Map/BaseMap.h"
#include "Data/GameManager.h"
#include "Data/SoundManager.h"
#include "Monster/Desert/Immortal.h"
#include "Monster/Desert/Wolf.h"
#include "Monster/Desert/Fallen.h"
#include "Monster/Desert/Raider.h"
#include "Monster/Desert/WaspHornet.h"
#include "Monster/Desert/Thug.h"
#include "Layer/Victory.h"
#include "Monster/Desert/Scorpion.h"
#include "Monster/Desert/Tremor.h"
#include "Monster/Desert/Munra.h"
#include "Monster/Desert/Executioner.h"
#include "Monster/Desert/WaspQueen.h"
#include "Monster/Jungle/Canibal.h"
#include "Monster/Jungle/Gorilla.h"
#include "Monster/Jungle/Hunter.h"
#include "Monster/Jungle/Priest.h"
#include "Monster/Jungle/Shaman.h"
#include "Monster/Jungle/Shield.h"
#include "Monster/Jungle/WingRider.h"
#include "Monster/Underground/Blazefang.h"
#include "Monster/Underground/Broodguard.h"
#include "Monster/Underground/Elite.h"
#include "Monster/Underground/Myrmidon.h"
#include "Monster/Underground/Nightscale.h"
#include "Monster/Underground/Quetzal.h"
#include "Monster/Boss/Boss_Efreeti.h"
#include "Monster/Boss/Boss_Canibal.h"
#include "Layer/Failure.h"
#include <algorithm>
#if ENABLE_DEV_TOOLKIT
#include "DevToolkit/DevToolkit.h"
#endif

USING_NS_CC;

void BaseMap::loadPathFromPlist()
{
	winSize = Director::getInstance()->getWinSize();
	auto plistDic = Dictionary::createWithContentsOfFile(
		__String::createWithFormat("level%d_paths.plist", getLevel())->getCString());

	auto path_array = dynamic_cast<__Array*>(plistDic->objectForKey("paths"));

	for (int i = 0; i < path_array->count(); i++)
	{
		std::vector<std::vector<Point>> tempPathVector;
		auto path_array2 = dynamic_cast<__Array*>(path_array->getObjectAtIndex(i));
		for (int j = 0; j < path_array2->count(); j++)
		{
			std::vector<Point> tempRandomPathVector;
			auto path_array3 = dynamic_cast<__Array*>(path_array2->getObjectAtIndex(j));
			for (int k = 0; k < path_array3->count(); k++)
			{
				auto tempDic = dynamic_cast<__Dictionary*>(path_array3->getObjectAtIndex(k));
				Point tempPath = Point();
				tempPath.x = dynamic_cast<__String*>(tempDic->objectForKey("x"))->floatValue() * 1.15;
				tempPath.y = dynamic_cast<__String*>(tempDic->objectForKey("y"))->floatValue() * 1.20 + 50;
				tempRandomPathVector.push_back(tempPath);
			}
			tempPathVector.push_back(tempRandomPathVector);
		}
		path.push_back(tempPathVector);
	}
}

void BaseMap::showWaveProgressBars(float dt)
{
	for (int i = 0; i < waveFlags.size(); i++)
	{
		waveFlags.at(i)->restartWaveFlag();
	}
}

void BaseMap::addWaveProgressBars(std::vector<Point> waveFlagLocations)
{
	for (unsigned int i = 0; i < waveFlagLocations.size(); i++)
	{
		auto waveFlag = WaveFlag::createWaveFlag();
		waveFlag->setPosition(waveFlagLocations.at(i));
		addChild(waveFlag, 20);
		auto waveflag_listener = EventListenerTouchOneByOne::create();
		waveflag_listener->onTouchBegan = [&](Touch* touch, Event* event)
		{
			auto target = static_cast<WaveFlag*>(event->getCurrentTarget());

			Point locationInNode = target->convertTouchToNodeSpace(touch);

			Size size = target->waveProgressTimer->getContentSize();
			Rect rect = Rect(0 - size.width / 2, 0 - size.height / 2, size.width, size.height);
			if (rect.containsPoint(locationInNode) && target->isShown)
			{
				if (target->selected->isVisible())
				{
					for (int i = 0; i < waveFlags.size(); i++)
					{
						waveFlags.at(i)->stopRespiration();
					}
				}
				for (int i = 0; i < waveFlags.size(); i++)
				{
					waveFlags.at(i)->setSelected();
				}
				return true;
			}
			return false;
		};
		waveflag_listener->setSwallowTouches(true);
		_eventDispatcher->addEventListenerWithSceneGraphPriority(waveflag_listener, waveFlag);
		waveFlags.pushBack(waveFlag);
	}
}

void BaseMap::onEnterTransitionDidFinish()
{
	GameManager::getInstance()->MONEY = startGold;
	GameManager::getInstance()->LIFE = maxLife;
	playerState->setGold(startGold);
	playerState->setLife(maxLife);
	playerState->setWave(0, maxWave);
	playerState->startProgressTimers();
	scheduleUpdate();
	schedule(schedule_selector(BaseMap::addWaves), 0.5f);
#if ENABLE_DEV_TOOLKIT
    Director::getInstance()->getScheduler()->setTimeScale(DevToolkitState::getInstance()->getBattle().timeScale);
#endif
}

void BaseMap::loadAndSetLevelData()
{
	//??????????????
	auto dataDic = Dictionary::createWithContentsOfFile(
		__String::createWithFormat("level%d_%d_monsters.plist", getLevel(), difficulty)->getCString());
	auto data_array = dynamic_cast<__Array*>(dataDic->objectForKey("data"));
	auto data_tempDic = dynamic_cast<__Dictionary*>(data_array->getObjectAtIndex(0));
	startGold = dynamic_cast<__String*>(data_tempDic->objectForKey("gold"))->intValue();
	maxLife = dynamic_cast<__String*>(data_tempDic->objectForKey("life"))->intValue();
	maxWave = dynamic_cast<__String*>(data_tempDic->objectForKey("wave"))->intValue();
	//???????????
	auto monsters_array = dynamic_cast<__Array*>(dataDic->objectForKey("monsters"));

	for (int i = 0; i < monsters_array->count(); i++)
	{
		auto monster_array = dynamic_cast<__Array*>(monsters_array->getObjectAtIndex(i));
		std::vector<Vector<GroupMonster*>> thisTimeMonster;
		for (int j = 0; j < monster_array->count(); j++)
		{
			auto tempArray = dynamic_cast<__Array*>(monster_array->getObjectAtIndex(j));
			Vector<GroupMonster*> monsterVector;
			for (int k = 0; k < tempArray->count(); k++)
			{
				auto tempDic = dynamic_cast<__Dictionary*>(tempArray->getObjectAtIndex(k));
				monsterVector.pushBack(GroupMonster::initGroupEnemy(
					dynamic_cast<__String*>(tempDic->objectForKey("type"))->intValue(),
					dynamic_cast<__String*>(tempDic->objectForKey("road"))->intValue(),
					dynamic_cast<__String*>(tempDic->objectForKey("path"))->intValue()));
			}
			thisTimeMonster.push_back(monsterVector);
			monsterVector.clear();
		}
		waveVector.push_back(thisTimeMonster);
		thisTimeMonster.clear();
	}
}

void BaseMap::setMapPosition()
{
	Point location = Point();
	auto mapSize = mapSprite->getBoundingBox().size;
	location.x = winSize.width / 2 - mapSize.width / 2;
	location.y = winSize.height / 2 - mapSize.height / 2;
	location.x = MIN(location.x,0);
	location.x = MAX(location.x, -mapSize.width + winSize.width);
	location.y = MIN(location.y,0);
	location.y = MAX(location.y, -mapSize.height + winSize.height);
	this->setPosition(location);
}

void BaseMap::update(float dt)
{
	updateGoldAndLife();
#if ENABLE_DEV_TOOLKIT
    if (DevToolkitState::getInstance()->getBattle().freezeEnemies)
    {
        auto monstersVector = GameManager::getInstance()->monsterVector;
        for (int i = 0; i < monstersVector.size(); ++i)
        {
            auto monster = monstersVector.at(i);
            if (monster != nullptr)
            {
                monster->frozen();
            }
        }
    }
#endif
	if (isStart && isEnd && GameManager::getInstance()->monsterVector.size() == 0)
	{
		isStart = false;
		isEnd = false;
		victory();
	}
}

void BaseMap::updateGoldAndLife()
{
#if ENABLE_DEV_TOOLKIT
    if (DevToolkitState::getInstance()->getBattle().infiniteBaseHP && GameManager::getInstance()->LIFE < maxLife)
    {
        GameManager::getInstance()->LIFE = maxLife;
    }
#endif
	if (GameManager::getInstance()->LIFE > 0)
	{
		playerState->setGold(GameManager::getInstance()->MONEY);
		playerState->setLife(GameManager::getInstance()->LIFE);
	}
	else if (isStart)
	{
		isStart = false;
		playerState->setLife(0);
		unscheduleAllCallbacks();
		for (int i = 0; i < waveFlags.size(); i++)
		{
			waveFlags.at(i)->stopRespiration();
		}
		auto failure = Failure::create();
		mTouchLayer->removeAllChildren();
		failure->level = getLevel();
		failure->difficulty = difficulty;
		playerState->addChild(failure, 99);
	}
}

void BaseMap::onExitTransitionDidStart()
{
	GameManager::eraseAll();
	this->unscheduleAllCallbacks();
#if ENABLE_DEV_TOOLKIT
    DebugMenuManager::getInstance()->onBattleFinished();
#endif
}

void BaseMap::initTouchLayer()
{
	//???????????????????
	mTouchLayer = TouchLayer::create();
	mTouchLayer->setContentSize(mapSprite->getContentSize());
	mTouchLayer->setAnchorPoint(Point(0, 0));
	mTouchLayer->setPosition(Point(0, 0));
	addChild(mTouchLayer, 99);
}

void BaseMap::bindPlayerStateMenu(PlayerStateMenu* playerState)
{
	this->playerState = playerState;
	this->playerState->mTouchLayer = this->mTouchLayer;
}

void BaseMap::addWaves(float dt)
{
    (void)dt;
    const int availableWaves = static_cast<int>(waveVector.size());
    const int cappedMaxWave = std::min(maxWave, availableWaves);
    if (cappedMaxWave <= 0)
    {
        return;
    }

	bool newWave = false;
	for (int i = 0; i < waveFlags.size(); i++)
	{
		if (waveFlags.at(i)->getWavePercentage() == 100.0f)
		{
			newWave = true;
			break;
		}
	}
#if ENABLE_DEV_TOOLKIT
    if (DevToolkitState::getInstance()->getBattle().autoStartWaves)
    {
        newWave = true;
    }
#endif
	if (newWave && wave < cappedMaxWave)
	{
		isStart = true;
		SoundManager::playIncomingWave();
		wave ++;
		for (int i = 0; i < waveFlags.size(); i++)
		{
			waveFlags.at(i)->setWavePercentage(0.0f);
		}
		playerState->setWave(wave + 1, cappedMaxWave);
		waveEvent();
	}
}

//void BaseMap::addWaves(float dt)
//{ 
//	for(int i = 0;i<waveFlags.size();i++){
//		if(waveFlags.at(i)->getWavePercentage() == 100.0f){
//			if(wave<maxWave)
//			{
//				isStart = true;
//				SoundManager::playIncomingWave();
//				wave ++;
//				for(int i = 0;i<waveFlags.size();i++){
//					waveFlags.at(i)->setWavePercentage(0.0f);
//				}
//				playerState->setWave(wave+1,maxWave);
//				waveEvent();
//			}
//			break;
//		}
//	}
//}

void BaseMap::waveEvent()
{
    if (wave < 0 || wave >= static_cast<int>(waveVector.size()))
    {
        return;
    }
	schedule(schedule_selector(BaseMap::addMonsters), 1.0f, waveVector.at(wave).size(), 0);
}

void BaseMap::initMap()
{
	isStart = false;
	isEnd = false;
	GameManager::getInstance()->LEVEL = level;
	this->difficulty = difficulty;
	mapSprite = Sprite::createWithSpriteFrameName(__String::createWithFormat("Stage_%d.png", level + 1)->getCString());
	mapSprite->setAnchorPoint(Point(0, 0));
	mapSprite->setPosition(Point(0, 0));
	addChild(mapSprite);

	loadAndSetLevelData();
	loadPathFromPlist();

	addOrnament();

	wave = -1;
	time = 0;

	addTerrains();
	initTouchLayer();
	setMapPosition();
}

void BaseMap::victory()
{
	//???????
	auto instance = GameManager::getInstance();
	auto dataInstance = UserDefault::getInstance();
	unscheduleUpdate();
	unschedule(schedule_selector(BaseMap::addWaves));
	unschedule(schedule_selector(BaseMap::addMonsters));
    bool allowSync = instance->isProgressionSyncAllowed();

    // Always unlock next challenge on victory, regardless of cheat usage.
    int oldNewDown = dataInstance->getIntegerForKey(instance->LEVELX_NEWDOWN, 0);
    int nextUnlock = std::max(oldNewDown, getLevel() + 1);
    dataInstance->setIntegerForKey(instance->LEVELX_NEWDOWN, nextUnlock);
    int oldDownCount = dataInstance->getIntegerForKey(instance->SLOTX_DOWNCOUNT, 0);
    dataInstance->setIntegerForKey(instance->SLOTX_DOWNCOUNT, std::max(oldDownCount, nextUnlock));

    if (allowSync)
    {
        //?????????????0??????????????
        if (UserDefault::getInstance()->getIntegerForKey(
            __String::createWithFormat(GameManager::getInstance()->LEVELX_STARNUM, getLevel())->getCString(), 0) == 0)
        {
            UserDefault::getInstance()->setIntegerForKey(GameManager::getInstance()->LEVELX_NEWDOWN, nextUnlock);
        }
    }
	//?????????????
	int gotStar = 0;
	switch (difficulty)
	{
	case(0):
		if (GameManager::getInstance()->LIFE >= 18)
		{
			gotStar = 3;
		}
		else if (GameManager::getInstance()->LIFE > 10)
		{
			gotStar = 2;
		}
		else
		{
			gotStar = 1;
		}
		break;
	case(1):
		gotStar = 4;
		break;
	case(2):
		gotStar = 5;
		break;
	}
    int gem = 0;
    if (allowSync)
    {
        //????????????????????????????
        int oldStar = dataInstance->getIntegerForKey(
            __String::createWithFormat(instance->LEVELX_STARNUM, getLevel())->getCString(), 0);
        if (gotStar > oldStar)
        {
            //?????????
            int starCount = dataInstance->getIntegerForKey(instance->SLOTX_STAR);
            //????????????
            dataInstance->setIntegerForKey(instance->SLOTX_STAR, starCount + gotStar - oldStar);
            //????????????
            dataInstance->setIntegerForKey(__String::createWithFormat(instance->LEVELX_STARNUM, getLevel())->getCString(),
                                           gotStar);
            //??????????????
            dataInstance->setIntegerForKey(instance->SLOTX_STARLEFT,
                                           dataInstance->getIntegerForKey(instance->SLOTX_STARLEFT) + gotStar - oldStar);
        }
        //??????????????
        gem = gotStar * 10 * (level + 1) / 2;
        int oldGem = dataInstance->getIntegerForKey(instance->SLOTX_GEM);
        dataInstance->setIntegerForKey(instance->SLOTX_GEM, gem + oldGem);
    }
	//???????????????????????
	auto victory = Victory::createVictory(gotStar, gem);
	mTouchLayer->removeAllChildren();
	victory->level = getLevel();
	victory->difficult = difficulty;
	playerState->addChild(victory, 999);
}

void BaseMap::devStartNextWave()
{
    const int availableWaves = static_cast<int>(waveVector.size());
    const int cappedMaxWave = std::min(maxWave, availableWaves);
    if (wave < cappedMaxWave - 1)
    {
        for (int i = 0; i < waveFlags.size(); ++i)
        {
            waveFlags.at(i)->setWavePercentage(100.0f);
        }
        addWaves(0.0f);
    }
}

void BaseMap::devSpawnTestEnemies(int count)
{
    if (path.empty() || path.at(0).empty())
    {
        return;
    }
    auto points = path.at(0).at(0);
    for (int i = 0; i < count; ++i)
    {
        auto thug = Thug::createMonster(points);
        addChild(thug);
        GameManager::getInstance()->monsterVector.pushBack(thug);
    }
}

void BaseMap::devClearCurrentWave()
{
    auto monstersVector = GameManager::getInstance()->monsterVector;
    for (int i = 0; i < monstersVector.size(); ++i)
    {
        auto monster = monstersVector.at(i);
        if (monster != nullptr)
        {
            monster->explosion();
        }
    }
}

void BaseMap::addMonsters(float dt)
{
    (void)dt;
    const int availableWaves = static_cast<int>(waveVector.size());
    const int cappedMaxWave = std::min(maxWave, availableWaves);
    if (wave < 0 || wave >= availableWaves)
    {
        isEnd = true;
        unschedule(schedule_selector(BaseMap::addMonsters));
        return;
    }

	//waveVector.size?????????
	//waveVector.at()?????wave????size????????
	//waveVector.at().at()?????0.5s??????????????,.size????????
	if (time < waveVector.at(wave).size())
	{
		for (int i = 0; i < waveVector.at(wave).at(time).size(); i++)
		{
			auto monsterData = waveVector.at(wave).at(time).at(i);
			switch (monsterData->getType())
			{
			case(0):
				{
					auto thug = Thug::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					addChild(thug);
					GameManager::getInstance()->monsterVector.pushBack(thug);
				}
				break;
			case(1):
				{
					auto raider = Raider::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					addChild(raider);
					GameManager::getInstance()->monsterVector.pushBack(raider);
				}
				break;
			case(2):
				{
					auto wolf = Wolf::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(wolf);
					addChild(wolf);
				}
				break;
			case(3):
				{
					auto Immortal = Immortal::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(Immortal);
					addChild(Immortal);
				}
				break;
			case(4):
				{
					auto fallen = Fallen::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(fallen);
					addChild(fallen);
				}
				break;
			case(5):
				{
					auto waspHornet = WaspHornet::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(waspHornet);
					addChild(waspHornet);
				}
				break;
			case(6):
				{
					auto waspQueen = WaspQueen::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(waspQueen);
					addChild(waspQueen);
				}
				break;
			case(7):
				{
					auto scorpion = Scorpion::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(scorpion);
					addChild(scorpion);
				}
				break;
			case(8):
				{
					auto tremor = Tremor::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(tremor);
					addChild(tremor);
				}
				break;
			case(9):
				{
					auto munra = Munra::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(munra);
					addChild(munra);
				}
				break;
			case(10):
				{
					auto executioner = Executioner::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(executioner);
					addChild(executioner);
				}
				break;
			case(11):
				{
					auto canibal = Canibal::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(canibal);
					addChild(canibal);
				}
				break;
			case(12):
				{
					auto gorilla = Gorilla::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(gorilla);
					addChild(gorilla);
				}
				break;
			case(13):
				{
					auto hunter = Hunter::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(hunter);
					addChild(hunter);
				}
				break;
			case(14):
				{
					auto priest = Priest::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(priest);
					addChild(priest);
				}
				break;
			case(15):
				{
					auto shaman = Shaman::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(shaman);
					addChild(shaman);
				}
				break;
			case(16):
				{
					auto shield = Shield::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(shield);
					addChild(shield);
				}
				break;
			case(17):
				{
					auto wingRider = WingRider::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(wingRider);
					addChild(wingRider);
				}
				break;
			case(18):
				{
					auto blazefang = Blazefang::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(blazefang);
					addChild(blazefang);
				}
				break;
			case(19):
				{
					auto broodguard = Broodguard::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(broodguard);
					addChild(broodguard);
				}
				break;
			case(20):
				{
					auto elite = Elite::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(elite);
					addChild(elite);
				}
				break;
			case(21):
				{
					auto myrmidon = Myrmidon::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(myrmidon);
					addChild(myrmidon);
				}
				break;
			case(22):
				{
					auto nightscale = Nightscale::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(nightscale);
					addChild(nightscale);
				}
				break;
			case(23):
				{
					auto quetzal = Quetzal::createMonster(path.at(monsterData->getRoad()).at(monsterData->getPath()));
					GameManager::getInstance()->monsterVector.pushBack(quetzal);
					addChild(quetzal);
				}
				break;
			case(100):
				{
					auto Boss_Efreeti = Boss_Efreeti::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()), path);
					GameManager::getInstance()->monsterVector.pushBack(Boss_Efreeti);
					addChild(Boss_Efreeti);
				}
				break;
			case(101):
				{
					auto Boss_Canibal = Boss_Canibal::createMonster(
						path.at(monsterData->getRoad()).at(monsterData->getPath()), path);
					GameManager::getInstance()->monsterVector.pushBack(Boss_Canibal);
					addChild(Boss_Canibal);
				}
				break;
			default:
				break;
			}
		}
		time ++;
	}
	else
	{
		time = 0;
		if (wave != cappedMaxWave - 1)
			//15??????WaveProgressBar
		{
			SoundManager::playNextWaveReady();
			scheduleOnce(schedule_selector(BaseMap::showWaveProgressBars), 15.0f);
		}
		else
		{
			isEnd = true;
		}
	}
}
