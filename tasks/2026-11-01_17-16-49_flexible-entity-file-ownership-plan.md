# План: гибкое размещение C++-сущностей по файлам

## Цель и исходные требования

Сохранить действующую раскладку `.h`/`.cpp` по умолчанию, но заменить жесткую привязку сущностей к ней на явное, изменяемое размещение. Каждая глобальная переменная, функция и тип должны иметь адресуемое место объявления и/или определения. Несколько сущностей, включая несколько функций, могут находиться в одном файле; объявления и определения функции могут принадлежать разным файлам. Файл должен управлять порядком содержащихся в нем определений, с ручной настройкой, автосортировкой и группировкой по namespace.

Перемещение сущности должно удалять ее из прежнего места и материализовать в новом; повторная декомпиляция функции должна обновлять ее в назначенном новом файле, используя decompilation index. CodeLens и навигация должны оставаться привязанными к реальному материализованному коду. `Edit Function` должен создавать отдельную редактируемую пару файлов для целевой функции и отделять ее от соседних сущностей. Материализованные исходники и редактируемые артефакты должны сохранять требуемое различие read-only. Дополнительно нужен RPC для сбора методов структуры по первому аргументу `this` через decompilation index и CodeLens на типе для запуска этой операции.

## Базовый принцип совместимости

- Не менять пользовательский результат по умолчанию: новая установка и существующие проекты без пользовательских назначений продолжают получать сегодняшнюю раскладку файлов и именование.
- Представить текущую раскладку как стратегию/правило первоначального назначения, а не как неявный инвариант генератора. Явные назначения конкретных сущностей имеют приоритет над правилом по умолчанию.
- Не переписывать все проекты в новую раскладку при обновлении. Добавить версионируемую модель владения файлами; при миграции сохранить наблюдаемые пути текущих сущностей и старое поведение для будущих сущностей.
- Любое перемещение должно быть адресным: изменяются строки только перемещаемой сущности, старый и новый файлы-владельцы, их упорядочивание и непосредственно зависимые артефакты.

## Что исследовать перед реализацией

1. Текущий контракт материализации: источники моделей, генераторы `.h`/`.cpp`, соглашения каталогов, отображение исходник ↔ сущность, работа с проектами без бинарника и generated tree.
2. Где хранятся идентификаторы сущностей, пути, line ranges, hash/версия артефактов и состояние read-only; как они восстанавливаются из SQLite projection и событий.
3. Как decompilation index хранит и выбирает действующую декомпиляцию функции; какой сигнал инвалидирует и повторно публикует ее source artifact.
4. Как `Edit Function` создает editable-файлы, отделяет функцию, обеспечивает read-only границу и обновляет CodeLens/навигацию после операции.
5. Существующие RPC для глобальных объявлений, типов, функций и source mapping; их схемы, задержки, запись в проекцию и очередь фоновой работы.
6. Frontend CodeLens provider и команды, в частности типовые CodeLens и function CodeLens; как они разрешают путь/диапазон и обновляют редактор после RPC.
7. Существующие тесты компилируемости generated C++, стабильности include/navigation, CodeLens, повторной декомпиляции и миграции.

## Предлагаемая модель владения

### Сущность и точки размещения

Ввести стабильный `entity_id`/ключ для типа, глобальной переменной и функции, не зависящий от пути и позиции в тексте. Размещение должно раздельно описывать роли, применимые к сущности:

- `declaration_path` для объявления в заголовке;
- `definition_path` для определения в реализации;
- для сущностей, которым достаточно одной формы (например, типа или объявления с определением), явно задокументированное правило роли и допустимости одного пути.

Функция — отдельный случай: декларация и определение могут быть назначены разным файлам. Нельзя использовать путь файла как идентификатор функции или как единственный ключ decompilation index. Путь нормализуется относительно корня generated source, проверяется на допустимые расширение/корень, регистрируется в source map и не может выйти из разрешенной области.

Разделить **правило по умолчанию** и **эффективное назначение**. Правило текущей раскладки вычисляет начальные пути для сущностей без override. Явное назначение фиксируется в проекции, имеет источник/версию и переопределяет default; отсутствие назначения после очистки override возвращает сущность к текущей раскладке.

### Метаданные файла и порядок

