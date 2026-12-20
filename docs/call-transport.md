# Клиентский WebRTC transport

`joinRoom(roomId)` открывает WebSocket с `room_id` в query и токеном сессии в заголовке `Authorization`. Signaling для offer, answer и ICE передаёт `peer_id` получателю, а клиент указывает `target_id` и данные в `payload`. `joined` означает только вход в комнату. Состояние `Connected` выставляется, когда все известные peer-соединения подключены; при отсутствии участников остаётся `JoinedRoom`.

Тест локального транспорта запускается командой `ctest --test-dir build/Desktop_Debug --output-on-failure`. `call-tests` создаёт временный DataChannel до offer, проверяет обмен в обе стороны и повторное подключение. Для проверки входа и переключения локальных устройств можно запустить `call-sandbox <room_id> <peer_id>`; это не тест обмена через DataChannel. Реальный интернет-тест требует двух разных сетей и совместимого signaling-сервера.

## Настройка ICE

Перед каждым входом в комнату `CallController` отправляет `POST /creds` на API с токеном текущей сессии и проверяет `url`, `username`, `credential` и `expires_at`. WebSocket открывается после настройки ICE с полученным UDP TURN-сервером в режиме `Relay`. При ошибке клиент предлагает повторить вход; STUN и прямое соединение для звонков не используются. `MEETPLACE_SIGNALING_URL` меняет только адрес WebSocket.

В закреплённой libdatachannel `Candidate` содержит `mid`, но не предоставляет `sdp_m_line_index`; клиент не выдумывает индекс. Для диагностики выбранного маршрута API предоставляет `PeerConnection::getSelectedCandidatePair()` и `Candidate::type()`. Не выводите адреса кандидатов и credentials в публичные отчёты. Реальную работу relay-only необходимо подтвердить при наличии TURN и совместимого signaling-сервера.

## Граница media

`PeerManager::setPrepareMedia` задаёт синхронный callback в Qt-потоке. Он вызывается до локального offer, а на ответной стороне — после применения remote offer и до answer. Возврат `false` останавливает negotiation. `remoteTrackReady` доставляет входящий track в Qt-поток; `peerClosing` отправляется до закрытия соединения. Media-слой отвечает за владение своими tracks и освобождение ресурсов при `peerClosing`. Callback не должен синхронно удалять peer, который сейчас подготавливается. Добавление tracks после первой negotiation требует отдельного согласования renegotiation с Dev2; данный API не реализует её автоматически.
