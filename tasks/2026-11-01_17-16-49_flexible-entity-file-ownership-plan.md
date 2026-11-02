# План: гибкое размещение C++-сущностей по файлам

## Цель и исходные требования

Заменить жесткую привязку сущностей к `.h`/`.cpp` на явное, изменяемое размещение. Каждая глобальная переменная, функция и тип должны иметь адресуемое место объявления и/или определения. Несколько сущностей, включая несколько функций, могут находиться в одном файле; объявления и определения функции могут принадлежать разным файлам. Файл должен управлять порядком содержащихся в нем определений, с ручной настройкой, автосортировкой и группировкой по namespace. Масштабируемая раскладка каталогов для функций и ограниченные по размеру файлы глобальных переменных становятся новым default layout.

Перемещение сущности должно удалять ее из прежнего места и материализовать в новом; повторная декомпиляция функции должна обновлять ее в назначенном новом файле, используя decompilation index. CodeLens и навигация должны оставаться привязанными к реальному материализованному коду. В UI должно быть доступно изменение размещения функций и глобальных переменных; уже существующее редактирование размещения типов следует обобщить до общей логики для всех видов сущностей. `Edit Function` редактирует полную модель функции и пути ее объявления/определения, а текущее открытие редактируемого исходника переименовывается в `Edit Source`. У декларации/определения функции связанный режим с одним контролом — значение по умолчанию; отдельные пути включаются явно. Глобальная переменная получает диалог с именем, типом данных и размещением. Для generated `.h`/`.cpp` нужен отдельный диалог layout файла, вызываемый из контекстного меню Explorer и редактора кода.

Layout/order/grouping — настройка файла: она хранится на file record и его membership, а не в полях типа/функции/глобальной переменной. Entity record содержит только привязки ролей к файлам. Размещение функций по адресным prefix-каталогам и глобальных переменных по bounded shards является default; пользователь может кардинально менять его через явные file bindings. Generated-файлы read-only отдельно от writable `Edit Source`.

Производительность — обязательный критерий: include/dependency graph должен быть индексирован и обновляться инкрементально. Любая локальная мутация пересчитывает только затронутую сущность/старый и новый файлы/обратных зависимых потребителей; project-wide scan и `refresh all sources` не являются путем мутации. Открытие проекта не гидратирует граф в RAM.

## Базовый принцип совместимости

- Зафиксировать scalable default layout: функции остаются в отдельных `.h`/`.cpp` парах, но раскладываются по вложенным каталогам адресных префиксов; глобальные переменные распределяются по последовательным file shards максимум по 1000 переменных на generated файл. Типы без измененного явного binding сохраняют существующие type paths.
- Представить default placement как стратегию/правило назначения, а не как неявный инвариант генератора. Явные назначения конкретных сущностей имеют приоритет над default layout и не перебалансируются автоматически.
- Разделить ownership: entity properties хранят identity/signature и роль-ориентированные file bindings; file layout record владеет manual/auto order, sort key, namespace grouping и порядком всех своих members. Не сохранять порядок/группировку в records сущностей.
- Не сканировать и не перепубликовывать все файлы при открытии проекта. Добавить версионируемую модель владения файлами; сохранить существующие explicit placements и переводить только legacy type ordering в общий file-owned order.
- Текущий `DataTypeFileBinding.typeIds` order при миграции перенести в file-owned manual member order того же файла, чтобы прежние заголовки не меняли порядок. После перехода удалить type-only order mutation/UI/storage path как отдельную активную модель; старые `TypeFileStateChanged` события оставить только для replay/migration совместимости. Один authoritative order source — общий file record/membership.
- Любое перемещение должно быть адресным: изменяются строки только перемещаемой сущности, старый и новый файлы-владельцы, их упорядочивание и непосредственно зависимые артефакты.

### Масштабируемый default layout и ленивое дерево

- Для функции сохранять отдельные per-function `.h`/`.cpp` файлы. Их default-каталоги строить по стабильному entry address, не по редактируемому имени функции. Папки с накопительным префиксом, например `FUN_14/FUN_1400/FUN_140001/...`, дают адресную навигацию. Двух hex-символов на уровень ограничивают fan-out каждой папки 256 префиксными дочерними папками; конечная папка содержит не более 256 функций, поскольку последние два hex-символа адресного ключа имеют не более 256 уникальных значений. Это гарантированно ниже N=1000 без подсчета/сортировки всех функций и без ребалансировки уже опубликованных путей.
- Для global declarations/definitions использовать stable, append-only shards максимум по N=1000 global members на каждый физический `.h`/`.cpp`. Текущий default header остается первым shard; следующие globals получают новые пары файлов. Счетчик/назначение shard поддерживаются индексом SQLite при импорте/анализе и при появлении новой global, поэтому изменение одного symbol не пересобирает существующие shards. Explicit placement исключает global из default shard allocation.
- Путь default global shard должен быть стабильным для уже назначенных символов: новые globals добавляются в доступный shard либо открывают следующий; удаление/переименование global не сдвигает пути оставшихся символов и не переписывает другие shard файлы.
- Применять стратегию во время обычного projection/import/analysis и материализации записей; не запускать отдельный полный обход функций после миграции или анализа. Индекс хранит только нужное для навигации/назначения, а дерево Explorer вычисляет дочерние узлы страницами по path prefix.
- Explorer и file picker обязаны быть lazy/paginated. Не возвращать 200k file/folder nodes одним RPC, не гидратировать полный tree на открытии проекта и не сортировать его в RAM. Нажатие на folder запрашивает только bounded страницу непосредственных дочерних folder/file rows через SQLite path index; next/previous cursor сохраняет стабильный порядок.
- Общий placement picker для type/function/global ищет существующие файлы по введенному prefix, выбирает существующий файл либо принимает новый путь и создает managed file. Рядом с выбором располагается явная кнопка открытия File Layout dialog для выбранного существующего/нового файла.

## Что исследовать перед реализацией

1. Текущий контракт материализации: источники моделей, генераторы `.h`/`.cpp`, соглашения каталогов, отображение исходник ↔ сущность, работа с проектами без бинарника и generated tree.
2. Где хранятся идентификаторы сущностей, пути, line ranges, hash/версия артефактов и состояние read-only; как они восстанавливаются из SQLite projection и событий.
3. Как decompilation index хранит и выбирает действующую декомпиляцию функции; какой сигнал инвалидирует и повторно публикует ее source artifact.
4. Как текущая source-edit команда создает editable-файлы и обеспечивает read-only границу; как новый `Edit Function` properties dialog вместе с CodeLens работает с полной функцией и ее role paths.
5. Существующие RPC для глобальных объявлений, типов, функций и source mapping; их схемы, задержки и запись в проекцию. Новые операции размещения/сборки на этом этапе выполняются синхронно; отдельно не менять уже существующий жизненный цикл декомпиляции.
6. Frontend CodeLens provider и команды, в частности типовые CodeLens и function CodeLens; как они разрешают путь/диапазон и обновляют редактор после RPC.
7. Существующие тесты компилируемости generated C++, стабильности include/navigation, CodeLens, повторной декомпиляции и миграции.

