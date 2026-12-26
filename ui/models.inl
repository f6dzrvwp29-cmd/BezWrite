void Menu::Impl::models(Menu& host) {
    BeginChild("models",{bodyW,bodyH},ImGuiChildFlags_AlwaysUseWindowPadding);
    TextUnformatted("СВОЯ МОДЕЛЬ");SameLine();TextDisabled("OBJ / статическая геометрия");Separator();
    if(Button("Импорт OBJ",{155,28}))host.importModelRequested=true;
    SameLine();BeginDisabled(!host.customModel);
    if(Button("Удалить модель",{155,28}))host.clearModelRequested=true;
    EndDisabled();
    TextWrapped("%s",host.modelName.c_str());TextWrapped("%s",host.modelStatus.c_str());
    if(host.customModel) {
        const auto& mesh=*host.customModel;
        TextDisabled("Вершин: %zu / треугольников: %zu",mesh.vertices.size(),mesh.indices.size()/3);
        const auto p=GetCursorScreenPos();const float w=GetContentRegionAvail().x,h=125;
        InvisibleButton("model preview",{w,h});auto* dl=GetWindowDrawList();
        dl->AddRectFilledMultiColor(p,xy(p,w,h),alpha(colors.dark,255),alpha(colors.elevated,255),alpha(colors.accent,35),alpha(colors.dark,255));
        dl->AddRect(p,xy(p,w,h),alpha(colors.accent,70),8);
        for(int i=1;i<8;i++)dl->AddLine(xy(p,i*w/8,0),xy(p,i*w/8,h),alpha(colors.accent,14));
        for(int i=1;i<5;i++)dl->AddLine(xy(p,0,i*h/5),xy(p,w,i*h/5),alpha(colors.accent,14));
        dl->AddLine(xy(p,w*.5f-45,110),xy(p,w*.5f+45,110),alpha(colors.accent,110),1);
        float angle=float(GetTime()*.45),c=std::cos(angle),s=std::sin(angle);
        auto point=[&](bezwrite::Vec3 v){float x=v.x*c+v.z*s,z=-v.x*s+v.z*c;return xy(p,w*.5f+x*90,108-v.y*85+z*18);};
        std::size_t count=std::min<std::size_t>(mesh.indices.size(),3000);
        for(std::size_t i=0;i+2<count;i+=3) {
            auto a=mesh.indices[i],b=mesh.indices[i+1],d=mesh.indices[i+2];
            if(a>=mesh.vertices.size()||b>=mesh.vertices.size()||d>=mesh.vertices.size())continue;
            auto v0=point(mesh.vertices[a]),v1=point(mesh.vertices[b]),v2=point(mesh.vertices[d]);
            dl->AddTriangleFilled(v0,v1,v2,alpha(colors.accent,36));
            dl->AddTriangle(v0,v1,v2,alpha(colors.accent,185),.7f);
        }
        if(mesh.indices.size()>count)TextDisabled("Предпросмотр ограничен 1000 треугольниками.");
    }
    TextWrapped("Откройте «Игроки», выберите противников или союзников и включите «Своя модель OBJ». Параметры модели открываются кнопкой с тремя точками.");
    TextWrapped("Ось высоты — Y. Поза статическая; материалы, текстуры и анимация не импортируются.");
    EndChild();
}
