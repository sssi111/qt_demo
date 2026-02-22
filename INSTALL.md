# Установка и запуск

## macOS

### Установка зависимостей

```bash
brew install qt@6 grpc protobuf cmake
```

### Настройка окружения

```bash
# Для Apple Silicon (M1/M2/M3)
echo 'export PATH="/opt/homebrew/opt/qt@6/bin:$PATH"' >> ~/.zshrc
echo 'export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qt@6"' >> ~/.zshrc

# Для Intel Mac
echo 'export PATH="/usr/local/opt/qt@6/bin:$PATH"' >> ~/.zshrc
echo 'export CMAKE_PREFIX_PATH="/usr/local/opt/qt@6"' >> ~/.zshrc

# Применить
source ~/.zshrc
```

### Сборка

```bash
mkdir build && cd build
cmake ..
cmake --build . -j8
```

### Запуск

```bash
# Терминал 1
./server/board_server

# Терминал 2
./client/board_client_demo
```

---

## Ubuntu / Debian

### Установка зависимостей

```bash
sudo apt update
sudo apt install -y \
    build-essential \
    cmake \
    qt6-base-dev \
    libgrpc++-dev \
    libprotobuf-dev \
    protobuf-compiler-grpc
```

### Сборка

```bash
mkdir build && cd build
cmake ..
cmake --build . -j$(nproc)
```

### Запуск

```bash
# Терминал 1
./server/board_server

# Терминал 2
./client/board_client_demo
```

---

## Быстрый тест

После запуска клиента:

1. Нажмите **"Регистрация"**
2. Логин: `demo`, Пароль: `1234`, Подтверждение: `1234`
3. Нажмите **"Зарегистрироваться"**
4. Нажмите **"Создать новую доску"**
5. Название: `Test Board`
6. **Дважды кликните** на доску
7. Вы увидите heartbeat события каждую секунду! ✅

---

## Устранение проблем

### macOS: Qt not found

```bash
# Проверьте
brew list qt@6
echo $CMAKE_PREFIX_PATH

# Должно показать /opt/homebrew/opt/qt@6
```

### Ubuntu: gRPC not found

```bash
# Установите через apt
sudo apt install libgrpc++-dev protobuf-compiler-grpc

# Или соберите из исходников
git clone --recurse-submodules -b v1.60.0 https://github.com/grpc/grpc
cd grpc
mkdir build && cd build
cmake -DgRPC_INSTALL=ON -DgRPC_BUILD_TESTS=OFF ..
sudo make install
```

### Ошибки компиляции

```bash
# Очистите и пересоберите
rm -rf build
mkdir build && cd build
cmake ..
cmake --build . -j8
```

---

Подробная документация: [README.md](README.md)