Файл — владелец локального порядка, а не глобального порядка проекта. Для каждого генерируемого файла хранить или детерминированно вычислять:

- режим: ручной порядок или автоматическая сортировка;
- список упорядоченных `entity_id`/роль-блоков в ручном режиме;
- ключ автосортировки и tie-breaker (стабильный entity key), чтобы генерация была детерминированной;
- namespace для группировки (явное поле сущности/артефакта, не текстовая эвристика);
- служебные метаданные материализованных диапазонов для каждого entity/роли.

Генератор группирует смежные сущности одного namespace в блоки `namespace my_ns { ... }`, оставляя между сущностями форматирующий интервал, заданный единым стилем. Для глобального namespace не генерировать искусственный namespace. Ручное перемещение/порядок должны сохраняться при регенерации; автоматический режим может перестроить файл по имени. Нужны правила для вложенных namespace, одинаковых имен в разных namespace, перегруппировки namespace при перемещении, include-блоков и заголовочных guards.

### Формирование файлов и source map

Файл строится из принадлежащих ему сущностей и служебной шапки, а не редактируется строковыми вставками в неизвестный текст. Генерация должна быть детерминированной и идемпотентной. Для сущности хранить диапазоны отдельно для декларации и определения; после каждого render обновлять диапазоны/URI/version и публиковать карту символов в реальные файлы. Заголовки и определения должны оставаться согласованными, namespace-квалификация корректной, includes минимально достаточными и разрешимыми.

Для пользовательского кода, который не является управляемым материализованным артефактом, не применять молча destructive rewrite. До реализации определить политику коллизий и границу владения файла: генерируемые файлы полностью принадлежат рендереру; editable build-файлы принадлежат командам редактирования; посторонний файл либо не перезаписывается, либо импортируется/помечается как managed после явного действия.

## Изменения по подсистемам

### 1. SQLite projection, события и миграция

- Добавить проекции назначения сущностей (entity id, declaration path, definition path, origin/default-vs-explicit, revision) и метаданных файла (ordering mode, order entries, namespace grouping/render metadata).
- Сохранить индексы для поиска файла по сущности и сущностей по файлу/роли. Уникальность назначения проверять в границах поддерживаемых ролей; один файл может содержать много сущностей.
- Зафиксировать мутацию перемещения и изменения порядка событийно/транзакционно тем же источником истины, что и прочие пользовательские изменения. При реконструкции проекции сохранять явные назначения и их ревизии.
- Миграция старых проектов должна заполнять либо лениво вычислять эквивалент текущих путей без обхода всех инструкций и без полной перегенерации. Для больших проектов предпочесть ленивый default + выборочную запись override; если таблицу заполнить необходимо — выполнять инкрементально вне блокирующего open path.
- Пересмотреть связь entity id с decompilation index и symbol/source mapping: индексы декомпиляции адресуются стабильным ключом функции, publication выводит тело в текущий `definition_path`.

### 2. RPC для назначения и порядка

Добавить/расширить ограниченные RPC (названия уточнить по текущему API), минимум:

1. `getEntitySourcePlacement(entity)` — вернуть эффективные пути, режим default/override, revision и применимые роли.
2. `setEntitySourcePlacement(entity, declarationPath?, definitionPath?)` — атомарно проверить назначение, удалить сущность из старых файлов, добавить в новые, перестроить только затронутые файлы и опубликовать source maps. Возвратить operation/task id, если работа превышает короткий синхронный бюджет.
3. `resetEntitySourcePlacement(entity)` — снять override и вернуть путь по умолчанию.
4. `setSourceFileOrder(path, mode, orderedEntities?/sortKey?)` либо эквивалент для ручного списка и автосортировки файла.
5. `collectStructureMethods(type)` — найти по decompilation index функции, у которых первый аргумент является указателем на данный тип, назначить их декларации/определения в пару файлов с именем типа, затем перестроить затронутые файлы.

Для любого RPC определить стабильные entity keys, нормализацию путей, допустимые типы сущностей, семантику отсутствующего поля и очистки, конкурентную ревизию/optimistic concurrency, поведение при коллизии, отмену/ошибку, лимит ответа и operation status. Запрос `collectStructureMethods` должен использовать индекс decompilation index по типу первого параметра, не сканировать все функции на request path и не выполнять N+1 RPC/SQL.

