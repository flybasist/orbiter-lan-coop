[English](../QUICKSTART.md) · **Русский**

# Быстрый старт для разработчика

**Нужен готовый плагин, а не сборка?** Вам в [PACKAGE.md](PACKAGE.md).

Подготовка окружения разработчика (Windows и сборка Orbiter из исходников на базовом
коммите), сборка плагина и запуск хоста и клиента. Команды взяты из `COMPILE.md` и
`CMakePresets.json` репозитория Orbiter. На стенде Windows 11 ARM (этап 0,
[PLAN.md](PLAN.md)) проверены полная сборка с D3D9Client, ядра SPICE, загрузка плагина,
запуск без графики и две копии с картинкой.

## 1. Требования

- Windows 10/11 x64 (или Windows 11 ARM: Orbiter x64 работает через эмуляцию).
- Около 10 ГБ на диске для исходников, сборки и текстур.
- Доступ в интернет на время установки зависимостей.

## 2. Подготовка окружения

1. **Visual Studio** 2022 или 2026 (подойдёт бесплатная Community) с набором
   «Desktop development with C++» и компонентом «C++ MFC» во вкладке Individual Components.
2. **DirectX SDK (June 2010):** https://www.microsoft.com/en-us/download/details.aspx?id=6812.
   Если уже установлен Visual C++ 2010 Redistributable, установщик падает с ошибкой S1023 и
   SDK **не ставит** (в каталоге остаётся одна папка `system`). Проверяйте по файлу
   `Include\d3dx9.h`. Обход от Microsoft: удалить Visual C++ 2010 Redistributable, поставить
   SDK, вернуть Redistributable. Так делает скрипт `tools/stands/setup-windows.ps1`.
3. **Git для Windows:** https://git-scm.com/install/windows.
4. **Python 3.13+** — только если собирать скриптом `compileOrbiter.py` (см. ниже).

## 3. Сборка Orbiter

Вариант А — скрипт из репозитория Orbiter (сам ставит зависимости, собирает и создаёт
каталог `install` с готовым к запуску Orbiter). Скачайте репозиторий, перейдите на базовый
коммит и запустите `compileOrbiter.py`, в меню выберите пункт 3 (сборка локального репозитория).

Вариант Б — вручную, из «x64 Native Tools Command Prompt for VS»
(на Windows ARM — среда кросс-сборки под x64):

```bat
git clone https://github.com/orbitersim/orbiter.git
cd orbiter
git checkout df8e7281
cmake --preset windows-x64-release
cmake --build --preset windows-x64-release
```

Сборка появится в `out\build\windows-x64-release`, готовая к запуску установка — после
`cmake --install out\build\windows-x64-release` в `out\install\windows-x64-release`.

Что выяснилось на стенде:

- **Windows 11 ARM.** Сборка x64 идёт из обычной среды `vcvarsall.bat x64`: компилятор x64
  работает через эмуляцию. Настройка CMake (с загрузкой сторонних библиотек) — около 4 минут,
  сборка — около 6 минут на 4 ядрах.
- **Без DirectX SDK собрать полный Orbiter нельзя.** С `-DORBITER_BUILD_D3D9CLIENT=OFF` падает
  LuaInterpreter: ему нужен `gcCoreAPI.h`, который появляется только при сборке D3D9Client.
  Цели `Orbiter` и `Orbitersdk` (так собирает CI) при этом собираются. Каталог сборки не
  заменяет установку: часть модулей (атмосферы планет) Orbiter ищет там, куда их кладёт
  только `cmake --install`.

## 4. Первый запуск

1. Текстуры планет в репозиторий не входят. Укажите каталог с ними переменной
   `ORBITER_PLANET_TEXTURE_INSTALL_DIR` до сборки или параметром `PlanetTexDir` в `Orbiter.cfg`
   после (например, каталог `Textures` установленного Orbiter 2016; в релизе 2024 текстур Земли нет).
2. **Ядра SPICE обязательны.** Без `Kernels\orbiter.bsp` (1,6 ГБ) Orbiter закрывает сессию
   сразу после запуска (`SUN - Couldn't load kernel`). Архивы — по ссылкам из `COMPILE.md`
   Orbiter, раздел SPICE: `Kernels.7z` (1,2 ГБ) распаковывается в `Kernels`, `Textures.7z` — в
   `Textures`. Для второй копии Orbiter на той же машине `orbiter.bsp` можно не копировать, а
   сделать жёсткую ссылку (`mklink /H`).
