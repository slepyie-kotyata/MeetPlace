# MeetPlace — обновлённый план доработки MVP

План учитывает текущее состояние веток, фактически реализованный сигналинг-контракт, минимальную авторизацию и текущую работу Dev1 над интерфейсом чата.

## 1. Уточнённый scope MVP

### Входит в MVP

- Регистрация и вход по email + password.
- Автоматическое имя пользователя:
  - `username@email.com` → `username`;
  - username отображается в комнате, списке участников и чате;
  - пользователь не редактирует username отдельно.
- Комнаты по ID.
- Сигнальный сервер на Go.
- P2P mesh до 4 участников.
- Видеозвонок и аудиозвонок.
- Включение/выключение микрофона и камеры.
- Чат через WebRTC DataChannel.
- Screen share.
- Базовое переподключение.
- Windows/macOS/Linux.
- CI, тесты, сборка и минимальная упаковка.

### Не входит в MVP

- Подтверждение email.
- Восстановление пароля.
- OAuth/SSO.
- Контакты, поиск пользователей, приглашения по аккаунту.
- Запись звонков, реакции, breakout rooms.
- SFU и звонки более чем на 4 участников.
- Мобильные платформы.

---

# 2. Зафиксированные технические решения

## 2.1. Авторизация

Авторизация остаётся минимальной, но должна быть безопасной.

### Регистрация

Клиент отправляет:

```json
{
  "email": "username@email.com",
  "password": "password"
}
```

Сервер:

1. Валидирует email и минимальную длину пароля.
2. Проверяет, что email ещё не зарегистрирован.
3. Создаёт `username` из части email до `@`.
4. Хеширует пароль — нельзя хранить пароль в открытом виде.
5. Сохраняет пользователя.
6. Возвращает сессию/токен и профиль:

```json
{
  "token": "<session-token>",
  "user": {
    "id": "uuid",
    "email": "username@email.com",
    "username": "username"
  }
}
```

### Вход

Клиент отправляет:

```json
{
  "email": "username@email.com",
  "password": "password"
}
```

Сервер возвращает тот же формат с токеном и профилем.

### Минимальные требования

- Email уникален.
- Пароль хранится только как хеш, например bcrypt/argon2.
- Токен не передаётся в URL.
- Токен передаётся при WebSocket-подключении через заголовок `Authorization: Bearer <token>` либо через безопасный WebSocket handshake.
- Сервер определяет `peer_id` и `username` из токена, а не получает их от недоверенного клиента.
- В MVP можно использовать долгоживущую серверную сессию в SQLite; JWT не обязателен.

> Рекомендация: использовать непрозрачный session token, сохранённый в таблице `sessions`. Это проще безопасно отзывать, чем JWT, и достаточно для MVP.

---

## 2.2. Сигнальный контракт

Используется фактически реализованная схема: комната и peer передаются через WebSocket URL query-параметры, JSON использует `snake_case`.

### Подключение к комнате

```text
wss://meetplace.enjine.ru/ws?room_id=<room-id>
Authorization: Bearer <session-token>
```

После проверки токена сервер определяет пользователя и создаёт peer.

> Текущая схема также содержит `peer_id` в query. После добавления авторизации её следует убрать из публичного клиентского API: peer ID должен быть связан с авторизованной сессией, а не задаваться клиентом.

### Сообщения peer → server

```json
{
  "type": "offer",
  "target_id": "peer-2",
  "payload": {
    "sdp": "..."
  }
}
```

```json
{
  "type": "answer",
  "target_id": "peer-1",
  "payload": {
    "sdp": "..."
  }
}
```

```json
{
  "type": "ice",
  "target_id": "peer-1",
  "payload": {
    "candidate": "...",
    "sdp_mid": "0",
    "sdp_m_line_index": 0
  }
}
```

```json
{
  "type": "state-changed",
  "media": "audio",
  "enabled": false
}
```

### Сообщения server → peer

```json
{
  "type": "joined",
  "peer_id": "my-peer-id",
  "peers": [
    {
      "peer_id": "peer-1",
      "name": "username"
    }
  ]
}
```

```json
{
  "type": "peer-joined",
  "peer_id": "peer-3",
  "name": "new_username"
}
```

```json
{
  "type": "peer-left",
  "peer_id": "peer-3"
}
```

