namespace {
constexpr std::size_t configLimit=1024*1024;
constexpr std::size_t profileLimit=128;
void encode(std::ostream& out,const Snapshot& snap) {
    out<<"velocity-ui-1 "<<snap.theme<<' '<<snap.values.size()<<'\n'<<std::setprecision(9);
    for(auto& [key,v]:snap.values) {
        out<<key<<' '<<v.n<<' '<<int(v.key)<<' '<<v.mode;
        for(float c:v.color)out<<' '<<c;
        out<<' '<<std::quoted(v.input)<<'\n';
    }
}
bool decode(std::istream& in,Snapshot& result) {
    Snapshot tmp;string magic;int count;
    if(!(in>>magic>>tmp.theme>>count)||magic!="velocity-ui-1"||tmp.theme<0||tmp.theme>=5||count<0||count>4096)return false;
    for(int i=0;i<count;i++) {
        string id,input;Value v;int key;
        if(!(in>>id>>v.n>>key>>v.mode)||id.size()>100||!std::isfinite(v.n)||fabsf(v.n)>100000||
           v.mode<0||v.mode>2||(key!=0&&(key<BezGUI::NamedKeyBegin||key>BezGUI::KeyMouseX2)))return false;
        v.key=BezGUI::Key(key);
        for(float& c:v.color)if(!(in>>c)||!std::isfinite(c)||c<0||c>1)return false;
        if(!(in>>std::quoted(input))||input.size()>=sizeof v.input)return false;
        memcpy(v.input,input.c_str(),input.size()+1);
        // Ignore retired silhouette and OBJ options without shifting other IDs.
        bool retired=false;
        for(const char* root:{"detail/1@0","detail/1@1","detail/6@0","detail/6@1"})
            if(id==root||id.starts_with(string(root)+"/"))retired=true;
        if(retired)continue;
        if(id=="world/2"||id=="world/3"||id=="world/4")continue;
        if(!tmp.values.emplace(id,v).second)return false;
    }
    result=std::move(tmp);return true;
}
std::filesystem::path withSuffix(std::filesystem::path path,const char* suffix){path+=suffix;return path;}
std::optional<string> readConfig(const std::filesystem::path& path) {
    std::ifstream in(path,std::ios::binary);if(!in)return {};
    string data(configLimit+1,'\0');in.read(data.data(),static_cast<std::streamsize>(data.size()));
    data.resize(static_cast<std::size_t>(in.gcount()));
    if(in.bad()||data.size()>configLimit)return {};
    return data;
}
string snapshotText(const Snapshot& snapshot){std::ostringstream out;encode(out,snapshot);return out.str();}
bool snapshotFrom(const string& data,Snapshot& result) {
    std::istringstream in(data);Snapshot candidate;
    if(!decode(in,candidate))return false;
    in>>std::ws;if(in.peek()!=std::char_traits<char>::eof())return false;
    result=std::move(candidate);return true;
}
bool profileSetFrom(const string& data,std::map<string,Snapshot>& result) {
    std::istringstream in(data);std::map<string,Snapshot> candidate;
    for(;;) {
        in>>std::ws;if(in.peek()==std::char_traits<char>::eof())break;
        string name;Snapshot snapshot;
        if(!(in>>std::quoted(name))||name.empty()||name.size()>128||name.find_first_not_of(' ')==string::npos||
           candidate.size()>=profileLimit||!decode(in,snapshot)||!candidate.emplace(name,std::move(snapshot)).second)return false;
    }
    result=std::move(candidate);return true;
}
bool writeConfig(const std::filesystem::path& path,const string& data,bool keepBackup) {
    if(path.empty()||data.size()>configLimit)return false;
    std::error_code ec;
    if(path.has_parent_path())std::filesystem::create_directories(path.parent_path(),ec);
    if(ec)return false;
    auto temp=withSuffix(path,".tmp");
    std::ofstream out(temp,std::ios::binary|std::ios::trunc);
    out.write(data.data(),static_cast<std::streamsize>(data.size()));out.close();if(!out)return false;
    if(keepBackup) {
        auto backupTemp=withSuffix(path,".bak.tmp"),backup=withSuffix(path,".bak");
        bool exists=std::filesystem::exists(path,ec);if(ec)return false;
        if(exists) {
            if(!std::filesystem::copy_file(path,backupTemp,std::filesystem::copy_options::overwrite_existing,ec)||ec)return false;
            std::filesystem::rename(backupTemp,backup,ec);if(ec)return false;
        }
    }
    // POSIX rename replaces only this app's preferences after the new file is complete.
    std::filesystem::rename(temp,path,ec);return !ec;
}
}
void Menu::Impl::readProfiles() {
    if(file.empty())return;
    if(auto data=readConfig(file);data&&profileSetFrom(*data,profiles)){profilesPrimaryValid=true;return;}
    auto backup=readConfig(withSuffix(file,".bak"));
    if(backup&&profileSetFrom(*backup,profiles)){status="Список профилей загружен из резервной копии";return;}
    std::error_code ec;
    if(std::filesystem::exists(file,ec))status="Файл профилей повреждён или недоступен";
}
void Menu::Impl::readCurrent() {
    if(file.empty())return;
    auto active=withSuffix(file,".current");
    if(auto data=readConfig(active);data&&snapshotFrom(*data,current)) {
        currentPrimaryValid=true;lastSavedCurrent=snapshotText(current);autosaveStatus="Настройки восстановлены";return;
    }
    if(auto data=readConfig(withSuffix(active,".bak"));data&&snapshotFrom(*data,current)) {
        lastSavedCurrent=snapshotText(current);autosaveStatus="Настройки загружены из резервной копии";return;
    }
    autosaveStatus="Автосохранение включено";
}
bool Menu::Impl::writeProfiles(const std::map<string,Snapshot>& candidate,bool backup) {
    if(candidate.size()>profileLimit)return false;
    std::ostringstream data;
    for(const auto& [name,snapshot]:candidate){data<<std::quoted(name)<<'\n';encode(data,snapshot);}
    if(!file.empty()&&!writeConfig(file,data.str(),backup&&profilesPrimaryValid))return false;
    profiles=candidate;profilesPrimaryValid=!file.empty();return true;
}
bool Menu::Impl::saveCurrent(bool force) {
    if(file.empty())return false;
    const auto now=std::chrono::steady_clock::now();
    if(!force&&now-lastAutosaveAttempt<std::chrono::seconds(1))return true;
    lastAutosaveAttempt=now;auto data=snapshotText(current);
    if(data==lastSavedCurrent)return true;
    if(!writeConfig(withSuffix(file,".current"),data,currentPrimaryValid)) {
        autosaveStatus="Не удалось сохранить текущие настройки";return false;
    }
    currentPrimaryValid=true;lastSavedCurrent=std::move(data);autosaveStatus="Все изменения сохранены";return true;
}
void Menu::Impl::restoreProfiles() {
    auto data=file.empty()?std::optional<string>{}:readConfig(withSuffix(file,".bak"));
    std::map<string,Snapshot> candidate;
    if(!data||!profileSetFrom(*data,candidate)){status="Доступной копии профилей нет";return;}
    if(!writeProfiles(candidate,false)){status="Не удалось восстановить профили";return;}
    selected.clear();profileLabel[0]=0;status="Список профилей восстановлен из копии";
}
void Menu::Impl::restoreCurrent() {
    auto active=withSuffix(file,".current");
    auto data=file.empty()?std::optional<string>{}:readConfig(withSuffix(active,".bak"));Snapshot candidate;
    if(!data||!snapshotFrom(*data,candidate)){status="Доступной копии настроек нет";return;}
    auto text=snapshotText(candidate);
    if(!writeConfig(active,text,false)){status="Не удалось восстановить настройки";return;}
    current=std::move(candidate);lastSavedCurrent=std::move(text);currentPrimaryValid=true;
    selected.clear();profileLabel[0]=0;status=autosaveStatus="Настройки восстановлены из копии";
}
void Menu::Impl::configs() {
    BeginChild("cfg_panel",{bodyW,bodyH},BezGUI::ChildFlagsAlwaysUseWindowPadding);
    TextUnformatted("ПРОФИЛИ");SameLine();TextDisabled("%zu / %zu",profiles.size(),profileLimit);
    Separator();
    float available=GetContentRegionAvail().x;
    BeginChild("cfg_left",{available*.42f,0});
    SetNextItemWidth(-1);InputTextWithHint("##cfg_search","Поиск профиля...",filter,sizeof filter);
    BeginChild("cfg_list",{0,-40},BezGUI::ChildFlagsAlwaysUseWindowPadding);
    bool any=false;
    for(const auto& [name,snapshot]:profiles) {
        if(lower(name).find(lower(filter))==string::npos)continue;
        any=true;PushID(name.c_str());auto p=GetCursorScreenPos();
        if(Selectable("##profile",selected==name,0,{0,35})) {
            current=snapshot;selected=name;std::snprintf(profileLabel,sizeof profileLabel,"%s",name.c_str());status="Профиль загружен";confirm=0;
        }
        auto color=themes[snapshot.theme].accent;
        GetWindowDrawList()->AddCircleFilled(xy(p,8,17),3.5f,color);
        GetWindowDrawList()->PushClipRect(xy(p,19,0),xy(p,GetContentRegionAvail().x,35),true);
        text(xy(p,21,9),name.c_str(),selected==name?colors.accent:colors.text);
        GetWindowDrawList()->PopClipRect();PopID();
    }
    if(!any)TextDisabled("Профили не найдены");
    EndChild();
    if(Button("Вернуть профили",{-1,28}))restoreProfiles();
    if(IsItemHovered())SetTooltip("Восстановить весь список профилей из последней резервной копии");
    EndChild();SameLine();
    BeginChild("cfg_right",{0,0});
    TextUnformatted("Текущие настройки");TextWrapped("%s",autosaveStatus.c_str());
    SetNextItemWidth(-1);InputTextWithHint("##profile_name","Имя профиля...",profileLabel,sizeof profileLabel);
    float buttonW=(GetContentRegionAvail().x-8)*.5f;
    bool nameValid=profileLabel[0]&&string(profileLabel).find_first_not_of(' ')!=string::npos;
    BeginDisabled(!nameValid);
    if(Button("Сохранить",{buttonW,28})) {
        auto candidate=profiles;candidate[profileLabel]=current;
        if(writeProfiles(candidate)){selected=profileLabel;status="Профиль сохранён";}else status="Не удалось сохранить профиль";
        confirm=0;
    }
    EndDisabled();SameLine();
    if(Button("Сохранить сейчас",{buttonW,28}))status=saveCurrent(true)?"Текущие настройки сохранены":"Не удалось сохранить настройки";
    if(GetTime()>timeout)confirm=0;
    BeginDisabled(selected.empty());
    if(Button(confirm==2?"Точно удалить?":"Удалить",{buttonW,28})) {
        if(confirm==2) {
            auto candidate=profiles;candidate.erase(selected);
            if(writeProfiles(candidate)){selected.clear();profileLabel[0]=0;status="Профиль удалён";}else status="Не удалось удалить профиль";
            confirm=0;
        }else {confirm=2;timeout=GetTime()+3;}
    }
    EndDisabled();SameLine();
    if(Button(confirm==1?"Точно сбросить?":"Сбросить",{buttonW,28})) {
        if(confirm==1){current={};selected.clear();profileLabel[0]=0;status="Настройки сброшены";confirm=0;}
        else {confirm=1;timeout=GetTime()+3;}
    }
    if(Button("Импорт",{buttonW,28})) {
        const char* data=GetClipboardText();Snapshot candidate;status="В буфере обмена нет подходящего профиля";
        if(data&&std::char_traits<char>::length(data)<=configLimit&&snapshotFrom(data,candidate)) {
            current=std::move(candidate);selected.clear();profileLabel[0]=0;status="Импортировано. Укажите имя для сохранения";
        }
    }
    SameLine();if(Button("Экспорт",{buttonW,28})) {
        auto data=snapshotText(current);SetClipboardText(data.c_str());status="Настройки скопированы в буфер обмена";
    }
    if(Button("Вернуть настройки",{-1,28}))restoreCurrent();
    if(IsItemHovered())SetTooltip("Восстановить предыдущие текущие настройки, не изменяя список профилей");
    Separator();
    TextWrapped("%s",status.empty()?"Выберите профиль слева или сохраните текущие настройки под новым именем.":status.c_str());
    TextDisabled("Импорт и экспорт — через буфер обмена.");
    TextWrapped("Настройки сохраняются автоматически. Резервная копия содержит предыдущую сохранённую версию.");
    EndChild();EndChild();
}
