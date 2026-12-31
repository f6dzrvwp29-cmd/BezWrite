
// ================================================================================
// ================================================================================

#include "menu.hpp"
#include "BezGUI.hpp"
#include "EquipmentIcons.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cctype>
#include <chrono>
#include <cstring>
#include <ctime>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace velocity_ui {
namespace {
using namespace BezGUI;
using std::string;
using std::vector;
using std::to_string;
#include "assets.inl"

constexpr float width = 540, height = 320, gap = 7, side = 40, bar = 32;
constexpr float bodyX = 2*gap+side, bodyY = 2*gap+bar;
constexpr float bodyW = width-bodyX-gap, bodyH = height-bodyY-gap;
struct Page { const char* name; vector<const char*> tabs; };
const Page pages[] = {
    {"ESP", {"ESP"}},
    {"Aim", {"Aim","Прицел"}},
    {"Оформление", {"Виджеты"}},
    {"Configs", {"Configs"}}
};
struct Theme { BezGUI::U32 accent, dark, text, elevated; };
constexpr BezGUI::U32 rgb(int r,int g,int b) { return IM_COL32(r,g,b,255); }
constexpr Theme themes[] = {
    {rgb(173,192,255),rgb(17,17,17),rgb(221,229,255),rgb(31,31,35)},
    {rgb(190,164,255),rgb(18,17,23),rgb(235,229,255),rgb(34,31,43)},
    {rgb(122,224,181),rgb(14,20,19),rgb(222,246,238),rgb(25,39,35)},
    {rgb(255,171,112),rgb(22,17,15),rgb(255,232,214),rgb(43,32,26)},
    {rgb(210,214,224),rgb(18,18,20),rgb(232,235,242),rgb(35,35,39)}
};
BezGUI::U32 alpha(BezGUI::U32 c,int a) { return (c & ~IM_COL32_A_MASK) | (BezGUI::U32(a)<<IM_COL32_A_SHIFT); }
BezGUI::Vec2 xy(BezGUI::Vec2 p,float x,float y) { return {p.x+x,p.y+y}; }
void box(BezGUI::Vec2 p,float w,float h,BezGUI::U32 c,float r=8) {
    GetWindowDrawList()->AddRectFilled(p,xy(p,w,h),GetColorU32(c),r);
}
void text(BezGUI::Vec2 p,const char* s,BezGUI::U32 c) {
    GetWindowDrawList()->AddText({floorf(p.x),floorf(p.y)},GetColorU32(c),s);
}
void centered(BezGUI::Vec2 p,float w,float h,const char* s,BezGUI::U32 c) {
    BezGUI::Vec2 t=CalcTextSize(s);
    text(xy(p,(w-t.x)/2,(h-t.y)/2),s,c);
}
float animate(const char* id,bool on,float speed=15) {
    float* f=GetStateStorage()->GetFloatRef(GetID(id),on ? 1.f : 0.f);
    *f+=((on?1.f:0.f)-*f)*std::min(1.f,speed*GetIO().DeltaTime);
    return *f;
}
string lower(string s) {
    for(std::size_t i=0;i<s.size();++i) {
        auto c=static_cast<unsigned char>(s[i]);
        if(c<128) {s[i]=char(std::tolower(c));continue;}
        if(c==0xd0&&i+1<s.size()) {
            auto next=static_cast<unsigned char>(s[i+1]);
            if((next&0xc0)!=0x80)continue;
            unsigned code=((c&0x1f)<<6)|(next&0x3f);
            if(code>=0x410&&code<=0x42f)code+=0x20;
            else if(code==0x401)code=0x451;
            s[i]=char(0xc0|(code>>6));s[++i]=char(0x80|(code&0x3f));
        }
    }
    return s;
}
struct Artwork {
    BezGUI::Font* font;
    int ids[15];
    Artwork() {
        BezGUI::FontAtlas* atlas=GetIO().Fonts;
        BezGUI::FontConfig cfg;
        cfg.FontDataOwnedByAtlas=false;
        cfg.OversampleH=3;
        static const ImWchar ranges[]={32,255,0x400,0x4ff,0x2010,0x2026,0};
        font=atlas->AddFontFromMemoryTTF((void*)inter,sizeof inter,32,&cfg,ranges);
        font->Scale=.40f;
        bezwrite::artwork::installEquipmentFont();
        for(int i=0;i<15;i++) {
            int h=i<2?16:i==9?35:i>=10?12:22;
            ids[i]=atlas->AddCustomRectRegular(i==0?19:i==10?15:h,h);
        }
        unsigned char* pixels;
        int w,h;
        atlas->GetTexDataAsRGBA32(&pixels,&w,&h);
        const unsigned char* src=art;
        for(int id:ids) {
            const auto* r=atlas->GetCustomRectByIndex(id);
            for(int y=0;y<r->Height;y++) {
                memcpy(pixels+4*((r->Y+y)*w+r->X),src,r->Width*4);
                src+=r->Width*4;
            }
        }
        atlas->TexPixelsUseColors=true;
    }
    void icon(int i,BezGUI::Vec2 center,BezGUI::U32 tint=IM_COL32_WHITE,BezGUI::DrawList* dl=nullptr) {
        auto* a=GetIO().Fonts;
        auto* r=a->GetCustomRectByIndex(ids[i]);
        BezGUI::Vec2 uv0,uv1;
        a->CalcCustomRectUV(r,&uv0,&uv1);
        float w=dl && i==9?20.f:r->Width,h=dl && i==9?20.f:r->Height;
        BezGUI::Vec2 p(floorf(center.x-w*.5f),floorf(center.y-h*.5f));
        if(!dl) dl=GetWindowDrawList();
        dl->AddImageRounded(a->TexID,p,xy(p,w,h),uv0,uv1,GetColorU32(tint),i==9?7.f:0.f);
    }
};

enum Kind { Check, Number, Choice, Multi, Picker, Edit, SeparatorLine };
struct Field {
    Kind kind;
    string label;
    float initial=0,lo=0,hi=1;
    const char* fmt="";
    vector<const char*> options;
    vector<Field> popup;
    BezGUI::Key key=BezGUI::KeyNone;
    int mode=0;
};
Field check(const char* label,bool enabled,vector<Field> children={},BezGUI::Key key=BezGUI::KeyNone,int mode=0) {
    Field f{};f.kind=Check;f.label=label;f.initial=float(enabled);f.popup=std::move(children);f.key=key;f.mode=mode;return f;
}
Field number(const char* label,float lo,float hi,float initial,const char* format) {
    Field f{};f.kind=Number;f.label=label;f.lo=lo;f.hi=hi;f.initial=initial;f.fmt=format;return f;
}
Field picker(const char* label){Field f{};f.kind=Picker;f.label=label;return f;}
Field choice(const char* label,vector<const char*> options) {
    Field f{};f.kind=Choice;f.label=label;f.options=std::move(options);f.hi=float(f.options.size()-1);return f;
}
struct Card { string name; int page,mask,column; vector<Field> fields; };
#include "layout.inl"
string fieldId(const Card& card,int index,int subtab,int) {
    // Preserve existing profile identifiers when controls are removed.
    static constexpr int playerIds[]={0,2,3,4,6,7,8,10};
    static constexpr int detailIds[]={0,3,4,5,7};
    int mapped=index;
    if(card.name=="player")mapped=playerIds[index];
    else if(card.name=="detail")mapped=detailIds[index];
    else if(card.name=="limits")mapped=index+1;
    string id=card.name+"/"+to_string(mapped);
    if(card.name=="player"||card.name=="detail")id+="@"+to_string(subtab);
    return id;
}

struct Value {
    float n=0;
    BezGUI::Key key=BezGUI::KeyNone;
    int mode=0;
    float color[4]={.678f,.753f,1,1};
    char input[65]{};
};
struct Snapshot {
    int theme=0;
    std::map<string,Value> values;
};
struct BindRow {
    string label,extra;
    bool toggle=false,active=false;
    float opacity=0,y=0;
};
struct Notice {
    double start;
    bool miss;
    vector<string> spans;
};
void glass(BezGUI::DrawList* dl,BezGUI::Vec2 p,BezGUI::Vec2 size,float r,BezGUI::TextureID texture,BezGUI::U32 bg,float opacity=1) {
    BezGUI::Vec2 q=xy(p,size.x,size.y);
    if(texture) {
        auto* vp=GetMainViewport();
        auto uv=[&](BezGUI::Vec2 v){return BezGUI::Vec2((v.x-vp->Pos.x)/vp->Size.x,(v.y-vp->Pos.y)/vp->Size.y);};
        dl->AddImageRounded(texture,p,q,uv(p),uv(q),alpha(IM_COL32_WHITE,int(255*opacity)),r);
    }
    dl->AddRectFilled(p,q,alpha(bg,int((texture?175:255)*opacity)),r);
}
const char* keyName(BezGUI::Key key) {
    switch(key) {
    case BezGUI::KeyNone: return "не назначена";
    case BezGUI::KeyMouseX1: return "m4";
    case BezGUI::KeyMouseX2: return "m5";
    case BezGUI::KeyMouseMiddle: return "m3";
    case BezGUI::KeyLeftAlt: return "alt";
    case BezGUI::KeySpace: return "пробел";
    default: return GetKeyName(key);
    }
}
}