## Предлагаемая модель владения

### Сущность и точки размещения

Ввести стабильный `entity_id`/ключ для типа, глобальной переменной и функции, не зависящий от пути и позиции в тексте. Размещение должно раздельно описывать роли, применимые к сущности:

- `declaration_path` для объявления в заголовке;
- `definition_path` для определения в реализации;
- для типа и глобальной переменной зафиксировать отдельную роль только там, где она нужна языковой модели: например, forward/full type declaration либо `extern` declaration и единственное storage definition глобала. Для переменной с external linkage renderer должен обеспечивать ровно одно определение и корректные объявления для всех translation units; для internal linkage сохранять ее linkage и не превращать ее в общий external symbol. Существующее default-представление сохранять там, где оно уже корректно, а его ABI/ODR-семантику проверить до миграции.

Функция — отдельный случай: декларация и определение могут быть назначены разным файлам. Нельзя использовать путь файла как идентификатор функции или как единственный ключ decompilation index. Путь нормализуется относительно корня generated source, проверяется на допустимые расширение/корень, регистрируется в source map и не может выйти из разрешенной области.

Разделить **правило по умолчанию** и **эффективное назначение**. Правило текущей раскладки вычисляет начальные пути для сущностей без override. Явное назначение фиксируется в проекции, имеет источник/версию и переопределяет default; отсутствие назначения после очистки override возвращает сущность к текущей раскладке.

### Метаданные файла и порядок

Файл — владелец локального порядка, а не глобального порядка проекта. В entity record хранить только file binding по применимым ролям; порядок участника хранить как данные membership конкретного файла, а не как поле entity. Для каждого генерируемого файла хранить или детерминированно вычислять:

- режим: ручной порядок или автоматическая сортировка;
- список упорядоченных `entity_id`/роль-блоков в ручном режиме;
- ключ автосортировки и tie-breaker (стабильный entity key), чтобы генерация была детерминированной;
- namespace для группировки (явное поле сущности/артефакта, не текстовая эвристика);
- служебные метаданные материализованных диапазонов для каждого entity/роли.

Ручной список задает порядок всех членов данного файла независимо от kind (type/function/global) и учитывает declaration/definition role. Автоматический режим задает правило сортировки и стабильный tie-breaker. Namespace grouping и порядок namespace-групп также задаются политикой файла; внутри группы применяется его ручной или автоматический порядок сущностей. Все эти настройки доступны в одном File Layout dialog, который редактирует файл как целое, а не текущую выбранную сущность.

Генератор группирует смежные сущности одного namespace в блоки `namespace my_ns { ... }`, оставляя между сущностями форматирующий интервал, заданный единым стилем. Для глобального namespace не генерировать искусственный namespace. Ручное перемещение/порядок должны сохраняться при регенерации; автоматический режим может перестроить файл по имени. Нужны правила для вложенных namespace, одинаковых имен в разных namespace, перегруппировки namespace при перемещении, include-блоков и заголовочных guards.

### Формирование файлов и source map

Файл строится из принадлежащих ему сущностей и служебной шапки, а не редактируется строковыми вставками в неизвестный текст. Генерация должна быть детерминированной и идемпотентной. Для сущности хранить диапазоны отдельно для декларации и определения; после каждого render обновлять диапазоны/URI/version и публиковать карту символов в реальные файлы. Заголовки и определения должны оставаться согласованными, namespace-квалификация корректной, includes минимально достаточными и разрешимыми.

Для пользовательского кода, который не является управляемым материализованным артефактом, не применять молча destructive rewrite. До реализации определить политику коллизий и границу владения файла: генерируемые файлы полностью принадлежат рендереру; editable build-файлы принадлежат командам редактирования; посторонний файл либо не перезаписывается, либо импортируется/помечается как managed после явного действия.

### Граф зависимостей, include resolution и точечная инвалидация

- Хранить связи по стабильным entity IDs, а не по исходным путям: `dependent entity/file -> required entity/file`, с relation/role (signature type, field type, global type, called function, declaration include, definition include и др.). Для функций использовать dependency/reference данные decompilation index; для типов — поля/typedef targets; для глобальных переменных — datatype links. Projected reverse edges должны отвечать на вопрос «кто зависит от измененной сущности/файла?» индексным запросом.
- При materialization разрешать каждую dependency в текущий declaration/definition file по роли. Формировать минимальный набор `#include` на конкретный `.h`/`.cpp`: дедуплицировать, исключать self/same-file dependencies, не включать все generated headers проекта. Использовать forward declaration только когда тип/сигнатура допускает это; include cycles и несовместимые declaration/definition зависимости диагностировать, а не маскировать случайным общим include.
- Поддерживать file-to-file include/dependency edges и обратный индекс. При переносе entity путь зависимости меняется с прежнего header на новый; через reverse index найти только файлы-потребители, которым нужен новый include/path. При изменении функции или типа обновлять зависимые outputs только если изменились их нужные декларации/includes; не пересобирать всех consumers по косвенному факту существования связи.
- Алгоритм мутации: зафиксировать старое/новое placement и изменение semantic artifact; инкрементально заменить только outgoing dependency edges измененной сущности; получить impact frontier через индексированные reverse edges с дедупликацией и ограниченными страницами; материализовать old/new owner files и только реально затронутые dependent files; затем обновить include edges, source maps и revisions. При обычном refresh без изменения зависимости и пути можно заменить только entity block; при изменении file membership/order/includes детерминированно пересобрать соответствующий физический файл из его локальной membership.
- Длинная цепочка зависимостей обрабатывается обходом только затронутого подграфа (indexed BFS/pages либо эквивалент), без project-wide traversal и без загрузки графа в память. Каждый отдельный RPC остается bounded; пользовательская команда синхронно проходит страницы до окончания. Для нового file owner order/include metadata использовать file record и membership, не переносить эти настройки в entity records.
- Добавить индексы для `(project_id, dependency_entity_id, dependent_entity_id)` и `(project_id, included_file_id, including_file_id)`, а также направления от owner к requirements для пересчета outgoing edges. Проверить `EXPLAIN QUERY PLAN`, write amplification и фактическую fan-out стоимость. При planning baseline порядка 200k functions/10m instructions/500k references это хранимые/проецируемые SQLite edges порядка числа реальных зависимостей; на открытии проекта RAM не растет с полным графом, а запрос и renderer держат только ограниченную страницу (например, 256 edges/members) и один временный file stream.