RPC обязаны оставаться выборочными и инкрементальными: ожидание менее 1 секунды в среднем, жесткий максимум 3 секунды на запрос. Если рендер нескольких больших файлов или поиск/перепубликация выходит за бюджет, поставить адресную задачу в существующую очередь и вернуть task id. Ключи дедупликации должны включать сущность/файл и ревизию, а обработчик должен отбрасывать устаревшую работу.

### 3. Инкрементальный renderer и передекомпиляция

- Ввести единый renderer файла, который получает ограниченный список сущностей файла из SQLite в нужном порядке и актуальные payload только этих сущностей.
- При move: одной транзакцией обновить назначения и file membership; затем для старого и нового владельца сформировать свежие outputs. Удаленная из старого файла сущность больше не должна оставаться в тексте, metadata, source map или CodeLens.
- Передекомпиляция функции берет актуальный результат из decompilation index по stable function id, читает ее текущее эффективное назначение и заменяет только ее блок в логической модели нового файла; при фактической генерации файл целиком рендерится из bounded membership, поэтому соседи сохраняются и порядок остается файловым.
- Если одно назначение файла содержит несколько функций, конкурентные рендеры сериализуются/коалесцируются по file path + revision; не допускать lost update. Все рендеры должны иметь наблюдаемую причину, operation id и diagnostics.
- Ошибка компиляции/неразрешимый include/namespace conflict не должна оставлять проекцию и файл в разных ревизиях: определить staged output + atomic replace или recoverable dirty state и механизм повтора.

### 4. `Edit Function` и разделение editable/generated

- Команда `Edit Function` продолжает создавать отдельные `.h`/`.cpp` только для выбранной функции в локальной `build` папке, используя существующее соглашение каталогов и compile metadata.
- Убрать выбранную функцию из прежнего managed materialized файла и восстановить в нем остальных соседей через renderer; связать созданную editable-пару с этой функцией и ее source map.
- Зафиксировать, как перепекомпиляция из decompilation index взаимодействует с пользовательским editable override: сохраняется ли editable-копия, обновляется ли generated copy отдельно и какой источник отображается/компилируется. Определить явное состояние source ownership, чтобы нельзя было случайно затереть ручные правки.
- Read-only назначать всем managed generated `.h`/`.cpp` во всех текущих и новых путях, в том числе после move, создания новых файлов и перезапуска extension. Editable `build` артефакты, создаваемые `Edit Function` и сходными командами, оставлять доступными для записи. Не полагаться только на расширение/имя файла: read-only определяется происхождением артефакта и регистрируется централизованно.
- Проверить VS Code `FileSystemProvider`/document open flow, `onDidOpenTextDocument`/workspace edit protections и command lifecycle, чтобы запрет записи распространялся и на произвольный пользовательский путь размещения.

### 5. CodeLens, навигация и frontend

- CodeLens должен запрашивать/получать актуальное source mapping entity → file + диапазон после materialization; не выводить позицию из старого шаблонного пути.
- Сохранить function actions (переход к декомпилированному адресу/редактирование/другие текущие команды) после объединения нескольких функций в одном файле; каждый lens привязывать к своему диапазону и stable id.
- Добавить CodeLens на объявление типа структуры: команда вызывает `collectStructureMethods`, передает стабильный type id и показывает завершение/ошибки операции; повторный запрос должен быть идемпотентным.
- После мутации обновлять/инвалидировать только измененные документы, source map и CodeLens; следить, чтобы открытый старый файл исчезнувшей сущностью показывал обновленное содержимое и новая пара появилась без полного reload проекта.
- Валидация Go to Definition/Type Definition, Find All References и include resolution должна указывать на реальные `.h`/`.cpp`, где теперь находятся декларации/определения.

## Порядок реализации

### Фаза 0 — архитектурное уточнение и контракт

Инвентаризировать настоящие компоненты backend и frontend, принять стабильный entity key, default layout adapter, семантику declaration/definition для каждого вида сущности, права владения файлами, транзакционный протокол публикации и API контракт. Зафиксировать сценарии коллизий и поведение пользовательских изменений.

### Фаза 1 — storage и совместимость

Добавить проекции/события file ownership и order, lazy default resolution и миграционный тест. Проверить, что открытие старого проекта сохраняет существующие пути и не запускает project-wide hydration/rebuild.