struct Menu::Impl {
    Artwork icons;
    Snapshot current;
    std::filesystem::path file;
    std::map<string,Snapshot> profiles;
    int page=0,tab=0,lastPage=-1,skin=-1,confirm=0;
    float pill=0;
    double until=0,timeout=0;
    bool searching=false,focus=false,scrollTo=false;
    string target,listening,selected,status,autosaveStatus,lastSavedCurrent;
    char query[96]{},filter[129]{},profileLabel[129]{},skinFilter[65]{};
    bool profilesPrimaryValid=false,currentPrimaryValid=false;
    std::chrono::steady_clock::time_point lastAutosaveAttempt{};
    Theme colors=themes[0];
    BezGUI::U32 dim=0,cardBg=0;
    BezGUI::TextureID blurred=0;
    BezGUI::Vec2 lastViewport{},lastPosition{};
    int weapon[2]{},playerGroup=0;
    float watermarkWidth=0,smoothedSpeed=0,chartScale=50,scope=0,bindY=0,bindAlpha=0;
    vector<float> history;
    std::map<string,BindRow> rows;
    vector<Notice> notices;
    bool preview=false;
    explicit Impl(std::filesystem::path p):file(std::move(p)) { readProfiles();readCurrent(); }
    void navigate(int p,int t) {
        page=p; tab=t; searching=focus=false;
        if(p==0) playerGroup=t;
        
        skin=-1; skinFilter[0]=0; query[0]=0;
        target.clear(); listening.clear(); scrollTo=false;
    }
    void navigation(BezGUI::Vec2 origin,Menu& menu);
    void search();
    void panels();
    void widget(const Field&,const string&,int group=0);
    void bindings(Value&,const string&);
    void configs();
    void readProfiles();
    void readCurrent();
    bool writeProfiles(const std::map<string,Snapshot>&,bool backup=true);
    bool saveCurrent(bool force=false);
    void restoreProfiles();
    void restoreCurrent();
    void draw(Menu&);
    float value(const string& id,float fallback=1) const {
        auto it=current.values.find(id);
        if(it==current.values.end()) return fallback;
        return it->second.key==BezGUI::KeyNone?it->second.n:float(checked(it->second));
    }
    BezGUI::U32 color(const string& id) const;
    bool checked(const Value&) const;
    void updateBinds();
    void hud(const Menu&);
    void popupGlass() const {
        if(!blurred) return;
        auto* dl=GetWindowDrawList();
        dl->PushClipRectFullScreen();
        glass(dl,GetWindowPos(),GetWindowSize(),8,blurred,colors.elevated);
        dl->PopClipRect();
    }
};