Ожидаемый выигрыш: изменение одной сущности перестает запускать работу порядка всего проекта `O(N)` и ограничивается сущностью, затронутыми файлами и реальной reverse-dependency fan-out. Стоимость — дополнительные SQLite rows/indexes пропорционально числу dependency/include edges и точечные записи при изменении артефакта; RAM ограничена страницей в 256 строк и одним последовательным render stream, большие outputs идут через временный файл. Эти оценки подтвердить на baseline замерами latency, peak RAM, disk/index growth и write amplification; полная переиндексация/графовая гидратация не допускаются в открытии проекта или обычном RPC.

## Изменения по подсистемам

### 1. SQLite projection, события и миграция

- Добавить проекции назначения сущностей (entity id, declaration path, definition path, origin/default-vs-explicit, revision) и метаданных файла (ordering mode, order entries, namespace grouping/render metadata).
- Сохранить индексы для поиска файла по сущности и сущностей по файлу/роли. Уникальность назначения проверять в границах поддерживаемых ролей; один файл может содержать много сущностей.
- Зафиксировать мутацию перемещения и изменения порядка событийно/транзакционно тем же источником истины, что и прочие пользовательские изменения. При реконструкции проекции сохранять явные назначения и их ревизии.
- Миграция старых проектов должна заполнять либо лениво вычислять эквивалент текущих путей без обхода всех инструкций и без полной перегенерации. Для больших проектов предпочесть ленивый default + выборочную запись override; если таблицу заполнить необходимо — выполнять инкрементально вне блокирующего open path.
- Пересмотреть связь entity id с decompilation index и symbol/source mapping: индексы декомпиляции адресуются стабильным ключом функции; общая материализация выводит актуальное тело в текущий `definition_path`.

### 2. RPC для назначения и порядка

Добавить/расширить ограниченные RPC (названия уточнить по текущему API), минимум:

1. `getEntitySourcePlacement(entity)` — вернуть эффективные пути, режим default/override, revision и применимые роли.
2. `setEntitySourcePlacement(entity, declarationPath?, definitionPath?)` — сохранить старые пути, проверить и записать новое назначение, затем синхронно материализовать affected set: объединение старых/новых owner files плюс только files, чьи include/dependency paths изменились. Новый owner содержит сущность, старый рендерится без нее с сохранением co-members; пустой managed-файл удалить. В bounded случае это один синхронный RPC; если один mutation выходит за 3 секунды, UI не запускает его молча или в фоне — сначала renderer/contract нужно переработать на адресные file/page операции.
3. `resetEntitySourcePlacement(entity)` — снять override и вернуть путь по умолчанию.
4. `listSourceFiles(role/kind?, cursor?, limit?)` — bounded список зарегистрированных generated files, подходящих для binding и роли (header/source); `getSourceFileLayout(fileId/path)` и `setSourceFileLayout(fileId, layout, expectedRevision)` — читать/изменять layout физического файла: automatic/manual mode, sort key, порядок members и namespace grouping. Это отдельная от entity placement модель; type/function/global update не должны принимать порядок файла как настройку сущности.
5. Расширить type update либо generic `setEntitySourcePlacement`, чтобы типы, функции и globals использовали один контракт выбора/binding файла. Перенести текущую type-file order mutation из type editor в `setSourceFileLayout`; удалить type-only create/update/order RPC из активного UI и оставить старые type-file events только для replay/migration.
6. `function/update` (или эквивалент) — одним сохранением обновлять полные редактируемые свойства функции (имя, signature/parameters и declaration/definition placements) с expected revision; при изменении signature без move запускать materialization `refresh`, при смене путей — `move` для старых и новых файлов.
7. `global/update` (или эквивалент) — одним сохранением обновлять имя, data type и применимые file bindings глобальной переменной, включая declaration/definition roles, если они есть у этой модели. Существующий default global layout и linkage сохраняются; при path change использовать `move`, при изменении только имени/type — `refresh`.
8. `collectStructureMethods(type, cursor?, limit?)` — найти через индекс использования типа функции-кандидаты, пакетно проверить их сохраненные сигнатуры, выбрать те, у которых первый аргумент — указатель на данный тип, и назначить их в пару файлов с именем типа. Запуск с CodeLens остается синхронной пользовательской командой; при необходимости она последовательно вызывает ограниченные страницы RPC и завершается только после обработки всех кандидатов и записи файлов.
Для любого RPC определить стабильные entity keys, нормализацию путей, допустимые типы сущностей, семантику отсутствующего поля и очистки, конкурентную ревизию/optimistic concurrency, поведение при коллизии и лимит ответа. Для поиска методов сначала использовать индекс `type -> candidate functions`, затем читать сигнатуры кандидатов пакетно/страницами и проверять ordinal первого параметра, без перебора всех функций проекта, тел функций, N+1 RPC или N+1 SQL.

Все новые операции размещения/сборки и публикация их файлов синхронны в одной пользовательской команде; добавлять для них фоновые задачи не нужно. Каждый RPC должен оставаться выборочным и ограниченным: средняя задержка менее 1 секунды, жесткий максимум 3 секунды. Большой file render должен стримить output во временный файл и завершаться адресно; нельзя маскировать за страницами один общий обход/refresh проекта. Каждая страница использует cursor и revision; устаревшая ревизия возвращает конфликт, не публикуя данные от старого состояния. Существующий асинхронный жизненный цикл самой декомпиляции сохраняется: шаг materialization выполняется синхронно как часть задачи и должен завершиться до ее успеха.

Ожидаемая сложность и индексы для новых RPC фиксируются до реализации:

| Операция | Работа зависит от | Основные индексы |
|---|---|---|
| `getEntitySourcePlacement` | Роли одной сущности | `(project, entity kind, entity id, role)` |
| `setEntitySourcePlacement`, `function/update`, `global/update` | Измененная сущность, ее старые/новые файлы и реальные reverse dependents | entity-role owner; `(project, file id, order key)`; `(project, required entity, dependent entity)`; обратные include edges |
| `listSourceFiles`, `getSourceFileLayout` / `setSourceFileLayout` | bounded page файлов для role/kind, один файл и измененная страница его members/order | `(project, path/file id, role/ext)`; `(project, file id, order key, entity id)` |
| `collectStructureMethods` | Кандидаты использования заданного типа и их signature parameters | `(project, type id, function id)`; `(project, function id, parameter ordinal)` |
Read/mutation RPC не делает N+1 query и не материализует проект целиком. Средний server latency target <1 s и hard cap 3 s проверяются на малом и большом проектах; синхронный frontend-flow делит только фактически крупные работы на bounded requests.

### 3. Инкрементальный renderer и передекомпиляция