### Фаза 2 — renderer/source map

Сделать детерминированный multi-entity renderer, поддержать declaration/definition в разных файлах, несколько сущностей в одном файле, namespace grouping и ручной/автоматический порядок. Проверить compileability и точное mapping символов в материализованный C++.

### Фаза 3 — move RPC и передекомпиляция

Добавить read/set/reset placement и ordering RPC; атомарно обновлять старый/новый файл; маршрутизировать повторную декомпиляцию через decompilation index к актуальному назначению. Проверить гонки, повторные операции, восстановление после сбоя и RPC лимиты.

### Фаза 4 — `Edit Function` и read-only

Обновить команду до выделения одной функции в editable пару файлов, восстановить прежние managed-файлы без соседней функции, централизовать read-only для всех managed outputs.

### Фаза 5 — сбор методов структуры и UI

Индексировать/использовать lookup по первому `this`-аргументу, реализовать batch RPC, затем CodeLens типа, progress/error и targeted refresh.

### Фаза 6 — интеграция и rollout

Проверить открытие новых/старых проектов, инкрементальную работу, переключение ручного и авто порядка, reset к прежней раскладке и отсутствие неявной массовой миграции. Только после завершения матрицы принять feature как обычный workflow.

## Приемочные сценарии

1. Проект без override материализуется ровно в сегодняшних путях и с сегодняшними базовыми именами.
2. Тип, глобальная переменная и функция переносятся в произвольный валидный путь; старые файлы теряют только перенесенную сущность.
3. Несколько функций определяются последовательно в одном `.cpp`; объявления функций находятся в одном либо в разных `.h` согласно назначениям.
4. Изменение и повторная декомпиляция функции после переноса обновляет ее блок в новом файле, сохраняя соседние определения, ручной порядок и CodeLens.
5. В ручном режиме порядок переживает изменение payload и перезапуск; в auto mode повторный render имеет стабильную сортировку по имени и tie-breaker.
6. Сущности с одинаковыми именами, но разными namespace корректно объединяются и компилируются; повторяющиеся namespace оформлены единым блоком.
7. Перенос/удаление не оставляет stale line maps, stale CodeLens, dangling includes или пустых неубираемых блоков (кроме явно выбранной политики сохранить пустой файл).
8. `Edit Function` создает собственную редактируемую пару только выбранной функции, а прежний файл сохраняет всех соседей; generated outputs read-only при любом пути, editable output writable.
9. По CodeLens типа все функции с первым аргументом `T* this` находятся через decompilation index, группируются в файлы `T.h`/`T.cpp`, остаются компилируемыми; нерелевантные функции не выбираются.
10. Go to Definition/Type Definition, Find All References и include navigation разрешают реальные generated файлы после перемещения и совместного размещения.
11. Старый проект открывается в пределах 10 секунд без массового обхода сущностей; обычные RPC держат среднюю задержку ниже 1 секунды и hard cap 3 секунды, а дорогое рендер/публикация возвращает task id.
12. Сбои между записью назначения и записью файлов восстанавливаются идемпотентно; две параллельные операции над одним файлом не теряют изменения.

## Валидация, обязательная при реализации

- Unit tests: key/path validation; entity-role placements; ordering/namespace grouping; renderer golden cases; declaration/definition split; stable auto-sort; generated ownership and read-only classification.
- Backend tests: projection migration/rebuild; transaction/competing move; decompilation republish after move; index lookup for structure methods; cancellation/retry/outbox/task behavior.
- Frontend tests: multi-function CodeLens ranges, stale lens invalidation, type CodeLens command, editable/read-only behavior across arbitrary generated paths, navigation after move.
- C++ compile: compile a generated target with declared config covering multiple same-file definitions, namespace groups, separate declaration/definition files, types and globals; validate headers/includes and symbol navigation against actual files.
- Performance/resource: query plans for entity↔file and `this`-type index; representative bounded queries; RPC latency at small and large-binary planning baseline; peak RAM and disk for render/task. Confirm open path stays bounded and under 10 seconds.
- Recovery: interrupt/fail before publish, between staged write and atomic replace, and after projection commit; reopen/retry and verify projection, source map, file contents and CodeLens converge.

## Решения, требующие подтверждения архитектурой (не пользователя)

