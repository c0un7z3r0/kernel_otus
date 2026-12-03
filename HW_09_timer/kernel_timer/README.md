# HW_09_timer

Модуль ядра Linux с API timer_list. Интервал по умолчанию — 30 секунд, максимальное время работы — 5 минут. Требуется современное ядро с timer_shutdown_sync() (например, Linux 6.16).

## Сборка и запуск

```bash
make
make load
sudo dmesg -w
```

## Изменение интервала через sysfs

```bash
echo 10000 | sudo tee /sys/module/hw_timer/parameters/interval_ms
```

Интервал задаётся в миллисекундах и применяется при следующем перепланировании. Из-за задержек планирования последний callback может быть пропущен, чтобы не превышать лимит в пять минут.

## Выгрузка и очистка

```bash
make unload
make clean
```

## Проверка стиля

```bash
make format
make check
```

Для проверки необходим checkpatch.pl в дереве ядра; при необходимости укажите KDIR. Для форматирования необходим clang-format.

Лицензия: GPL-2.0.
