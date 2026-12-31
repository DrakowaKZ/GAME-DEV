# Структура проекта ASHIN

Основа для всех работ по игре. Каркас собран на Windows в UE 5.9.0: импорт 13 персонажей и тесты `Ashin.` прошли.

Версия движка — 5.9: её же требует проба `StopTrial` в этом репозитории. Справка в `docs/engine-reference/unreal` написана для 5.8, поэтому новые API сверяйте с документацией Epic.

## Код: `Source/Ashin/`

Один модуль `Ashin`. Заголовки лежат в `Public/<Папка>/`, реализация в `Private/<Папка>/`, тесты в `Private/Tests/`.

| Папка | Что внутри |
|---|---|
| `Core/Progress` | Прогресс главы: один источник данных для всех систем |
| `Core/Save` | Сохранения (работа «Интерфейс, журнал и сохранения») |
| `Player` | Ашин: движение, прыжки, перекат, захват края, камера, ввод |
| `Companion` | Боз Гурд |
| `Combat` | Посох, праща, здоровье, противники, Страж |
| `World` | Сцены, контрольные точки, переправа, знаки, переход семей, видения |
| `UI` | Экран, меню, журнал, карты. Строится на CommonUI |
| `Audio` | Звук и озвучка |

Каждая работа меняет свою папку. Правку в `Core`, `Ashin.uproject`, `Ashin.Build.cs` и `Default*.ini` делайте отдельным небольшим коммитом: эти файлы общие.

## Ресурсы: `Content/Ashin/`

| Папка | Что внутри |
|---|---|
| `Characters/<Имя>/` | Блюпринты и анимации персонажа |
| `Characters/<Имя>/Imported/` | Результат импорта FBX. В git не попадает |
| `Maps/Act1/` | `L_Act1` и сцены `L_Act1_01`…`L_Act1_08` |
| `Data/`, `Input/`, `UI/`, `Audio/`, `VFX/` | По назначению, внутри папка своей работы |

Репозиторий открытый, поэтому рисунки, FBX, импортированные модели и само ТЗ в него не добавляем. `.uasset`, `.umap` и `.wav` идут через Git LFS.

## Имена

| Вид | Пример |
|---|---|
| Классы C++ | `AAshinCharacter`, `UAshinProgressSubsystem` |
| Модель, скелет | `SK_BozGurd`, `SKEL_BozGurd` |
| Анимация, Anim Blueprint | `AS_Ashin_Run`, `ABP_Ashin` |
| Блюпринт, данные | `BP_Ashin`, `DA_Staff` |
| Ввод | `IA_Jump`, `IMC_Gameplay` |
| Виджет, уровень | `WBP_Journal`, `L_Act1_03` |
| Материал, эффект, звук | `M_Rock`, `NS_Dust`, `SW_StaffHit` |

Персонажи: `Ashin`, `BozGurd`, `CampAdult`, `GroupElder`, `ContenderTall`, `ContenderAgile`, `YoungTraveller`, `FutureTravellerA`, `FutureTravellerB`, `RubbleRunner`, `FlintSentinel`, `DustWhirl`, `PassGuardian`. Соответствие номерам FBX: `tools/import/act1_asset_names.json`.

## Идентификаторы и прогресс

Идентификаторы сцен, контрольных точек, предметов и карточек — это Gameplay Tags. Они попадают в сохранения, поэтому после выпуска их не переименовывают.

- Общие теги первого акта: `Config/Tags/Act1.ini` (`act1.scene03`, `act1.cp2`, `act1.item.staff`, `act1.encounter.dust_whirl`).
- Свои теги каждая работа добавляет в свой файл, например `Config/Tags/Act1Cards.ini`.
- Что игрок сделал, хранит только `UAshinProgressSubsystem`: `AddFact`, `HasFact`, `ReachCheckpoint`. Повторный `AddFact` возвращает `false`, поэтому награда не выдаётся дважды.
- Запись на диск подключает система сохранений через `GetSnapshot` и `RestoreSnapshot`.

Числа из ТЗ (урон, окна, дальность, буфер прыжка) храните в `DA_` или параметрах `UPROPERTY(EditDefaultsOnly)`, а не в коде.

## Оси и масштаб

1 единица = 1 см. X — вдоль уровня, Z — вверх, Y — глубина. Персонажи смотрят в +X, стоят корнем в нуле, поэтому поворот модели на −90° в блюпринте не нужен.

Сейчас модели — заготовки без UV-развёртки, для текстур её нужно сделать. У персонажей 01–09 Unreal при импорте пересоздал позу привязки, поэтому деформации в анимации нужно проверить глазами.

## Первый запуск на Windows

Нужны Unreal Engine 5.9, Visual Studio 2022 17.14 или новее с компонентами для C++ и Git LFS.

```bat
set UE_ROOT=<папка UE_5.9>
set ASHIN_ART_SOURCE=<папка с skeleton_manifest.json>
"%UE_ROOT%\Engine\Build\BatchFiles\Build.bat" AshinEditor Win64 Development -Project="<путь>\Ashin.uproject"
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<путь>\Ashin.uproject" -run=pythonscript -script="<путь>/tools/import/import_act1.py"
"%UE_ROOT%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "<путь>\Ashin.uproject" -ExecCmds="Automation RunTests Ashin.; Quit" -unattended -nullrhi -stdout
```

Unreal делит значение `-script` по пробелам. Если в пути к репозиторию есть пробел, скопируйте `tools/import` в папку без пробелов и укажите её. Импорт сверяет каждую кость с `skeleton_manifest.json` и пишет отчёт в `Saved/ImportReports/act1.json`.

У каждого персонажа свой скелет. У восьми людей одинаковая иерархия костей, поэтому общие анимации можно подключать через Compatible Skeletons.
