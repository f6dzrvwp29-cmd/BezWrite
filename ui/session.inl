void Menu::Impl::session(Menu& host) {
    BeginChild("connection",{bodyW,bodyH},ImGuiChildFlags_AlwaysUseWindowPadding);
    TextUnformatted("BezWrite");TextUnformatted("Разработчик: @gotovoid");Separator();
    TextWrapped("%s",host.profileName.c_str());TextWrapped("%s",host.connectionStatus.c_str());
    TextWrapped("%s",host.dataStatus.c_str());
    char pid[24]{},base[24]{};
    std::snprintf(pid,sizeof pid,"%s",host.pidText.c_str());
    std::snprintf(base,sizeof base,"%s",host.baseText.c_str());
    SetNextItemWidth(250);
    if(InputText("PID",pid,sizeof pid,ImGuiInputTextFlags_CharsDecimal))host.pidText=pid;
    SetNextItemWidth(250);
    if(InputText("Адрес модуля (hex, пусто — поиск)",base,sizeof base,ImGuiInputTextFlags_CharsHexadecimal))host.baseText=base;
    if(Button("Импорт профиля"))host.importRequested=true;
    SameLine();if(Button("Подключить"))host.attachRequested=true;
    SameLine();if(Button("Отключить"))host.detachRequested=true;
    if(Button("Прочитать UUID модуля"))host.inspectRequested=true;
    if(!host.observedUuid.empty()) {
        TextWrapped("Прочитанный UUID: %s",host.observedUuid.c_str());
        TextWrapped("UUID определяет образ модуля. Версия игры и правильность полей проверяются отдельно.");
        if(Button("Использовать UUID в этом сеансе"))host.pinRequested=true;
    }
    Separator();
    TextWrapped("Доступ к памяти запрашивается у iOS. Если система его не разрешает, подключение не выполняется.");
    TextWrapped("Сейчас интерфейс отображается внутри BezWrite. Вывод поверх игры требует отдельного разрешённого системного окна.");
    TextWrapped("Режим только чтения: память игры не изменяется, касания и нажатия в игру не отправляются.");
    EndChild();
}