void Menu::Impl::navigation(BezGUI::Vec2 origin,Menu& menu) {
    const BezGUI::Vec2 logo=xy(origin,gap,gap), rail=xy(origin,gap,bodyY);
    box(logo,side,bar,cardBg,10);
    box(xy(logo,4,4),side-8,bar-8,colors.accent);
    {
        const BezGUI::Vec2 sz=CalcTextSize("BW");
        text(xy(logo,(side-sz.x)*.5f,(bar-sz.y)*.5f),"BW",colors.dark);
    }
    box(rail,side,bodyH,cardBg,10);
    auto drawTabIcon=[&](int idx,BezGUI::Vec2 c,BezGUI::U32 col) {
        auto* dl=GetWindowDrawList();
        if(idx==0) { // ESP: eye
            constexpr float kDeg=3.14159265f/180.f;
            dl->PathArcTo({c.x,c.y+6.f},11.f,-132.f*kDeg,-48.f*kDeg,14);
            dl->PathStroke(col,0,1.7f);
            dl->PathArcTo({c.x,c.y-6.f},11.f,48.f*kDeg,132.f*kDeg,14);
            dl->PathStroke(col,0,1.7f);
            dl->AddCircle(c,3.2f,col,16,1.6f);
            dl->AddCircleFilled(c,1.3f,col);
        } else if(idx==1) { // Aim: crosshair
            dl->AddCircle(c,6.5f,col,24,1.6f);
            dl->AddLine({c.x-9.f,c.y},{c.x-4.f,c.y},col,1.6f);
            dl->AddLine({c.x+4.f,c.y},{c.x+9.f,c.y},col,1.6f);
            dl->AddLine({c.x,c.y-9.f},{c.x,c.y-4.f},col,1.6f);
            dl->AddLine({c.x,c.y+4.f},{c.x,c.y+9.f},col,1.6f);
            dl->AddCircleFilled(c,1.4f,col);
        } else if(idx==2) { // Appearance: sliders
            dl->AddLine({c.x-7.5f,c.y-5.f},{c.x+7.5f,c.y-5.f},col,1.5f);
            dl->AddCircleFilled({c.x-2.5f,c.y-5.f},2.2f,col);
            dl->AddLine({c.x-7.5f,c.y},{c.x+7.5f,c.y},col,1.5f);
            dl->AddCircleFilled({c.x+3.f,c.y},2.2f,col);
            dl->AddLine({c.x-7.5f,c.y+5.f},{c.x+7.5f,c.y+5.f},col,1.5f);
            dl->AddCircleFilled({c.x-1.f,c.y+5.f},2.2f,col);
        } else { // Configs: document
            dl->AddRect({c.x-6.f,c.y-7.5f},{c.x+6.f,c.y+7.5f},col,2.f,0,1.6f);
            dl->AddLine({c.x-3.f,c.y-2.5f},{c.x+3.f,c.y-2.5f},col,1.4f);
            dl->AddLine({c.x-3.f,c.y+1.f},{c.x+3.f,c.y+1.f},col,1.4f);
            dl->AddLine({c.x-3.f,c.y+4.5f},{c.x+1.f,c.y+4.5f},col,1.4f);
        }
    };
    for(int i=0;i<int(std::size(pages));i++) {
        PushID(i);
        BezGUI::Vec2 p=xy(rail,3.5f,4+39.f*i);
        SetCursorScreenPos(p);
        if(InvisibleButton("page",{35,35})) navigate(i,0);
        bool hover=IsItemHovered();
        if(IsItemHovered(BezGUI::HoveredFlagsDelayNormal)) SetTooltip("%s",pages[i].name);
        float active=animate("active",page==i,13);
        box(p,35,35,alpha(colors.accent,int(255*active)));
        drawTabIcon(i,xy(p,17.5f,17.5f),active>.45f?colors.dark:hover?colors.accent:dim);
        PopID();
    }
    if(!searching) {
        BezGUI::Vec2 dot=xy(rail,21,bodyH-20.f);
        auto* dl=GetWindowDrawList();
        dl->AddCircleFilled(dot,7,GetColorU32(colors.text));
        dl->AddCircleFilled(dot,5,GetColorU32(colors.accent));
        SetCursorScreenPos(xy(dot,-10,-10));
        InvisibleButton("accent_info",{20,20});
        if(IsItemHovered(BezGUI::HoveredFlagsDelayNormal))
            SetTooltip("%s",menu.language==1?"Accent from loader":"Акцент из настроек лоадера");
    }
    constexpr float unloadW=68;
    const float topW=bodyW-bar-gap-unloadW-gap;
    BezGUI::Vec2 top=xy(origin,bodyX,gap),unloadPos=xy(origin,width-gap-bar-gap-unloadW,gap),util=xy(origin,width-gap-bar,gap);
    box(top,topW,bar,cardBg,10);
    box(unloadPos,unloadW,bar,cardBg,10);
    SetCursorScreenPos(unloadPos);
    if(InvisibleButton("unload_hud",{unloadW,bar}))menu.unloadRequested=true;
    if(IsItemHovered())box(unloadPos,unloadW,bar,IM_COL32(235,92,102,48),10);
    centered(unloadPos,unloadW,bar,"Unload",IsItemHovered()?IM_COL32(255,180,171,255):colors.text);
    box(util,bar,bar,cardBg,10);
    SetCursorScreenPos(util);
    if(InvisibleButton("search",{bar,bar}) || (GetIO().KeyCtrl && IsKeyPressed(BezGUI::KeyF,false))) {
        searching=!searching; focus=searching; query[0]=0;
    }
    BezGUI::U32 tint=IsItemHovered()?colors.text:dim;
    if(searching) {
        auto* dl=GetWindowDrawList();
        dl->AddLine(xy(util,12,12),xy(util,23,23),GetColorU32(tint),1.6f);
        dl->AddLine(xy(util,23,12),xy(util,12,23),GetColorU32(tint),1.6f);
        SetCursorScreenPos(xy(top,5,4));
        SetNextItemWidth(topW-10);
        if(focus) {SetKeyboardFocusHere(); focus=false;}
        PushStyleVar(BezGUI::StyleVarFramePadding,{8,5});
        InputTextWithHint("##find","Поиск по настройкам...",query,sizeof query);
        PopStyleVar();
        if(IsKeyPressed(BezGUI::KeyEscape,false)) searching=false;
        return;
    }
    {
        auto* dl=GetWindowDrawList();
        const BezGUI::Vec2 c=xy(util,16.f,16.f);
        dl->AddCircle(c,5.f,tint,20,1.6f);
        dl->AddLine({c.x+3.6f,c.y+3.6f},{c.x+7.5f,c.y+7.5f},tint,1.8f);
    }
    const auto& tabs=pages[page].tabs;
    float w=(topW-8)/tabs.size();
    if(lastPage!=page) {pill=w*tab;lastPage=page;}
    pill+=(w*tab-pill)*std::min(1.f,18*GetIO().DeltaTime);
    box(xy(top,4+pill,4),w,27,colors.accent);
    for(int i=0;i<int(tabs.size());i++) {
        auto p=xy(top,4+w*i,4);
        SetCursorScreenPos(p);
        if(InvisibleButton(tabs[i],{w,27})) navigate(page,i);
        centered(p,w,27,tabs[i],fabsf(pill-w*i)<w*.5f?colors.dark:IsItemHovered()?colors.text:dim);
    }
}