В процессе Фазы 0 сверить с кодом и принять: точный стабильный ключ функции/типа/глобала; является ли декларация частью типа/глобала в отдельном файле; допускаются ли include directives и preamble как управляемые сущности файла; формат хранения порядка (строки projection или компактный JSON per-file); точная область editable build и политика повторной декомпиляции при ручном editable override; удалять ли опустевший generated-файл; использовать ли очередь задач для всех writes или только для превышающих бюджет операций.




## Привязка плана к существующему коду и решения реализации

Эти уточнения основаны на текущей реализации и конкретизируют общие предложения выше. Главный продуктовый инвариант: без пользовательского override все пути остаются прежними; гибкая модель включается точечно, без обязательного массового переноса.

### Нынешние механизмы, которые нужно расширить

| Область | Что существует сейчас | Что это означает для плана |
|---|---|---|
| Типы и файлы | [DataTypeFileBinding](../core/domain/data_type.cppm) содержит ID, путь, упорядоченные type IDs, readonly и revision; [type_events.cppm](../core/events/type_events.cppm) фиксирует состояние, а [sqlite_projection_store.cppm](../runtime/storage/sqlite_projection_store.cppm) проецирует нормализованное членство | Сохранить совместимость этого контракта и использовать как первый adapter общего file membership. Не заменять его массивом всех сущностей проекта |
| Материализация функций | [dependency_index.cppm](../runtime/decompilation_index/dependency_index.cppm) хранит durable function artifacts/dependencies; [generated_function_artifact.cppm](../runtime/rpc/service/source/generated_function_artifact.cppm) держит DTO snapshot; [function_artifact_builder.cppm](../runtime/rpc/service/source/function_artifact_builder.cppm) рендерит одну функцию | Decompilation index остается per-function и path-independent. Путь применяется при публикации, а не при вычислении entity identity или хранении canonical artifact |
| Текущие function paths | [generated_source_repository.cppm](../runtime/rpc/service/source/generated_source_repository.cppm) вычисляет functions/FUN_<entry>/FUN_<entry>.{h,cpp} по адресу входа | Вынести это вычисление в default-layout provider и использовать только при отсутствии explicit placement |
| Общие заголовки | [text_builder.cppm](../runtime/rpc/service/source/text_builder.cppm) рендерит один type binding; GeneratedSourceTreeService в [tree.cppm](../runtime/rpc/service/source/tree.cppm) публикует type/global/function stages | Оставить type rendering как file-kind renderer; добавить function/global file rendering, который получает все file members в локальном порядке |
| Map/resolve | [mapping.cppm](../runtime/rpc/service/source/mapping.cppm) собирает карту физического документа, [resolution.cppm](../runtime/rpc/service/source/resolution.cppm) разрешает editor cursor/address, а source/map объявлен в [API.md](../runtime/rpc/API.md) | Расширить запрос и map result до всех entity roles в одном физическом документе; адреса и map ranges остаются привязаны к реальному пути |
| Типовые RPC | [types.cppm](../runtime/rpc/service/types.cppm) уже поддерживает create/update/delete для type file, включая ordered typeIds и optimistic revision | Сохранить эти RPC для type-specific операций. Generic placement/order должен управлять той же authoritative file membership, не расходиться с type/get.fileBinding |
| Edit Function | [backend_service.cppm](../runtime/rpc/backend_service.cppm) читает canonical source по фиксированному function_source_relative_path; [runtime_patch.cppm](../runtime/rpc/service/runtime_patch.cppm) создает только functions/<FUN>/build/<FUN>.cpp и использует canonical header | Перейти на lookup entity/artifact по function ID и расширить editable output до отдельной пары .h/.cpp; build path — отдельный editable ownership domain |
| Frontend | [contracts/src/index.ts](../../re-vscode/contracts/src/index.ts) имеет одиночный GeneratedSourceFile.entityId; [generatedSource.ts](../../re-vscode/extension/src/generatedSource.ts) фильтрует function map по одному ID; [typeCodeLens.ts](../../re-vscode/extension/src/typeCodeLens.ts) требует /recode/types/ | Добавить file membership в контракт; строить CodeLens из entity map/marker и перестать выводить назначение из directory name |

### Рекомендуемая запись file ownership

Не хранить для каждого физического файла постоянно копируемый список тысяч/миллионов сущностей в событии. Рекомендуемая projection-форма:

