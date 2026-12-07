# ЛР 5. Сериализация состояния программы

Курс «ММО РПГ с нуля», 3 семестр. Язык: C++17, компилятор g++ или clang++, без внешних библиотек.

Продолжение ЛР1–4: те же поле, юниты, фабрики, итератор, база, ландшафт с Proxy, нейтральные объекты
со Strategy, Observer, команды (Chain of Responsibility, Command, Facade, Mediator) и журнал
(`LoggingProxy`). Добавлены сохранение и загрузка **полного** состояния игры в любой момент — командами
`save <файл>` и `load <файл>`. Используются паттерн «Снимок» (Memento), RAII для файлов и проверка файла:
сигнатура, версия, CRC-32 и полная проверка данных.

## Сборка и запуск

Из корня проекта:

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Isrc $(find src -name "*.cpp") -o build/lab5 && ./build/lab5
```

Тесты (`assert`, без `-DNDEBUG`):

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Isrc tests/tests.cpp $(find src -name "*.cpp" ! -path "src/main.cpp") -o build/tests && ./build/tests
```

Главный экран — игра. Слева карта 20×20, справа база (с номером хода), здания и подсказка, снизу журнал.
Каждая строка ввода уходит в `GameFacade::processInput`. Служебные слова программы: `scenarios` (сценарии
1–22 на весь экран), `new` (новый мир) и `quit` (выход). Нужен терминал примерно 105×45 с ANSI-цветами.

## Команды ЛР5

| Команда | Обработчик | Команда-объект | Метод фасада | Журнал |
|---|---|---|---|---|
| `save <файл>` | `SaveHandler` | `SaveCommand` | `saveGame` → `createMemento` + `GameSaver::save` | `SAVE`: INFO / ERROR |
| `load <файл>` | `LoadHandler` | `LoadCommand` | `loadGame` → `GameLoader::load` + `restore` | `LOAD`: INFO / ERROR |

Пример:

```
> create unit swordsman at 6,3
  ✓ создан Swordsman (ID=1) в (6, 3)
> move unit 1 to 6,5
  ✓ юнит #1: (6, 3) -> (6, 5)
> save game1.sav
  ✓ сохранено в «game1.sav»: юнитов 1, ход 2, crc32 7398a00f
> load game1.sav
  ✓ загружено из «game1.sav»: юнитов 1, ход 2, crc32 7398a00f
```

Обе команды доступны в любой момент игры. Ошибка не роняет программу и не меняет мир: команда получает
отказ с причиной, а в журнал уходит запись ERROR. Например: `«game1.sav»: контрольная сумма не совпадает
(в файле ffca8d50, по данным 3b6db186): файл повреждён или изменён — загрузка отменена, мир не изменён`.

**Ход.** Ходом считается каждое успешное игровое действие: `create`, `move`, `attack`, `collect`, `heal`,
`build`, `research`, `distribute`, `produce`. Номер хода — часть состояния мира, он сохраняется и
загружается. Отказы, `stats`, `help`, `save`, `load` и команды журнала ходом не считаются.

## Формат файла

Текст в UTF-8, переводы строк LF, файл читается и пишется в бинарном режиме. Три строки заголовка, затем тело:

```
GAME_SAVE_V1                 сигнатура (magic)
version 1                    версия формата — целое число
crc32 ffca8d50               CRC-32 тела: ровно 8 шестнадцатеричных цифр в нижнем регистре
{ ... }                      тело — JSON снимка, всё после третьего '\n', с завершающим '\n'
```

- **CRC-32** (IEEE 802.3, как в zip и PNG): полином `0xEDB88320` (отражённый), начальное значение и итоговый
  XOR `0xFFFFFFFF`. Эталон — `crc32("123456789") == 0xCBF43926`, его проверяет тест. Сумма считается по
  байтам тела **точно так, как они лежат в файле**. `std::hash` не подходит: его алгоритм не задан
  стандартом и разный у разных компиляторов.
- **Канонический текст.** Тело пишет один детерминированный `JsonWriter`: порядок ключей фиксирован, отступ
  два пробела, «плоские» объекты и массивы — в одну строку. Поэтому у одного и того же состояния всегда
  один и тот же текст и одна контрольная сумма. Повторное сохранение загруженного мира даёт файл байт в байт.
- **Лимиты недоверенного файла:** строка заголовка не длиннее 64 байт, тело не больше 8 МиБ, вложенность
  JSON не глубже 64 уровней, в объекте не больше 1024 ключей, сторона карты не больше 256.
- **Только целые числа.** Дроби, экспоненты, ведущие нули и переполнение — ошибка разбора.