void Menu::Impl::search() {
    BeginChild("results",{bodyW,bodyH},BezGUI::ChildFlagsAlwaysUseWindowPadding);
    string q=lower(query);
    int count=0;
    for(const Card& card:cards) {
        for(int t=0;t<int(pages[card.page].tabs.size());t++) {
            if(!(card.mask&(1<<t))) continue;
            const string category=string(pages[card.page].name)+" / "+pages[card.page].tabs[t];
            for(int i=0;i<int(card.fields.size());i++) {
                const auto& f=card.fields[i];
                if(f.kind==SeparatorLine || (card.name=="player_chams" && t==1 && i>=8)) continue;
                string label=f.label;
                if(lower(category+" "+label).find(q)==string::npos) {
                    auto match=std::find_if(f.popup.begin(),f.popup.end(),[&](const Field& child){return lower(child.label).find(q)!=string::npos;});
                    if(match==f.popup.end()) continue;
                    label+=" / "+match->label;
                }
                PushID(count++);
                BezGUI::Vec2 p=GetCursorScreenPos();
                bool hit=InvisibleButton("result",{GetContentRegionAvail().x,44});
                box(p,GetItemRectSize().x,44,IsItemHovered()?alpha(colors.accent,35):cardBg);
                text(xy(p,8,4),label.c_str(),colors.text);
                text(xy(p,8,23),category.c_str(),dim);
                PopID();
                if(hit || (count==1 && IsKeyPressed(BezGUI::KeyEnter,false))) {
                    navigate(card.page,t);
                    
                    target=fieldId(card,i,t,0);
                    until=GetTime()+1.4; scrollTo=true;
                    EndChild(); return;
                }
            }
        }
    }
    if(!count) TextDisabled("Ничего не найдено");
    EndChild();
}

