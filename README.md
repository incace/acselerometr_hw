# Distributed Accelerometer Processing System

## Архитектура

- `accelerometer_node_a`: источник данных акселерометра. В текущей Linux-реализации генерирует поток измерений с частотой `sensor_frequency_hz`, открывает bidirectional gRPC stream к серверу и пишет полученные модули ускорения в `accel/module.log`.
- `accelerometer_server`: relay-сервер. Принимает поток от узла A, проверяет `api_key`, фильтрует подряд идущие дубликаты по `x/y/z` с порогом `0.00005`, затем проксирует валидные пакеты на узел B и возвращает результаты обратно на узел A.
- `accelerometer_node_b`: вычислительный сервис. Получает `AccelPacket`, считает `sqrt(x^2 + y^2 + z^2)` и немедленно отправляет `AccelModule`.

## Структура

- `include/acselerometer/common`: типы, конфигурация, логирование, потокобезопасная очередь.
- `include/acselerometer/node_a`: сенсорный источник, gRPC-клиент, writer для лога.
- `include/acselerometer/server`: relay-сервер и фильтр дубликатов.
- `include/acselerometer/node_b`: сервис вычисления модуля.
- `src/`: реализации.
- `apps/`: точки входа для трёх бинарников.
- `tests/`: минимальный unit-тест фильтра дубликатов.
- `scripts/generate_certs.sh`: генерация самоподписанных сертификатов для TLS/mTLS.

## Сборка на Linux

Требования:

- CMake `>= 3.16`
- GCC/Clang с поддержкой C++17
- `protobuf`
- `grpc++`

Команды:

```bash
cmake -S . -B build
cmake --build build -j
ctest --test-dir build --output-on-failure
```

## Запуск

В трёх терминалах:

```bash
./build/accelerometer_node_b configs/node_b.conf
./build/accelerometer_server configs/server.conf
./build/accelerometer_node_a configs/node_a.conf
```

Результаты узла A пишутся в `accel/module.log`.


## TLS/mTLS и API-ключ

Скрипт генерации сертификатов:

```bash
bash scripts/generate_certs.sh certs
```

Готовые конфиги для защищённого режима уже добавлены:

- `configs/node_a_tls.conf`
- `configs/server_tls.conf`
- `configs/node_b_tls.conf`