3. Запустите Orbiter, во вкладке Modules включите графический клиент D3D9Client, откройте
   сценарий с DeltaGlider и убедитесь, что всё летает. Без лаунчера: `Orbiter.exe -s
   "Checklists\Quickstart" -p D3D9Client`.
4. **Текстур Земли нет ни в сборке, ни в `Textures.7z`, ни в релизе Orbiter на GitHub** — они
   ставятся отдельным пакетом. Без них D3D9Client при старте показывает окно «Surface textures
   are missing for Earth» и ждёт нажатия OK. Для проверок, где поверхность не важна, хватит
   пустого каталога `Textures\Earth`: окна не будет, Земля будет без текстуры.
   Для сценариев на Луне так же нужен `Textures\Moon`.

## 5. Сборка плагина OLC

Плагину нужны заголовки SDK и две библиотеки из сборки Orbiter (раздел 3). Соберите
каталог SDK, например `C:\olc\orbiter-sdk`:

- `include` — копия `Orbitersdk\include` из репозитория Orbiter;
- `lib\Orbiter.lib` и `lib\Orbitersdk.lib` — из каталога сборки Orbiter
  (`out\build\windows-x64-release`, поиском по имени файла).

Затем в той же командной строке x64 из каталога OLC:

```bat
cmake -S . -B orbiter-lan-coop.out -G Ninja -DCMAKE_BUILD_TYPE=Release -DOLC_ORBITER_SDK_DIR=C:\olc\orbiter-sdk
cmake --build orbiter-lan-coop.out
ctest --test-dir orbiter-lan-coop.out
```

Готовый плагин — `orbiter-lan-coop.out\plugin\OrbiterLanCoop.dll`. Скопируйте его в
`Modules\Plugin` Orbiter и включите во вкладке Modules. Как запустить хост и клиент —
раздел 6.

То же самое делает сборка в GitHub Actions (`.github/workflows/build.yml`): она собирает
ядро Orbiter из базового коммита и выкладывает DLL как артефакт `OrbiterLanCoop-x64`. Отдельное задание на Linux собирает и проверяет только сетевое ядро.

## 6. Запуск хоста и клиента

1. Скопируйте `OrbiterLanCoop.dll` в `Modules\Plugin` обеих копий Orbiter (хоста и клиента)
   и включите плагин во вкладке Modules или ключом `-p OrbiterLanCoop`.
2. В Launchpad на вкладке «Extra» откройте пункт «OLC - LAN co-op»: роль, адрес хоста, порт,
   имя игрока. Настройки сохраняются в `Config\OrbiterLanCoop.cfg` (пример с пояснениями —
   `plugin/OrbiterLanCoop.cfg`; без графики, по SSH, файл пишут руками).
3. Хост (`host`) запускает любой сценарий как обычно.
4. Клиент (`client`) нажимает «Connect» в том же окне: плагин получает мир хоста, записывает
   его в `Scenarios\OLC\Host world.scn` и сам запускает. Через 20–40 с пилот в мире хоста.
   Запасной путь — запустить этот сценарий вручную или тот же сценарий, что у хоста:
   клиент подключается при старте любой сессии, недостающие корабли создаёт, лишние удаляет.
5. В `Orbiter.log` обоих — строки `OLC ...`: подключение, раз в 10 с статистика
   (задержка, принятые пакеты, расхождение сим-времени).

На всех копиях выключите столкновения кораблей (`VesselCollision = FALSE` в `Orbiter.cfg`, в пакете
так и есть): на клиенте локальный расчёт спорит с состояниями хоста, а рядом с кораблями ядро само
сбрасывает ускорение времени на ×1. Свой корабль
клиент ведёт сам, чужие только показывает (этап 3, [PILOT-GUIDE.md](PILOT-GUIDE.md)).

Для замера расхождения положений у обоих задайте `TraceVessel` (имя летящего корабля): в
`olc-trace.csv` каждой копии окажутся положения, их можно сравнить по MJD.

Две копии с картинкой на одном экране:

- размер окна — `WindowWidth` и `WindowHeight` в `Orbiter.cfg` каждой копии, в логических
  пикселях (при масштабе экрана 200% окно 640 пикселей займёт 1280 точек). Orbiter сохраняет
  эти поля при выходе, только если в файле задан и `DeviceIndex`, иначе размер сбросится;
- записанный полёт Orbiter ищет в `Flights\<имя сценария>`: если сценарий скопирован под
  другим именем (например, чтобы сменить камеру), каталог записи тоже копируется под новым
  именем;