Пример тела (сценарий 19):

```json
{
  "units": [
    {"id": 1, "type": "swordsman", "x": 5, "y": 7, "health": 100, "attackBonus": 0, "armorBonus": 0}
  ],
  "base": {
    "x": 0,
    "y": 0,
    "health": 500,
    "defenseLevel": 20,
    "maxUnits": 6,
    "currentUnits": 1,
    "resources": 50,
    "nextBuildingId": 2,
    "buildings": [
      {"id": 1, "type": "forge", "x": 3, "y": 3, "stock": 10}
    ]
  },
  "map": {
    "width": 10,
    "height": 8,
    "terrainTypes": [
      [0, 0, 0, 0, 0, 0, 0, 0, 0, 0],
      [0, 0, 1, 1, 0, 0, 0, 0, 0, 0],
      ...
    ]
  },
  "objects": [
    {"id": 9, "type": "chest", "x": 7, "y": 0, "isUsed": false, "power": 100},
    {"id": 12, "type": "source", "x": 9, "y": 2, "isUsed": false, "power": 40},
    {"id": 11, "type": "altar", "x": 4, "y": 4, "isUsed": false, "power": 0},
    {"id": 10, "type": "trap", "x": 8, "y": 6, "isUsed": false, "power": 30}
  ],
  "progress": {
    "turnNumber": 5,
    "researched": ["armor_upgrade"],
    "nextUnitId": 2,
    "nextObjectId": 13
  }
}
```

Коды ландшафта: `0` — равнина `.`, `1` — лес `^`, `2` — болото `~`. Виды юнитов, зданий, объектов и
технологий записываются **строковыми идентификаторами** (`swordsman`, `forge`, `chest`, `armor_upgrade`),
а не номерами `enum`: файл не ломается, если порядок перечисления в коде изменится.

## Что сохраняется: пять категорий

Сохраняется прежняя модель ЛР1–4 с её ID и связями, а не отдельный «примерный» набор классов из ТЗ.
Поля ТЗ сопоставлены с тем, что реально есть в игре:

| Категория (ТЗ) | DTO | Поля | Как поля ТЗ отображены на модель |
|---|---|---|---|
| Юниты | `UnitData` | `id`, `type`, `x`, `y`, `health`, `attackBonus`, `armorBonus` | базовые атака и броня следуют из вида (фабрика), поэтому хранятся только бонусы алтаря; бонус исследований восстанавливает база. Приказов, очков действий и статусов (отравлен, оглушён) в игре нет |
| База | `BaseData` + `BuildingData` | `x`, `y`, `health`, `defenseLevel`, `maxUnits`, `currentUnits`, `resources`, `nextBuildingId`, `buildings[id, type, x, y, stock]` | ресурс в игре один (вместо дерева, металла, золота, энергии); у зданий нет уровня и стройки, зато есть склад `stock` |
| Карта | `MapData` | `width`, `height`, `terrainTypes[y][x]` | типы ландшафта ЛР2: равнина, лес, болото |
| Нейтральные объекты | `NeutralObjectData` | `id`, `type`, `x`, `y`, `isUsed`, `power` | `power` — «заряд» объекта: ресурсы сундука, урон ловушки, сила источника; алтарь и источник многоразовые |
| Прогресс | `GameProgressData` | `turnNumber`, `researched`, `nextUnitId`, `nextObjectId` | исследование в игре мгновенное, поэтому вместо «текущего исследования с процентом» хранится список изученного; очереди производства и миссий в игре нет; счётчики ID нужны, чтобы новые объекты не получили занятых номеров |

Не сохраняются (и не должны): указатели, ссылки, подписки Observer, открытые файлы, текущий логгер и
формат журнала. Это связи процесса, а не состояние игры. При загрузке они **создаются заново**.

## Архитектура

