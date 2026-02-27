#include <Geode/modify/LevelEditorLayer.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>

using namespace geode::prelude;

class SettingsPopup : public geode::Popup {
protected:
	bool init() {
		if (!Popup::init(200, 120)) return false;
		
		this->setTitle("Settings");
		this->setID("build-helper-settings-popup");

		auto offSpr = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
		auto onSpr = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");

		auto toggleGroupsBtn = CCMenuItemToggler::create(offSpr, onSpr, this, menu_selector(SettingsPopup::onToggleGroups));
		auto toggleChannelsBtn = CCMenuItemToggler::create(offSpr, onSpr, this, menu_selector(SettingsPopup::onToggleChannels));

		toggleGroupsBtn->toggle(Mod::get()->getSavedValue<bool>("groups", true));
		toggleChannelsBtn->toggle(Mod::get()->getSavedValue<bool>("channels", false));
		toggleGroupsBtn->setScale(0.8f);
		toggleChannelsBtn->setScale(0.8f);

		auto toggleGroupsLabel = CCLabelBMFont::create("Groups", "bigFont.fnt");
		auto toggleChannelsLabel = CCLabelBMFont::create("Channels", "bigFont.fnt");
		toggleGroupsLabel->setScale(0.5f);
		toggleChannelsLabel->setScale(0.5f);

		toggleGroupsLabel->setAnchorPoint({0.f, 0.5f});
		toggleChannelsLabel->setAnchorPoint({0.f, 0.5f});

		toggleGroupsBtn->setPosition(-40, 5);
		toggleGroupsLabel->setPosition(-20, 5);
		toggleChannelsBtn->setPosition(-40, -25);
		toggleChannelsLabel->setPosition(-20, -25);

		auto menu = CCMenu::create();
		menu->setPosition(this->m_mainLayer->getContentSize() / 2);
		menu->addChild(toggleGroupsBtn);
		menu->addChild(toggleGroupsLabel);
		menu->addChild(toggleChannelsBtn);
		menu->addChild(toggleChannelsLabel);

		this->m_mainLayer->addChild(menu);

		return true;
	}

	void onToggleGroups(CCObject* sender) {
		Mod::get()->setSavedValue<bool>("groups", !static_cast<CCMenuItemToggler*>(sender)->isToggled());
		(void)Mod::get()->saveData();
	}

	void onToggleChannels(CCObject* sender) {
		Mod::get()->setSavedValue<bool>("channels", !static_cast<CCMenuItemToggler*>(sender)->isToggled());
		(void)Mod::get()->saveData();
	}

public:
	static SettingsPopup* create() {
		auto ret = new SettingsPopup();
		if (ret->init()) {
			ret->autorelease();
			return ret;
		}

		delete ret;
		return nullptr;
	}
};

class $modify(mEditorPauseLayer, EditorPauseLayer) {
	$override
	bool init(LevelEditorLayer* layer) {
		if (!EditorPauseLayer::init(layer)) return false;

		auto settingsSpr = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
		settingsSpr->setScale(0.4f);

		auto settingsBtn = CCMenuItemSpriteExtra::create(
			settingsSpr,
			this,
			menu_selector(mEditorPauseLayer::onClick)
		);		

		auto settingsMenu = CCMenu::create();
		settingsMenu->addChild(settingsBtn);
		settingsMenu->setID("build-helper-settings-menu");

		auto actionsMenu = this->getChildByID("actions-menu");
		auto buildHelperBtn = actionsMenu->getChildByID("build-helper-button");
		settingsBtn->setID("build-helper-settings-button");

		settingsMenu->setPosition(
			buildHelperBtn->getPositionX() + buildHelperBtn->getContentWidth() / 2,
			buildHelperBtn->getPositionY()
		);

		actionsMenu->addChild(settingsMenu);

		return true;
	}

	void onClick(CCObject* sender) {
		SettingsPopup::create()->show();
	}

	$override
	void onBuildHelper(CCObject* sender) {
		bool bhGroups = Mod::get()->getSavedValue<bool>("groups", true);
		bool bhChannels = Mod::get()->getSavedValue<bool>("channels", false);

		log::debug("Selected Order Channel: {}", this->m_editorLayer->getSelectedOrderChannel());

		if (bhGroups) {
			EditorPauseLayer::onBuildHelper(sender);
		}

		if (bhChannels) {
			this->buildHelperChannels();
		}
	}

	void buildHelperChannels() {
		auto editorUI = this->m_editorLayer->m_editorUI;
		auto selectedObjects = CCArray::create();
	
		if (editorUI->m_selectedObject) {
			selectedObjects->addObject(editorUI->m_selectedObject);
		} else {
			selectedObjects = editorUI->m_selectedObjects;
		}

		struct ChannelObjects {
			std::unordered_set<EffectGameObject*> effectObjects;
			std::unordered_set<RotateGameplayGameObject*> arrowTriggers;
		};
		auto channels = std::map<int, ChannelObjects>();

		for (auto object : CCArrayExt<GameObject*>(selectedObjects)) {
			if (object->m_classType == GameObjectClassType::Effect) {
				auto effectObject = static_cast<EffectGameObject*>(object);
				if (effectObject->m_isTrigger || effectObject->m_channelValue != 0) {
					channels[effectObject->m_channelValue].effectObjects.insert(effectObject);
				}
			}

			if (object->m_objectID == 2900) {
				auto arrowTrigger = static_cast<RotateGameplayGameObject*>(object);
				if (arrowTrigger->m_changeChannel) {
					channels[arrowTrigger->m_targetChannelID].arrowTriggers.insert(arrowTrigger);
				}
			}
		}

		bool first = true;
		for (const auto& [channel, objects] : channels) {
			int nextFree = this->m_editorLayer->getNextFreeOrderChannel(gd::unordered_set<int>{});
			if (first) {
				nextFree--;
				first = false;
			}

			for (auto effectObject : objects.effectObjects) {
				effectObject->m_channelValue = nextFree;
			}
			for (auto arrowTrigger : objects.arrowTriggers) {
				arrowTrigger->m_targetChannelID = nextFree;
			}
		}
	}
};