- Ввести единый renderer файла, который получает ограниченный список сущностей файла из SQLite в нужном порядке и актуальные payload только этих сущностей.
- Перенос: зафиксировать старые и новые role paths, обновить placement/membership и передать общему materializer-у старые/новые owner files плюс indexed reverse dependents, которым действительно нужно обновить include. Новый файл рендерится с сущностью, старый — без нее; соседи сохраняются. Физический старый файл удаляется только если после рендера в нем не осталось managed membership и он принадлежит generated-source registry. Удаление старой позиции является частью завершения переноса.
- Передекомпиляция: после получения нового function artifact из decompilation index существующая задача передекомпиляции вызывает тот же materializer в режиме refresh по текущему placement. Она заменяет содержимое функции в назначенном файле, сохраняет соседей/порядок и обновляет исходящие dependency edges. Если signature/include requirements изменились, материализуются только affected reverse-dependent files; если изменилось только тело без новых file dependencies — только текущий definition file. Поскольку location не менялся, старую позицию/файл refresh не удаляет. Задача передекомпиляции завершается только после записи всех affected outputs.
- Если одно назначение файла содержит несколько функций, конкурентные рендеры сериализуются/коалесцируются по file path + revision; не допускать lost update. Все рендеры должны иметь наблюдаемую причину, operation id и diagnostics.
- Ошибка компиляции/неразрешимый include/namespace conflict не должна оставлять проекцию и файл в разных ревизиях: определить staged output + atomic replace или recoverable dirty state и механизм повтора.

### 4. `Edit Source` и разделение editable/generated

- Текущую команду открытия исходника переименовать в `Edit Source`; она создает/открывает editable `.h`/`.cpp` пару только выбранной функции в локальной `build` папке, используя существующее соглашение каталогов и compile metadata.
- Editable-пара содержит только выбранную функцию; не копировать в нее соседние сущности из общего файла. Это editable patch/copy и не перемещает canonical placement, поэтому managed materialized `.h`/`.cpp` остаются на прежнем пути и read-only.
- Новая команда `Edit Function` — dialog свойств entity: полное редактирование имени/signature/parameters и declaration/definition paths. Это не редактирование текста function body; для текста используется `Edit Source`.
- Зафиксировать, как перепекомпиляция из decompilation index взаимодействует с пользовательским editable override: сохраняется ли editable-копия, обновляется ли generated copy отдельно и какой источник отображается/компилируется. Определить явное состояние source ownership, чтобы нельзя было случайно затереть ручные правки.
- Read-only назначать всем managed generated `.h`/`.cpp` во всех текущих и новых путях, в том числе после move, создания новых файлов и перезапуска extension. Editable `build` артефакты, создаваемые `Edit Source` и сходными командами, оставлять доступными для записи. Не полагаться только на расширение/имя файла: read-only определяется происхождением артефакта и регистрируется централизованно.
- Проверить VS Code `FileSystemProvider`/document open flow, `onDidOpenTextDocument`/workspace edit protections и command lifecycle, чтобы запрет записи распространялся и на произвольный пользовательский путь размещения.

### 5. CodeLens, навигация и frontend

- CodeLens должен запрашивать/получать актуальное source mapping entity → file + диапазон после materialization; не выводить позицию из старого шаблонного пути.
- Сохранить function actions (переход к декомпилированному адресу/редактирование/другие текущие команды) после объединения нескольких функций в одном файле; каждый lens привязывать к своему диапазону и stable id.
- Обобщить существующий type header/file picker до общей `EntityFilePlacementControl`, используемой `Edit Type`, `Edit Function` и `Edit Global`. Список существующих generated files получать через bounded `listSourceFiles(role, cursor, limit)` и фильтровать по расширению/роли; custom path валидировать backend-ом относительно allowed generated root. Контрол меняет только file binding применимых declaration/definition roles; он не редактирует file layout. В Type editor сохранить выбор привязанного header, но убрать оттуда изменение порядка всех типов файла.
- В CodeLens заменить текущую пару действий на `Edit Function` (открывает full function properties/signature editor) и `Edit Source` (открывает текущую writable build-копию тела). Переназначить существующий VS Code command ID `recode.editFunction` на `recode.editSource`, а `recode.editFunctionPrototype` — на `recode.editFunction` либо временно оставить совместимый alias. Backend runtime-patch RPC `runtimePatch/editFunction` остается внутренней операцией `Edit Source`; UI-текст, menu bindings, activation events, contexts и test hooks должны соответствовать новым значениям.
- Расширенный `FunctionEditor` показывает имя, return type, полный список/порядок параметров, ABI/calling convention-поля, документируемые свойства и места declaration/definition. По умолчанию включен linked mode: один `File pair`/base-path контрол выводит preview `.h` declaration + `.cpp` definition, отдельные контролы отключены. Явный переключатель `Separate files` включает независимые path pickers для declaration `.h` и definition `.cpp`. Если при открытии уже сохранены разные пути/базы, сразу показать separate mode с текущими значениями, не схлопывать их автоматически. Сохранение имени/signature/paths одной формы должно быть одним revision-checked backend update, затем завершаться соответствующей materialization.
- Добавить `GlobalEditor` по CodeLens на имя переменной (и из доступных entity/context действий): поля name, data type и file location, с существующим default path как исходным значением. Для external-linkage globals показывать linked/separate declaration/definition file controls по тем же правилам, что у функции; для internal/imported/address-backed и single-file cases показывать только применимые роли, не предлагать несуществующее storage definition. Сохранение свойств и placement одной формы также выполняется одним revision-checked update и не должно случайно менять linkage/address metadata.
- Добавить `File Layout` dialog с точкой входа **Edit File Layout** в контекстном меню VS Code Explorer для registered generated `.h`/`.cpp` и в editor right-click menu для активного registered generated source. Explorer contribution ограничить project generated-source root и расширениями `.h`/`.cpp` (не `/recode/types/`); команда при запуске проверяет file URI через generated-source registry и не принимает произвольные/user-owned/build files. В editor context использовать активный document `fileId`/generated-file context, поэтому меню работает и когда курсор не стоит на сущности. Диалог загружает и сохраняет настройки самого выбранного файла через `getSourceFileLayout`/`setSourceFileLayout`: auto/manual mode, auto-sort key, смешанный список type/function/global members, namespace grouping/group order и revision. Manual mode дает reorder list/drag-and-drop; auto mode показывает стабильный результат и критерий сортировки.
- Перемещение, сохранение и открытие диалогов остаются синхронным UI-flow. Для большого объема materialization frontend показывает `withProgress` с обработанными bounded pages/members/files и выполняет continuations последовательно; не создавать очередь фоновых задач. Неизвестный total показывать как indeterminate. После успеха закрыть/обновить форму и обновить только affected open documents, source maps и CodeLens.
- Добавить CodeLens на объявление типа структуры: команда вызывает `collectStructureMethods`, передает стабильный type id и показывает завершение/ошибки операции; повторный запрос должен быть идемпотентным.
- После мутации обновлять/инвалидировать только измененные документы, source map и CodeLens; следить, чтобы открытый старый файл исчезнувшей сущностью показывал обновленное содержимое и новая пара появилась без полного reload проекта.
- Валидация Go to Definition/Type Definition, Find All References и include resolution должна указывать на реальные `.h`/`.cpp`, где теперь находятся декларации/определения.