```json
{
  "type": "offer",
  "peer_id": "peer-1",
  "target_id": "peer-2",
  "payload": {
    "sdp": "..."
  }
}
```

```json
{
  "type": "error",
  "code": "room-full",
  "message": "Room is full (max 4)"
}
```

### Обязательная задача Dev3

Все поля C++-клиента должны быть приведены к этому контракту:

- `peerId` → `peer_id`;
- `targetId` → `target_id`;
- `sdpMid` → `sdp_mid`;
- `sdpMLineIndex` → `sdp_m_line_index`.

Сейчас Go-сервер и C++-клиент используют разные имена полей, из-за чего работающий обмен сообщениями невозможен.

---

# 3. Порядок работ и критические зависимости

```text
Авторизация + единый сигналинг
             ↓
WebSocket integration tests
             ↓
PeerManager: SDP + ICE
             ↓
1-to-1: видео и аудио
             ↓
Интеграция реального UI
             ↓
Mesh до 4 человек
             ↓
Чат DataChannel
             ↓
Mute/camera/screen share
             ↓
Reconnect + TURN
             ↓
Профилирование, CI, упаковка, демо
```

Нельзя начинать полноценную mesh-логику, чат и screen share, пока не подтверждён минимальный сценарий:

> Два авторизованных пользователя на двух устройствах в LAN входят в одну комнату, видят и слышат друг друга.

---

# 4. План Dev1 — UI Lead

## Текущая зона

- QML-интерфейс;
- дизайн-система;
- навигация;
- экран авторизации;
- окно звонка;
- UI чата;
- подключение визуальных компонентов к C++ API.

---

## Этап UI-1. Авторизация и стартовый сценарий

### Задачи

1. Доработать `AuthAppWindow.qml`:
   - переключатель «Вход / Регистрация»;
   - поле email;
   - поле password;
   - повтор password при регистрации;
   - валидация до отправки;
   - отображение ошибки сервера;
   - индикатор загрузки;
   - запрет повторных запросов во время отправки.

2. Добавить состояния:
   - неверный email;
   - пустой пароль;
   - слишком короткий пароль;
   - пользователь уже существует;
   - неверный email/password;
   - сетевой сбой.

3. После успешного входа:
   - показывать username;
   - переходить на домашний экран;
   - сохранить сессию через API, предоставленный Dev3.

4. Доработать домашний экран:
   - поле ID комнаты;
   - «Создать встречу» генерирует ID комнаты;
   - «Присоединиться» использует введённый ID;
   - переход в `Connecting` только после вызова `CallController.joinRoom()`.

### DoD

Пользователь может зарегистрироваться, войти, увидеть username и перейти в комнату через настоящий C++ API, а не через статический переход экранов.

---

## Этап UI-2. Реальный экран звонка

### Задачи

1. Убрать mock-логику из `VideoCallScreen.qml`:
   - `participantCount: 25`;
   - искусственные карточки;
   - тестового «говорящего» участника.

2. Подключить экран к `ParticipantModel`:
   - плитка локального видео;
   - плитка каждого удалённого участника;
   - имя пользователя;
   - статус камеры;
   - статус микрофона;
   - speaking indicator;
   - обработка отсутствия видеопотока.

3. Вынести компоненты:
   - `VideoTile.qml`;
   - `CallBar.qml`;
   - `ParticipantPanel.qml`;
   - `ConnectionStatus.qml`;
   - `ErrorOverlay.qml`.

4. Подключить кнопки:
   - mute;
   - camera;
   - leave;
   - screen share;
   - чат;
   - список участников.

5. Добавить состояния:
   - подключение к серверу;
   - ожидание других участников;
   - подключение P2P;
   - ошибка комнаты;
   - потеря соединения;
   - reconnect.

### DoD

Видеосетка выводит реальные данные модели, а элементы управления вызывают реальные методы `CallController`.

---

## Этап UI-3. Чат

Dev1 уже работает над интерфейсом чата в Figma. После завершения макетов:

### Задачи

1. Реализовать `ChatPanel.qml`:
   - открытие/закрытие панели;
   - адаптация к размеру окна;
   - список сообщений;
   - входящие/исходящие bubble-сообщения;
   - имя отправителя;
   - время сообщения;
   - поле ввода;
   - отправка по Enter;
   - перенос строки через Shift+Enter.

