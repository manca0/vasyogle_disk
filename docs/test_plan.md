# Тест-план и тест-спецификация

## 1. Назначение

Тесты разделены по зонам ответственности, чтобы каждый участник мог проверить собственные файлы отдельно. Все тестовые исходники расположены непосредственно в `src/`. Catch2 используется для unit- и smoke-проверок, CTest запускает обнаруженные тест-кейсы.

## 2. Сборка и запуск

Из корня репозитория:

```bash
cmake -S . -B build -DVASYOOGLE_BUILD_TESTS=ON
cmake --build build -j
ctest --test-dir build --output-on-failure
```

Запуск проверок отдельного участника:

```bash
ctest --test-dir build -R protocol --output-on-failure
ctest --test-dir build -R storage --output-on-failure
ctest --test-dir build -R logging --output-on-failure
ctest --test-dir build -R client --output-on-failure
ctest --test-dir build -R server --output-on-failure
```

Или напрямую запустить соответствующий исполняемый файл из каталога `build/`:

```bash
./build/vasyoogle-protocol-tests
./build/vasyoogle-storage-tests
./build/vasyoogle-logging-tests
./build/vasyoogle-client-tests
./build/vasyoogle-server-tests
```

Если Catch2 3 отсутствует локально, CMake загружает его через FetchContent; для первой загрузки нужен доступ к GitHub.

## 3. Проверки по участникам

| Участник / модуль | Исходники и тесты | Что проверяется | Команда CTest |
|---|---|---|---|
| 1 — Protocol | `protocol.h`, `protocol.cpp`, `protocol_test.cpp` | Обмен кадрами через socketpair, сохранение команды и payload, big endian, отказ при неполном буфере. | `ctest --test-dir build -R protocol --output-on-failure` |
| 2 — Storage | `file_storage.h`, `file_storage.cpp`, `file_storage_test.cpp` | Запись, чтение, список, удаление, некорректные имена и отсутствующие файлы. | `ctest --test-dir build -R storage --output-on-failure` |
| 3 — Server | `tcp_server.h`, `tcp_server.cpp`, `server_main.cpp`, `server_smoke_test.cpp` | Smoke-проверка: серверный исполняемый файл отклоняет порт вне допустимого диапазона и выводит сообщение об ошибке. | `ctest --test-dir build -R server --output-on-failure` |
| 4 — Client | `cli_client.cpp`, `client_main.cpp`, `client_smoke_test.cpp` | Smoke-проверка: клиент без обязательного адреса выводит подсказку по использованию. | `ctest --test-dir build -R client --output-on-failure` |
| 5 — Logging | `logger.h`, `logger.cpp`, `logger_test.cpp` | Создание/уничтожение Logger и вызовы Info, Warning, Error без исключений. | `ctest --test-dir build -R logging --output-on-failure` |
| 6 — QA/docs | `CMakeLists.txt`, `src/*_test.cpp`, `docs/` | Сборка всех тестовых целей, обнаружение Catch2 тестов через CTest, актуальность документации. | `ctest --test-dir build --output-on-failure` |

## 4. Существующие unit-тесты

| ID | Модуль | Сценарий | Ожидаемый результат |
|---|---|---|---|
| UT-01 | Protocol | Отправить кадр через локальную пару сокетов и принять его. | Команда и payload совпадают. |
| UT-02 | Protocol | Записать uint16 и uint64 в буфер. | Байты расположены в big endian. |
| UT-03 | Protocol | Прочитать uint64 из короткого буфера. | Функция возвращает `false`. |
| UT-04 | Storage | Записать файл и прочитать его. | Содержимое совпадает побайтно. |
| UT-05 | Storage | Получить список после загрузки. | В списке есть имя и размер. |
| UT-06 | Storage | Удалить файл. | Файл отсутствует в списке. |
| UT-07 | Storage | Передать `../outside.txt`. | Имя отклоняется. |
| UT-08 | Storage | Скачать или удалить отсутствующий файл. | Возвращается ошибка. |
| UT-09 | Logging | Вызвать Info, Warning и Error. | Вызовы завершаются без исключений. |
| UT-10 | Client | Запустить клиент без аргументов. | Выводится строка Usage. |
| UT-11 | Server | Запустить сервер с недопустимым портом. | Выводится сообщение о диапазоне портов. |

## 5. Ручные интеграционные проверки

| ID | Действия | Ожидаемый результат |
|---|---|---|
| IT-01 | Запустить сервер и клиент на localhost. | Клиент подключается. |
| IT-02 | Выполнить `ping`. | Клиент выводит `PONG`. |
| IT-03 | Выполнить `put` для небольшого текстового файла, затем `ls`. | Файл появляется в списке с корректным размером. |
| IT-04 | Выполнить `get`, сравнить оригинал и копию. | Файлы идентичны. |
| IT-05 | Выполнить `rm`, затем `ls`. | Файл удалён. |
| IT-06 | Передать имя `../outside.txt`. | Сервер отклоняет запрос. |
| IT-07 | Подключить два клиента. | Оба клиента могут выполнять команды. |

## 6. Ограничения покрытия

Проверки client и server в текущем наборе являются smoke-тестами аргументов командной строки, а не полными тестами сетевого обмена. Logging-тесты подтверждают вызовы интерфейса, но не анализируют содержимое syslog. Ручные сценарии IT-01—IT-07 выполняются отдельно перед демонстрацией.
