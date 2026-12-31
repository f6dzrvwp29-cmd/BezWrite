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
    auto* dl=GetForegroundDrawList();
    constexpr float kDeg=3.14159265f/180.f;
    const BezGUI::U32 colBg=IM_COL32(11,11,17,190);
    const BezGUI::U32 colBorder=IM_COL32(28,28,38,255);
    const BezGUI::U32 colAccent=colors.accent;
    const BezGUI::U32 colWhite=IM_COL32(255,255,255,255);
    const BezGUI::U32 colGray=IM_COL32(140,140,155,255);
    const BezGUI::U32 colSubBg=IM_COL32(20,20,28,150);
    const BezGUI::U32 colSubBrd=IM_COL32(35,35,48,255);

    const int fpsVal=std::clamp(int(std::lround(std::max(0.f,GetIO().Framerate))),0,999);
    const int msVal=fpsVal>0?std::clamp(int(std::lround(1000.f/float(fpsVal))),1,999):0;
    std::time_t now=std::time(nullptr);std::tm tm{};
    localtime_r(&now,&tm);
    char clockBuf[16];std::snprintf(clockBuf,sizeof clockBuf,"%02d:%02d",tm.tm_hour,tm.tm_min);

    const bool showLogo=cfg.watermark||cfg.compactWidgets;
    const bool showClock=cfg.clockWidget;
    const bool showFps=cfg.fpsWidget;
    const bool showMs=cfg.fpsWidget&&!cfg.compactWidgets;

    const float barH=44.f;
    float barW=8.f;
    if(showLogo)barW+=36.f+12.f;
    if(showClock)barW+=30.f+8.f+16.f+6.f+CalcTextSize("TIME").x+16.f;
    if(showFps)barW+=30.f+8.f+16.f+6.f+CalcTextSize("FPS").x+16.f;
    if(showMs)barW+=30.f+8.f+16.f+6.f+CalcTextSize("MS").x+16.f;
    if(!showClock&&!showFps&&!showMs&&cfg.watermark)barW+=CalcTextSize("BezWrite").x+18.f;
    barW=std::min(std::max(barW+4.f,96.f),std::max(96.f,GetIO().DisplaySize.x-24.f));
    watermarkWidth=barW;

    const BezGUI::Vec2 pos{14.f,10.f};
    const float yc=pos.y+barH*.5f;
    dl->AddRectFilled(pos,{pos.x+barW,pos.y+barH},colBg,22.f);
    dl->AddRect(pos,{pos.x+barW,pos.y+barH},colBorder,22.f,0,1.f);
    dl->PushClipRect({pos.x+1.f,pos.y+1.f},{pos.x+barW-1.f,pos.y+barH-1.f},true);

    float x=8.f;
    if(showLogo) {
        const BezGUI::Vec2 c{pos.x+x+18.f,yc};
        for(int i=0;i<5;++i) {
            dl->AddCircle(c,17.f+float(i),alpha(colAccent,90/(i+1)),48,1.4f);
        }
        dl->AddCircle(c,17.f,colAccent,48,2.f);
        dl->AddLine({c.x-4.5f,c.y-6.5f},{c.x-1.5f,c.y+6.5f},colWhite,3.2f);
        dl->AddLine({c.x+2.5f,c.y-6.5f},{c.x+5.5f,c.y-1.f},colWhite,3.2f);
        x+=36.f+12.f;
    }

    if(!showClock&&!showFps&&!showMs&&cfg.watermark) {
        const BezGUI::Vec2 sz=CalcTextSize("BezWrite");
        dl->AddText({pos.x+x,yc-sz.y*.5f},colWhite,"BezWrite");
    }

    if(showClock) {
        const BezGUI::Vec2 c{pos.x+x+15.f,yc};
        dl->AddCircleFilled(c,15.f,colSubBg);
        dl->AddCircle(c,15.f,colSubBrd,32,1.f);
        const BezGUI::Vec2 sz=CalcTextSize(clockBuf);
        dl->AddText({c.x-sz.x*.5f,c.y-sz.y*.5f},colWhite,clockBuf);
        dl->PathArcTo(c,15.f,-135.f*kDeg,-45.f*kDeg,16);
        dl->PathStroke(colAccent,0,2.f);
        x+=30.f+8.f;

        const BezGUI::Vec2 w{pos.x+x+8.f,yc};
        dl->AddCircleFilled({w.x,w.y+5.f},1.5f,colAccent);
        dl->PathArcTo({w.x,w.y+5.f},5.f,-140.f*kDeg,-40.f*kDeg,8);
        dl->PathStroke(colAccent,0,1.5f);
        dl->PathArcTo({w.x,w.y+5.f},9.f,-140.f*kDeg,-40.f*kDeg,8);
        dl->PathStroke(colAccent,0,1.5f);
        x+=16.f+6.f;

        const BezGUI::Vec2 lsz=CalcTextSize("TIME");
        dl->AddText({pos.x+x,yc-lsz.y*.5f},colGray,"TIME");
        x+=lsz.x+16.f;
    }

    if(showFps) {
        const BezGUI::Vec2 c{pos.x+x+15.f,yc};
        dl->AddCircleFilled(c,15.f,colSubBg);
        dl->AddCircle(c,15.f,colSubBrd,32,1.f);
        dl->AddCircle(c,15.5f,alpha(colAccent,80),32,1.5f);
        char fbuf[16];std::snprintf(fbuf,sizeof fbuf,"%d",fpsVal);
        const BezGUI::Vec2 sz=CalcTextSize(fbuf);
        dl->AddText({c.x-sz.x*.5f,c.y-sz.y*.5f},colWhite,fbuf);
        const float ratio=std::clamp(float(fpsVal)/120.f,0.1f,1.f);
        dl->PathArcTo(c,15.f,-220.f*kDeg,(-220.f+260.f*ratio)*kDeg,32);
        dl->PathStroke(colAccent,0,2.f);
        x+=30.f+8.f;

        const BezGUI::Vec2 s{pos.x+x+8.f,yc};
        dl->PathArcTo(s,6.f,-140.f*kDeg,140.f*kDeg,12);
        dl->PathStroke(colAccent,0,1.5f);
        dl->AddLine(s,{s.x+4.f,s.y-4.f},colAccent,1.5f);
        x+=16.f+6.f;

        const BezGUI::Vec2 lsz=CalcTextSize("FPS");
        dl->AddText({pos.x+x,yc-lsz.y*.5f},colGray,"FPS");
        x+=lsz.x+16.f;
    }

    if(showMs) {
        const BezGUI::Vec2 c{pos.x+x+15.f,yc};
        dl->AddCircleFilled(c,15.f,colSubBg);
        dl->AddCircle(c,15.f,colSubBrd,32,1.f);
        char mbuf[16];std::snprintf(mbuf,sizeof mbuf,"%d",msVal);
        const BezGUI::Vec2 sz=CalcTextSize(mbuf);
        dl->AddText({c.x-sz.x*.5f,c.y-sz.y*.5f},colWhite,mbuf);
        const float endDeg=35.f;
        dl->PathArcTo(c,15.f,-240.f*kDeg,endDeg*kDeg,32);
        dl->PathStroke(colAccent,0,2.f);
        dl->AddCircleFilled({c.x+std::cos(endDeg*kDeg)*15.f,c.y+std::sin(endDeg*kDeg)*15.f},2.f,colWhite);
        dl->AddCircleFilled({c.x+std::cos(75.f*kDeg)*19.5f,c.y+std::sin(75.f*kDeg)*19.5f},1.3f,IM_COL32(180,180,200,200));
        x+=30.f+8.f;

        const BezGUI::Vec2 t{pos.x+x+8.f,yc};
        dl->PathArcTo(t,5.5f,-160.f*kDeg,120.f*kDeg,16);
        dl->PathStroke(colAccent,0,1.5f);
        dl->AddTriangleFilled({t.x-3.5f,t.y-7.5f},{t.x-0.5f,t.y-4.5f},{t.x-5.5f,t.y-3.5f},colAccent);
        x+=16.f+6.f;

        const BezGUI::Vec2 lsz=CalcTextSize("MS");
        dl->AddText({pos.x+x,yc-lsz.y*.5f},colGray,"MS");
    }

    dl->PopClipRect();
}

