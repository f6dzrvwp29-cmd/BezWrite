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
    const auto cfg=host.settings();
    if(!cfg.watermark&&!cfg.fpsWidget&&!cfg.clockWidget)return;
    const bool en=host.language==1;
    auto* dl=GetForegroundDrawList();
    vector<string> parts;
    if(cfg.watermark)parts.push_back("BezWrite");
    if(cfg.fpsWidget) {
        const float fps=std::max(0.f,GetIO().Framerate);
        char buf[32];std::snprintf(buf,sizeof buf,"%.0f FPS",fps);
        parts.emplace_back(buf);
    }
    if(cfg.clockWidget) {
        std::time_t now=std::time(nullptr);std::tm tm{};
        localtime_r(&now,&tm);
        char buf[16];std::snprintf(buf,sizeof buf,"%02d:%02d:%02d",tm.tm_hour,tm.tm_min,tm.tm_sec);
        parts.emplace_back(buf);
    }
    if(cfg.compactWidgets) {
        string line;
        for(size_t i=0;i<parts.size();++i){if(i)line+="  |  ";line+=parts[i];}
        if(cfg.watermark&&!selected.empty())line+="  |  "+selected;
        const float textW=CalcTextSize(line.c_str()).x;
        const float panelW=std::min(std::max(96.f,textW+28.f),std::max(96.f,GetIO().DisplaySize.x-24.f));
        watermarkWidth=panelW;
        const float x=14.f,y=10.f,h=30.f;
        dl->AddRectFilled({x+2,y+3},{x+panelW+2,y+h+3},IM_COL32(0,0,0,60),10);
        dl->AddRectFilled({x,y},{x+panelW,y+h},alpha(colors.elevated,230),10);
        dl->AddRect({x,y},{x+panelW,y+h},alpha(colors.accent,75),10);
        dl->AddCircleFilled({x+11,y+h*.5f},3.f,host.connected?IM_COL32(122,224,181,255):colors.accent);
        dl->PushClipRect({x+18,y+2},{x+panelW-6,y+h-2},true);
        dl->AddText({x+20,y+7},colors.text,line.c_str());
        dl->PopClipRect();
        return;
    }
    const char* connection=host.connected?(en?"Connected":"Подключено"):(en?"Waiting":"Ожидание");
    string info;
    if(cfg.fpsWidget) {
        char buf[32];std::snprintf(buf,sizeof buf,"%.0f FPS",std::max(0.f,GetIO().Framerate));
        info=buf;
    }
    if(cfg.clockWidget) {
        std::time_t now=std::time(nullptr);std::tm tm{};
        localtime_r(&now,&tm);
        char buf[16];std::snprintf(buf,sizeof buf,"%02d:%02d:%02d",tm.tm_hour,tm.tm_min,tm.tm_sec);
        if(!info.empty())info+="  ";info+=buf;
    }
    if(info.empty())info=(en?"Config: ":"Config: ")+(selected.empty()?string("Default"):selected);
    float panelWidth=std::max({185.f,CalcTextSize(connection).x+44,CalcTextSize(info.c_str()).x+28});
    panelWidth=std::min(panelWidth,std::max(120.f,GetIO().DisplaySize.x-20));
    watermarkWidth=panelWidth;
    dl->AddRectFilled({13,12},{panelWidth+13,85},IM_COL32(0,0,0,55),11);
    dl->AddRectFilled({10,8},{panelWidth+10,81},alpha(colors.elevated,235),10);
    dl->AddRect({10,8},{panelWidth+10,81},alpha(colors.accent,65),10);
    dl->AddRectFilled({10,21},{13,67},colors.accent,1.5f);
    dl->PushClipRect({18,9},{panelWidth+3,80},true);
    dl->AddText({24,15},colors.accent,"BezWrite");
    dl->AddCircleFilled({27,41},3,host.connected?IM_COL32(122,224,181,255):IM_COL32(255,191,112,255));
    dl->AddText({38,34},colors.text,connection);
    dl->AddText({24,56},alpha(colors.text,180),info.c_str());
    dl->PopClipRect();
}

