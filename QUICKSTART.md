## Быстрый старт

Мини-гайд по сборке и использованию `magenta_cli.exe`.

### 1. Подготовка среды

1. Установите MSYS2 или любой GCC для Windows.
2. Добавьте `mingw64/bin` (или каталог установленного компилятора) в `PATH`.
3. Убедитесь, что команды `gcc` и `make` доступны:
   ```bash
   gcc --version
   make --version
   ```

### 2. Сборка

```bash
cd C:\proj\schneier\MAGENTA
make
```

После успешной компиляции в каталоге появится `magenta_cli.exe`.

### 3. Подготовка входных данных

```bash
echo Hello MAGENTA > plain.txt
```

Или используйте любой бинарный файл — размер не важен.

### 4. Шифрование

```bash
magenta_cli enc -k 00112233445566778899aabbccddeeff -m ecb \
  -i plain.txt -o cipher.bin
```

- `-k` — шестнадцатеричный ключ (32 символа = 128 бит).
- Для CBC добавьте `-m cbc -iv <32-hex-symbols>`.

### 5. Расшифровка

```bash
magenta_cli dec -k 00112233445566778899aabbccddeeff -m ecb \
  -i cipher.bin -o out.txt
```

Убедитесь, что ключ и IV совпадают с использованными при шифровании.

### 6. Проверка результата

```bash
fc /b plain.txt out.txt
```

Команда должна сообщить об отсутствии различий.

### 7. Очистка

```bash
make clean
del cipher.bin out.txt
```

Готово: теперь можно повторять эксперимент с другими файлами, ключами и режимами.