- generated_source_files(project_id, file_id, relative_path, ownership_kind, order_mode, namespace_policy, revision, published_revision);
- generated_source_members(project_id, file_id, entity_kind, entity_id, role, namespace_key, order_key, placement_revision);
- placement lookup по (project_id, entity_kind, entity_id, role) и file enumeration по (project_id, file_id, namespace_key, order_key, entity_id);
- уникальная проверка path/role через indexed owner row. Несколько definitions одного файла допустимы; конфликтом считается неоднозначное владение одной ролью или запись в чужой/user-owned файл.

Событийный log хранит изменения placement и file policy; SQLite держит join-готовую проекцию. Для ручного порядка предпочтителен move-before/after над одной записью с order key; если требуется плотная перенумерация большого файла, выполнять ее bounded task-ом. Auto order вычисляется индексным запросом. Существующие type-file events/read path временно или постоянно адаптируются к этому generic membership, сохраняя wire compatibility.

Для всех новых индексов указать стоимость и измерить disk/write overhead. В частности, row count растет с числом сущностей, у которых есть один/несколько path roles, а не с количеством инструкций. При baseline 200k functions/10m instructions/500k references рост membership/index должен быть O(functions + types + globals); это отдельные строки, а не in-memory map всего проекта. EXPLAIN QUERY PLAN подтвердит точный lookup entity-to-file, file-to-members и type-to-first-parameter functions.

### File rendering, publication и восстановление

1. Запросить из SQLite только membership указанного file ID в его order. Декодировать/прочитать artifacts только для соответствующих function IDs; type/global records брать адресно.
2. Сформировать namespace blocks и declaration/definition roles детерминированным renderer-ом. Сохранить line/character ranges с entity ID, role, path и file revision.
3. Рендерить большой файл потоком во временный файл с пределом рабочего буфера; одновременно выполнять ограниченное число file renders. Не создавать огромную временную vector всех функций или полное дерево project source maps.
4. Разместить move в durable publication/task lifecycle. Сначала записать desired placements и pending file revisions, затем подготовить все затронутые outputs (старый/новый файл для каждой измененной роли), атомарно заменить каждый файл и только после сверки всей группы отметить revision published. Файловая система не имеет общей транзакции на пару/несколько файлов, поэтому промежуточный сбой фиксируется как recoverable pending operation; retry обязан быть идемпотентным. Не выдавать новые source-map ranges как окончательные до публикации соответствующей revision.
5. После успешной публикации снять старые CodeLens/source-map cache entries, вернуть changedFiles/task ID и удалить прежний файл только когда его managed membership пуст. Для локального move удалять известный старый путь по индексированному owner ID; не использовать recursive scan всего generated tree.

Перекомпиляция меняет только native function artifact и его dependencies через существующий decompilation index. Путь не зашивается в decompilation task input, поэтому смена размещения сама по себе не требует повторной декомпиляции. Source-output task получает function ID, читает текущее placement после получения актуального artifact и регенерирует именно его definition file. Если за время задачи placement поменялось, file revision fences устаревший publish и запускает повтор для актуального владельца.

### Source map, inventory и CodeLens

Новая GeneratedSourceFile должна быть record физического файла (file ID/path/kind/materialization revision) плюс bounded/пагинируемое множество members с entity ID и ролью. Одиночный entityId можно пока оставить optional compatibility shortcut. source/map(documentPath) разрешает file ID через индекс, возвращает function/type/global entries разных членов этого файла и указывает entity declaration/definition role. Для больших файлов использовать cursor/line-range pages; VS Code provider загружает/кэширует только открытую страницу/документ, отменяет устаревшие ответы и сбрасывает cache по source revision.

Function CodeLens строится по каждому source-map entry, а не по owner file entity ID. В одном .cpp у нескольких функций должны быть разные range, function ID, address/Show Listing action, Edit Function и prototype/reference actions. Declaration CodeLens получает declaration range/URI; body actions идут к definition location. Go to Definition, Go to Type Definition, Find All References, debugger breakpoints и source/resolveSymbol должны использовать новые member/path indexes.

Type header markers <recode-type id="…"> сохраняют стабильное распознавание type definitions. TypeCodeLens убирает hardcoded /recode/types/ условие и проверяет registered generated file + source map. Рядом с Edit Type появляется Collect Methods. Обновление method pair перерегистрирует membership/source maps без перестроения CodeLens всех открытых workspace документов.