#include "widgets.inl"
#include "profiles.inl"
#include "hud.inl"

void Menu::Impl::draw(Menu& menu) {
    current.theme=std::clamp(menu.accentPalette,0,4);
    colors=themes[std::clamp(menu.accentPalette,0,4)];
    if(icons.font)icons.font->Scale=std::clamp(value("limits/4",.40f),.34f,.48f);
    dim=alpha(colors.accent,145);
    blurred=menu.blurTexture;
    cardBg=alpha(colors.dark,blurred?92:118);
    PushFont(icons.font);
    updateBinds();
    hud(menu);
    if(!menu.open) {PopFont();return;}
    PushStyleVar(BezGUI::StyleVarWindowRounding,12);
    PushStyleVar(BezGUI::StyleVarChildRounding,10);
    PushStyleVar(BezGUI::StyleVarFrameRounding,5);
    PushStyleVar(BezGUI::StyleVarPopupRounding,8);
    PushStyleVar(BezGUI::StyleVarWindowBorderSize,0);
    PushStyleVar(BezGUI::StyleVarWindowPadding,{10,10});
    PushStyleVar(BezGUI::StyleVarItemSpacing,{8,8});
    PushStyleVar(BezGUI::StyleVarFramePadding,{7,3});
    PushStyleVar(BezGUI::StyleVarScrollbarSize,5);
    PushStyleColor(BezGUI::ColWindowBg,0u);
    PushStyleColor(BezGUI::ColChildBg,cardBg);
    PushStyleColor(BezGUI::ColPopupBg,colors.elevated);
    PushStyleColor(BezGUI::ColText,colors.text);
    PushStyleColor(BezGUI::ColTextDisabled,dim);
    PushStyleColor(BezGUI::ColBorder,alpha(colors.accent,40));
    PushStyleColor(BezGUI::ColFrameBg,cardBg);
    PushStyleColor(BezGUI::ColFrameBgHovered,alpha(colors.accent,27));
    PushStyleColor(BezGUI::ColFrameBgActive,alpha(colors.accent,41));
    PushStyleColor(BezGUI::ColButton,cardBg);
    PushStyleColor(BezGUI::ColButtonHovered,alpha(colors.accent,32));
    PushStyleColor(BezGUI::ColButtonActive,alpha(colors.accent,65));
    PushStyleColor(BezGUI::ColHeader,alpha(colors.accent,42));
    PushStyleColor(BezGUI::ColHeaderHovered,alpha(colors.accent,28));
    PushStyleColor(BezGUI::ColHeaderActive,alpha(colors.accent,65));
    PushStyleColor(BezGUI::ColCheckMark,colors.accent);
    PushStyleColor(BezGUI::ColSliderGrab,colors.accent);
    PushStyleColor(BezGUI::ColScrollbarBg,0u);
    PushStyleColor(BezGUI::ColScrollbarGrab,alpha(colors.accent,90));
    SetNextWindowSize({width,height});
    const auto* vp=GetMainViewport();
    if(lastViewport.x==0) SetNextWindowPos(vp->GetCenter(),BezGUI::CondAlways,{.5f,.5f});
    else if(lastViewport.x!=vp->Size.x || lastViewport.y!=vp->Size.y) {
        BezGUI::Vec2 pos=xy(lastPosition,(vp->Size.x-lastViewport.x)*.5f,(vp->Size.y-lastViewport.y)*.5f);
        pos.x=std::clamp(pos.x,vp->Pos.x,vp->Pos.x+std::max(0.f,vp->Size.x-width));
        pos.y=std::clamp(pos.y,vp->Pos.y,vp->Pos.y+std::max(0.f,vp->Size.y-height));
        SetNextWindowPos(pos);
    }
    if(Begin("##bezgui",nullptr,BezGUI::WindowFlagsNoDecoration|BezGUI::WindowFlagsNoSavedSettings|BezGUI::WindowFlagsNoScrollWithMouse)) {
        auto p=GetWindowPos();
        lastViewport=vp->Size;
        lastPosition=p;
        auto* dl=GetWindowDrawList();
        dl->PushClipRectFullScreen();
        dl->AddRectFilled(xy(p,4,9),xy(p,width+4,height+9),IM_COL32(0,0,0,70),16);
        glass(dl,p,{width,height},12,blurred,colors.elevated);
        dl->AddRect(p,xy(p,width,height),alpha(colors.accent,65),12,0,1);
        dl->AddLine(xy(p,18,1),xy(p,width-18,1),alpha(colors.accent,150),1);
        dl->PopClipRect();
        navigation(p,menu);
        SetCursorScreenPos(xy(p,bodyX,bodyY));
        if(searching) search();
        else if(page==3) configs();
        else panels();
    }
    End();
    PopStyleColor(19);
    PopStyleVar(9);
    PopFont();
}
Menu::Menu(std::filesystem::path path):ui(std::make_unique<Impl>(std::move(path))) {}
Menu::~Menu(){ui->saveCurrent(true);}
bool Menu::flushSettings(){return ui->saveCurrent(true);}
bool Menu::binding() const { return !ui->listening.empty(); }
bool Menu::logoAt(float x,float y) const {
    x-=ui->lastPosition.x; y-=ui->lastPosition.y;
    return open && x>=0 && x<54 && y>=0 && y<48;
}
bool Menu::watermarkAt(float x,float y) const {
    return settings().watermark && x>=10 && x<=ui->watermarkWidth+10 && y>=8 && y<=89;
}
void Menu::draw(){ui->draw(*this);ui->saveCurrent();}
void Menu::drawHud(){ui->hud(*this);}
bool Menu::selectProfile(const std::string& name){
    auto found=ui->profiles.find(name);if(found==ui->profiles.end())return false;
    ui->current=found->second;ui->selected=name;
    std::snprintf(ui->profileLabel,sizeof ui->profileLabel,"%s",name.c_str());return true;
}
bezwrite::VisualSettings Menu::settings()const {
    bezwrite::VisualSettings result;
    {
        auto& p=result.players[0];
        auto flag=[&](const char* card,int i){return ui->value(string(card)+"/"+to_string(i)+"@0",0)!=0;};
        p.enabled=flag("player",0);p.box=false;p.skeleton=flag("player",2);
        p.lines=flag("player",3);p.health=flag("player",4);p.armor=false;
        p.ammo=flag("player",6);p.name=flag("player",7);p.weapon=flag("player",8);p.distance=false;
        p.arrows=flag("detail",0);p.glow=false;p.trails=flag("detail",3);
        auto child=[&](const char* parent,int i,float fallback){return ui->value(string(parent)+"@0/"+to_string(i),fallback);};
        p.onlyVisible=child("player/0",0,0)!=0;p.hideDead=child("player/0",1,1)!=0;
        p.lineOrigin=int(child("player/3",0,0));
        p.lineThickness=child("player/3",1,1.6f);
        p.lineOpacity=child("player/3",2,.85f);
        p.weaponStyle=int(child("player/8",0,0));
        p.weaponScale=child("player/8",1,1.f);
        auto copyColor=[&](int i,auto& out){
            auto it=ui->current.values.find("detail/"+to_string(i)+"@0");
            if(it!=ui->current.values.end())std::copy_n(it->second.color,4,out.begin());
        };
        copyColor(4,p.visible);copyColor(5,p.hidden);copyColor(7,p.unknown);
    }
    result.players[1].enabled=false;
    auto yes=[&](const char* id,float fallback=0){return ui->value(id,fallback)!=0;};
    result.objects=false;result.grenades=yes("player/10@0")||yes("world/1");
    result.grenadeLabel=ui->value("player/10@0/0",1)!=0;
    result.grenadeCircle=ui->value("player/10@0/1",1)!=0;
    result.grenadeLine=ui->value("player/10@0/2",0)!=0;
    result.grenadeRadius=ui->value("player/10@0/3",7.f);
    result.maxDistance=ui->value("limits/0",1000);
    result.thickness=ui->value("limits/1",1.5);result.trailSeconds=ui->value("limits/2",2);
    result.crosshair=yes("guides/0");result.circleGuide=yes("guides/1");
    result.guideRadius=ui->value("guides/2",100);
    result.fpsWidget=yes("widgets/0",0);result.clockWidget=yes("widgets/1",0);
    result.watermark=yes("widgets/2",0)||yes("guides/3",0);
    result.pingWidget=yes("widgets/3",0);
    result.hideFromCapture=yes("widgets/4",0);
    result.labelScale=ui->value("limits/3",.85f);
    result.crosshairSize=ui->value("guides/0/0",5);result.crosshairGap=ui->value("guides/0/1",2);result.crosshairDot=yes("guides/0/2");
    auto& aim=result.aim;
    aim.enabled=yes("aim/0");aim.onlyVisible=yes("aim/1");
    aim.radius=std::clamp(ui->value("aim/2",100),10.f,400.f);
    aim.maxDistance=std::clamp(ui->value("aim/3",1000),5.f,1000.f);
    aim.point=ui->value("aim/4",0)>=.5f?bezwrite::AimPoint::Torso:bezwrite::AimPoint::Head;
    aim.priority=ui->value("aim/5",0)>=.5f?bezwrite::AimPriority::Distance:bezwrite::AimPriority::Crosshair;
    aim.showFov=yes("aimvisual/0",1);aim.showLine=yes("aimvisual/1",1);aim.showLabel=yes("aimvisual/2",1);
    return result;
}
}