## Отложенные дополнительные предложения

Эти предложения были добавлены в ходе usability review, но пользователь попросил пока не включать их в этот план реализации: impact preview перед сохранением, отслеживание устаревших копий `Edit Source`, progress UI, bulk-group выбранных сущностей, перемещение/переименование целого файла, undo/revert, dependency inspector UI и редактирование semantic namespace в entity dialogs. Они не являются критериями приемки этой реализации.
## Порядок реализации

### Фаза 0 — архитектурное уточнение и контракт

Инвентаризировать настоящие компоненты backend и frontend, принять stable entity/file keys, default layout adapter, роли declaration/definition, правила linked/separate UI, ownership entity-binding vs file-layout, command ID migration, права файла и транзакционный протокол materialize refresh/move. Определить dependency-edge source/indexes и impact frontier. Зафиксировать сценарии коллизий, include resolution, конкурентных mutations и незавершенной материализации.

### Фаза 1 — storage и совместимость

Добавить проекции/события file ownership/layout и dependency/include edges, lazy default resolution и миграционный тест. Проверить, что открытие старого проекта сохраняет существующие пути, не строит in-memory dependency graph и не запускает project-wide hydration/rebuild.

### Фаза 2 — renderer/source map

Сделать детерминированный multi-entity renderer, поддержать declaration/definition в разных файлах, несколько сущностей в одном файле, namespace grouping и ручной/автоматический порядок. Разрешать includes из indexed dependency graph, строить impact frontier и точечно обновлять affected files. Проверить compileability и точное mapping символов в материализованный C++.

### Фаза 3 — move RPC и передекомпиляция

Добавить read/set/reset entity placement и file layout RPC; atomic move/refresh semantics; включить shared file picker (поиск существующего или ввод нового пути) и переход в File Layout dialog из placement control, Explorer и editor context. Type editor оставить assignment-only, order controls вынести в общий file dialog. Передекомпиляция вызывает тот же materializer из decompilation task. Проверить reverse-dependent fan-out, гонки, повторные операции, recovery и RPC лимиты без `refresh all sources`.

### Фаза 4 — `Edit Function`, `Edit Source` и read-only

Переназначить command IDs и CodeLens labels: расширить prototype editor до полной формы `Edit Function`, текущую команду открытия runtime-patch source назвать `Edit Source`; перенос свойства/размещения остается отделенным от writable patch-copy. Вынести создание editable пары только для выбранной функции, оставить canonical materialized placement без изменения и централизовать read-only для всех managed outputs. Сохранить базовую artifact/signature revision editable copy и явно обнаруживать ее устаревание, никогда не перезаписывая пользовательские правки молча.

### Фаза 5 — сбор методов структуры и UI

Добавить full Function editor на базе текущего prototype editor, `Edit Source` переименование, linked `.h`/`.cpp` control и split toggle. Добавить Global editor для name/type/path и CodeLens/Edit Global. Обеспечить общий file placement component во всех entity dialogs. Индексировать/использовать type-use lookup и signature filter для методов структуры, реализовать sync batch flow и Type CodeLens.

### Фаза 6 — интеграция и rollout

Проверить открытие новых/старых проектов, инкрементальную dependency/include работу, включение/выключение linked paths, layout menus обоих контекстов, mixed manual/auto order, reset к прежней раскладке и отсутствие неявной массовой миграции/full-source refresh. Только после завершения матрицы принять feature как обычный workflow.

## Приемочные сценарии

1. Проект без override материализуется ровно в сегодняшних путях и с сегодняшними базовыми именами.
2. Тип, глобальная переменная и функция переносятся в произвольный валидный путь; старые файлы теряют только перенесенную сущность.
3. Несколько функций определяются последовательно в одном `.cpp`; объявления функций находятся в одном либо в разных `.h` согласно назначениям.
4. Изменение и повторная декомпиляция функции после переноса обновляет ее блок в новом файле, сохраняя соседние определения, ручной порядок и CodeLens.
5. В ручном режиме порядок переживает изменение payload и перезапуск; в auto mode повторный render имеет стабильную сортировку по имени и tie-breaker.
6. Сущности с одинаковыми именами, но разными namespace корректно объединяются и компилируются; повторяющиеся namespace оформлены единым блоком.
7. Перенос/удаление не оставляет stale line maps, stale CodeLens, dangling includes или пустых неубираемых блоков (кроме явно выбранной политики сохранить пустой файл).
8. `Edit Function` открывает полный редактор имени/signature/parameters и declaration/definition placement. Для обычной функции один linked file-pair контрол активен по умолчанию; split toggle включает оба независимых пути, существующий split сохраняется при открытии формы.
9. `Edit Source` создает/открывает writable pair только выбранной функции, не копирует co-members и не меняет canonical placement; canonical generated files read-only при любом пути.
10. Global CodeLens/команда открывает `Edit Global` для имени, data type, linkage-совместимых declaration/definition bindings; изменения сохраняются и материализуются без затрагивания несвязанных сущностей. External global включена из двух test translation units и получает ровно одно storage definition; internal/imported cases сохраняют свою linkage semantics.
11. `File Layout` dialog вызывается по ПКМ из Explorer и source editor для любого managed generated `.h`/`.cpp`. В одном файле поддерживаются mixed entity members, manual/auto order и namespace groups; после закрытия/повторного открытия настройки сохраняются на file record, а не на entities. Entity placement picker ищет существующий файл по prefix, принимает новый path и содержит shortcut в File Layout для выбранного path.
12. По CodeLens типа индекс использования находит candidate functions, signature filtering оставляет только функции с `T*` первым параметром; их новый placement назначает одну `T.h`/`T.cpp` пару, старые файлы очищаются по move semantics, результат компилируется.
13. Go to Definition/Type Definition, Find All References и include navigation разрешают реальные generated файлы после перемещения и совместного размещения; dependency/include graph обновляется инкрементально.
14. В default function tree каждая папка содержит не более N=1000 функций и открывается bounded страницами; default global `.h`/`.cpp` shards содержат не более N=1000 globals, а следующая переменная назначается в существующий подходящий shard или новый file pair без переписывания других shards.
15. Мутация одной сущности обновляет только old/new owner files и действительно зависимые files по reverse indexes, не вызывает `refresh all sources` или project-wide scan; на baseline проекта open remains <10 s, RPC <1 s average / <=3 s hard cap, peak RAM remains bounded.
16. Большой пользовательский сценарий остается синхронным и заканчивается до ответа команды; фоновые task IDs для новых операций не вводятся. Сбои между записью назначения и материализацией восстанавливаются идемпотентно; две параллельные операции над одним файлом не теряют изменения.

