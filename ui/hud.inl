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
    if(!cfg.watermark&&!cfg.fpsWidget&&!cfg.clockWidget&&!cfg.pingWidget)return;
    const int themeIndex=std::clamp(host.accentPalette,0,int(std::size(themes))-1);
    colors=themes[themeIndex];
    auto* dl=GetForegroundDrawList();
    constexpr float kDeg=3.14159265f/180.f;
    const BezGUI::U32 colBg=alpha(colors.elevated,215);
    const BezGUI::U32 colBorder=alpha(colors.accent,95);
    const BezGUI::U32 colAccent=colors.accent;
    const BezGUI::U32 colText=colors.text;
    const BezGUI::U32 colSubBg=alpha(colors.dark,195);
    const BezGUI::U32 colSubBrd=alpha(colors.accent,55);

    const int fpsVal=std::clamp(int(std::lround(std::max(0.f,GetIO().Framerate))),0,999);
    const int msVal=fpsVal>0?std::clamp(int(std::lround(1000.f/float(fpsVal))),1,999):0;
    std::time_t now=std::time(nullptr);std::tm tm{};
    localtime_r(&now,&tm);
    char clockBuf[16];std::snprintf(clockBuf,sizeof clockBuf,"%02d:%02d",tm.tm_hour,tm.tm_min);

    const float barH=40.f;
    const float pad=10.f;
    const float itemGap=12.f;
    float barW=pad;
    bool any=false;
    auto addGap=[&]{if(any)barW+=itemGap;any=true;};
    if(cfg.watermark){addGap();barW+=10.f+CalcTextSize("BezWrite").x;}
    if(cfg.clockWidget){addGap();barW+=18.f+CalcTextSize(clockBuf).x;}
    if(cfg.fpsWidget){addGap();barW+=28.f+6.f+16.f;}
    if(cfg.pingWidget){addGap();barW+=28.f+6.f+14.f;}
    barW=std::min(std::max(barW+pad,72.f),std::max(72.f,GetIO().DisplaySize.x-24.f));
    watermarkWidth=barW;

    const BezGUI::Vec2 pos{14.f,10.f};
    const float yc=pos.y+barH*.5f;
    dl->AddRectFilled({pos.x+1.f,pos.y+2.f},{pos.x+barW+1.f,pos.y+barH+2.f},IM_COL32(0,0,0,70),20.f);
    dl->AddRectFilled(pos,{pos.x+barW,pos.y+barH},colBg,20.f);
    dl->AddRect(pos,{pos.x+barW,pos.y+barH},colBorder,20.f,0,1.2f);
    dl->PushClipRect({pos.x+1.f,pos.y+1.f},{pos.x+barW-1.f,pos.y+barH-1.f},true);

    float x=pad;
    bool drawn=false;
    auto stepGap=[&]{if(drawn)x+=itemGap;drawn=true;};

    if(cfg.watermark) {
        stepGap();
        dl->AddCircleFilled({pos.x+x+3.5f,yc},3.2f,colAccent);
        const BezGUI::Vec2 sz=CalcTextSize("BezWrite");
        dl->AddText({pos.x+x+10.f,yc-sz.y*.5f},colText,"BezWrite");
        x+=10.f+sz.x;
    }

    if(cfg.clockWidget) {
        stepGap();
        const BezGUI::Vec2 c{pos.x+x+7.f,yc};
        dl->AddCircle(c,6.f,colAccent,20,1.5f);
        dl->AddLine(c,{c.x,c.y-3.5f},colAccent,1.4f);
        dl->AddLine(c,{c.x+2.8f,c.y+1.2f},colAccent,1.4f);
        const BezGUI::Vec2 sz=CalcTextSize(clockBuf);
        dl->AddText({pos.x+x+18.f,yc-sz.y*.5f},colText,clockBuf);
        x+=18.f+sz.x;
    }

    if(cfg.fpsWidget) {
        stepGap();
        const BezGUI::Vec2 c{pos.x+x+14.f,yc};
        dl->AddCircleFilled(c,14.f,colSubBg);
        dl->AddCircle(c,14.f,colSubBrd,32,1.f);
        dl->AddCircle(c,14.8f,alpha(colAccent,65),32,1.4f);
        char fbuf[16];std::snprintf(fbuf,sizeof fbuf,"%d",fpsVal);
        const BezGUI::Vec2 sz=CalcTextSize(fbuf);
        dl->AddText({c.x-sz.x*.5f,c.y-sz.y*.5f},colText,fbuf);
        const float ratio=std::clamp(float(fpsVal)/120.f,0.12f,1.f);
        dl->PathArcTo(c,14.f,-220.f*kDeg,(-220.f+260.f*ratio)*kDeg,32);
        dl->PathStroke(colAccent,0,2.f);
        x+=28.f+6.f;

        const BezGUI::Vec2 s{pos.x+x+8.f,yc+1.f};
        dl->PathArcTo(s,6.2f,-195.f*kDeg,15.f*kDeg,16);
        dl->PathStroke(colAccent,0,1.6f);
        dl->AddLine(s,{s.x+3.8f,s.y-3.8f},colAccent,1.6f);
        dl->AddCircleFilled(s,1.4f,colAccent);
        x+=16.f;
    }

    if(cfg.pingWidget) {
        stepGap();
        const BezGUI::Vec2 c{pos.x+x+14.f,yc};
        dl->AddCircleFilled(c,14.f,colSubBg);
        dl->AddCircle(c,14.f,colSubBrd,32,1.f);
        char mbuf[16];std::snprintf(mbuf,sizeof mbuf,"%d",msVal);
        const BezGUI::Vec2 sz=CalcTextSize(mbuf);
        dl->AddText({c.x-sz.x*.5f,c.y-sz.y*.5f},colText,mbuf);
        const float ratio=std::clamp(1.f-float(msVal)/60.f,0.15f,1.f);
        dl->PathArcTo(c,14.f,-220.f*kDeg,(-220.f+260.f*ratio)*kDeg,32);
        dl->PathStroke(colAccent,0,2.f);
        x+=28.f+6.f;

        const float bx=pos.x+x+1.f;
        const float by=yc+5.5f;
        dl->AddRectFilled({bx,by-4.f},{bx+2.6f,by},colAccent,1.f);
        dl->AddRectFilled({bx+4.5f,by-7.5f},{bx+7.1f,by},colAccent,1.f);
        dl->AddRectFilled({bx+9.f,by-11.f},{bx+11.6f,by},colAccent,1.f);
        x+=14.f;
    }

    dl->PopClipRect();
}

