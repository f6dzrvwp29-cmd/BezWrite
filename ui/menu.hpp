#pragma once
#include "Overlay.hpp"
#include "imgui.h"
#include <filesystem>
#include <memory>
#include <string>
namespace velocity_ui {
class Menu {
public:
    explicit Menu(std::filesystem::path profiles={});
    ~Menu();
    void draw();
    bool selectProfile(const std::string& name);
    bool flushSettings();
    bezwrite::VisualSettings settings() const;
    bool open=true;
    ImTextureID blurTexture=0;
    std::string connectionStatus="Для подключения импортируйте профиль чтения игры";
    std::string profileName="Нет подтверждённого профиля";
    std::string pidText,baseText;
    bool importRequested=false,attachRequested=false,detachRequested=false;
    bool importModelRequested=false,clearModelRequested=false;
    std::shared_ptr<const bezwrite::Mesh> customModel;
    std::string modelName="Модель OBJ не загружена",modelStatus="Импортируйте статическую модель OBJ с осью высоты Y";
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
