void Menu::Impl::session(Menu& host) {
    const bool en=host.language==1;
    BeginChild("connection",{bodyW,bodyH},BezGUI::ChildFlagsAlwaysUseWindowPadding);
    TextUnformatted("BezWrite");
    SameLine();TextDisabled(en?"External HUD":"Внешний HUD");
    Separator();
    TextWrapped("%s",host.profileName.c_str());
    TextWrapped("%s",host.connectionStatus.c_str());
    TextDisabled("%s",host.dataStatus.c_str());
    char pid[24]{},base[24]{};
    std::snprintf(pid,sizeof pid,"%s",host.pidText.c_str());
    std::snprintf(base,sizeof base,"%s",host.baseText.c_str());
    SetNextItemWidth(220);
    if(InputText("PID",pid,sizeof pid,BezGUI::InputTextFlagsCharsDecimal))host.pidText=pid;
    SetNextItemWidth(220);
    if(InputText(en?"Module base (hex)":"База модуля (hex)",base,sizeof base,BezGUI::InputTextFlagsCharsHexadecimal))host.baseText=base;
    if(Button(en?"Import":"Импорт"))host.importRequested=true;
    SameLine();if(Button(en?"Connect":"Подключить"))host.attachRequested=true;
    SameLine();if(Button(en?"Disconnect":"Отключить"))host.detachRequested=true;
    SameLine();if(Button("Unload"))host.unloadRequested=true;
    if(Button(en?"Check UUID":"Проверить UUID"))host.inspectRequested=true;
    if(!host.observedUuid.empty()) {
        TextWrapped("UUID: %s",host.observedUuid.c_str());
        if(Button(en?"Use UUID":"Применить UUID"))host.pinRequested=true;
    }
    Separator();
    TextDisabled("%s",en?"Read-only HUD: game memory is not modified.":"Только чтение: память игры не изменяется.");
    EndChild();
}
