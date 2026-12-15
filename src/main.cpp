#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/binding/LevelEditorLayer.hpp>
#include <Geode/binding/UndoObject.hpp>
#include <fmt/format.h>
#include <cmath>
#include <set>
#include <tuple>
#include <vector>
#include <string>
#include <utility>

using namespace geode::prelude;
namespace {
using Cell = std::pair<int,int>;
constexpr Cell steps[] = {{1,0},{0,1},{-1,0},{0,-1}};
constexpr char const* styles[] = {"Neon Cyber", "Glow Minimal", "Retro Grid"};
struct Ink { int channel; char const* name; };
constexpr Ink inks[] = {{1005,"Player 1"},{1006,"Player 2"},{1010,"Black"},{1,"Channel 1"},{2,"Channel 2"}};

std::string decorate(int style, int primary, int secondary) {
    auto level = LevelEditorLayer::get();
    if (!level || !level->m_objects) return "Editor unavailable.";
    std::set<Cell> cells;
    std::set<std::tuple<int,int,int>> occupied;
    std::set<int> layers;
    for (auto obj : CCArrayExt<GameObject*>(level->m_objects)) {
        layers.insert(obj->m_editorLayer);
        layers.insert(obj->m_editorLayer2);
        auto p = obj->getPosition();
        if (!std::isfinite(p.x) || !std::isfinite(p.y) ||
            std::abs(p.x)>10000000 || std::abs(p.y)>10000000) continue;
        int x = static_cast<int>(std::round(p.x));
        int y = static_cast<int>(std::round(p.y));
        if (std::abs(p.x-x)>.01f || std::abs(p.y-y)>.01f) continue;
        occupied.emplace(obj->m_objectID,x,y);
        // Restrict the footprint to known full squares, not slopes or half blocks.
        if (obj->m_objectID != 1 || obj->m_objectType != GameObjectType::Solid ||
            obj->m_isPassable || obj->m_isNoTouch || (x-15)%30 || (y-15)%30 ||
            std::abs(obj->m_customScaleX-1.f)>.001f ||
            std::abs(obj->m_customScaleY-1.f)>.001f ||
            std::abs(std::remainder(obj->getRotation(),90.f))>.01f) continue;
        cells.emplace((x-15)/30,(y-15)/30);
    }
    if (cells.empty()) return "No standard grid blocks (ID 1).";
    int layer = 1;
    while (layer<=999 && layers.contains(layer)) ++layer;
    if (layer>999) return "No empty layer in 1-999.";
    std::string data;
    int count = 0;
    auto emit = [&](int id,int x,int y,double w,double h,int color,int angle,int z) {
        if (count>10000 || !occupied.emplace(id,x,y).second) return;
        ++count;
        data += fmt::format("1,{},2,{},3,{},6,{},20,{},21,{},24,5,25,{},128,{:.3f},129,{:.3f},135,1;",
                            id,x,y,angle,layer,color,z,w,h);
    };
    auto remaining = cells;
    while (!remaining.empty()) {
        std::vector<Cell> group{*remaining.begin()};
        remaining.erase(group.front());
        int left = group.front().first;
        for (size_t i=0;i<group.size();++i) {
            auto [x,y] = group[i];
            for (auto [dx,dy] : steps) {
                Cell next{x+dx,y+dy};
                if (remaining.erase(next)) group.push_back(next);
            }
        }
        for (auto [a,b] : group) {
            int x=30*a+15, y=30*b+15;
            bool edge[4]{};
            for (int i=0;i<4;++i) {
                auto [dx,dy]=steps[i];
                edge[i]=!cells.contains({a+dx,b+dy});
                if (edge[i]) {
                    double thin = style==1 ? .05 : .09;
                    emit(211,x+dx*13,y+dy*13,dx?thin:.90,dy?thin:.90,primary,0,3);
                }
            }
            if (style==0) {
                emit(211,x,y,.26,.26,secondary,45,2);
                if (edge[3] && (a-left)%3==0) emit(211,x,y-7,.11,.18,primary,0,2);
            } else if (style==2) {
                for (int dx : {-6,6}) for (int dy : {-6,6})
                    emit(211,x+dx,y+dy,.32,.32,dx==dy?primary:secondary,0,2);
            }
            if (style!=2) for (int i=0;i<4;++i) {
                int j=(i+1)%4;
                if (edge[i] && edge[j]) {
                    int cx=x+11*(steps[i].first+steps[j].first);
                    int cy=y+11*(steps[i].second+steps[j].second);
                    emit(504,cx,cy,.24,.24,secondary,0,1);
                }
            }
            if (count>10000) return "Over 10,000 pieces. Nothing added.";
        }
    }
    if (!count) return "No new pieces needed.";
    // Suppress automatic undo; register only the actual returned objects.
    auto made=level->createObjectsFromString(data,true,false);
    if (!made || !made->count()) return "No pieces created. Check level limit.";
    for (auto obj : CCArrayExt<GameObject*>(made)) obj->m_isNoTouch=true;
    level->addToUndoList(UndoObject::createWithArray(made,UndoCommand::Paste),false);
    level->updateObjectColors(made);
    return fmt::format("Added {}/{} on layer {}. Undo once to revert.",made->count(),count,layer);
}

class BloomPopup final : public geode::Popup {
    int style=0, primary=0, secondary=1;
    CCLabelBMFont* labels[3]{};
    CCLabelBMFont* status=nullptr;
    void refresh() {
        labels[0]->setString(styles[style]);
        labels[1]->setString(inks[primary].name);
        labels[2]->setString(inks[secondary].name);
    }
    void cycle(CCObject* sender) {
        int tag=static_cast<CCNode*>(sender)->getTag();
        if (tag==0) style=(style+1)%3;
        else if (tag==1) primary=(primary+1)%5;
        else secondary=(secondary+1)%5;
        refresh();
    }
    void apply(CCObject*) {
        auto result=decorate(style,inks[primary].channel,inks[secondary].channel);
        status->setString(result.c_str());
        status->setScale(.48f);
        if (status->getContentSize().width*.48f>320) status->setScale(320.f/status->getContentSize().width);
    }
    bool setupPanel() {
        if (!Popup::init(350.f,235.f)) return false;
        setTitle("EdgeBloom Auto Deco");
        char const* names[]={"Style","Primary","Secondary"};
        for (int i=0;i<3;++i) {
            float y=173.f-i*36.f;
            auto spr=ButtonSprite::create(names[i]);
            spr->setScale(.65f);
            auto item=CCMenuItemSpriteExtra::create(spr,this,menu_selector(BloomPopup::cycle));
            item->setPosition({85.f,y});
            item->setTag(i);
            m_buttonMenu->addChild(item);
            labels[i]=CCLabelBMFont::create("-","bigFont.fnt");
            labels[i]->setScale(.48f);
            labels[i]->setPosition({237.f,y});
            m_mainLayer->addChild(labels[i]);
        }
        refresh();
        auto spr=ButtonSprite::create("Decorate Level");
        spr->setScale(.8f);
        auto go=CCMenuItemSpriteExtra::create(spr,this,menu_selector(BloomPopup::apply));
        go->setPosition({175.f,56.f});
        m_buttonMenu->addChild(go);
        status=CCLabelBMFont::create("Tap a setting to cycle. Uses existing colors.","chatFont.fnt");
        status->setScale(.55f);
        status->setPosition({175.f,21.f});
        m_mainLayer->addChild(status);
        return true;
    }
public:
    static BloomPopup* create() {
        auto panel=new BloomPopup();
        if (panel->setupPanel()) {
            panel->autorelease();
            return panel;
        }
        delete panel;
        return nullptr;
    }
};
}

class $modify(BloomEditor, EditorUI) {
    bool init(LevelEditorLayer* level) {
        if (!EditorUI::init(level)) return false;
        auto menu=CCMenu::create();
        menu->setID("edgebloom-menu");
        auto size=CCDirector::sharedDirector()->getWinSize();
        menu->setPosition({size.width*.5f,size.height-48.f});
        auto spr=ButtonSprite::create("Deco");
        spr->setScale(.55f);
        auto item=CCMenuItemSpriteExtra::create(spr,this,menu_selector(BloomEditor::openBloom));
        menu->addChild(item);
        addChild(menu,100);
        return true;
    }
    void openBloom(CCObject*) {
        if (auto panel=BloomPopup::create()) panel->show();
    }
};