```mermaid
classDiagram
    class GameFacade {
        <<Originator>>
        -LoggingProxy logger_
        -unique_ptr~GameMediator~ mediator_
        -unique_ptr~Handler~ chain_
        +createMemento() GameMemento
        +restore(GameMemento)
        +saveGame(fileName) ActionResult
        +loadGame(fileName) ActionResult
    }
    class GameMediator {
        -GameField field_
        -TerrainMap map_
        -Base base_
        -int turn_
        +GameMediator(GameMemento, ILogger&)
        +createMemento() GameMemento
        +turn() int
        +endTurn()
    }
    class GameMemento {
        <<Memento, неизменяемый>>
        -vector~UnitData~ unitsData_
        -BaseData baseData_
        -MapData mapData_
        -vector~NeutralObjectData~ neutralObjectsData_
        -GameProgressData gameProgressData_
        -int version_
        -uint32 checksum_
        +unitsData() const&
        +checksum() uint32
    }
    class GameSaver {
        <<Caretaker>>
        +save(GameMemento, fileName)$
        +save(GameFacade, fileName)$
    }
    class GameLoader {
        <<Caretaker>>
        +load(fileName)$ GameMemento
    }
    class FileValidator {
        +validate(fileName)$ bool
        +validateStream(istream)$ string
        +validateSignature(istream)$
        +validateVersion(istream)$
        +validateChecksum(istream)$ string
    }
    class AtomicFileWriter {
        <<RAII>>
        -ofstream out_
        +write(bytes)
        +commit()
        +~AtomicFileWriter()
    }
    class MementoSerializer {
        <<namespace>>
        +toJson(...) JsonValue
        +toText(GameMemento) string
        +mementoFromJson(JsonValue) GameMemento
    }
    class SaveCommand
    class LoadCommand
    class SaveHandler
    class LoadHandler

    GameFacade *-- GameMediator : unique_ptr, подменяется при load
    GameFacade ..> GameMemento : создаёт / восстанавливает
    GameMediator ..> GameMemento : снимает / собирается из
    GameFacade ..> GameSaver
    GameFacade ..> GameLoader
    GameSaver ..> AtomicFileWriter
    GameSaver ..> MementoSerializer
    GameLoader ..> FileValidator
    GameLoader ..> JsonParser
    GameLoader ..> MementoSerializer
    FileValidator ..> Crc32
    GameMemento ..> MementoSerializer : checksum по каноническому тексту
    MementoSerializer ..> JsonValue
    JsonWriter ..> JsonValue
    JsonParser ..> JsonValue
    Command <|-- SaveCommand
    Command <|-- LoadCommand
    Handler <|-- SaveHandler
    Handler <|-- LoadHandler
    SaveCommand ..> GameFacade : saveGame
    LoadCommand ..> GameFacade : loadGame
```

### Паттерн «Снимок» (Memento)

| Роль | Класс | Что делает |
|---|---|---|
| Originator (`GameEngine` в ТЗ) | `GameFacade` (данные собирает `GameMediator`) | `createMemento()` снимает состояние; `restore(memento)` заменяет мир |
| Memento | `GameMemento` | неизменяемое значение: только данные (DTO), никаких ссылок на живые объекты; поля приватные, наружу — `const&`-геттеры |
| Caretaker | `GameSaver`, `GameLoader` | носят снимок в файл и обратно, не зная устройства мира |

- **Снимок — значение.** Копия и присваивание `GameMemento` дают независимые данные. Мир, изменённый после
  `createMemento()`, на снимок не влияет. Это проверяет `testMementoIsIndependentValue`.
- **Снять снимок** может только посредник: он владеет полем, картой и базой. Юниты он обходит
  `ConstIterator` из ЛР1, а вид юнита определяет по таблице `allUnitTypes()`, без `dynamic_cast`.
- **Собрать мир из снимка** — отдельный конструктор `GameMediator(const GameMemento&, ILogger&)`. Порядок:
  поле → карта → база (здания, склады, технологии) → объекты → юниты. Каждый следующий шаг проверяется
  на конфликт с уже поставленными: юнит на базе, тяжёлый юнит в лесу, hp выше максимума вида, два объекта
  на одной клетке.
- **Passkey `RestoreKey`.** Методы, которые ставят сохранённые ID и hp (`Unit::restore`,
  `NeutralObject::restoreId`, `Base::restoreUnit`), принимают `const RestoreKey&`. Создать ключ может
  только `GameMediator` (`friend`), поэтому обычный игровой код эти методы вызвать не может.

### Полная замена без частично загруженного состояния

```
GameFacade::loadGame(file)
  GameLoader::load(file)                      ← файл: открыть (RAII), проверить заголовок и CRC,
                                                разобрать JSON, проверить все поля -> GameMemento
  GameFacade::restore(memento)
    fresh = make_unique<GameMediator>(memento) ← новый мир В СТОРОНЕ; противоречие -> SaveError,
                                                недособранный мир удаляется сам, текущий не тронут
    mediator_ = std::move(fresh)              ← noexcept: подмена «всё или ничего», старый мир удалён
```

Это строгая гарантия исключений. Поэтому мир хранится за `unique_ptr`: сам `GameMediator` не копируется и
не перемещается (база держит ссылки на его поля). Подменить указатель можно одной операцией, которая не
бросает исключений. Отказ на любом из четырёх барьеров (файл → заголовок и CRC → JSON → правила мира)
оставляет игру ровно в том состоянии, что было до `load`.

