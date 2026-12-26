#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <algorithm>
#include <filesystem>
#include <string>
#include <vector>
 
using namespace geode::prelude;
 
// Шлях із налаштувань як UTF-8 (щоб працювали папки з кирилицею)
static std::string settingPath(char const* key) {
    return Mod::get()->getSettingValue<asp::fs::Path>(key).string();
}
 
static std::filesystem::path toFsPath(std::string const& s) {
    return std::filesystem::path(std::u8string(s.begin(), s.end()));
}
 
static std::string toUtf8(std::filesystem::path const& p) {
    auto s = p.u8string();
    return std::string(s.begin(), s.end());
}
 
// Усі PNG з папки, по порядку номерів
static std::vector<std::string> findFrames() {
    std::vector<std::string> files;
    auto folder = settingPath("frames");
    if (folder.empty()) return files;
 
    std::error_code ec;
    std::filesystem::directory_iterator it(toFsPath(folder), ec), end;
    for (; !ec && it != end; it.increment(ec)) {
        auto ext = toUtf8(it->path().extension());
        if (ext == ".png" || ext == ".PNG") files.push_back(toUtf8(it->path()));
    }
 
    // коротші назви першими: frame2 перед frame10
    std::sort(files.begin(), files.end(), [](auto const& a, auto const& b) {
        return a.size() != b.size() ? a.size() < b.size() : a < b;
    });
    if (files.size() > 120) files.resize(120);
    return files;
}
 
class $modify(MyGameManager, GameManager) {
    std::string getMenuMusicFile() {
        auto music = settingPath("music");
        std::error_code ec;
        if (!music.empty() && std::filesystem::is_regular_file(toFsPath(music), ec)) {
            return music;
        }
        return GameManager::getMenuMusicFile();
    }
};
 
class $modify(MyMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
 
        this->addBackground();
 
        if (Mod::get()->getSettingValue<bool>("hide-logo")) {
            if (auto logo = this->getChildByID("main-title")) logo->setVisible(false);
        }
 
        // Кнопка налаштувань мода в правому верхньому куті
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto button = CCMenuItemExt::createSpriteExtraWithFrameName(
            "GJ_optionsBtn_001.png", 0.5f,
            [](auto) { openSettingsPopup(Mod::get()); }
        );
        auto menu = CCMenu::create();
        menu->setPosition(ccp(win.width - 25.f, win.height - 25.f));
        menu->addChild(button);
        this->addChild(menu, 10);
 
        return true;
    }
 
    void addBackground() {
        auto files = findFrames();
        if (files.empty()) {
            auto image = settingPath("background");
            if (!image.empty()) files.push_back(image);
        }
 
        auto frames = CCArray::create();
        CCTexture2D* first = nullptr;
        for (auto const& file : files) {
            auto texture = CCTextureCache::sharedTextureCache()->addImage(file.c_str(), false);
            if (!texture) continue;
            if (!first) first = texture;
            auto size = texture->getContentSize();
            frames->addObject(CCSpriteFrame::createWithTexture(
                texture, CCRect(0, 0, size.width, size.height)
            ));
        }
 
        // Нічого не вибрано: лишаємо звичайний фон
        if (!first) return;
 
        auto win = CCDirector::sharedDirector()->getWinSize();
        auto sprite = CCSprite::createWithTexture(first);
        auto size = sprite->getContentSize();
        sprite->setScale(std::max(win.width / size.width, win.height / size.height));
        sprite->setPosition(ccp(win.width / 2, win.height / 2));
 
        if (auto game = this->getChildByID("main-menu-bg")) game->setVisible(false);
        this->addChild(sprite, -10);
 
        auto dim = static_cast<GLubyte>(Mod::get()->getSettingValue<int64_t>("dim"));
        this->addChild(CCLayerColor::create(ccc4(0, 0, 0, dim)), -9);
 
        if (frames->count() > 1) {
            auto fps = Mod::get()->getSettingValue<int64_t>("fps");
            auto animation = CCAnimation::createWithSpriteFrames(frames, 1.f / fps);
            sprite->runAction(CCRepeatForever::create(CCAnimate::create(animation)));
        }
    }
};
 
