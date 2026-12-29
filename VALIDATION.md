# Проверка BezWrite 0.4.5 — 2026-12-29

Основа: main b9246ac39f4b47f3d0dd6d9d2e7ac4ba63881116. Изменены лоадер,
настройки темы, README и состав выдаваемого артефакта. Путь запуска HUD,
полномочия и игровой decoder не расширяются.

## Выполнено локально

- Portable verification is defined by `TMPDIR="$PWD/.build/tmp" make -j4 verify`.
  This Windows session has no C++ compiler, Make, CMake, or Xcode, so that command
  could not be executed here. The available Python archive checks are environment
  dependent: symlink creation requires the Windows developer privilege, and the
  fixture executable permissions are not representable on this filesystem.
- Новые проверки Appearance: формат v3, round-trip тем и параметров, сохранение
  старого OLED при миграции v2, отклонение неверных motion/ambient, отдельная
  тёмная палитра и приоритет системного Reduce Motion.
- Workflow прочитан YAML-парсером, shell-этапы проверены через `bash -n`.
  Проверено, что upload-artifact остался один и его path — `dist/*.tipa`.
- `ios/Info.plist`: версия приложения и сборки 0.4.5. Версия CI читается из plist.
- Appearance v4 adds persisted `language` (`0 = Russian`, `1 = English`) while
  v1/v2/v3 settings load with Russian as the safe default. The loader settings
  tab and read-only HUD use the same language and accent state.
- Project UI code now enters through the `BezGUI` facade in `ui/BezGUI.hpp`;
  vendored Dear ImGui sources remain unchanged behind that facade.
- `git diff --check`: exit 0. Контрольные суммы исходников обновляются перед push.

## CI

Новый коммит проходит Linux checks, ASan/UBSan с проверкой утечек, native macOS
и сборку UIKit/Xcode для arm64 + arm64e. Пакет подписывается и проверяется,
проверяются ресурсы и иконка. Результат относится к точному SHA запуска Actions;
предыдущий успешный CI не считается компиляцией нового UIKit-кода.

Native macOS-проверка сохранения темы дополнена motion/ambient. Локально
Xcode, iOS SDK и iPhone отсутствуют; реальный внешний вид, VoiceOver и плавность
анимаций на телефоне здесь не проверены. Постоянные Core Animation-эффекты
ограничены видимым активным лоадером и учитывают Reduce Motion.

## Подтверждённое ограничение

BezWrite-diagnostics(3).txt: 0.4.4, iPhone14,3, iOS 17.2.1, UID/EUID 501.
Все операции подготовки успешны, затем сам posix_spawn возвращает EPERM до
входа в HUD. Эта ревизия не объявляется исправлением отказа исполнения ОС.
Без проверки на устройстве пакет не называется подтверждённо рабочим HUD.

Подробности темы: docs/LOADER_0.4.5.md. История предыдущего аудита ядра:
docs/AUDIT_0.4.4.md.
