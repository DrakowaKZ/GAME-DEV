# PROTOTYPE - NOT FOR PRODUCTION
# Собирает пробную остановку на Unreal Engine 5.9: берёт файлы из этой копии репозитория, скачивает подробные модели, готовит модели, строит уровень. Можно запускать повторно.
param([string]$Root = 'C:\ue-projects', [ValidateSet('2k', '4k', '8k')][string]$Detail = '4k', [string]$EngineFolder, [switch]$Open)
$ErrorActionPreference = 'Stop'
$code = (Resolve-Path "$PSScriptRoot\..\..").Path
if ($Root -match '\s') { throw 'Остановка: в пути рабочей папки не должно быть пробелов.' }
function Ok($text) { if ($LASTEXITCODE) { throw "Остановка: $text" } }

$places = @()
if ($EngineFolder) { $places += $EngineFolder }
$list = "$env:ProgramData\Epic\UnrealEngineLauncher\LauncherInstalled.dat"
if (Test-Path $list) { $places += (Get-Content $list -Raw | ConvertFrom-Json).InstallationList | Where-Object { $_.AppName -like 'UE_5.9*' } | ForEach-Object { $_.InstallLocation } }
$builds = Get-ItemProperty 'HKCU:\SOFTWARE\Epic Games\Unreal Engine\Builds' -ErrorAction SilentlyContinue
if ($builds) { $places += $builds.PSObject.Properties | Where-Object { $_.Name -notlike 'PS*' } | ForEach-Object { $_.Value } }
$system = Get-ItemProperty 'HKLM:\SOFTWARE\EpicGames\Unreal Engine\5.9' -ErrorAction SilentlyContinue
if ($system) { $places += $system.InstalledDirectory }
$places += "$env:ProgramFiles\Epic Games\UE_5.9", "$env:USERPROFILE\Epic Games\UE_5.9", 'D:\Epic Games\UE_5.9', 'F:\Epic Games\UE_5.9'
$engine = $places | Where-Object { $_ -and (Test-Path "$_\Engine\Build\Build.version") -and (Test-Path "$_\Engine\Binaries\Win64\UnrealEditor-Cmd.exe") } | Where-Object {
    $v = Get-Content "$_\Engine\Build\Build.version" -Raw | ConvertFrom-Json; $v.MajorVersion -eq 5 -and $v.MinorVersion -eq 9 } | Select-Object -First 1
if (!$engine) { throw 'Остановка: не найден Unreal Engine 5.9. Установите его в Epic Games Launcher и запустите снова.' }
if (Get-Process UnrealEditor, UnrealEditor-Cmd -ErrorAction SilentlyContinue) { throw 'Остановка: открыт Unreal. Сохраните работу, закройте его и запустите снова.' }
$free = (Get-PSDrive $Root.Substring(0, 1)).Free / 1GB
if ($free -lt 40) { throw "Остановка: на диске свободно $([int]$free) ГБ, нужно хотя бы 40." }
Write-Host "Unreal: $engine"

Write-Host '1/4 Копирую проект в рабочую папку'
foreach ($need in "$code\source\Levels\Steppe1\Steppe1.prefab", "$code\source\Zones\Zone1") { if (!(Test-Path $need)) { throw "Остановка: в копии репозитория нет $need" } }
$ProgressPreference = 'SilentlyContinue'
New-Item -ItemType Directory -Force "$Root\StopTrial" | Out-Null
Copy-Item "$code\StopTrial\*" "$Root\StopTrial" -Recurse -Force

Write-Host '2/4 Готовлю Python'
$python = Get-ChildItem "$engine\Engine\Binaries\ThirdParty\Python3" -Recurse -Filter python.exe | Where-Object { $_.FullName -match '\\Win64\\python\.exe$' } | Select-Object -First 1
if (!$python) { throw 'Остановка: в папке Unreal не найден Python' }
if (!(Test-Path "$Root\venv\Scripts\python.exe")) { & $python.FullName -m venv "$Root\venv"; Ok 'не создалось окружение Python' }
& "$Root\venv\Scripts\python.exe" -m pip install --quiet --disable-pip-version-check numpy pillow; Ok 'не установились numpy и pillow'

Write-Host '3/4 Скачиваю подробные модели и готовлю сцену'
& "$Root\venv\Scripts\python.exe" "$code\tools\unreal\export_scene.py" "$code\source" "$Root\stop-source" --dense "$Root\polyhaven" $Detail; Ok 'не подготовилась сцена'

Write-Host '4/4 Собираю уровень в Unreal. В первый раз это долго, окно не закрывайте'
$log = "$Root\build.log"
if (Test-Path $log) { Remove-Item $log }
# В пути репозитория могут быть пробелы, а Unreal делит эту строку по ним: запускаем копию
Copy-Item "$code\tools\unreal\build_stop.py" "$Root\build_stop.py" -Force
$script = "$Root\build_stop.py $Root\stop-source".Replace('\', '/')
$run = Start-Process "$engine\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "`"$Root\StopTrial\StopTrial.uproject`" -ExecutePythonScript=`"$script`" -unattended -nosplash -nop4 -abslog=`"$log`"" -PassThru -Wait -NoNewWindow
$lines = Select-String -Path $log -Pattern 'STOP: |STOP PROBLEM|LogPython: Error' | ForEach-Object { $_.Line }
$lines | Select-Object -Last 40 | ForEach-Object { Write-Host $_ }
if (!($lines -match 'BUILD OK')) { throw "Остановка: уровень собран не полностью. Подробности в $log" }
Write-Host "Готово: $Root\StopTrial\StopTrial.uproject"
if ($Open) { Start-Process "$Root\StopTrial\StopTrial.uproject" }
