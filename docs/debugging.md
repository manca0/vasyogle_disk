# Руководство по отладке

Ниже приведены команды, которые команда использует при поиске ошибок. Команды запускаются в Linux из корня репозитория.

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

Проверяются вызовы `socket`, `bind`, `listen`, `accept`, `recvfrom`/`sendto`, `openat`, `read`, `write` и `close`. Это помогает отличить ошибку файловой системы от ошибки сетевого обмена.

## tcpdump / Wireshark: сетевой обмен

Для просмотра локального трафика:

```bash
sudo tcpdump -i lo -nn -s 0 -w vasyoogle.pcap tcp port 9000
```

Полученный `vasyoogle.pcap` открывается в Wireshark. В фильтре можно использовать `tcp.port == 9000`. Проверяется установление TCP-соединения, порядок пакетов и наличие обмена данными после команд клиента. Полезная нагрузка приложения в этой версии не зашифрована.

## Логи syslog

В зависимости от дистрибутива сообщения можно искать, например, так:

```bash
journalctl -t vasyoogle-disk
```

или:

```bash
grep vasyoogle-disk /var/log/syslog
```

## Повторяемый ручной сценарий

1. Запустить сервер на порту 9000.
2. Запустить клиент на `127.0.0.1:9000`.
3. Выполнить `ping`, `put`, `ls`, `get`, `rm`.
4. Сравнить загруженный и скачанный файлы командой `cmp`.
5. При сбое повторить запуск через GDB или включить `strace`.
