static const std::vector<Card> cards={
    {"player",0,3,0,{
        check("Включить",false,{check("Только видимые",false),check("Скрывать мёртвых",true)}),
        check("Рамки",false,{choice("Стиль рамки",{"Обычная","Уголки","Скруглённая"}),check("Заливка",false),number("Ширина рамки",.20f,.9f,.45f,"%.2f")}),check("Скелет",false),
        check("Линии",false,{choice("Откуда",{"Снизу","Из центра","Сверху"})}),check("Здоровье",false),check("Броня",false),
        check("Патроны",false),check("Имя",false),check("Оружие",false),check("Дистанция",false),
    }},
    {"detail",0,3,1,{
        check("Стрелки",false),
        check("Свечение",false),check("Трейлы",false),
        picker("Цвет видимых"),picker("Цвет за стеной"),
        picker("Цвет по умолчанию"),
    }},
    {"world",1,1,0,{
        check("Объекты",false),check("Гранаты",false),
    }},
    {"limits",1,1,1,{
        number("Макс. дистанция",5,1000,300,"%.0f"),
        number("Толщина линий",.5f,4,1.5f,"%.1f"),
        number("Длительность трейла",.1f,5,2,"%.1f с"),
        number("Размер текста",.7f,1.6f,1,"%.2f"),
    }},
    {"guides",2,1,0,{
        check("Прицел",false,{number("Размер",1,25,5,"%.0f пкс"),number("Зазор",0,20,2,"%.0f пкс"),check("Точка",false)}),check("Круг по центру",false),
        number("Радиус круга",10,400,100,"%.0f пкс"),check("Вотермарка",false),
    }},
    {"aim",2,2,0,{
        check("Аим",false),check("Только видимые",false),
        number("Радиус FOV",10,400,100,"%.0f пкс"),
        number("Макс. дистанция",5,1000,300,"%.0f"),
        choice("Точка наведения",{"Голова","Корпус"}),
        choice("Приоритет",{"К прицелу","По дистанции"}),
    }},
    {"aimvisual",2,2,1,{
        check("Круг FOV",true),check("Линия к цели",true),check("Инфо о цели",true),
    }},
};