### ID и связи

- ID юнитов и объектов восстанавливаются **прежними**: команды вида `attack unit 1 target 2` после загрузки
  работают с теми же номерами.
- Счётчики ID (`Unit::nextId`, `NeutralObject::nextId`) только растут. После загрузки они не меньше
  сохранённых, поэтому новый юнит никогда не получит уже занятый номер. ID, которые конструктор выдал при
  сборке и тут же заменил сохранёнными, возвращаются счётчику, поэтому загрузка «не сжигает» номера.
- **Подписки — ровно один раз.** Журнал юнитов (`UnitLogObserver`) и база подписываются на каждого
  восстановленного юнита в `Base::restoreUnit`. Подписки не сериализуются. Старый мир при замене удаляется
  и отписывается сам. Проверка: после `load` одна атака даёт одну запись `UNIT` и одну `COMBAT`, а гибель —
  одну `ALERT` и одно освобождение лимита (`testSubscriptionsOnceAfterLoad`, сценарий 22).

### RAII: файлы

| Где | Ресурс | Гарантия |
|---|---|---|
| `AtomicFileWriter` | временный `<файл>.tmp` | конструктор открывает `std::ofstream`; `commit()` закрывает, проверяет ошибки и одним `std::filesystem::rename` ставит файл на место; без `commit` (исключение, ранний выход) деструктор закрывает и удаляет `.tmp`. Старое сохранение никогда не остаётся «наполовину перезаписанным». Копирование и перемещение запрещены |
| `GameLoader` | `std::ifstream` | открывается в функции `readVerifiedBody` и закрывается при выходе из неё — и при успехе, и при исключении; дальше разбор идёт по проверенным байтам в памяти |
| `FileValidator::validate` | `std::ifstream` | закрывается при любом выходе из функции |
| сценарий 21 | `std::fstream` | порча байта файла на месте; закрытие — деструктором |

Ошибки открытия, чтения и записи проверяются явно (`!stream`, `bad()`, `fail()` после `close()`) и
превращаются в `SaveError` с понятной причиной.

### Валидация

| Шаг | Где | Что ловит |
|---|---|---|
| сигнатура | `FileValidator::validateSignature` | чужой файл; CRLF после редактора в Windows — отдельным сообщением |
| версия | `FileValidator::validateVersion` | `version` не число или не поддерживается |
| контрольная сумма | `FileValidator::validateChecksum` | формат записи суммы; пустое или слишком большое тело; несовпадение CRC-32 — **случайная или ручная порча байтов** |
| JSON | `JsonParser` | синтаксис, дроби, переполнение, повтор ключа, глубина; сообщение со строкой и столбцом |
| структура и типы | `MementoSerializer::*FromJson` | нет поля или лишнее поле, не тот тип, число вне `int`, недопустимое значение, повтор ID; путь до поля: `units[2].health: …` |
| согласованность | `MementoSerializer::mementoFromJson` | `currentUnits` ≠ числу юнитов, счётчики ID ниже существующих ID, ID здания не меньше `nextBuildingId`, лимит юнитов, повтор технологии |
| правила мира | конструкторы `Base` и `GameMediator` | вне карты, клетка занята базой, зданием, объектом или юнитом, непроходимая клетка, hp выше максимума вида, неверное состояние алтаря или источника |

CRC защищает от случайной порчи. Но файл можно отредактировать и честно пересчитать сумму. Поэтому
данные после CRC проверяются полностью, как любой недоверенный ввод. Ни один шаг не исполняет и не
создаёт ничего «по описанию из файла»: из файла читаются только числа, строки-идентификаторы и
логические значения.

### Файлы ЛР5

```
src/json/        JsonValue (дерево JSON), JsonParser (разбор недоверенного текста), JsonWriter (канонический текст)
src/util/        JsonEscape — экранирование строк, общее для журнала (ЛР4) и сохранений
src/save/        GameData (DTO), GameMemento, MementoSerializer, Crc32, SaveFormat, SaveError, RestoreKey,
                 AtomicFileWriter, FileValidator, GameSaver, GameLoader
src/game/        GameMediatorSnapshot.cpp — снимок мира и сборка мира из снимка (часть GameMediator);
                 GameFacade — createMemento / restore / saveGame / loadGame, счёт ходов
src/neutral/     NeutralObjectType — вид объекта и его строковый идентификатор
src/commands/    SaveLoadCommands — SaveCommand, LoadCommand
src/handlers/    SaveLoadHandlers — SaveHandler, LoadHandler (звенья цепочки ЛР4)
```