## Валидация, обязательная при реализации

- Unit tests: key/path validation; entity-role placements; file-owned layout ownership/order; cross-kind mixed members; namespace grouping; linked/separate function locations and extension validation; renderer golden cases; generated ownership/read-only classification.
- Backend tests: projection migration/rebuild; transaction/competing move; redecompilation refresh at current location; type-use candidate lookup plus signature filtering; dependency edge delta and reverse fan-out; only affected include paths change; function prefix directory fan-out and bounded global-shard allocation; synchronous recovery after interrupted materialization.
- Frontend tests: CodeLens label/command migration (`Edit Function` vs `Edit Source`) while retaining Create Tests/Show Listing/navigation; full function properties and linked/split controls; global name/type/linkage/location dialog; shared search-or-create file selector in Type editor; removal of TypeFileBindingEditor order controls; per-file settings shortcut from the picker; File Layout dialog via Explorer and editor right-click even with cursor off-symbol; bounded lazy folder children; mixed-member manual/auto ordering persistence; stale lens invalidation; type CodeLens command; editable/read-only behavior across arbitrary generated paths.
- C++ compile: compile a generated target with declared config covering multiple same-file definitions, namespace groups, separate declaration/definition files, types and globals. Include a multi-translation-unit case for external globals to prove the header declaration resolves and exactly one storage definition links; also verify internal/imported global cases preserve their intended linkage. Change a type/function/global path and verify only required `#include` paths are rewritten and resolve; validate symbol navigation against actual files.
- Performance/resource: inspect query plans for entity↔file, type-use/signature, entity reverse-dependency and file reverse-include indexes; measure one local placement change, one artifact refresh with stable dependencies, one refresh with changed dependencies, and one high-fan-out change. Confirm no test invokes project-wide `refresh all sources`; validate RPC latency at small and large-binary baseline, total affected-row fan-out, peak RAM/disk for materialization, and open <10 s.
- Recovery: interrupt/fail before materialization, between staged writes and atomic replaces, and after placement/artifact projection commit; synchronous retry/recovery must converge projection, source map, file contents and CodeLens.

## Решения, требующие подтверждения архитектурой (не пользователя)

В процессе Фазы 0 сверить с кодом и принять: точный стабильный ключ функции/типа/глобала; конкретную linkage/storage модель существующих globals и применимые declaration/definition roles; является ли декларация части типа отдельным файлом; допускаются ли include directives и preamble как управляемые сущности файла; формат хранения порядка (строки projection или компактный JSON per-file); точная область editable build и политика повторной декомпиляции при ручном editable override; удалять ли опустевший generated-файл; размер страниц и формат курсора для последовательного синхронного RPC-сценария.




## Привязка плана к существующему коду и решения реализации

Эти уточнения основаны на текущей реализации и конкретизируют общие предложения выше. Default strategy управляет только неизмененными placements: function paths используют bounded prefix tree, globals — bounded append-only shards, а типы сохраняют существующие paths, пока пользователь не меняет их placement.

### Нынешние механизмы, которые нужно расширить

| Область | Что существует сейчас | Что это означает для плана |
|---|---|---|
| Типы и файлы | [DataTypeFileBinding](../core/domain/data_type.cppm) содержит ID, путь, упорядоченные type IDs, readonly и revision; [type_events.cppm](../core/events/type_events.cppm) фиксирует состояние, а [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm) проецирует нормализованное членство | Перенести существующее членство/order в общий GeneratedSourceFile. Удалить отдельный активный type order editor/RPC/projection; оставить legacy event decoder для миграции и replay. Type editor меняет только binding выбранного типа через общий placement API. |
| Материализация функций | [dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm) хранит durable function artifacts/dependencies; [generated_function_artifact.cppm](../runtime/rpc/service/source/generated_function_artifact.cppm) держит DTO snapshot; [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) рендерит одну функцию | Decompilation index остается per-function и path-independent. Путь применяется при материализации, а не при вычислении entity identity или хранении canonical artifact |
| Текущие function paths | [generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm) вычисляет functions/FUN_<entry>/FUN_<entry>.{h,cpp} по адресу входа | Заменить на стабильные накопительные address-prefix каталоги с ограниченным fan-out; использовать только при отсутствии explicit placement, не переименовывать сущности и не сканировать все функции для вычисления одного пути |
| Общие заголовки | [text_builder.cppm](../runtime/rpc/service/source/text_builder.cppm) рендерит один type binding; GeneratedSourceTreeService в [tree.cppm](../runtime/rpc/service/source/tree.cppm) публикует type/global/function stages | Оставить type rendering как file-kind renderer; добавить function/global file rendering, который получает все file members в локальном порядке |
| Map/resolve | [mapping.cppm](../runtime/rpc/service/source/mapping.cppm) собирает карту физического документа, [resolution.cppm](../runtime/rpc/service/source/resolution.cppm) разрешает editor cursor/address, а source/map объявлен в [API.md](../runtime/rpc/API.md) | Расширить запрос и map result до всех entity roles в одном физическом документе; адреса и map ranges остаются привязаны к реальному пути |
| Типовые RPC | [types.cppm](../runtime/rpc/service/types.cppm) уже поддерживает create/update/delete для type file, включая ordered typeIds и optimistic revision | Сохранить эти RPC как совместимый adapter, но определить одну authoritative file-layout/membership projection. Type editor изменяет выбранный type binding; общий File Layout dialog изменяет порядок файла. Не допустить второго независимого источника order и не расходиться с type/get.fileBinding |
| Source editing | [backend_service.cppm](../runtime/rpc/backend_service.cppm) читает canonical source по фиксированному function_source_relative_path; [runtime_patch.cppm](../runtime/rpc/service/runtime_patch.cppm) сейчас создает `build/<FUN>.cpp` и использует canonical header | Под UI command `Edit Source` сделать отдельную writable pair только выбранной функции, получать содержимое по function ID/decompilation artifact; build path остается отдельным editable ownership domain, canonical placement не перемещается |
| Frontend dialogs/CodeLens | [DataTypeEditor.tsx](../../re-vscode/webview/src/components/DataTypeEditor.tsx) содержит HeaderFilePicker и TypeFileBindingEditor/order; [FunctionPrototypeEditor.tsx](../../re-vscode/webview/src/components/FunctionPrototypeEditor.tsx) редактирует prototype; [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts) публикует текущие source CodeLens; menu/command IDs заданы в [package.json](../../re-vscode/extension/package.json) и routed через [extension.ts](../../re-vscode/extension/src/extension.ts) | Обобщить picker в shared entity placement control; убрать file order из Type editor; расширить prototype form до Edit Function; переименовать source action в Edit Source; добавить Global editor, File Layout dialog и Explorer/editor contexts; держать command routing source-map/registry-driven |
| Frontend contracts | [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts) имеет одиночный `GeneratedSourceFile.entityId`; [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts) фильтрует function map по одному ID; [typeCodeLens.ts](../../re-vscode/extension/src/typeCodeLens.ts) требует `/recode/types/` | Добавить file membership в контракт, строить CodeLens из entity map/marker и разрешать File Layout из физического registered file, не выводить назначение из directory name |

