# Antigravity Patcher (`agypatch`)

Кроссплатформенный графический патчер (C++ / Qt Quick) для проверки статуса, патчинга и восстановления бинарников Antigravity через `manager.py`.

On Linux (Omarchy) it follows your live theme, Hyprland window rounding, and language automatically. On Windows it ships as a portable `agypatch.exe` built via GitHub Actions.

---

## Возможности / Features

- Показывает реальный статус всех найденных целей:
  - **Antigravity CLI (system)** (`/usr/bin/agy` на Linux)
  - **Antigravity CLI (local)** (`~/.local/bin/agy.real`, если есть)
  - **Antigravity Manager** (`language_server` / `language_server.exe`)
  - **Antigravity IDE** и **Antigravity Extension**
- Обновлённая сигнатура `MANAGER_GATE_X64` для актуального Linux x64 `language_server` (`mov rdx, [rsp+0x90]`).
- Асинхронный запуск `manager.py` через `QProcess` с живым моноширинным логом.
- На Linux автоматически запрашивает права через `pkexec` для системных файлов (`root:root`).
- Поддержка тёмной/светлой темы и локализации **EN / RU**.

---

## Установка и запуск на Windows

1. Скачай `agypatch-windows-x64.zip` из последнего [релиза на GitHub](https://github.com/sshremoteh/agypatch/releases/latest).
2. Распакуй архив в любую папку (например, `C:\Tools\agypatch`).
3. Убедись, что установлен **Python 3** (доступен как `python` или `py` в `PATH`).
4. Запусти **`agypatch.exe`**.
   - Если Antigravity установлен в `Program Files`, запускай `agypatch.exe` **от имени администратора** (правый клик → *Запуск от имени администратора*).
5. Нажми **Refresh**, чтобы просканировать цели, затем **Patch** (или **Patch All**).
6. Чтобы вернуть оригинал, выбери пропатченную цель и нажми **Restore Backup**.

### Если `agypatch.exe` пишет `Unknown signature`

На Windows сигнатура `MANAGER_GATE_X64` совпадает, если версия `language_server.exe` использует то же смещение `[rsp+0x90]`. Если стоит более старая или новая сборка, патчер безопасно откажется менять файл и выведет `Unknown signature` без повреждений.

---

## Установка и сборка на Linux (Omarchy / Arch)

```bash
./bin/build
./bin/test
cmake --install build --prefix ~/.local
```

После установки приложение появится в лаунчере (`Super + Space`) как **Antigravity Patcher**.

---

## Горячие клавиши / Keyboard Shortcuts

| Клавиша | Действие |
|---|---|
| `Up` / `Down` | Выбрать цель |
| `Space` | Пропатчить выбранную цель |
| `Shift + Space` | Восстановить бэкап выбранной цели |
| `A` | Пропатчить все непропатченные цели |
| `R` | Обновить статусы |
| `?` | Показать справку |
| `Q` | Выход |

---

## CLI (`manager.py`)

`manager.py` входит в поставку и работает отдельно (только стандартная библиотека Python):

```bash
python3 manager.py status
python3 manager.py patch manager
python3 manager.py --path-cli ~/.local/bin/agy.real status cli
```

На Windows используйте `python manager.py status` или `py manager.py status`.

---

## Лицензия / License

MIT
