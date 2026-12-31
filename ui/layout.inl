static const std::vector<Card> cards={
    {"player",0,1,0,{
        check("Включить",false,{check("Только видимые",false),check("Скрывать мёртвых",true)}),
        check("Скелет",false),
        check("Линии",false,{choice("Откуда",{"Снизу","Из центра","Сверху"})}),check("Здоровье",false),
        check("Патроны",false),check("Имя",false),check("Оружие",false),check("Дистанция",false),
        check("Гранаты",false),
    }},
    {"detail",0,1,1,{
        check("Стрелки",false),
        check("Трейлы",false),
        picker("Цвет видимых"),picker("Цвет за стеной"),
        picker("Цвет по умолчанию"),
    }},
    {"limits",0,2,0,{
        number("Макс. дистанция",5,1000,300,"%.0f"),
        number("Толщина линий",.5f,4,1.5f,"%.1f"),
        number("Длительность трейла",.1f,5,2,"%.1f с"),
        number("Размер текста",.65f,1.4f,.85f,"%.2f"),
    }},
    {"guides",1,1,0,{
        check("Прицел",false,{number("Размер",1,25,5,"%.0f пкс"),number("Зазор",0,20,2,"%.0f пкс"),check("Точка",false)}),check("Круг по центру",false),
        number("Радиус круга",10,400,100,"%.0f пкс"),check("Вотермарка",false),
    }},
    {"aim",1,2,0,{
        check("Аим",false),check("Только видимые",false),
        number("Радиус FOV",10,400,100,"%.0f пкс"),
        number("Макс. дистанция",5,1000,300,"%.0f"),
        choice("Точка наведения",{"Голова","Корпус"}),
        choice("Приоритет",{"К прицелу","По дистанции"}),
    }},
    {"aimvisual",1,2,1,{
        check("Круг FOV",true),check("Линия к цели",true),check("Инфо о цели",true),
    }},
};
