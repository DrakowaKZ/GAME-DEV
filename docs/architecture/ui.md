# Интерфейс: как пользоваться

Экраны собраны в C++ (`Source/Ashin/UI`), подписи лежат в `Content/Ashin/UI/Text/ST_UI.csv`.

## Что вызывать

| Событие | Вызов |
|---|---|
| Игрок вошёл в уровень | `UAshinMenuSubsystem::HandleHeroReady()`; у героя уже подключено. В игре из слота показывает карту акта и карточки знакомства, если их ещё не было. Уровень, открытый без слота, начинается сразу |
| Реплика во время игры | `UAshinVoiceSubsystem::PlayLine`; субтитр появится сам |
| Нажата кнопка паузы | `UAshinMenuSubsystem::TogglePause()`; у героя уже подключено |
| Открыть карточку журнала | `UAshinProgressSubsystem::AddFact(act1.card.…)`. Больше ничего вызывать не нужно |
| Нажата кнопка журнала | `UAshinJournalSubsystem::ToggleJournal()`; у героя уже подключено |
| Игрок получил управление героем | `UAshinUiSubsystem::AttachHero(боевой компонент)`; у героя уже подключено. Здоровье видно только в бою |
| Подсказка у предмета | виджет `UAshinInputPrompt`, `SetAction(действие, текст)` |

Обе подсистемы берутся у `ULocalPlayer`. Полноэкранная страница сама ставит игру на паузу и возвращает управление при закрытии.

## Стартовое меню

Открывается в пустом уровне: `/Engine/Maps/Entry?game=/Script/Ashin.AshinMenuGameMode`.
«Новая игра» и «Продолжить» загружают слот и открывают уровень по сцене из записи: `act1.scene03` это `/Game/Ashin/Maps/Act1/L_Act1_03`. Поэтому уровень при входе должен вызвать `UAshinProgressSubsystem::EnterScene`, а место героя восстановить по контрольной точке.

## Кнопки

Клавиши обоих устройств хранит `FAshinKeyBindings`, исходные записаны там же. Меняет их страница `UAshinControlsMenu` через `UAshinInputSubsystem::SetKey`; игра и подсказки узнают новые клавиши сразу. Новое действие добавляют в `AshinKeyBindings.cpp`, в `UAshinInputActions::MapKeys` и в `ST_UI.csv` под ключом `action.<имя>`. Клавишу в коде не писать, спрашивать `GetBindings().Find`.

## Журнал

`Content/Ashin/Journal/Cards.csv` перечисляет записи: факт прогресса, раздел, категория. Название лежит в `ST_UI.csv` под ключом `card.<факт>`. Тексты карточек лежат рядом в `CardTexts.csv`; этого файла в открытом репозитории нет, без него карточка показывает только название.

## Снимки экранов

`UnrealEditor-Cmd.exe Ashin.uproject /Engine/Maps/Entry -game -windowed -ResX=1280 -ResY=720 -ExecCmds="Ashin.UiShots"`

Файлы: `Saved/Screenshots/AshinUI`. Проверяем 1280×720 и 1920×1080.