2. Подключить UI к `ChatModel`:
   - автоскролл при новых сообщениях;
   - сохранение позиции пользователя при чтении старых сообщений;
   - badge непрочитанных сообщений;
   - очистка поля после успешной отправки.

3. Реализовать состояния:
   - чат недоступен, пока нет DataChannel;
   - ошибка отправки;
   - пустой чат.

### DoD

Два пользователя обмениваются настоящими DataChannel-сообщениями; UI показывает sender username, текст, время и направление сообщения.

---

## Этап UI-4. Screen share и настройки

### Задачи

1. Реализовать `ScreenPicker.qml`:
   - список экранов;
   - список доступных окон, если API платформы это позволяет;
   - подтверждение выбора;
   - отмена выбора.

2. Подключить настройки камеры:
   - список камер из `LocalCameraManager`;
   - выбор камеры;
   - реальный preview;
   - ошибка отсутствующей/недоступной камеры.

3. Подключить настройки звука:
   - список input/output устройств;
   - выбор устройств;
   - реальный индикатор уровня микрофона;
   - тест микрофона.

4. Убрать или отложить профильные поля, не относящиеся к MVP:
   - телефон;
   - редактирование username;
   - расширенные данные аккаунта.

### DoD

Все настройки связаны с настоящими данными и медиа-менеджерами, а не только с макетом.

---

## Этап UI-5. Полировка релиза

- Empty states.
- Error states.
- Tooltips и accessibility labels.
- Анимации только после завершения функционала.
- Проверка на минимальном размере окна.
- Скриншоты для README.
- Короткий GIF с авторизацией, входом в комнату и звонком.

---

# 5. План Dev2 — Media и integration owner

## Текущая зона

- CMake и интеграция;
- камеры, микрофоны, звук;
- захват и отображение видео;
- WebRTC media tracks;
- screen share;
- CI, сборка и упаковка.

---

## Этап Media-1. Сборка и CI

### Задачи

1. Привести корневую CMake-конфигурацию к целевой:
   - C++20;
   - единая версия Qt;
   - Qt Core, Quick, Multimedia, Network, WebSockets;
   - libdatachannel;
   - MbedTLS;
   - отдельные executable для тестов.

2. Создать GitHub Actions:
   - Linux build;
   - macOS build;
   - Windows build;
   - CMake configure/build;
   - запуск тестов;
   - `go test`;
   - `go vet`;
   - clang-format check.

3. Добавить CI для `server`, несмотря на отдельную ветку:
   - Go version, реально существующая в runner;
   - `go mod download`;
   - `go vet ./...`;
   - `go test ./...`.

4. Проверить, что приложение собирается из чистого checkout без Qt Creator build-каталогов.

### DoD

Сборка и проверки автоматически проходят на трёх ОС; PR нельзя считать готовым без зелёного CI.

---

## Этап Media-2. Локальное видео и аудио в основном приложении

### Задачи

1. Перенести работающий сценарий из `media-sandbox` в основное приложение:
   - регистрация `LocalCameraManager`;
   - регистрация `AudioManager`;
   - QML-доступ;
   - локальный `VideoOutput`;
   - настройки устройств.

2. Добавить корректный `Info.plist` в основной `appMeetPlace`:
   - `NSCameraUsageDescription`;
   - `NSMicrophoneUsageDescription`.

3. Определить и задокументировать:
   - форматы видеокадров на Windows/macOS/Linux;
   - формат PCM аудио;
   - sample rate;
   - число каналов;
   - порядок потоков и ownership QVideoFrame.

### DoD

Основное приложение показывает локальную камеру и уровень микрофона, правильно запрашивая разрешения на macOS.

---

## Этап Media-3. WebRTC video/audio pipeline

### Задачи

1. Совместно с Dev3 определить интерфейс между `PeerManager` и media layer:
   - создание local tracks;
   - отправка video frame;
   - отправка audio samples;
   - callback incoming video/audio;
   - lifecycle tracks при leave/reconnect.

2. Реализовать video pipeline:
   - `QVideoSink` → `QVideoFrame`;
   - преобразование pixel format;
   - ограничение FPS;
   - безопасная очередь кадров;
   - отправка кадров во все peer connections;
   - приём и декодирование удалённых кадров;
   - `QVideoFrame`/`QVideoSink` для QML.

