static const std::vector<Card> cards={
    {"player",0,1,0,{
        check("Включить",false,{check("Только видимые",false),check("Скрывать мёртвых",true)}),
        check("Скелет",false),
        check("Линии",false,{choice("Откуда",{"Снизу","Из центра","Сверху"}),number("Толщина",.8f,3.5f,1.6f,"%.1f"),number("Прозрачность",.2f,1.f,.85f,"%.2f")}),
        check("Здоровье",false),
        check("Патроны",false),check("Имя",false),
        check("Оружие",false,{choice("Стиль",{"Иконка и текст","Только иконка","Только текст"}),number("Размер иконки",.7f,1.5f,1.f,"%.2f")}),
        check("Гранаты",false,{check("Название",true),check("Круг-маркер",true),check("Линия к гранате",false),number("Размер маркера",4,18,7,"%.0f")}),
    }},
    {"detail",0,1,1,{
        check("Стрелки",false),
        check("Трейлы",false),
        picker("Цвет видимых"),picker("Цвет за стеной"),
        picker("Цвет по умолчанию"),
    }},
    {"aim",1,1,0,{
        check("Аим",false),check("Только видимые",false),
        number("Радиус FOV",10,400,100,"%.0f пкс"),
        number("Макс. дистанция",5,1000,1000,"%.0f"),
        choice("Точка наведения",{"Голова","Корпус"}),
        choice("Приоритет",{"К прицелу","По дистанции"}),
    }},
    {"aimvisual",1,1,1,{
        check("Круг FOV",true),check("Линия к цели",true),check("Инфо о цели",true),
    }},
    {"guides",1,2,0,{
        check("Прицел",false,{number("Размер",1,25,5,"%.0f пкс"),number("Зазор",0,20,2,"%.0f пкс"),check("Точка",false)}),check("Круг по центру",false),
        number("Радиус круга",10,400,100,"%.0f пкс"),
    }},
    {"widgets",2,1,0,{
        check("Виджет FPS",false),
        check("Виджет времени",false),
        check("Вотермарка",false),
        check("Пинг",false),
        check("Скрыть на скриншотах",false),
    }},
    {"limits",2,1,1,{
        number("Толщина линий",.5f,3.5f,1.5f,"%.1f"),
        number("Длительность трейла",.1f,5,2,"%.1f с"),
        number("Размер текста ESP",.65f,1.35f,.85f,"%.2f"),
        number("Шрифт меню",.34f,.48f,.40f,"%.2f"),
    }},
};
