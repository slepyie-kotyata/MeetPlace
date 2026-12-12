# Media codec spike

## Вывод и статус

Рабочие кандидаты для совместного прототипа с Dev3: Opus (аудио) и H.264 (видео). Это **не окончательный выбор production-зависимостей**: не доказаны интеграция с Qt и WebRTC, сборка и распространение на трёх ОС, согласование SDP, задержка или лицензирование. VP8 также проверен отдельно как кандидат, но для него необходимо отдельно подтвердить RTP-реализацию в используемой версии libdatachannel.

Qt Multimedia предоставляет захват/отображение и запись через `QMediaRecorder`, но найденный публичный API записи ориентирован на запись медиаконтента, а не гарантированную выдачу отдельных кодированных кадров для RTP; возможности зависят от backend. Это не доказательство невозможности использовать Qt для кодирования: нужна отдельная проверка подходящего API и формата на всех платформах. Избегать зависимости от приватного API Qt.

В закреплённой версии libdatachannel есть H.264 packetizer/depacketizer и Opus packetizer/depacketizer, RTCP SR и NACK; её пример `examples/streamer` принимает уже закодированные samples. Она не заменяет encoder/decoder. У H.264 необходимо согласовать формат NAL units (Annex B/length-prefixed), packetization-mode, profile-level-id, SPS/PPS и keyframes. Opus RTP использует clock 48 кГц; входной PCM может требовать ресемплинга и отдельного согласования числа каналов и длительности кадра.

## Проверка кодеков без сети

`python3 tests/codec-spike/roundtrip.py` генерирует синтетические PCM и YUV кадры, кодирует и декодирует их через **внешний** `ffmpeg`; проверяет длину и уровень аудио, количество кадров и изменение яркости. Он требует Python 3, FFmpeg с `libopus` и выбранным видео-энкодером и не является тестом приложения. Варианты:

```sh
python3 tests/codec-spike/roundtrip.py --video-encoder libx264
python3 tests/codec-spike/roundtrip.py --video-encoder libvpx
python3 tests/codec-spike/roundtrip.py --video-encoder h264_videotoolbox
```

Проверено локально на macOS: FFmpeg 8.1.1 (Homebrew), все три варианта прошли с Opus, 48 кГц моно, и 12 видеофреймами 160×120. VideoToolbox зависит от macOS/доступного устройства. Это тест через CLI и контейнеры Ogg/IVF или элементарный H.264, **не** тест прямого API Qt, RTP или пригодности кодека к распространению. Linux и Windows ещё не проверены.

Homebrew FFmpeg в этом эксперименте собран с `--enable-gpl` и `libx264`: **не включать эту сборку в продукт по умолчанию**. FFmpeg имеет разные варианты лицензирования в зависимости от конфигурации; x264 распространяется по GPL/коммерческой лицензии. До выбора production-зависимостей проверить лицензии всех библиотек, конфигурации сборки, Qt и обязательства распространения; отдельно изучить патентные условия H.264 в целевых регионах. Наличие бесплатной загрузки не равно отсутствию лицензионных обязательств.

## RTP без сети

`ctest --test-dir <build> --output-on-failure` включает `rtp-packetizer-tests`: искусственный Opus payload проходит packetize/depacketize, а искусственный H.264 NAL — фрагментацию и сборку; проверяются байты и payload type. Это проверка API уже подключённой библиотеки, не декодирование валидного потока и не DTLS/SRTP, сеть, потери, jitter или SDP negotiation.

Дополнительно доступен ручной сквозной offline probe для настоящего H.264:

```sh
cmake --build build/media-check --target h264-rtp-probe --config Release
python3 tests/codec-spike/roundtrip.py --rtp-probe build/media-check/tests/unit/h264-rtp-probe
```

Путь к executable зависит от генератора CMake и ОС. Требуется внешний FFmpeg с libx264; на macOS вместо него можно указать `--video-encoder h264_videotoolbox`. На macOS для libx264 получено 17 RTP-пакетов, восстановлены и декодированы все 12 кадров. Это offline проверка: весь elementary stream намеренно передаётся как одно сообщение с одним RTP timestamp. Поэтому она **не проверяет** границы access units, реальные timestamps, RTCP, packet loss, WebRTC и пригодность такой передачи для звонка. Opus в этой команде по-прежнему проверяется отдельно, без RTP.

## Открытые задачи перед Media-3

На клиентском `core` после `9be0de9` и серверном `001dd12` поля SDP/ICE согласованы; пользователь подтвердил deploy серверного коммита. Реальный обмен двух клиентов через сервер и интернет ещё не проверен. Не добавлять обходной второй протокол в media layer.

`media-track-tests` локально подключает два `PeerManager` через прямой обмен SDP/ICE, добавляет send-only Opus/H.264 tracks через `setPrepareMedia`, проверяет получение исходных тестовых байтов через `remoteTrackReady` и `onFrame`, затем закрывает соединения и повторяет цикл. Используются синтетические payload, а не валидный кодированный поток; тест не проверяет двустороннее медиа, signaling-сервер, TURN, кодеки или захват устройств. Тест пройден на macOS; Linux и Windows требуют CI.

1. С Dev3 согласовать media hook и порядок добавления tracks на offerer/answerer; проверить его фактическим SDP в `feat/mesh` после Network-5.
2. Подготовить реальный encode → RTP → decode тест с настоящими samples, затем передачу tracks через два `PeerConnection`, в том числе TURN relay-only.
3. Выбрать лицензируемые и воспроизводимые на трёх ОС библиотеки и API без обязательной зависимости от локального `ffmpeg`; зафиксировать версии, CI и упаковку.
4. Согласовать capture ownership, bounded queues, PCM conversion/resampling, timestamps, packet loss/jitter и обработку keyframe. Настройки сейчас останавливают локальный capture при закрытии и должны быть согласованы с жизненным циклом звонка.
5. Измерить latency и поведение устройств на Windows, Linux и macOS. Не утверждать готовность production до этой проверки.