### Рекомендуемая запись file ownership

Не хранить для каждого физического файла постоянно копируемый список тысяч/миллионов сущностей в событии. Рекомендуемая projection-форма:

- generated_source_files(project_id, file_id, relative_path, ownership_kind, order_mode, namespace_policy, revision, materialized_revision);
- generated_source_members(project_id, file_id, entity_kind, entity_id, role, namespace_key, order_key, placement_revision);
- placement lookup по (project_id, entity_kind, entity_id, role) и file enumeration по (project_id, file_id, namespace_key, order_key, entity_id);
- generated_entity_dependencies(project_id, dependent_entity_kind/id, required_entity_kind/id, relation_kind, artifact_revision) с индексами в обоих направлениях;
- generated_file_dependencies(project_id, including_file_id, included_file_id, relation_kind, materialized_revision) с reverse include index для нахождения точных consumers измененного пути;
- уникальная проверка path/role через indexed owner row. Несколько definitions одного файла допустимы; конфликтом считается неоднозначное владение одной ролью или запись в чужой/user-owned файл.

Событийный log хранит изменения placement и file policy; SQLite держит join-готовую проекцию. Для ручного порядка предпочтителен move-before/after над одной записью с order key; разреженные order keys избегают плотной перенумерации, а если ее нельзя избежать — выполнять ее bounded синхронными страницами в рамках той же команды. Auto order вычисляется индексным запросом. Существующие type-file events/read path временно или постоянно адаптируются к этому generic membership, сохраняя wire compatibility.

Для всех новых индексов указать стоимость и измерить disk/write overhead. В частности, row count растет с числом сущностей, у которых есть один/несколько path roles, а не с количеством инструкций. При baseline 200k functions/10m instructions/500k references рост membership/index должен быть O(functions + types + globals); это отдельные строки, а не in-memory map всего проекта. EXPLAIN QUERY PLAN подтвердит точный lookup entity-to-file, file-to-members, type-to-candidate-functions и пакетный lookup formal parameters по function ID/ordinal. Страницы должны иметь явные лимиты и курсор, чтобы RPC-затраты зависели от текущей страницы, а не от размера полного результата.

### Материализация файлов и восстановление

Материализация — единый процесс формирования и записи (публикации) generated `.h`/`.cpp`, обновления их metadata/source maps и приведения файлов к текущим entity artifacts и placements. Запись сформированного содержимого входит в материализацию; отдельной publication-операции после нее нет. Общий file renderer используется разными инициаторами с явной семантикой:

- `refresh` — artifact изменился, placement прежний. Обновить текущий owner file и исходящие dependency edges. Если поменялись signature/include requirements, найти и обновить только тех reverse dependents, которым реально изменились декларация или include. Если изменилось только тело — заменить function block в текущем definition file. Старые paths/files не удалять, потому что перемещения не было.
- `move` — placement изменился. Рассчитать разницу старых и новых role paths; материализовать старые/новые owner files и indexed reverse dependents, которым нужно заменить include path. Целевые файлы включают сущность, старые файлы пересобираются без нее и сохраняют остальных участников. Удалять прежний физический generated-файл можно только после успешного рендера, если его managed membership пуст и registry подтверждает владение файлом.

Таким образом `setEntitySourcePlacement` синхронно вызывает materializer в режиме `move`; существующая задача передекомпиляции после сохранения нового artifact вызывает тот же код в режиме `refresh` и ожидает его завершения до успешного окончания задачи. Сбор методов структуры — пакетное изменение placements: выбранные функции назначаются в целевую пару и материализуются в режиме `move` по объединению старых owner files, целевого `.h`/`.cpp` и только тех reverse-dependent files, где изменился include; старые места очищаются с сохранением их co-members. Декомпиляция сама по себе не меняет placement и не инициирует очистку старого пути. При конкурентном переносе обе операции сверяются по artifact/placement/file revisions: устаревший рендер не перезаписывает актуальный файл, а повторная материализация берет последние artifact и placement.

1. Запросить из SQLite только membership указанного file ID в его order. Декодировать/прочитать artifacts только для соответствующих function IDs; type/global records брать адресно.
2. Сформировать namespace blocks и declaration/definition roles детерминированным renderer-ом. Сохранить line/character ranges с entity ID, role, path и file revision.
3. Рендерить большой файл потоком во временный файл с пределом рабочего буфера; одновременно выполнять ограниченное число file renders. Не создавать огромную временную vector всех функций или полное дерево project source maps.
4. Перед заменой файлов материализовать все затронутые версии во временные файлы; проверять placement/artifact/file revisions непосредственно перед commit, чтобы конкурентный stale render не победил новый. Затем атомарно заменить каждый физический файл и зафиксировать materialized_revision только после завершения всей группы. Файловая система не имеет общей транзакции на несколько файлов: при сбое материализация не считается успешной, операция возвращает ошибку и сохраняет известную ревизию для восстановления. Повторный вызов команды синхронно и идемпотентно завершает ту же материализацию; фонового worker/task нет. Не выдавать новые source-map ranges как окончательные до завершения соответствующей ревизии.
5. После успешной материализации обновить только затронутые CodeLens/source-map cache entries и вернуть changedFiles/revision. Для режима `move` старый путь удалить/пересобрать согласно membership; для `refresh` старое назначение не очищать. Для локального move разрешать известный старый путь через owner index; не использовать recursive scan всего generated tree.

Передекомпиляция обновляет native function artifact и его outgoing dependencies через существующий decompilation index. Путь не зашивается в decompilation task input, поэтому смена размещения сама по себе не требует повторной декомпиляции. После получения актуального artifact задача передекомпиляции читает текущее placement и вызывает общий materializer в режиме `refresh`: definition file обновляется всегда, reverse-dependent files — только если изменились signature/dependencies/includes. Refresh заменяет представление на текущем назначенном пути, а прежнее расположение не удаляет. Если placement изменился одновременно, revision fence не дает устаревшему рендеру перезаписать актуальную версию; materializer перечитывает текущее назначение и affected set. Очистка старого места остается обязанностью синхронной операции `move`.

### Source map, inventory и CodeLens