### Edit Function и режимы записи

Editable output — самостоятельный snapshot/patch artifact, отдельный от readonly canonical materialization. Для выбранной функции runtimePatch/editFunction берет ее function artifact/decompilation result, prototype и canonical include dependencies по entity ID. .cpp содержит только эту функцию; .h содержит ее declaration/минимальные необходимые объявления. Если canonical definition лежит рядом с другими сущностями, они не копируются в build; renderer оставляет/перестраивает остальных участников canonical file. Повторное нажатие открывает ту же editable пару и не перезаписывает пользователя.

Четко разнести три понятия: canonical source placement; editable override/patch location; build/run selection. План рекомендует сохранить нынешнее поведение editable копии как patch, то есть не снимать canonical function из generated file автоматически. Если desired product behavior — именно transfer canonical ownership в build, это отдельное решение до Фазы 4, потому что оно меняет search/navigation/compile source of truth.

Класс read-only определяется registry ownership, а не шаблонным путем. Любой managed generated .h/.cpp, включая вручную назначенный путь под generated root, после записи и восстановления получает снятые write permissions. build outputs имеют editable owner flag и остаются writable; cleanup generated tree никогда не chmod/remove-ит user edits внутри build. Проверить Editor, OS permission, external write detection и reopen paths отдельно.

### Методный сборник типа

По клику на тип структуру запроса разрешает type ID в canonical descriptor, затем использует first-parameter relation/index, а не перебирает FunctionSnapshot или артефакты. Точное правило: первый formal parameter должен иметь pointer type, чей canonical target после разрешенного alias/qualifier resolution совпадает с выбранным structure ID; повторные matches одного function ID дедуплицируются. Хранить positional ordinal именно 0, если текущая dependency projection хранит только relation/entity и не доказывает порядок параметров.

Destination по умолчанию — одна generated .h/.cpp пара, имя файла состоит из safe type name; namespace components могут дать подкаталог, чтобы одноименные типы не конфликтовали. Все найденные функции добавляются в этот file membership, а файлы содержат группировку по namespace и декларации/тела с исходными сигнатурами. Не превращать автоматически C ABI function с T* первым параметром в C++ member declaration: это меняет ABI. Коллизия с уже созданными files/ручными назначениями должна возвращать ясный conflict либо объединять только после явного reassign, не переприсваивать молча.

Lookup должен поддерживаться индексом (project_id, first_parameter_type_id, function_identity) с pages. Если pointer/typedef canonicalization требует транзитивного resolved target, вычислять и проецировать resolved type при artifact publish, не делать recursive scan всех типов на запросе. На частые/изменяющиеся type aliases внести точечную invalidation этого индекса и связанных output files.

### Уточненный порядок работ и критерии завершения

1. Зафиксировать role semantics для function/global/type, build/edit behavior и default layout adapters; добавить/обновить RPC контракт и архитектурные docs.
2. Добавить normalized storage, events, indexes, first-parameter relation и migrate/replay coverage, сохраняя type-file/API compatibility.
3. Сделать deterministic multi-entity file renderer и per-file source-map ranges; проверить namespace, dependencies, collisions и compileability в актуальном toolchain.
4. Подключить indexed placement RPC и file-owned ordering; на небольшой ручной операции проверить переезд old-to-new и recovery. Измерить SQL plans, latency, bytes, allocations and disk writes.
5. Провести decompile_function через текущий artifact cache/index и новый file-output lifecycle; тестировать re-decompile после move, fencing/task retries и две функции в одном physical file.
6. Обновить runtimePatch/Edit Function до isolated editable pair и registry-based readonly/writable ownership.
7. Обновить TypeCodeLens, GeneratedSourceController, tree contract, type-method RPC и targeted refresh; включить source map, declarations, debugger mapping, include navigation.
8. Запустить верификацию на fixture и representative large project. Open existing project — <10 s; средняя latency каждого нового read/mutation RPC — <1 s, hard cap 3 s; любые превышающие publish work возвращают task ID. Отдельно измерить membership/index disk overhead и peak concurrent file-render memory. Существующая default directory layout должна совпасть байт-в-байт для golden cases до появления explicit override.

