# Standalone HUD, 0.4.1

Цель: отдельный BezWrite в IPA/TIPA, установленная игра, RootHide / rootless и iOS 15–17.3.1. Это целевой диапазон, а не результат проверки каждого устройства. Rootful и отдельные tweak/deb пакеты не собираются.

Start запрашивает запуск собственного бинарника в режиме HUD с унаследованной учётной записью приложения (см. HUD_IDENTITY_0.4.3.md). Отказ ОС не обходится. Лоадер ждёт подтверждения готовности через pipe и только затем открывает standoff2://. Поток чтения работает в отдельном HUD-процессе, автоматически ищет Standoff2 с bundle ID com.axlebolt.standoff2 и проверяет UUID UnityFramework. Обычная смена расширения IPA на TIPA не предоставляет эти возможности.

HUD использует UIKit plugin initialization, SBSAccessibilityWindowHostingController, FBSOrientationObserver и события Accessibility для собственного меню. События за пределами меню и кнопки не сохраняются; ввод в игру не генерируется. Окно не скрывается от записи экрана. HUD показывается только над целевой игрой; при переключении приложения чтение приостанавливается. Остановка выполняется из лоадера.

Привязки private API сверены с Lessica/TrollSpeed, MIT, commit a609be260c8261ead36509c3bc4ded8479da9c40: HUDApp.mm, HUDHelper.mm, HUDMainApplication.mm, HUDMainApplicationDelegate.mm и headers. Лицензия включена в THIRD_PARTY_NOTICES и ресурсы приложения. Дизассемблирование UIKit, обход PAC и патчи ОС не добавлены. Используются только разрешённые средой task ports.

Пути бинарника и каталога данных берутся из установленного приложения. Нет фиксированных /var/jb, LaunchDaemons или отдельного deb. RootHide использует динамический jbroot: https://github.com/owngoal-dev/Relaxin ; https://github.com/lansonsam/TrollStore-roothide .

На реальном iPhone этот код ещё не проверен. Private API, разрешения подписи и прежний decoder layout требуют проверки на устройстве. Ошибки подготовки HUD возвращаются в лоадер; ошибки чтения показываются в HUD. Пустое окно или принятие openURL не считаются подтверждением работы чтения.
