#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <unordered_map>
#include <vector>
#include <cmath>
#include <random>

using namespace geode::prelude;

enum class DecorStyle {
    NeonGlow = 0,
    ModernClean = 1,
    CyberCore = 2
};

struct GridPos {
    int x;
    int y;
    bool operator==(const GridPos& other) const {
        return x == other.x && y == other.y;
    }
};

struct GridPosHash {
    std::size_t operator()(const GridPos& k) const {
        return std::hash<int>()(k.x) ^ (std::hash<int>()(k.y) << 1);
    }
};

class AutoDecorPopup : public geode::Popup {
protected:
    EditorUI* m_editorUI = nullptr;

    bool init(EditorUI* editor) {
        if (!Popup::init(260.f, 200.f)) return false;

        m_editorUI = editor;
        this->setTitle("Auto Decor AI");

        auto winSize = m_mainLayer->getContentSize();

        auto desc = CCLabelBMFont::create("Select AI Decoration Style:", "bigFont.fnt");
        desc->setScale(0.45f);
        desc->setPosition({winSize.width / 2, winSize.height - 55.f});
        m_mainLayer->addChild(desc);

        auto btnNeon = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Neon Glow", "goldFont.fnt", "GJ_button_01.png", 0.8f),
            this,
            menu_selector(AutoDecorPopup::onSelectNeon)
        );
        btnNeon->setPosition({0.f, 25.f});