## Сценарии ЛР5

`scenarios` → номер, дальше Enter по шагам. Каждый шаг проверяет себя (`✓` / `✗`). Каждый сценарий
создаёт свой мир, поэтому их можно запускать в любом порядке.

| № | Что показывает | Команды |
|---|---|---|
| 19 | сохранение: заголовок и начало JSON на экране, файл проходит проверку, мир при сохранении не меняется | `create unit swordsman at 5,5`, `move unit <id> to 5,7`, `build forge`, `distribute`, `research`, `save game1.sav` |
| 20 | загрузка в другой, пустой мир: снимок совпадает байт в байт, юниты и объекты те же | `load game1.sav`, `stats units`, `stats objects` |
| 21 | повреждённый файл: один байт `100 → 900` — отказ по CRC; чужая сигнатура и `version 2` — отказ по заголовку; мир не изменён | `save game1.sav`, порча байта, `load game1.sav` |
| 22 | сохранение посреди игры и продолжение без перезапуска: hp и ход вернулись, ID прежние, подписки один раз | `save mid.sav`, `attack unit …`, `load mid.sav`, `attack unit …` |

Команды ТЗ приведены к синтаксису игры: `infantry` → `swordsman`, `attack unit 1 target 2` — по
настоящим ID. Карта сценариев 10×8, поэтому вместо хода в `10,10` юнит идёт на допустимую клетку.

## Тесты ЛР5

`tests/tests.cpp`, группы «ЛР5»:

- эталон CRC-32, круг JSON «запись → разбор», отказы парсера с позицией;
- независимость копии и присваивания снимка;
- круг `save → load` без потерь по всем категориям: ID, hp, бонусы, склад, технологии, ландшафт, ход,
  счётчики; повторное сохранение байт в байт;
- 10 видов испорченного файла (бит в теле, сигнатура, версия, формат суммы, обрыв, пустой файл, CRLF,
  битый JSON при верном CRC, неверные данные при верном CRC): отказ с причиной, мир не изменён;
- атомарность `restore`: противоречивый снимок не меняет мир;
- подписки после двух загрузок подряд — ровно один раз;
- `AtomicFileWriter`: без `commit` старый файл цел и `.tmp` удалён, с `commit` файл заменён;
- `save` и `load` в цепочке команд, справка `help`, ход не меняется от `save`, `stats`, `load`.

## Соответствие заданию

| Требование | Реализация |
|---|---|
| Минимум 5 категорий | юниты, база (со зданиями), карта, нейтральные объекты, прогресс — таблица выше |
| Save / load в любой момент | команды `save <файл>` / `load <файл>` в цепочке обязанностей ЛР4 |
| Безопасная работа с файлами (RAII) | `AtomicFileWriter`, `std::ifstream` в `GameLoader` и `FileValidator` |
| Memento: `GameMemento`, `createMemento()`, `restore()` | `GameFacade` / `GameMediator`, `save/GameMemento.h` |
| Валидация: сигнатура, версия, контрольная сумма | `FileValidator`, CRC-32; при несовпадении загрузка отменяется |
| `GameSaver::save(engine, file)` | `GameSaver::save(const GameFacade&, …)` и `save(const GameMemento&, …)` |
| `GameLoader::load(file) -> GameMemento` | `save/GameLoader.h` |
| `FileValidator::validate(file) -> bool` | есть; загрузчик вызывает `validateStream` на своём уже открытом потоке |
| Ошибка десериализации — `std::runtime_error` | `SaveError : std::runtime_error`, `JsonParseError : std::runtime_error` |
| Журнал SAVE / LOAD через `LoggingProxy` | `GameFacade::saveGame` / `loadGame` |
| Сценарии сохранения, загрузки, повреждённого файла, `save mid` → `attack` → `load mid` | сценарии 19–22 |
| UML | диаграмма выше |

### Отличия от буквы ТЗ (осознанные)

- **Своя библиотека JSON** вместо nlohmann/json: в проекте нет внешних зависимостей. Модуль небольшой и
  рассчитан на недоверенный ввод: лимиты, только целые числа, позиции ошибок.
- **Роль `GameEngine` играет `GameFacade`.** Это и так единая точка входа игры, а данные снимка собирает
  посредник, который владеет миром.
- **`GameLoader` вызывает `FileValidator::validateStream`, а не `validate(filename)`.** Иначе файл
  открывался бы дважды, и между проверкой и чтением его могли бы подменить (TOCTOU). `validate(filename)`
  оставлен как удобная проверка «да или нет» и используется в сценариях и тестах.