3. Реализовать audio pipeline:
   - `QAudioSource` → PCM;
   - отправка в аудиотрек;
   - приём аудиопотока;
   - вывод через `QAudioSink`/подходящий Qt API.

4. Проверить latency, отсутствие постоянных копирований и утечек.

### DoD

На двух разных устройствах в LAN пользователи видят и слышат друг друга. Целевой ориентир: end-to-end latency менее 500 мс.

---

## Этап Media-4. Mute, camera toggle и screen share

### Задачи

1. Реализовать mute/unmute на уровне media track:
   - без закрытия peer connection;
   - без пересоздания комнаты;
   - с отправкой `state-changed`.

2. Реализовать camera on/off:
   - без разрыва WebRTC;
   - с корректной плиткой «камера выключена» у удалённых пользователей.

3. Передать уровень микрофона в `ParticipantModel` для speaking indicator.

4. Реализовать screen share:
   - выбрать кроссплатформенный API Qt 6;
   - захват экрана/окна;
   - выбор источника;
   - отправка screen track;
   - остановка screen share;
   - возврат к камере.

### DoD

Локальный пользователь может менять mute, camera и screen share посреди активного вызова; другие участники видят актуальное состояние.

---

## Этап Media-5. Производительность и релиз

- Профилирование CPU/RAM при 4 участниках.
- Проверка на слабом устройстве.
- Ограничение FPS/разрешения/битрейта.
- Упаковка:
  - macdeployqt;
  - windeployqt;
  - AppImage или другой Linux package.
- Проверка камеры, микрофона и рендеринга на трёх ОС.

---

# 6. План Dev3 — Network, Logic, Server

## Текущая зона

- Go сервер;
- авторизация;
- сессии;
- WebSocket signaling;
- `SignalClient`;
- `CallController`;
- `PeerManager`;
- `ParticipantModel`;
- `ChatModel`;
- reconnect;
- TURN.

---

## Этап Network-1. Минимальная авторизация

### Задачи

1. Доработать структуру БД:
   - `users`:
     - id;
     - email, unique;
     - username;
     - password_hash;
     - created_at.
   - `sessions`:
     - id/token;
     - user_id;
     - expires_at;
     - created_at.

2. Реализовать HTTP API:
   - `POST /api/auth/register`;
   - `POST /api/auth/login`;
   - `POST /api/auth/logout`;
   - `GET /api/auth/me`.

3. Реализовать:
   - email normalization;
   - username из local-part email;
   - уникальность email;
   - bcrypt/argon2 для passwords;
   - ошибки без утечки лишней информации;
   - выдачу и проверку session token.

4. Убрать seed passwords в открытом виде из production-сценария.
5. Оставить тестовые пользователи только в test fixture, если это действительно нужно для тестов.

6. Реализовать C++ `AuthClient`:
   - register;
   - login;
   - logout;
   - restore session;
   - получение текущего профиля;
   - хранение токена через `QSettings`/платформенное безопасное хранилище, если доступно.

### DoD

Пользователь регистрируется, закрывает и открывает приложение, остаётся авторизованным до logout/истечения сессии. Пароли не хранятся и не логируются в открытом виде.

---

## Этап Network-2. Привести C++ и Go к одному signaling-протоколу

### Задачи

1. Сохранить фактический snake_case контракт:
   - `peer_id`;
   - `target_id`;
   - `room_id`;
   - `sdp_mid`;
   - `sdp_m_line_index`.

2. Исправить C++ обработчик сообщений:
   - читать `peer_id`, а не `peerId`;
   - читать `target_id`, если нужен target;
   - корректно разбирать `payload`;
   - валидировать JSON.

3. Исправить WebSocket handshake:
   - `room_id` в query;
   - токен из Authorization;
   - user/username/peer определяется сервером;
   - клиент не может выдать себя за другого пользователя.

4. Обновить события:
   - `joined`;
   - `peer-joined`;
   - `peer-left`;
   - `offer`;
   - `answer`;
   - `ice`;
   - `state-changed`;
   - `error`.

5. Добавить явный сценарий leave:
   - закрытие WebSocket;
   - cleanup на сервере;
   - `peer-left` для остальных;
   - cleanup PeerManager на клиенте.

### DoD

Два авторизованных клиента входят в одну комнату и получают корректные `joined` / `peer-joined` / `peer-left`, с совпадающими полями JSON на сервере и клиенте.

---

