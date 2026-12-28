> Исторический отчёт. В текущей ревизии силуэты и OBJ-модели удалены; описание их кода ниже устарело. Актуальный статус: FEATURE_STATUS.md и ../VALIDATION.md.

# Конкретный перенос read-only логики Modemovsky

Примечание к русской ревизии: приведённые ниже результаты сборки относятся к предыдущей версии. Текущую версию по просьбе пользователя не собирали и не запускали; актуальный статус находится в `../VALIDATION.md`. Радар в текущем коде удалён.

Эта ревизия добавляет исполняемый C++ decoder `core/RecoveredRemaster.*`, а не только метаданные профиля. Его вызов подключён в `SnapshotReader::capture`, выбор — через `Profile.decoder`; JSON importer распознаёт `modemovsky-remaster-recovered`. Candidate profile входит в CMake iOS bundle и загружается при старте.

## Восстановлено и подключено

| Оригинальная функция / участок | Реализация BezWrite | Куда поступает результат |
|---|---|---|
| ResolveRemasterWorld, 0x1000936E4 | roots / visitLoopObjects | Корневые world/manager/camera для каждого снимка |
| GetRemasterPlayerList, 0x100093C54 | players / playerStorage | Список активных игроков, с повторной проверкой |
| GetRemasterNetObjectsByClass, 0x100093ABC | netObjects | Дополнительные network objects; фильтрация класса и дедупликация |
| GetRemasterMyId, 0x100093D78 | localOwner | Определение локального игрока и команды |
| GetRemasterPlayerOwnerId, 0x100093EA4 | owner | Связь player ↔ localOwner ↔ name |
| GetRemasterPlayerTeam, 0x100093E8C | team | Enemy/ally группы GUI |
| GetRemasterPlayerHP, 0x100093DD8 | health | HP текст; maxHealth не выдуман |
| GetRemasterPlayerArmory, 0x100093E34 | armory | Armor; вызывающий участок 0x10008DA54..0x10008DA7C проверяет именно `_rc_esp_armor` |
| GetRemasterPlayerTransforms, 0x100093EBC | transforms | Feet/head Transform wrappers |
| get_position_by_transform, 0x100093148 | position | World positions через TRS/parent hierarchy, не локальные позиции |
| GetRemasterVPMatrix, 0x100093F24 | cameraMatrix | Матрица для renderer и расчёта центра перспективной камеры |
| PNAME_Poll и helper, 0x100088DC4..0x1000892F0 | names | UTF-16 name list, owner ID mapping; Unicode сохранён |
| WorldToScreen, 0x100093358 | project | Проекция боксов, линий, подписей и направлений |
| NADE_Scan: обход net objects и получение позиции | optional network object capture | Только измеренные state и Transform position; типы гранат не придуманы |

Таблица не означает, что каждая инструкция оригинала восстановлена буквально. Перенос заменяет кеши и собственные блокировки чита на типизированный снимок и ограниченный reader. Ошибочные частичные чтения, циклы Transform и переполнение адресов отклоняются. Восстановленная TRS-формула проверена отдельно на вращении, переносе и неравномерном масштабе.

Источник: Modemovsky Mach-O SHA-256 `70eb658e504968c6ddff67e922c3b514c41282ce346d0facf6f1c9e8fb609316`. Полный рассмотренный текст ARM64: `recovered_remaster_evidence_arm64.txt`. Это значения из предоставленного чита, не доказательство их актуальности в установленном Remaster 1.2.0.

## Цепочка исполнения

`Velocity checkbox → VisualSettings → CaptureOptions → SnapshotReader → RecoveredRemaster → Frame → Overlay → ImGui draw-data → Metal renderer`.

Для basic ESP, HP/armor, names, team filters, lines, distance, arrows и position trails используются реальные результаты восстановленного decoder. При ошибке захвата и устаревании снимка игровые данные не выводятся. Имя не подставляется из тестовых данных.

## Идентичность без файла игры

Из подключённого через штатный task-port процесса можно читать dyld image list, находить UnityFramework и извлекать UUID из LC_UUID. В Session это отдельный шаг: `Inspect selected module`, затем явный выбор наблюдаемой идентичности. Штатный task-port остаётся обязательным, ошибки прав не обходятся. UUID после этого проверяется снова перед каждым capture. Выбор UUID подтверждает только выбранный runtime image; версия и правильность layout требуют проверки поведения.

Поиск image и UIKit workflow написаны, но ещё не собраны с реальным iOS SDK. Переносимый LC_UUID reader протестирован. Не выдавать эти два уровня проверки за одно и то же.

## Не перенесено полностью

- Weapon/ammo decoder и специфические weapon data; их отсутствие не замещено предполагаемыми полями.
- Полный набор костей игрока и skinned mesh decoding. Два wrapper-а feet/head не названы полным skeleton.
- MESH/GEOM world geometry, достоверный visibility/occlusion decoder.
- Original hit-event decoder, bullet tracers, footsteps/hit effects. Position trails в BezWrite не выдаются за эти события.
- Полная реконструкция Axiom chams. Общий renderer mesh silhouette существует, но ещё не питается восстановленным Axiom decoder.
- Native cross-app overlay-host. Обычный UIKit view не становится системным HUD.

Код записи, input synthesis, recoil/aim/skin patches и средства маскировки не перенесены. Наличие read-only пути не означает незаметность для игры.

## Проверки

`make -C BezWrite -j4 verify` — exit 0. Новый sparse-memory fixture проверяет весь путь root resolver → players → TRS world positions → owner/team/HP/armor/name → Frame, а UI-тест использует этот Frame. Дополнительно проверены scale/rotation/translation, циклические parent chains, неактивные игроки, слишком большие counts, partial reads и unknown UUID rejection. Runtime module identity reader проверен без фиктивного UUID. Проверки проходят на Linux; iOS host/Mach adapter/Metal и реальная игра не проверены.
