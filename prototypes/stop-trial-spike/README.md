# Проба остановки на Unreal Engine 5.9

PROTOTYPE - NOT FOR PRODUCTION. Вопрос пробы: даёт ли Unreal Engine 5.9 реалистичную картинку на автобусной остановке первой зоны «КӨК ДАЛА» и с какой скоростью она идёт.

Статус: экспорт сцены проверен, сборка уровня в самом Unreal ещё ни разу не запускалась.

## Как собрать на любом компьютере

Нужны Windows, Unreal Engine 5.9, Git и 40 ГБ свободного места. Закройте Unreal и запустите из папки репозитория:

```powershell
powershell -ExecutionPolicy Bypass -File prototypes\stop-trial-spike\tools\unreal\stop_home.ps1 -Root D:\ue-projects -Open
```

`-Root` — рабочая папка без пробелов в пути, лучше на быстром диске. Туда попадают скачанные модели, готовый проект `StopTrial` и журнал `build.log`. Скрипт можно запускать повторно; уровень он при этом собирает заново.

## Что здесь лежит

| Папка | Что это |
| --- | --- |
| `StopTrial/` | проект Unreal, папку `Content` создаёт сборка |
| `source/` | уровень первой зоны и её модели, из них собирается остановка |
| `tools/unreal/` | экспорт сцены и сборка уровня в Unreal |
| `tools/make_zone1.py`, `tools/zone1_art.py`, `tools/scans/` | расчёты карты и моделей, нужны экспорту |

Сканы — с [Poly Haven](https://polyhaven.com), лицензия CC0. Файлы перенесены из ветки `claude/project-thread-vkglle` репозитория `DrakowaKZ/Own`, коммит `4ee6087`. Игра на O3DE осталась там.
