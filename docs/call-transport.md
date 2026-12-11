# Клиентский WebRTC transport

Вход в комнату остаётся прежним: `joinCall(roomId, peerId)` использует `peer_id` в query. Signaling для offer, answer и ICE ожидает `peer_id` отправителя, `target_id` адресата и данные в `payload`. Совместимость требует соответствующей реализации на signaling-сервере. `joined` означает только вход в комнату. Состояние `Connected` выставляется, когда все известные peer-соединения подключены; при отсутствии участников остаётся `JoinedRoom`.

Тест локального транспорта запускается командой `ctest --test-dir build/Desktop_Debug --output-on-failure`. `call-tests` создаёт временный DataChannel до offer, проверяет обмен в обе стороны и повторное подключение. Для проверки входа и переключения локальных устройств можно запустить `call-sandbox <room_id> <peer_id>`; это не тест обмена через DataChannel. Реальный интернет-тест требует двух разных сетей и совместимого signaling-сервера.

## Настройка ICE

До создания peer можно передать `rtc::Configuration` через `controller.getPeerManager()->setConfiguration(config)`. По умолчанию используется существующий публичный STUN. Полный список `iceServers` заменяет значение по умолчанию. TURN credentials передаются отдельно конструктору `rtc::IceServer(host, port, username, password, relayType)`; не сохраняйте их в исходниках, аргументах командной строки и логах. Режим relay-only задаётся `config.iceTransportPolicy = rtc::TransportPolicy::Relay` и требует хотя бы одного TURN-сервера. Изменить конфигурацию во время существования соединений нельзя.

В закреплённой libdatachannel `Candidate` содержит `mid`, но не предоставляет `sdp_m_line_index`; клиент не выдумывает индекс. Для диагностики выбранного маршрута API предоставляет `PeerConnection::getSelectedCandidatePair()` и `Candidate::type()`. Не выводите адреса кандидатов и credentials в публичные отчёты. Реальную работу relay-only необходимо подтвердить при наличии TURN и совместимого signaling-сервера.

## Граница media

`PeerManager::setPrepareMedia` задаёт синхронный callback в Qt-потоке. Он вызывается до локального offer, а на ответной стороне — после применения remote offer и до answer. Возврат `false` останавливает negotiation. `remoteTrackReady` доставляет входящий track в Qt-поток; `peerClosing` отправляется до закрытия соединения. Media-слой отвечает за владение своими tracks и освобождение ресурсов при `peerClosing`. Callback не должен синхронно удалять peer, который сейчас подготавливается. Добавление tracks после первой negotiation требует отдельного согласования renegotiation с Dev2; данный API не реализует её автоматически.
