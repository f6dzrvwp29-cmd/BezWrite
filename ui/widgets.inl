void Menu::Impl::bindings(Value& v,const string& id) {
    if(!BeginPopup("bind")) {
        if(listening==id) listening.clear();
        return;
    }
    popupGlass();
    if(listening==id) {
        TextDisabled("Нажмите клавишу; Esc снимает назначение");
        for(int k=ImGuiKey_NamedKey_BEGIN;k<=ImGuiKey_MouseX2;k++) {
            if(!IsKeyPressed(ImGuiKey(k),false)) continue;
            v.key=k==ImGuiKey_Escape?ImGuiKey_None:ImGuiKey(k);
            listening.clear();
            break;
        }
    } else if(Button(keyName(v.key),{140,24})) listening=id;
    const char* modes[]={"Переключать","Включать при удержании","Выключать при удержании"};
    for(int i=0;i<3;i++) if(Selectable(modes[i],v.mode==i)) v.mode=i;
    if(Selectable("Снять назначение")) v.key=ImGuiKey_None;
    EndPopup();
}

void Menu::Impl::widget(const Field& f,const string& id,int group) {
    if(f.kind==SeparatorLine) {Separator();return;}
    PushID(id.c_str());
    auto [it,created]=current.values.try_emplace(id,Value{f.initial,f.key,f.mode});
    auto& v=it->second;
    if(created&&f.kind==Picker) {
        if(f.label=="Цвет видимых"){v.color[0]=.48f;v.color[1]=.88f;v.color[2]=.71f;}
        if(f.label=="Видимость неизвестна"){v.color[0]=.88f;v.color[1]=.80f;v.color[2]=.58f;}
    }
    if(created && id=="misc_hud/0/3") {
        v.color[0]=v.color[1]=15/255.f;
        v.color[2]=25/255.f;v.color[3]=200/255.f;
    }
    v.n=std::clamp(v.n,f.lo,f.hi);
    auto p=GetCursorScreenPos();
    float w=GetContentRegionAvail().x;
    const bool highlight=GetTime()<until && (id==target || id.find(target+"@")==0);
    if(highlight) {
        box(xy(p,-4,-3),w+8,22,alpha(colors.accent,int(65*std::min(1.,until-GetTime()))),6);
        if(scrollTo) {SetScrollFromPosY(GetCursorPosY(),.45f);scrollTo=false;}
    }
    string label=f.label;
    if(group==5 && label=="Снаряды") label="Огонь";
    if(group==5 && label=="Место падения") label="Индикатор";
    const char* name=label.c_str();
    if(f.kind==Check) {
        float tw=CalcTextSize(name).x;
        float hit=std::min(w-(f.popup.empty()?0:24),tw+24);
        if(InvisibleButton("check",{hit,16})) v.n=!v.n;
        bool hover=IsItemHovered();
        if(IsItemClicked(ImGuiMouseButton_Right)) OpenPopup("bind");
        bool on=checked(v);
        float t=animate("Заливка модели",on,19);
        box(p,16,16,alpha(colors.accent,20),4);
        box(p,16,16,alpha(colors.accent,int(t*255)),4);
        GetWindowDrawList()->AddRect(p,xy(p,16,16),GetColorU32(alpha(colors.accent,on?255:115)),4,0,1);
        if(on){auto* draw=GetWindowDrawList();draw->AddLine(xy(p,4,8),xy(p,7,11),GetColorU32(colors.dark),1.7f);draw->AddLine(xy(p,7,11),xy(p,12,5),GetColorU32(colors.dark),1.7f);}
        text(xy(p,24,0),name,hover||on||highlight?colors.text:dim);
        if(v.key!=ImGuiKey_None) {
            const char* ks=keyName(v.key);
            float kw=CalcTextSize(ks).x+8;
            if(tw+kw+50<w) {
                SameLine(0,4);
                if(InvisibleButton("badge",{kw,16})) {OpenPopup("bind");listening.clear();}
                auto kp=GetItemRectMin();
                box(kp,kw,16,IsItemHovered()?alpha(colors.accent,48):cardBg,4);
                centered(kp,kw,16,ks,dim);
            }
        }
        bindings(v,id);
        if(!f.popup.empty()) {
            SameLine(GetCursorPosX()+w-18);
            if(InvisibleButton("dots",{18,16})) OpenPopup("options");
            auto d=GetItemRectMin();
            auto col=IsItemHovered()||IsPopupOpen("options")?colors.accent:dim;
            for(int j=0;j<3;j++)
                GetWindowDrawList()->AddCircleFilled(xy(d,2+j*7.f,8),1.6f,GetColorU32(col));
            SetNextWindowSizeConstraints({238,0},{238,395});
            if(BeginPopup("options")) {
                popupGlass();
                for(int j=0;j<int(f.popup.size());j++) {
                    if(label=="Снаряды" && j>=4) continue;
                    if(label=="Огонь" && j<4) continue;
                    if(f.popup[j].label=="Файл" && current.values[id+"/0"].n!=9) continue;
                    if(label=="Попадания") {
                        auto type=current.values[id+"/0"].n;
                        if((type==1 && j>=2 && j<6) || (type==0 && j==6)) continue;
                        if(j==5 && !current.values[id+"/4"].n) continue;
                    }
                    widget(f.popup[j],id+"/"+to_string(j),group);
                }
                EndPopup();
            }
        }
    } else if(f.kind==Number) {
        const bool integer=strstr(f.fmt,"%d")!=nullptr;
        char buf[64]{};
        if(integer) std::snprintf(buf,sizeof buf,f.fmt,int(v.n));
        else std::snprintf(buf,sizeof buf,f.fmt,v.n);
        if(InvisibleButton("value",{w,16})) OpenPopup("edit");
        text(p,name,colors.text);
        text(xy(p,w-CalcTextSize(buf).x,0),buf,IsItemHovered()?colors.text:colors.accent);
        if(BeginPopup("edit")) {
            popupGlass();
            if(IsWindowAppearing()) SetKeyboardFocusHere();
            SetNextItemWidth(130);
            if(InputFloat("##number",&v.n,0,0,integer?"%.0f":"%.3f",ImGuiInputTextFlags_EnterReturnsTrue))
                CloseCurrentPopup();
            if(!std::isfinite(v.n)) v.n=f.initial;
            v.n=std::clamp(v.n,f.lo,f.hi);
            if(integer) v.n=roundf(v.n);
            EndPopup();
        }
        SetCursorScreenPos(xy(p,0,18));
        InvisibleButton("slider",{w,12});
        if(IsItemActive()) {
            float ratio=std::clamp((GetIO().MousePos.x-p.x)/w,0.f,1.f);
            v.n=f.lo+ratio*(f.hi-f.lo);
            if(integer) v.n=roundf(v.n);
        }
        auto track=xy(p,0,20);
        box(track,w,7,cardBg,3.5f);
        box(track,std::max(4.f,w*(v.n-f.lo)/(f.hi-f.lo)),7,colors.accent,3.5f);
    } else if(f.kind==Choice || f.kind==Multi) {
        string preview;
        if(f.kind==Choice) preview=f.options[std::clamp(int(v.n),0,int(f.options.size())-1)];
        else {
            for(int i=0;i<int(f.options.size());i++) if(int(v.n)&(1<<i)) {
                if(!preview.empty()) preview+=", ";
                preview+=f.options[i];
            }
            if(preview.empty()) preview="не выбрано";
        }
        text(p,name,colors.text);
        SetCursorScreenPos(xy(p,0,18));
        SetNextItemWidth(w);
        PushStyleVar(ImGuiStyleVar_FramePadding,{7,2});
        if(BeginCombo("##select",preview.c_str(),ImGuiComboFlags_HeightRegular)) {
            popupGlass();
            for(int i=0;i<int(f.options.size());i++) {
                bool selected=f.kind==Choice ? int(v.n)==i : (int(v.n)&(1<<i))!=0;
                if(Selectable(f.options[i],selected,f.kind==Choice?0:ImGuiSelectableFlags_NoAutoClosePopups))
                    v.n=float(f.kind==Choice ? i : int(v.n)^(1<<i));
                if(selected && f.kind==Choice) SetItemDefaultFocus();
            }
            EndCombo();
        }
        PopStyleVar();
    } else if(f.kind==Picker) {
        TextUnformatted(name);
        SameLine(GetWindowWidth()-GetStyle().WindowPadding.x-32);
        if(ColorButton("##swatch",{v.color[0],v.color[1],v.color[2],v.color[3]},
            ImGuiColorEditFlags_AlphaPreviewHalf|ImGuiColorEditFlags_NoTooltip,{26,16})) OpenPopup("color");
        if(BeginPopup("color")) {
            popupGlass();
            SetNextItemWidth(200);
            ColorPicker4("##picker",v.color,ImGuiColorEditFlags_AlphaBar|ImGuiColorEditFlags_NoSidePreview|
                ImGuiColorEditFlags_NoInputs|ImGuiColorEditFlags_NoLabel|ImGuiColorEditFlags_NoTooltip|ImGuiColorEditFlags_NoOptions);
            SliderFloat("Красный",&v.color[0],0,1,"%.2f");
            SliderFloat("Зелёный",&v.color[1],0,1,"%.2f");
            SliderFloat("Синий",&v.color[2],0,1,"%.2f");
            SliderFloat("Прозрачность",&v.color[3],0,1,"%.2f");
            EndPopup();
        }
    } else {
        TextUnformatted(name);
        SetNextItemWidth(-1);
        InputTextWithHint("##input",label=="Файл"?"hit.wav":"Введите текст...",v.input,sizeof v.input);
    }
    PopID();
}