Новая GeneratedSourceFile должна быть record физического файла (file ID/path/kind/materialization revision) плюс bounded/пагинируемое множество members с entity ID и ролью. Одиночный entityId можно пока оставить optional compatibility shortcut. source/map(documentPath) разрешает file ID через индекс, возвращает function/type/global entries разных членов этого файла и указывает entity declaration/definition role. Для больших файлов использовать cursor/line-range pages; VS Code provider загружает/кэширует только открытую страницу/документ, отменяет устаревшие ответы и сбрасывает cache по source revision.

Function CodeLens строится по каждому source-map entry, а не по owner file entity ID. Для одной функции `.cpp` definition range показывает обе команды с разными намерениями: `Edit Source` открывает writable source pair, `Edit Function` открывает dialog имени/signature/placement; `Edit Prototype` больше не показывается. Существующие `Create Tests`, `Show Listing`, `Go to References` и `Go to Declaration` сохраняются и адресуются stable function ID/range. В одном `.cpp` у нескольких функций должны быть разные ranges, IDs и actions. Declaration CodeLens получает declaration range/URI; body actions идут к definition location. Global declaration получает `Edit Global` на имени. File layout не привязан к CodeLens и вызывается от физического файла из context menu. Go to Definition, Go to Type Definition, Find All References, debugger breakpoints и source/resolveSymbol должны использовать новые member/path/dependency indexes.

Type header markers <recode-type id="…"> сохраняют стабильное распознавание type definitions. TypeCodeLens убирает hardcoded /recode/types/ условие и проверяет registered generated file + source map. Рядом с Edit Type появляется Collect Methods. Обновление method pair перерегистрирует membership/source maps без перестроения CodeLens всех открытых workspace документов.

### Edit Source и режимы записи

Editable output — самостоятельный snapshot/patch artifact, отдельный от readonly canonical materialization. Для выбранной функции runtimePatch/editFunction берет ее function artifact/decompilation result, prototype и canonical include dependencies по entity ID. .cpp содержит только эту функцию; .h содержит ее declaration/минимальные необходимые объявления. Если canonical definition лежит рядом с другими сущностями, они не копируются в build; renderer оставляет/перестраивает остальных участников canonical file. Повторное нажатие открывает ту же editable пару и не перезаписывает пользователя.

Четко разнести три понятия: canonical source placement; editable override/patch location; build/run selection. План рекомендует сохранить нынешнее поведение editable копии как patch, то есть не снимать canonical function из generated file автоматически. Если desired product behavior — именно transfer canonical ownership в build, это отдельное решение до Фазы 4, потому что оно меняет search/navigation/compile source of truth.

Класс read-only определяется registry ownership, а не шаблонным путем. Любой managed generated .h/.cpp, включая вручную назначенный путь под generated root, после записи и восстановления получает снятые write permissions. build outputs имеют editable owner flag и остаются writable; cleanup generated tree никогда не chmod/remove-ит user edits внутри build. Проверить Editor, OS permission, external write detection и reopen paths отдельно.

### Методный сборник типа

По клику на тип структура запроса разрешает type ID в canonical descriptor и сначала через индекс использования типа получает candidate function IDs. Тип может встречаться в параметрах (не только в первом), возвращаемом значении или других зависимостях, поэтому для каждого кандидата нужно пакетно прочитать сохраненную сигнатуру и оставить только функции, у которых formal parameter с ordinal 0 — указатель, чей canonical target после разрешенного alias/qualifier resolution совпадает с выбранным structure ID. Это соответствует алгоритму «найти использующие тип функции, затем проверить параметры», не требует декомпилировать тела или загружать FunctionSnapshot. Дедуплицировать function IDs. Большой список кандидатов обрабатывать bounded страницами по индексу и пакетно читать параметры каждой страницы; CodeLens-команда последовательно проходит страницы синхронными RPC-вызовами и возвращается только после записи результата.

Destination по умолчанию — одна generated .h/.cpp пара, имя файла состоит из safe type name; namespace components могут дать подкаталог, чтобы одноименные типы не конфликтовали. Все найденные функции получают новое placement в этой паре. Материализовать целевую пару и все старые файлы этих функций в режиме `move`: убрать функции из прежних файлов, сохраняя других участников и удаляя только опустевший managed-файл. Целевые файлы содержат группировку по namespace и декларации/тела с исходными сигнатурами. Не превращать автоматически C ABI function с T* первым параметром в C++ member declaration: это меняет ABI. Коллизия с уже созданными files/ручными назначениями должна возвращать ясный conflict либо объединять только после явного reassign, не переприсваивать молча.

Lookup должен поддерживаться индексом использования типа `(project_id, type_id, function_identity)` и индексом сигнатур `(project_id, function_identity, parameter_ordinal)`, а страницы candidate IDs читать keyset cursor-ом. Если pointer/typedef canonicalization требует транзитивного resolved target, вычислять и проецировать resolved type при записи/обновлении decompilation index, не делать recursive scan всех типов на запросе. На частые/изменяющиеся type aliases внести точечную invalidation relation и связанных output files. Параметры кандидатов выбирать set-based join-ом для страницы, не отдельным SQL-вызовом на каждую функцию.

### Уточненный порядок работ и критерии завершения

1. Зафиксировать role semantics для function/global/type, build/edit behavior и default layout adapters; добавить/обновить RPC контракт и архитектурные docs.
2. Добавить normalized storage, events, indexes типа-использования и параметров сигнатуры, а также migrate/replay coverage для legacy type-file events; все новые layout mutations используют generic GeneratedSourceFile.
3. Сделать deterministic multi-entity file renderer и per-file source-map ranges; проверить namespace, dependencies, collisions и compileability в актуальном toolchain.
4. Подключить indexed placement RPC и file-owned ordering; на небольшой ручной операции проверить синхронный переезд old-to-new и recovery. Измерить SQL plans, latency, bytes, allocations and disk writes.
5. Провести decompile_function через текущий artifact cache/index и новый file-output lifecycle; тестировать re-decompile после move, revision fencing/recovery и две функции в одном physical file.
6. Обновить runtimePatch source flow под UI `Edit Source`: isolated editable pair и registry-based readonly/writable ownership; оставить backend RPC `runtimePatch/editFunction` только как implementation detail/совместимый контракт.
7. Обновить TypeCodeLens, GeneratedSourceController, tree contract, type-method RPC и targeted refresh; включить source map, declarations, debugger mapping, include navigation.
8. Запустить верификацию на fixture и representative large project. Open existing project — <10 s; средняя latency каждого нового read/mutation RPC — <1 s, hard cap 3 s. Обычные mutations остаются синхронными и адресными; новые фоновые task IDs не вводить. Отдельно измерить membership/index disk overhead, глобальный shard allocator и peak concurrent file-render memory; проверить, что folder/file pages остаются bounded при 200k функций и 50k globals.

