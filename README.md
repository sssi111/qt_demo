# Board Demo - Online Board with Widgets

Полнофункциональный демо-проект на C++17/Qt6/gRPC для онлайн-доски с авторизацией: клиент (Qt UI) + сервер (gRPC).

> **⚡ Установка:** См. [INSTALL.md](INSTALL.md) для инструкций по Ubuntu и macOS  
> **🚀 Быстрый старт:** См. [QUICKSTART.md](QUICKSTART.md) для первого запуска  
> **📖 Руководство:** См. [USAGE.md](USAGE.md) для подробного гайда  
> **🏗️ Архитектура:** См. [ARCHITECTURE.md](ARCHITECTURE.md) для понимания устройства

## Возможности

**Клиент:**
- 🎨 Стартовый экран с кнопками "Авторизация" и "Регистрация"
- 🔐 Диалоги регистрации и входа с валидацией
- 📋 Список досок пользователя с возможностью создания новой
- 🖼️ Окно просмотра конкретной доски с подпиской на события
- ❤️ Обработка heartbeat событий в реальном времени
- 🔌 Автоматическое подключение к серверу (localhost:50051)
- 🛡️ Потокобезопасная архитектура (события в UI через Qt queued connection)

**Сервер:**
- 🔐 AuthService с регистрацией и авторизацией (in-memory)
- 📋 BoardService с управлением досками
- 👤 Хранение пользователей и токенов (для демо)
- 📊 Поддержка нескольких досок и пользователей одновременно
- ❤️ Server streaming с heartbeat событиями каждую секунду
- 🛑 Graceful shutdown (Ctrl+C)

## Требования

- CMake >= 3.20
- C++17 компилятор (GCC 7+, Clang 5+, MSVC 2017+)
- Qt 6 (модуль Widgets)
- gRPC C++
- Protobuf

## Быстрый старт

### macOS
```bash
brew install qt@6 grpc protobuf cmake
echo 'export PATH="/opt/homebrew/opt/qt@6/bin:$PATH"' >> ~/.zshrc
echo 'export CMAKE_PREFIX_PATH="/opt/homebrew/opt/qt@6"' >> ~/.zshrc
source ~/.zshrc

mkdir build && cd build
cmake .. && cmake --build . -j8
./server/board_server              # Терминал 1
./client/board_client_demo         # Терминал 2
```

### Ubuntu
```bash
sudo apt update
sudo apt install -y build-essential cmake qt6-base-dev \
    libgrpc++-dev libprotobuf-dev protobuf-compiler-grpc

mkdir build && cd build
cmake .. && cmake --build . -j$(nproc)
./server/board_server              # Терминал 1
./client/board_client_demo         # Терминал 2
```

**Детали:** См. [INSTALL.md](INSTALL.md)


## Использование

### Запуск сервера

```bash
# В первом терминале
cd build
./server/board_server
```

Сервер запустится на `0.0.0.0:50051` и будет выводить лог операций:
- Регистрации пользователей
- Авторизации
- Создания досок
- Подключения к доскам

### Запуск клиента

```bash
# Во втором терминале
cd build
./client/board_client_demo
```

**Workflow:**

1. **Стартовый экран** - выберите "Регистрация" или "Авторизация"

2. **Регистрация** (если новый пользователь):
   - Введите логин (минимум 3 символа)
   - Введите пароль (минимум 4 символа)
   - Подтвердите пароль
   - Нажмите "Зарегистрироваться"

3. **Авторизация** (если уже есть аккаунт):
   - Введите логин
   - Введите пароль
   - Нажмите "Войти"

4. **Список досок**:
   - Вы увидите список ваших досок (пустой для нового пользователя)
   - Нажмите "Создать новую доску" и введите название
   - Дважды кликните на доску для открытия

5. **Просмотр доски**:
   - Автоматически подключается к доске
   - Получает snapshot
   - Начинает получать heartbeat события
   - Все события отображаются в логе
   - Нажмите "Закрыть" для выхода

6. **Выход**: Нажмите "Выйти" в окне списка досок


## Структура проекта