        auto btnModern = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Modern Clean", "goldFont.fnt", "GJ_button_02.png", 0.8f),
            this,
            menu_selector(AutoDecorPopup::onSelectModern)
        );
        btnModern->setPosition({0.f, -20.f});

        auto btnCyber = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Cyber Core", "goldFont.fnt", "GJ_button_04.png", 0.8f),
            this,
            menu_selector(AutoDecorPopup::onSelectCyber)
        );
        btnCyber->setPosition({0.f, -65.f});

        auto menu = CCMenu::create();
        menu->setPosition({winSize.width / 2, winSize.height / 2});
        menu->addChild(btnNeon);
        menu->addChild(btnModern);
        menu->addChild(btnCyber);
        m_mainLayer->addChild(menu);

        return true;
    }

    void runAIDecorator(DecorStyle style) {
        if (!m_editorUI) return;

        auto selected = m_editorUI->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Auto Decor AI", "Please select blocks in the editor first!", "OK")->show();
            return;
        }

        std::unordered_map<GridPos, GameObject*, GridPosHash> gridMap;
        int minX = 999999, maxX = -999999, minY = 999999, maxY = -999999;

        for (auto* obj : CCArrayExt<GameObject*>(selected)) {
            auto pos = obj->getPosition();
            int gx = static_cast<int>(std::round((pos.x - 15.f) / 30.f));
            int gy = static_cast<int>(std::round((pos.y - 15.f) / 30.f));
            gridMap[{gx, gy}] = obj;

            minX = std::min(minX, gx);
            maxX = std::max(maxX, gx);
            minY = std::min(minY, gy);
            maxY = std::max(maxY, gy);
        }

        std::vector<GridPos> fillPositions;
        for (int x = minX + 1; x < maxX; ++x) {
            for (int y = minY + 1; y < maxY; ++y) {
                if (gridMap.find({x, y}) == gridMap.end()) {
                    bool hasLeft = false, hasRight = false, hasTop = false, hasBottom = false;
                    for (int lx = minX; lx < x; ++lx) if (gridMap.count({lx, y})) hasLeft = true;
                    for (int rx = x + 1; rx <= maxX; ++rx) if (gridMap.count({rx, y})) hasRight = true;
                    for (int by = minY; by < y; ++by) if (gridMap.count({x, by})) hasBottom = true;
                    for (int ty = y + 1; ty <= maxY; ++ty) if (gridMap.count({x, ty})) hasTop = true;

                    if (hasLeft && hasRight && hasTop && hasBottom) {
                        fillPositions.push_back({x, y});
                    }
                }
            }
        }

        int fillBlockID = 211;
        int edgeDecorID = 1715;
        int detailID = 915;

        if (style == DecorStyle::ModernClean) {
            fillBlockID = 211;
            edgeDecorID = 503;
        } else if (style == DecorStyle::CyberCore) {
            fillBlockID = 735;
            edgeDecorID = 1715;
            detailID = 468;
        }

        auto editorLayer = LevelEditorLayer::get();
        if (!editorLayer) return;

        std::mt19937 rng(42);
        std::uniform_int_distribution<int> chance(1, 100);

        for (const auto& cell : fillPositions) {
            CCPoint worldPos = {cell.x * 30.f + 15.f, cell.y * 30.f + 15.f};
            editorLayer->createObjectsFromSetup(
                fmt::format("1,{},2,{},3,{},21,1,24,-1;", fillBlockID, worldPos.x, worldPos.y)
            );

            if (style == DecorStyle::CyberCore && chance(rng) <= 35) {
                editorLayer->createObjectsFromSetup(
                    fmt::format("1,{},2,{},3,{},21,2,24,1;", detailID, worldPos.x, worldPos.y)
                );
            }
        }

        for (const auto& [cell, obj] : gridMap) {
            bool topEmpty = (gridMap.find({cell.x, cell.y + 1}) == gridMap.end());
            bool bottomEmpty = (gridMap.find({cell.x, cell.y - 1}) == gridMap.end());
            bool leftEmpty = (gridMap.find({cell.x - 1, cell.y}) == gridMap.end());
            bool rightEmpty = (gridMap.find({cell.x + 1, cell.y}) == gridMap.end());

            CCPoint worldPos = {cell.x * 30.f + 15.f, cell.y * 30.f + 15.f};

            if (topEmpty) {
                editorLayer->createObjectsFromSetup(
                    fmt::format("1,{},2,{},3,{},6,0,24,3;", edgeDecorID, worldPos.x, worldPos.y + 12.f)
                );
            }
            if (bottomEmpty) {
                editorLayer->createObjectsFromSetup(
                    fmt::format("1,{},2,{},3,{},6,180,24,3;", edgeDecorID, worldPos.x, worldPos.y - 12.f)
                );
            }
            if (leftEmpty) {
                editorLayer->createObjectsFromSetup(
                    fmt::format("1,{},2,{},3,{},6,270,24,3;", edgeDecorID, worldPos.x - 12.f, worldPos.y)
                );
            }
            if (rightEmpty) {
                editorLayer->createObjectsFromSetup(
                    fmt::format("1,{},2,{},3,{},6,90,24,3;", edgeDecorID, worldPos.x + 12.f, worldPos.y)
                );
            }
        }

        m_editorUI->updateButtons();
        this->onClose(nullptr);
        Notification::create("AI Decoration Applied!", NotificationIcon::Success)->show();
    }

    void onSelectNeon(CCObject*) { runAIDecorator(DecorStyle::NeonGlow); }
    void onSelectModern(CCObject*) { runAIDecorator(DecorStyle::ModernClean); }
    void onSelectCyber(CCObject*) { runAIDecorator(DecorStyle::CyberCore); }

public:
    static AutoDecorPopup* create(EditorUI* editor) {
        auto ret = new AutoDecorPopup();
        if (ret && ret->init(editor)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(MyEditorUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto btnSprite = ButtonSprite::create("AI Deco", "goldFont.fnt", "GJ_button_05.png", 0.6f);
        auto btn = CCMenuItemSpriteExtra::create(
            btnSprite,
            this,
            menu_selector(MyEditorUI::onOpenAutoDecor)
        );
        btn->setID("auto-decor-btn"_spr);

        if (auto menu = this->getChildByID("editor-buttons-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }

        return true;
    }

    void onOpenAutoDecor(CCObject*) {
        AutoDecorPopup::create(this)->show();
    }
};