- **`SaveCommand` / `LoadCommand` вызывают методы фасада**, а те — `GameSaver` / `GameLoader` и
  `restore`. Так команды не знают о журнале и файлах (как и все команды ЛР3).
- **Поля DTO приведены к модели игры** — см. «Что сохраняется».
- **Имя файла приводится к нижнему регистру**, как и в `set_logger file` (ЛР4): разбор команд ЛР3 приводит
  к нему всю строку. Пробелы в имени файла не поддерживаются: имя — одно слово.
- Запись синхронная. На файлах в десятки или сотни килобайт она занимает миллисекунды, игра не «зависает».
- `rename` атомарно заменяет файл в пределах одного каталога, но без `fsync`: при внезапном отключении
  питания ОС может не успеть сбросить данные на диск. Для учебной игры этого достаточно.

## Структура

```
src/
├── main.cpp                 главный экран (игра), сценарии 1–22
├── attributes/              Health, Armor, Attack
├── units/                   Unit → Infantry / Archer / Cavalry → 6 видов; restore по RestoreKey
├── factories/               UnitFactory + 3 фабрики
├── field/                   GameField + Iterator, ConstIterator
├── observer/                UnitEvent, IObserver, IObservable
├── terrain/                 Terrain, Plain, Forest, Swamp, TerrainProxy, TerrainMap
├── neutral/                 NeutralObject (+ NeutralObjectType), объекты и стратегии
├── base/                    Base (+ конструктор из снимка, restoreUnit), Building, Technology
├── game/                    GameMediator (+ GameMediatorSnapshot.cpp), GameFacade, ActionResult, Cell, UnitType
├── commands/                Command + команды юнитов, базы, запросов, журнала, save / load
├── handlers/                Handler + обработчики юнитов, базы, запросов, журнала, save / load
├── logging/                 журнал ЛР4
├── json/                    JsonValue, JsonParser, JsonWriter
├── save/                    сохранение и загрузка (см. «Файлы ЛР5»)
├── util/                    ToString.h, JsonEscape
└── ui/                      Console, ScenarioScreen
tests/tests.cpp              модульные тесты ЛР1–ЛР5
```

Файлы, которые создают программа и тесты (`*.sav`, `*.sav.tmp`, `game_log.json`, `*.log`, `test_lab*`),
в репозиторий не попадают — см. `.gitignore`.

---

# Приложение: журнал (ЛР4)

Журнал ЛР4 работает как раньше; сохранение и загрузка пишут в него записи `SAVE` и `LOAD`.

### Команды журнала

| Команда | Обработчик | Команда-объект | Метод фасада |
|---|---|---|---|
| `set_logger console` | `SetLoggerHandler` | `SetLoggerCommand` | `setLogger` |
| `set_logger null` | `SetLoggerHandler` | `SetLoggerCommand` | `setLogger` |
| `set_logger file <имя>` | `SetLoggerHandler` | `SetLoggerCommand` | `setLogger` |
| `set_format text \| json \| csv` | `SetFormatHandler` | `SetFormatCommand` | `setFormat` |

По умолчанию журнал пишется в консоль текстом. Смена получателя сохраняет формат: его хранит
`LoggingProxy`, а не сам логгер. Если файл открыть нельзя, команда получает отказ, а прежний
логгер остаётся работать. Сами команды `set_logger` / `set_format` в журнал не пишутся: это
настройка программы, а не игровое действие (`Command::isJournaled()` возвращает `false`).

Игровые команды ЛР3 не изменились: `create`, `move`, `attack`, `collect`, `heal`, `build`, `research`,
`distribute`, `produce`, `stats`, `help`. Полный формат — `help`.

### Что и кто пишет в журнал

Каждое событие записывает ровно один класс, поэтому дублей нет.

| Источник | Кто пишет | Что | Уровень |
|---|---|---|---|
| `USER` | `GameFacade::processInput` | строка ввода игрока до выполнения; ошибка разбора или отказ | INFO / WARNING |
| `UNIT:<вид>` | `UnitLogObserver` (подписчик юнита) | ход, атака, лечение | INFO |
| `COMBAT` | `UnitLogObserver` | полученный урон / гибель юнита | INFO / ALERT |
| `UNIT:<вид>` | `GameMediator` | сбор ресурсов с объекта | INFO |
| `BASE` | `Base` | создание и производство юнитов, здания, исследования, ресурсы, отказы | INFO / WARNING |
| `ENV` | `TerrainProxy` | запрет клетки, множитель скорости, бонус защиты | WARNING / INFO |
| `ENV` | `GameMediator` | срабатывание нейтрального объекта, повторная активация | INFO / WARNING |
| `LOGGER` | `LoggingProxy` | ошибка записи: журнал переключён на консоль | ERROR |

