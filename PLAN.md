# Current release: 0.4.8

All subsequent work uses main. Integrated expanded diagnostics; the latest attached log
is a 0.4.7 run with four EPERM failures and no storage write failures. The 0.4.8
release does not claim that the device execution restriction has been removed.
See ZIRTREST_STATE.md and docs/DIAGNOSTICS_045.md for current evidence.

## Historical 0.4.5 work

# BezWrite 0.4.5 — BezGUI

Основа: `main`, `dc6d1878fe61df4245c5e0df7399d6022a654a65`.
Публичный интерфейс: `ui/BezGUI.hpp`; реализация: `vendor/bezgui`.
Версия приложения сохраняется 0.4.5. Выдача: TIPA, arm64 + arm64e.

## Изменения

- [x] Сверить все 137 исходных файлов с Git blob SHA зафиксированной ревизии.
- [x] Объединить расходящиеся фасады в типизированный `ui/BezGUI.hpp`.
- [x] Переименовать файлы, include, namespace, типы, макросы и переменные реализации.
- [x] Обновить UIKit/Metal, меню, тесты, CMake и Make для BezGUI.
- [x] Удалить корневые дубликаты, исторические отчёты, индексы и старый план.
- [x] Удалить запрошенные разделы README; сохранить исходные лицензии.
- [x] Добавить проверку полноты SHA256SUMS и регрессии изменения/добавления/удаления файлов.
- [x] Выполнять preflight до сборки; native macOS checks до iOS build в Actions.
- [x] Исправить ошибки сборки callback-алиаса и доступа к языку меню;
  показывать подсказку акцента только при наведении.
- [x] Завершить локальную проверку и сборку текущего дерева.
- [x] Завершить Actions для точного commit SHA; проверить TIPA и обе архитектуры.
- [x] Очистить историческое соавторство и удалить одноразовый job очистки.

Публикация обновлённых исходников, GitHub Actions и очистка соавторства
в истории разрешены владельцем. Итоговый артефакт — только собранный TIPA.

## Порядок проверок до GitHub Actions

1. `python3 tools/checksums.py --write` после всех изменений исходников.
2. `make -j4 verify`: контрольные суммы и полнота манифеста, имена BezGUI,
   исходная лицензия, существующие проверки API/прав, shell syntax, C++ и Python.
3. ASan/UBSan с обнаружением утечек в отдельном каталоге сборки.
4. `git diff --check`; CMake/CTest локально при наличии CMake,
   обязательная проверка CMake/CTest в native macOS job.
5. Только затем публикация коммита и запуск GitHub Actions.

## GitHub Actions

`checks` → `native-checks` → `build-ios`: Linux verification и sanitizers,
native macOS adapters, затем Xcode arm64 + arm64e, подпись, ресурсы, TIPA.
Загрузка артефакта разрешена только после проверок обеих архитектур и пакета.
Внешняя ZIP-обёртка GitHub содержит только TIPA.

## Проверка результата

Локально: `make -j4 verify` прошёл, включая C++ проверки и 14 Python-тестов.
Фильтр сборочных каталогов ограничен корнем: workflow `build-ios.yml` и исходники
с префиксом `build-` включаются в манифест и публикуемое дерево.
Linux с LeakSanitizer и native macOS CMake/CTest прошли в Actions. Xcode также
успешно собрал и подписал arm64 + arm64e; после разделения jobs исправлено
создание `.build` перед сохранением entitlements в этапе проверки пакета.
ASan/UBSan прошли с `detect_leaks=0`: LeakSanitizer несовместим с трассировкой
текущей среды. В Actions `detect_leaks=1` сохранён. Локальный CMake отсутствует;
обязательные CMake/CTest выполняются на macOS перед iOS-сборкой.
YAML, shell-этапы workflow, ссылки документации и `git diff --check` проверены.
Очистка истории испытана на отдельном Git fixture: содержимое и метаданные
сохранены, посторонний трейлер соавторства не удаляется.

Изменение SHA-256 следует из изменения содержимого; для файлов без изменений
сохраняются исходные байты. SHA256SUMS описывает всё текущее дерево исходников,
исключая сам манифест, Git, сборочные каталоги и Python cache.
Переименование реализации не меняет происхождение стороннего кода:
copyright и лицензии сохранены в THIRD_PARTY_NOTICES.txt и vendor/bezgui/LICENSE.txt.

Прежний журнал устройства показывал `posix_spawn: EPERM` до `hud.entry`.
Компиляция и проверка архива не подтверждают запуск HUD на устройстве;
исправление EPERM в этой задаче не заявляется.

## История и финальная сборка

Run 52601454816 прошёл полностью: Linux с ASan/UBSan/LeakSanitizer,
native macOS CMake/CTest, Xcode arm64 + arm64e, codesign, ресурсы и TIPA.
Очистка истории завершена; проверены все 107 коммитов main — запрошенный
трейлер соавторства отсутствует. Деревья файлов, авторы, коммитеры и даты
сохранены. Одноразовый job очистки удалён из финального workflow.
Финальная ревизия снова проходит обычный pipeline checks → native-checks → build-ios.