## Этап Network-3. Исправить Go server reliability

### Задачи

1. Исправить `room-full`:
   - после отправки error закрыть connection;
   - обязательно сделать `return`;
   - не запускать goroutines и не слать `joined`.

2. Исправить concurrent access в Hub:
   - нельзя итерировать map комнат после снятия `RLock`;
   - создать снимок peers под lock либо удерживать корректную блокировку;
   - не допускать send в закрытый channel;
   - определить ownership закрытия каналов.

3. Добавить:
   - ограничение на размер входящих сообщений;
   - ping/pong WebSocket;
   - read deadline/write deadline;
   - контекстное завершение;
   - логирование с peer/room ID, но без токенов и паролей.

4. Изменить `CheckOrigin`:
   - для desktop MVP можно разрешить конкретные значения/отсутствие Origin;
   - не оставлять безусловный `true` без документированного решения.

5. Привести Docker/Compose к рабочему состоянию:
   - согласовать миграции и `AutoMigrate`;
   - не держать неиспользуемые goose environment variables;
   - проверить volume для SQLite;
   - добавить healthcheck.

### DoD

Сервер стабильно выдерживает join/leave/reconnect нескольких клиентов, не имеет data race и не падает при заполненной комнате.

---

## Этап Network-4. Автотесты сервера и сигналинга

### Задачи

1. Go unit tests:
   - регистрация;
   - повторная регистрация;
   - login success/failure;
   - session validation;
   - logout;
   - username generation.

2. Go WebSocket integration tests:
   - подключение первого peer;
   - список peers для второго;
   - peer joined;
   - peer left;
   - room full;
   - relay offer;
   - relay answer;
   - relay ice;
   - `state-changed`;
   - недоступный `target_id`;
   - invalid JSON/unknown type.

3. C++ tests:
   - parsing signal messages;
   - state transitions `CallController`;
   - `ParticipantModel`;
   - ошибки `SignalClient`;
   - contract tests с fixture JSON.

### DoD

`go test ./...` и CTest покрывают минимальные сценарии до ручного тестирования клиентов.

---

## Этап Network-5. Завершить PeerManager и первый P2P вызов

### Задачи

1. Взять `origin/feat/mesh` только как основу интерфейса, но закончить реализацию:
   - `PeerManager.cpp`;
   - добавить в `core/CMakeLists.txt`;
   - исправить API при необходимости;
   - добавить в тесты.

2. Реализовать `PeerConnection` lifecycle:
   - создание peer;
   - STUN:
     `stun:stun.l.google.com:19302`;
   - local description;
   - remote description;
   - offer;
   - answer;
   - ICE candidate;
   - ICE candidates до установки remote SDP;
   - state callbacks;
   - удаление peer;
   - cleanup `closeAll`.

3. Интегрировать `PeerManager` в `CallController`:
   - после `joined` создать peer для каждого существующего участника;
   - новый участник создаёт offer каждому existing peer;
   - `peer-joined` обрабатывается существующими участниками;
   - `peer-left` удаляет peer connection;
   - `offer`, `answer`, `ice` перестают быть пустыми ветками.

4. Вести разные состояния:
   - WebSocket connecting;
   - joined room;
   - WebRTC connecting;
   - connected;
   - error;
   - disconnected/reconnecting.

### DoD

Два клиента в LAN создают P2P WebRTC-соединение. После этого Dev2 подключает к нему видео и аудио.

---

## Этап Network-6. Модели для QML

### `ParticipantModel`

Развить текущий `PeerModel` или переименовать его:

- `peerId`;
- `username`;
- `muted`;
- `cameraOn`;
- `speaking`;
- `videoSink`;
- локальный/удалённый пользователь при необходимости.

Модель должна быть доступна из `CallController` как Q_PROPERTY.

### `ChatModel`

Реализовать отдельную модель:

- `messageId`;
- `username`;
- `text`;
- `timestamp`;
- `direction`;
- `deliveryState`.

### DoD

Dev1 подключает оба QML-экрана к реальным моделям без доступа к приватным деталям `PeerManager`.

---

## Этап Network-7. Chat через DataChannel

### Задачи

1. Создать DataChannel для каждого peer connection.
2. Согласовать протокол сообщения:

```json
{
  "kind": "chat",
  "id": "uuid",
  "text": "Привет",
  "ts": 1730000000,
  "username": "username"
}
```