- на хосте во время проигрывания записи камеру ведёт запись; у клиента своя камера из
  сценария.

Сервер без графики и клиент на одной машине (руководитель полётов, решение 34): сервером служит
копия Orbiter без D3D9Client (`Role = host`, запуск `Orbiter.exe -s "<сценарий>" -p OrbiterLanCoop`),
клиентом — копия с картинкой (`Role = client`, `HostAddress = 127.0.0.1`), порт один. Клиент
подключается кнопкой «Connect» как обычно. Проверено 2026-11-18 на Windows 11 ARM: клиент вошёл
в мир сервера, RTT около 16 мс, потерь нет. В журнале сервера без графики есть строки `ERROR:`
о недостающих модулях атмосфер планет — они не мешают, симуляция идёт.

Пауза и ускорение на сервере без графики (запасной путь, задача 5.5): основной путь — клавиши
руководителя полётов на его клиенте (Ctrl+P — пауза, T и R — ускорение, задача 5.2). Если клиента РП нет, команды
консоли «Orbiter Server Console» подаёт скрипт [`tools/stands/console-send.ps1`](../../tools/stands/console-send.ps1)
(Windows, из PowerShell, в том числе по SSH, под тем же пользователем, что запустил сервер):

```powershell
$pid_ = (Get-Process Orbiter).Id
powershell -ExecutionPolicy Bypass -File tools\stands\console-send.ps1 -ProcessId $pid_ -Command "pause on"
powershell -ExecutionPolicy Bypass -File tools\stands\console-send.ps1 -ProcessId $pid_ -Command "tacc 10"
```

Команды: `pause on` / `pause off`, `tacc <число>` (ускорение), `tacc 1` — вернуть обычное время.
Результат («sent N» или ошибка) скрипт дописывает в `C:\olc\console-send.log`, а не в свою консоль.
Если запущено несколько копий Orbiter, укажите `-ProcessId` сервера. Хост разошлёт клиентам
новое состояние времени как обычно. Ускорение рядом с кораблями у клиентов работает только при
`VesselCollision = FALSE` (раздел 22 `ORBITER-INTERNALS.md`).

Сохранения (задача 5.4, решение 55): хост пишет мир в `Scenarios\OLC\Saves\autosave.scn`
каждые `AutosaveMinutes` минут (по умолчанию 10, `0` — выключено), а Ctrl+Alt+S у руководителя
полётов делает отдельный файл `save-ГГГГММДД-ЧЧММСС.scn`. Сохранение — обычный сценарий Orbiter:
следующее занятие начинают с него (`Orbiter.exe -s "OLC\Saves\autosave" -p OrbiterLanCoop` или в Launchpad).

Запись занятия для разбора (задача 5.7, решение 56): руководитель полётов нажимает Ctrl+C на
своём клиенте с картинкой, повторное нажатие останавливает запись. Клиент записывает все корабли
мира, в том числе чужие. Запись лежит на машине РП: `Flights\<имя сценария>\<корабль>.pos` и
`Scenarios\Playback\<имя сценария>.scn`. Для разбора запустите этот сценарий в Orbiter без
плагина OLC (Launchpad, папка `Playback`): воспроизведение штатное, корабли ведёт запись.
Ограничения: корабли, созданные в ходе занятия, в запись не попадают; на сервере без графики
записи нет (там нет окна и клавиши), поэтому РП должен работать на клиенте с графикой.
Проверено 2026-11-19 на стенде (раздел 20 `ORBITER-INTERNALS.md`).

## 7. Обновление

Базовый коммит Orbiter меняется только осознанно (см. [README.md](README.md), условие 3):

```bat
git fetch
git checkout <новый коммит или тег релиза>
```

После этого Orbiter пересобирается, а карта ядра ([ORBITER-INTERNALS.md](ORBITER-INTERNALS.md))
сверяется с новым кодом.

## 8. Частые проблемы

| Сообщение или симптом | Что делать |
|---|---|
| Ошибки при сборке документации (LaTeX) | Пресеты Windows собирают без документации (`ORBITER_MAKE_DOC=OFF`); если включали — соберите в один поток |
| CMake не находит системные заголовки с генератором Ninja | Запускайте из «Native Tools Command Prompt», а не из обычной консоли |
| Планеты без текстур | Не указан каталог текстур (см. раздел 4) |

## 9. Удаление

Удалите каталог клона Orbiter и каталог `orbiter-lan-coop.out`. Visual Studio и DirectX SDK
удаляются через «Установка и удаление программ».