void Menu::Impl::panels() {
    const auto origin=GetCursorScreenPos();
    const float w=(bodyW-gap)/2;
    for(int col=0;col<2;++col) {
        float y=0;
        for(const auto& card:cards) {
            if(card.page!=page||!(card.mask&(1<<tab))||card.column!=col)continue;
            SetCursorScreenPos(xy(origin,col*(w+gap),y));
            float natural=20;
            for(const auto& field:card.fields)natural+=(field.kind==Number?38:field.kind==Choice||field.kind==Multi?48:field.kind==Picker?28:24);
            if(card.name=="aimvisual")natural+=180;
            float h=std::min(natural,bodyH-y);
            PushID(tab);
            if(BeginChild(card.name.c_str(),{w,h},ImGuiChildFlags_AlwaysUseWindowPadding)) {
                for(int i=0;i<int(card.fields.size());++i)widget(card.fields[i],fieldId(card,i,tab,0));
                if(card.name=="aimvisual") {
                    Separator();
                    TextWrapped("Маркер показывает выбранную точку для ручного наведения.");
                    Spacing();
                    TextWrapped("Жёлтый: видимость неизвестна. Фильтр видимости пропускает только подтверждённые цели.");
                    Spacing();
                    TextWrapped("FOV задан в экранных единицах интерфейса. Корпус — оценка между стопами и головой.");
                }
            }
            EndChild();PopID();y+=h+gap;
        }
    }
}

