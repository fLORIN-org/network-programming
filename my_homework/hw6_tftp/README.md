# ДЗ №6 — TFTP: запись файла (WRQ)

Основа: [сервер преподавателя](https://github.com/worriedlemon/TOPCollege-SysNet/blob/tftp_proto/tftp_server/server.cpp). UDP, 127.0.0.1:6969, режим octet. RRQ сохранён; WRQ отвечает ACK 0, принимает DATA по 512 байт, подтверждает номер каждого блока. Последний блок содержит меньше 512 байт (в том числе 0). Повторные блоки не записываются дважды. При совпадении имени используются суффиксы _1, _2 и т. д. Файлы хранятся в `files` рядом с исходниками.

## Сборка и запуск из корня репозитория

```powershell
cmake -S my_homework -B build-homework -G "MinGW Makefiles"
cmake --build build-homework --target hw6_server
.\my_homework\bin\hw6_server.exe
```

Linux: уберите `-G "MinGW Makefiles"`, запускайте `./my_homework/bin/hw6_server`.

## Проверка

В другом терминале Linux:

```bash
tftp -m octet 127.0.0.1 6969 -c put /tmp/file.txt file.txt
tftp -m octet 127.0.0.1 6969 -c put /tmp/file.txt file.txt
tftp -m octet 127.0.0.1 6969 -c get file.txt /tmp/result.txt
cmp /tmp/file.txt /tmp/result.txt
```

В Windows встроенный tftp.exe не позволяет указать нестандартный порт 6969. Для проверки используйте Python-скрипт `test_wrq.py` (или клиент с поддержкой выбора порта). Включение встроенного клиента из PowerShell от администратора: `Enable-WindowsOptionalFeature -Online -FeatureName TFTP`.

```powershell
python my_homework/hw6_tftp/test_wrq.py
```

Сервер учебный, обслуживает запросы последовательно, без аутентификации, только на loopback. Не предназначен для публичной сети.
