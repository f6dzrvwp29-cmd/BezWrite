#pragma once
#include "Overlay.hpp"
#include "BezGUI.hpp"
#include <filesystem>
#include <memory>
#include <string>
namespace velocity_ui {
class Menu {
public:
    explicit Menu(std::filesystem::path profiles={});
    ~Menu();
    void draw();
    void drawHud();
    bool selectProfile(const std::string& name);
    bool flushSettings();
    bezwrite::VisualSettings settings() const;
    bool open=true;
    int accentPalette=1;
    int language=0;
    BezGUI::TextureID blurTexture=0;
    std::string connectionStatus="Для подключения импортируйте профиль чтения игры";
    std::string profileName="Нет подтверждённого профиля";
    std::string pidText,baseText;
    bool importRequested=false,attachRequested=false,detachRequested=false,unloadRequested=false;
    bool connected=false;
    bool inspectRequested=false,pinRequested=false;
    std::string observedUuid;
    std::string dataStatus="Нет свежих данных игры";
    bool binding()const;
    bool logoAt(float x,float y)const;
    bool watermarkAt(float x,float y)const;
private:
    struct Impl;
    std::unique_ptr<Impl> ui;
};
}

