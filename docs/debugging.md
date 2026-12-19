# Руководство по отладке

Команды запускаются в Linux из корня репозитория. Сначала рекомендуется выполнить тесты только своего модуля, затем общий набор и ручной интеграционный сценарий.

## Быстрая проверка модуля

```bash
ctest --test-dir build -R storage --output-on-failure
ctest --test-dir build -R protocol --output-on-failure
ctest --test-dir build -R logging --output-on-failure
ctest --test-dir build -R client --output-on-failure
ctest --test-dir build -R server --output-on-failure
```

## GDB: пошаговая отладка

```bash
gdb --args ./build/vasyoogle-server 9000 ./data
```

Полезные команды GDB:

```text
break vasyoogle::server::TcpServer::Run
run
next
step
print port
backtrace
continue
quit
```

Для клиентской части аналогично запускается `gdb --args ./build/vasyoogle-cli 127.0.0.1 9000`.

## strace: системные вызовы

```bash
strace -f -e trace=network,openat,read,write,close ./build/vasyoogle-server 9000 ./data
```

Это помогает отличить ошибку файловой системы от ошибки сетевого обмена.

## tcpdump / Wireshark: сетевой обмен

```bash
sudo tcpdump -i lo -nn -s 0 -w vasyoogle.pcap tcp port 9000
```

Полученный файл открывается в Wireshark. Фильтр: `tcp.port == 9000`. Полезная нагрузка приложения в этой версии не зашифрована.

## Логи syslog

```bash
journalctl -t vasyoogle-disk
```

или:

```bash
grep vasyoogle-disk /var/log/syslog
```

## Повторяемый ручной сценарий

1. Запустить сервер: `./build/vasyoogle-server 9000 ./data`.
2. Запустить клиент: `./build/vasyoogle-cli 127.0.0.1 9000`.
3. Выполнить `ping`, `put`, `ls`, `get`, `rm`.
4. Сравнить загруженный и скачанный файлы командой `cmp`.
5. При сбое сначала запустить unit-тест соответствующего модуля, затем повторить сценарий под GDB или strace.
