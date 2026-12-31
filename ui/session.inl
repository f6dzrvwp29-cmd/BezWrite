void Menu::Impl::session(Menu& host) {
    const bool en=host.language==1;
    BeginChild("connection",{bodyW,bodyH},BezGUI::ChildFlagsAlwaysUseWindowPadding);
    TextUnformatted("BezWrite");TextUnformatted(en?"Read-only":"Только чтение");Separator();
    TextWrapped("%s",host.profileName.c_str());TextWrapped("%s",host.connectionStatus.c_str());
    TextWrapped("%s",host.dataStatus.c_str());
    char pid[24]{},base[24]{};
    std::snprintf(pid,sizeof pid,"%s",host.pidText.c_str());
    std::snprintf(base,sizeof base,"%s",host.baseText.c_str());
    SetNextItemWidth(250);
    if(InputText("PID",pid,sizeof pid,BezGUI::InputTextFlagsCharsDecimal))host.pidText=pid;
    SetNextItemWidth(250);
    if(InputText(en?"Module address (hex, empty = search)":"Адрес модуля (hex, пусто — поиск)",base,sizeof base,BezGUI::InputTextFlagsCharsHexadecimal))host.baseText=base;
    if(Button(en?"Import profile":"Импорт профиля"))host.importRequested=true;
    SameLine();if(Button(en?"Connect":"Подключить"))host.attachRequested=true;
    SameLine();if(Button(en?"Disconnect":"Отключить"))host.detachRequested=true;
    SameLine();if(Button("Unload"))host.unloadRequested=true;
    if(Button(en?"Read module UUID":"Прочитать UUID модуля"))host.inspectRequested=true;
    if(!host.observedUuid.empty()) {
        TextWrapped("Прочитанный UUID: %s",host.observedUuid.c_str());
        TextWrapped(en?"UUID identifies the module image. Game version and field layout still require separate validation.":"UUID определяет образ модуля. Версия игры и правильность полей проверяются отдельно.");
        if(Button(en?"Use UUID for this session":"Использовать UUID в этом сеансе"))host.pinRequested=true;
    }
    Separator();
    TextWrapped(en?"Memory access is requested from iOS. If the system denies it, no connection is made.":"Доступ к памяти запрашивается у iOS. Если система его не разрешает, подключение не выполняется.");
    TextWrapped(en?"The game module displays the HUD inside the game. BezWrite opens its own menu.":"Игровой модуль показывает HUD внутри игры. Отдельное приложение BezWrite открывает собственное меню.");
    TextWrapped(en?"Read-only mode: game memory is not changed and no touches or input are sent to the game.":"Режим только чтения: память игры не изменяется, касания и нажатия в игру не отправляются.");
    EndChild();
}