```
qt_demo/
├── CMakeLists.txt                 # Корневой CMake, генерация proto
├── README.md                      # Основная документация
├── QUICKSTART.md                  # Быстрый старт
├── INSTALL_MACOS.md              # Установка на macOS (Homebrew)
├── ARCHITECTURE.md               # Архитектура приложения
├── SERVER.md                     # Документация сервера
├── proto/
│   └── board.proto               # gRPC контракт (общий)
├── client/
│   ├── CMakeLists.txt
│   └── src/
│       ├── main.cpp              # Точка входа
│       ├── StartWindow.h/cpp     # Стартовый экран (Авторизация/Регистрация)
│       ├── AuthDialog.h/cpp      # Диалог авторизации
│       ├── RegisterDialog.h/cpp  # Диалог регистрации
│       ├── BoardListWindow.h/cpp # Список досок + создание
│       ├── BoardWindow.h/cpp     # Просмотр конкретной доски
│       └── GrpcBoardClient.h/cpp # gRPC клиент
└── server/
    ├── CMakeLists.txt
    └── src/
        ├── main.cpp              # Точка входа сервера
        ├── AuthServiceImpl.h/cpp # Реализация AuthService
        └── BoardServiceImpl.h/cpp # Реализация BoardService
```

## Архитектура

Подробное описание архитектуры и UI flow см. в [ARCHITECTURE.md](ARCHITECTURE.md)

### Клиент

**Окна:**
- `StartWindow` - стартовый экран с кнопками авторизации
- `AuthDialog` - форма входа
- `RegisterDialog` - форма регистрации
- `BoardListWindow` - список досок пользователя
- `BoardWindow` - просмотр конкретной доски с подпиской на события

**GrpcBoardClient** - общение с сервером:
- `registerUser()`, `login()`, `logout()` - авторизация
- `listBoards()`, `createBoard()` - работа со списком досок
- `getSnapshot()`, `startSubscribe()` - работа с конкретной доской
- Адрес сервера захардкожен: `localhost:50051`

### Сервер

**AuthServiceImpl** - авторизация:
- `Register()` - создание пользователя
- `Login()` - вход в систему
- `validateToken()` - проверка токена
- In-memory хранение пользователей и токенов

**BoardServiceImpl** - управление досками:
- `ListBoards()` - список досок пользователя
- `CreateBoard()` - создание новой доски
- `GetBoardSnapshot()` - получение состояния
- `SubscribeBoard()` - streaming событий
- In-memory хранение досок с привязкой к пользователям

## gRPC контракт

### AuthService

```protobuf
rpc Register(RegisterRequest) returns (RegisterResponse);
rpc Login(LoginRequest) returns (LoginResponse);
```

### BoardService

```protobuf
rpc ListBoards(ListBoardsRequest) returns (ListBoardsResponse);
rpc CreateBoard(CreateBoardRequest) returns (CreateBoardResponse);
rpc GetBoardSnapshot(GetBoardSnapshotRequest) returns (BoardSnapshot);
rpc SubscribeBoard(SubscribeBoardRequest) returns (stream BoardEvent);
```

Полный контракт см. в `proto/board.proto`

## Потокобезопасность

- gRPC стрим выполняется в отдельном `std::thread`
- При закрытии окна или Disconnect вызывается `ClientContext::TryCancel()`
- Поток корректно останавливается через `thread.join()`
- События передаются в UI поток через Qt queued connection
- Используется `std::atomic<bool>` для флагов состояния

## Известные ограничения

**Безопасность (только для демо!):**
- Пароли хранятся в plain text
- Нет шифрования gRPC (InsecureChannelCredentials)
- Токены не expire

**Функционал:**
- Нет удаления досок
- Нет sharing досок между пользователями
- Нет виджетов на доске (placeholder)
- Нет персистентного хранения (все в памяти)

**Сеть:**
- Нет переподключения при разрыве
- Порт захардкожен (localhost:50051)

## Разработка

Проект использует:
- C++17
- Qt 6 Widgets (не QML)
- gRPC C++ + protobuf
- CMake для сборки
- Автогенерация proto/grpc кода через CMake

Код следует принципам:
- Single Responsibility
- DRY
- Чистый и читаемый код
- Комментарии только для объяснения "почему"

## Лицензия

MIT