Юнит ничего не знает о журнале: он рассылает подписчикам события `Moved`, `Attacked`, `Damaged`,
`Healed`, `Destroyed` (Observer из ЛР2), а `UnitLogObserver` переводит их в записи. База подписывает
его вместе с собой в момент появления юнита на поле и отписывает при удалении или гибели.

### Форматы записи

Одно событие в трёх форматах:

```
[2025-05-08 14:23:01] [INFO] [USER] move unit 1 to 3,3
{"timestamp":"2025-05-08T14:23:01","level":"INFO","source":"USER","message":"move unit 1 to 3,3"}
2025-05-08 14:23:01;INFO;USER;move unit 1 to 3,3
```

- JSON: строки экранируются по RFC 8259 (`"`, `\`, управляющие символы как `\uXXXX`).
- CSV: разделитель `;`; символы `;`, `\n`, `\r` внутри полей заменяются пробелом, чтобы запись
  оставалась одной строкой с четырьмя полями.
- Текст: переводы строк в сообщении заменяются пробелом.

### Архитектура журнала

```mermaid
classDiagram
    class ILogger {
        <<interface>>
        +log(LogEvent)*
        +setFormatter(shared_ptr~const ILogFormatter~)*
    }
    class ILogFormatter {
        <<interface>>
        +format(LogEvent) string*
    }
    class LogEvent {
        -string timestamp_
        -LogLevel level_
        -string source_
        -string message_
        +getCurrentTimestamp()$ string
    }
    class LoggingProxy {
        -unique_ptr~ILogger~ currentLogger_
        -shared_ptr~const ILogFormatter~ formatter_
        +log(LogEvent)
        +setLogger(unique_ptr~ILogger~)
        +setLoggerFromString(type, fileName)
        +setFormatterFromString(type)
    }
    class ConsoleLogger {
        -ostream& out_
    }
    class FileLogger {
        -ofstream file_
    }
    class NullLogger
    class UnitLogObserver {
        -ILogger& logger_
        +onUnitEvent(UnitEvent)
    }
    class GameFacade {
        -LoggingProxy logger_
        -unique_ptr~GameMediator~ mediator_
        -unique_ptr~Handler~ chain_
        +setLogger(type, fileName) ActionResult
        +setFormat(type) ActionResult
    }

    ILogger <|.. LoggingProxy
    ILogger <|.. ConsoleLogger
    ILogger <|.. FileLogger
    ILogger <|.. NullLogger
    ILogFormatter <|.. TextFormatter
    ILogFormatter <|.. JsonFormatter
    ILogFormatter <|.. CsvFormatter
    IObserver <|.. UnitLogObserver

    LoggingProxy *-- ILogger : currentLogger_
    LoggingProxy o-- ILogFormatter : formatter_ (shared)
    ConsoleLogger o-- ILogFormatter
    FileLogger o-- ILogFormatter
    ILogger ..> LogEvent : log()
    ILogFormatter ..> LogEvent : format()

    GameFacade *-- LoggingProxy : logger_
    GameFacade *-- GameMediator
    GameMediator --> ILogger : ILogger&
    Base --> ILogger : ILogger&
    Base *-- UnitLogObserver
    TerrainProxy --> ILogger : ILogger&
    UnitLogObserver --> ILogger : ILogger&
```

Связь с прежними классами: `GameMediator`, `Base`, `TerrainMap` / `TerrainProxy` и `UnitLogObserver`
получают `ILogger&` в конструкторе и не знают, какой логгер за ним стоит. Фасад передаёт им ссылку на
свой `LoggingProxy`, поэтому смена логгера не трогает ни одного игрового объекта.

#### Паттерны

| Паттерн | Где | Зачем |
|---|---|---|
| Strategy / Adapter | `ILogFormatter` → `TextFormatter`, `JsonFormatter`, `CsvFormatter` | один `LogEvent` — три представления; логгер не знает формата |
| Proxy | `LoggingProxy` | постоянная точка входа для игры; подмена получателя на лету, хранение формата, переход на консоль при ошибке записи |
| Null Object | `NullLogger` | «журнал выключен» без проверок `if (logger)` в игровом коде |
| Фабричные функции | `createFormatter`, `createLogger` | строка команды → объект; неизвестный тип → `std::invalid_argument` |
| Observer (ЛР2) | `UnitLogObserver` | события юнита попадают в журнал без зависимости юнита от журнала |
| Chain of Responsibility, Command (ЛР3) | `SetLoggerHandler`, `SetFormatHandler`, `SetLoggerCommand`, `SetFormatCommand` | команды журнала идут тем же путём, что игровые |

#### Владение и время жизни

- `GameFacade` хранит `LoggingProxy logger_` по значению и объявляет его **первым** полем: он создаётся
  раньше посредника и удаляется позже него, поэтому ссылки `ILogger&` в игровых объектах всегда валидны.
- `LoggingProxy` — единственный владелец получателя (`unique_ptr<ILogger>`). Старый логгер удаляется
  при `setLogger`, и только после того, как новый успешно создан (строгая гарантия исключений).
- Форматтер — `shared_ptr<const ILogFormatter>`: его по-настоящему делят прокси и текущий логгер.
- `FileLogger` — RAII: файл открывается в конструкторе (режим дозаписи), закрывается деструктором
  `std::ofstream`. Копирование и перемещение запрещены: у файла один владелец. Ошибка открытия —
  `std::runtime_error`, ошибка записи — тоже исключение; прокси ловит его и переключается на консоль.
- `LogEvent` — значение: копируется целиком и не ссылается на игровые объекты.

#### Единое строковое представление

`operator<<` определён для `Unit` («Swordsman (ID=1)»), `Base` и `NeutralObject` («Сундук (ID=3)»).
Шаблон `toString` из `util/ToString.h` превращает в строку всё, у чего есть `operator<<`, поэтому одно и
то же представление используется и в журнале, и в ответах команд.

### Соответствие заданию

| Требование | Реализация |
|---|---|
| `LogEvent`: время, уровень, источник, сообщение | `logging/LogEvent.h`; время ISO 8601, `getCurrentTimestamp()` |
| Уровни INFO / WARNING / ERROR / ALERT | `enum class LogLevel`, `toString(LogLevel)` |
| Интерфейс логгера и три реализации | `ILogger`; `ConsoleLogger`, `FileLogger`, `NullLogger` |
| Три формата через общий интерфейс | `ILogFormatter`; `TextFormatter`, `JsonFormatter`, `CsvFormatter` |
| Смена логгера и формата во время игры | `LoggingProxy`, команды `set_logger` / `set_format` |
| RAII для файла | `FileLogger` + `std::ofstream`; чтение журнала в сценарии 16 — тоже через `std::ifstream` |
| Журнал действий игрока, юнитов, базы, боя, окружения | таблица «Что и кто пишет в журнал» |
| Перегрузка `operator<<` | `Unit`, `Base`, `NeutralObject` |
| Тесты | `tests/tests.cpp`, группы «ЛР4 …» |

#### Отличия от буквы ТЗ (осознанные)

- Фасад хранит `LoggingProxy` по значению, а не `shared_ptr<ILogger>`: журнал у игры один, совместного
  владения нет, а игровые объекты получают ссылку.
- Форматирует получатель (`ConsoleLogger` / `FileLogger`), а прокси хранит форматтер и передаёт его
  каждому новому логгеру — поэтому формат переживает `set_logger`.
- Отдельного `CombatSystem` в проекте нет: записи COMBAT строятся из событий юнита (`Damaged`, `Destroyed`).
- `Terrain::changeType` не добавлялся: ландшафт неизменяемый с ЛР2, записи ENV даёт `TerrainProxy`.
- Команды из примеров ТЗ приведены к синтаксису ЛР3: `collect unit <id> from <id>` (gather),
  `attack unit <id> target <id>`, `build barracks at <x>,<y>`.
- Разбор журнала обратно (`parse`) не реализован — в ТЗ он необязателен.
- Имя файла журнала приводится к нижнему регистру: разбор команд ЛР3 приводит к нему всю строку.

### Сценарии ЛР4

`scenarios` → номер, дальше Enter по шагам. Каждый шаг проверяет себя (`✓` / `✗`).

| № | Что показывает | Команды |
|---|---|---|
| 15 | журнал в консоль, текст; USER → UNIT → COMBAT | `set_logger console`, `set_format text`, `create`, `move`, `attack` |
| 16 | журнал в файл `game_log.json`, JSON; файл закрывается при смене логгера | `set_logger file game_log.json`, `set_format json`, `build`, `set_logger console`, `stats` |
| 17 | ALERT при гибели юнита; `null` и обратно с сохранённым форматом | `attack` ×3, `set_logger null`, `create`, `set_logger console`, `stats` |
| 18 | смена формата на лету | `set_format csv`, `collect`, `set_format text`, `collect` |

Сценарии 1–14 — демонстрации ЛР1–ЛР3, работают как раньше.
