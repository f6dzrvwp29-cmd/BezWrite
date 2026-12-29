namespace {
bool acceptKeys(){return !GetIO().WantTextInput&&!GetIO().KeyCtrl&&!IsPopupOpen(nullptr,BezGUI::PopupFlagsAnyPopup);}
}
BezGUI::U32 Menu::Impl::color(const string& id)const {
    auto it=current.values.find(id);return it==current.values.end()?colors.accent:ColorConvertFloat4ToU32({it->second.color[0],it->second.color[1],it->second.color[2],it->second.color[3]});
}
bool Menu::Impl::checked(const Value& v)const {
    if(v.mode&&v.key!=BezGUI::KeyNone&&acceptKeys()&&IsKeyDown(v.key))return v.mode==1;
    return v.n!=0;
}
void Menu::Impl::updateBinds() {
    if(!acceptKeys()||!listening.empty())return;
    for(auto& [id,v]:current.values)
        if(v.key!=BezGUI::KeyNone&&!v.mode&&IsKeyPressed(v.key,false))v.n=!v.n;
}
void Menu::Impl::hud(const Menu& host) {
    if(!host.settings().watermark)return;
    const bool en=host.language==1;
    auto* dl=GetForegroundDrawList();
    const char* connection=host.connected?(en?"Connected; module UUID checked":"Подключено; UUID модуля проверен"):(en?"No confirmed connection":"Нет подтверждённого подключения");
    string profile=(en?"Profile: ":"Профиль: ")+(selected.empty()?(en?string("current settings"):string("текущие настройки")):selected);
    float panelWidth=std::max({320.f,CalcTextSize(connection).x+44,CalcTextSize(profile.c_str()).x+28});
    panelWidth=std::min(panelWidth,std::max(120.f,GetIO().DisplaySize.x-20));
    watermarkWidth=panelWidth;
    dl->AddRectFilled({13,12},{panelWidth+13,93},IM_COL32(0,0,0,55),11);
    dl->AddRectFilled({10,8},{panelWidth+10,89},alpha(colors.elevated,235),10);
    dl->AddRect({10,8},{panelWidth+10,89},alpha(colors.accent,65),10);
    dl->AddRectFilled({10,23},{13,73},colors.accent,1.5f);
    dl->PushClipRect({18,9},{panelWidth+3,88},true);
    dl->AddText({24,17},colors.accent,en?"BezWrite | Read-only":"BezWrite | Только чтение");
    dl->AddCircleFilled({27,45},3,host.connected?IM_COL32(122,224,181,255):IM_COL32(255,191,112,255));
    dl->AddText({38,37},colors.text,connection);
    dl->AddText({24,62},alpha(colors.text,170),profile.c_str());
    dl->PopClipRect();
}