3. Реализовать mesh-delivery:
   - отправитель шлёт сообщение всем подключённым peers;
   - каждый клиент дедуплицирует сообщения по `id`;
   - отправитель также добавляет сообщение в локальную модель;
   - при временно отсутствующем peer история не пересылается: сервер её не хранит.

4. Добавить ошибки:
   - отправка без открытого DataChannel;
   - слишком длинное сообщение;
   - invalid JSON.

### DoD

Четыре участника комнаты видят одно и то же chat-сообщение один раз; сигналинг-сервер не участвует в передаче чата.

---

## Этап Network-8. Reconnect и TURN

### Reconnect

- exponential backoff;
- ограниченное число повторов;
- повторная авторизация по сохранённой сессии;
- повторное WebSocket-подключение;
- новый join room;
- очистка старых PeerConnection;
- повторное создание P2P connections;
- понятный статус для UI.

### TURN

- подготовить coturn;
- конфигурация через environment variables;
- серверы ICE передаются в `PeerManager`;
- секреты не коммитятся;
- STUN остаётся первым вариантом;
- TURN используется как fallback.

### DoD

Кратковременное отключение WebSocket не приводит к утечкам ресурсов, а пользователь получает понятный статус и может восстановить звонок.

---

# 7. Распределение по спринтам

## Sprint A — восстановление интеграции

**Цель:** авторизация и сигналинг работают по одному контракту.

| Разработчик | Результат |
|---|---|
| Dev1 | Вход/регистрация, UI ошибок, комната по ID |
| Dev2 | CMake/CI, сборка на 3 ОС, подготовка основного приложения к медиа |
| Dev3 | Auth API, сессии, исправленный signaling-контракт, Go/C++ тесты |

**Контрольная точка:** два авторизованных клиента входят в одну комнату и видят друг друга в списке участников.

---

## Sprint B — P2P 1-to-1

**Цель:** WebRTC connection, видео и аудио между двумя устройствами.

| Разработчик | Результат |
|---|---|
| Dev1 | Реальный экран звонка, состояния подключения, VideoTile |
| Dev2 | Отправка/приём видео и аудио, local preview |
| Dev3 | PeerManager, SDP/ICE relay, lifecycle соединений |

**Контрольная точка:** 1-to-1 LAN-вызов с видео и аудио.

---

## Sprint C — mesh, чат и медиа-управление

**Цель:** комната до 4 участников.

| Разработчик | Результат |
|---|---|
| Dev1 | ChatPanel, список участников, UI screen picker |
| Dev2 | mute/camera tracks, speaking indicator, screen share |
| Dev3 | Mesh lifecycle, ChatModel/DataChannel, тесты 3–4 peers |

**Контрольная точка:** 4 участника, видео, аудио, чат и базовый screen share.

---

## Sprint D — стабильность и выпуск

**Цель:** не просто демо, а воспроизводимый MVP.

| Разработчик | Результат |
|---|---|
| Dev1 | Error/empty states, полировка, README visuals |
| Dev2 | Profiling, bitrate/FPS, packaging 3 ОС |
| Dev3 | Reconnect, TURN fallback, resource cleanup |
| Все | Known Issues, тестовые сценарии, demo video |

---

# 8. Обязательные правила работы

1. `main` должен получать регулярные интеграционные PR, а не оставаться базовой веткой без функциональности.
2. Изменение сигналинг-контракта — только совместным PR с обновлением:
   - Go server;
   - C++ SignalClient;
   - C++ CallController;
   - тестов;
   - документации.
3. Dev1 не должен ждать полного завершения WebRTC:
   - Dev3 предоставляет mockable `CallController` API и модели;
   - Dev1 подключает UI к контракту заранее.
4. Dev2 не начинает screen share и оптимизацию до подтверждённого 1-to-1 media pipeline.
5. Dev3 не добавляет новые серверные возможности, не относящиеся к MVP, пока не готовы auth, signaling, tests и P2P.
6. Любая задача считается завершённой только с:
   - тестом или ручным воспроизводимым сценарием;
   - отсутствием регрессии сборки;
   - ревью вторым владельцем модуля.

Главная ближайшая цель команды: **закрыть Sprint A и получить два авторизованных клиента в одной комнате с корректным сигналингом.** После этого можно безопасно переходить к P2P-видеозвонку.
