//
// Created by timat on 19.02.2025.
// Задача канального уровня: получить пакет от сетевого уровня и передать его физическому (и наоборот).
// Для удобства и безопасности пакет делится на фреймы.
// Фреймы добавляют свои данные: контрольную сумму, номер фрейма, флаги подтверждения...
// Это сделано для того, чтобы эффективно использовать ресурсы физического уровня и при этом проверять, вся ли информация дошла успешно.
// Благодаря канальному уровню сетевой уровень всегда получает правильную информацию в нужном порядке.
// Канальные протоколы могут работать: без подтверждения и без соединения; без соединения с подтверждениями; с соединением и подтверждениями.
// РРР - протокол канального уровня (+ HDLC + LCP + ATM)
//
#include "protocol.h"

// Неограниченный симплексный протокол "Утопия"
void sender1() {
    Frame s;  // буфер для исходящего фрейма
    Packet buffer;  // буфер для исходящего пакета
    while (true) {
        from_network_layer(&buffer);  // получить у сетевого уровня пакет для передачи
        s.info = buffer;  // скопировать его во фрейм s для передачи
        to_physical_layer(&s);  // послать фрейм по каналу
    }
}

void receiver1() {
    Frame r;
    EventType event;  // заполняется процедурой ожидания событий, но не используется здесь
    while (true) {
        wait_for_event(&event);  // единственная возможность — событие frame_arrival (упрощение протокола)
        from_physical_layer(&r);  // получить прибывший фрейм
        to_network_layer(&r.info);  // передать данные сетевому уровню
    }
}


// Усложнение: протокол с остановкой и ожиданием
// канал симплексный, хотя от отправителя иногда поступают фреймы (так что он больше похож на полудуплексный).
void sender2() {
    Frame s;  // буфер для исходящего фрейма
    Packet buffer;  // буфер для исходящего пакета
    EventType event;  // frame_arrival является единственным возможным событием
    while (true) {
        from_network_layer(&buffer);  // получить у сетевого уровня пакет для передачи
        s.info = buffer;  // скопировать его во фрейм s для передачи
        to_physical_layer(&s); // отправка фрейма
        wait_for_event(&event);  // не продолжать, пока на это не будет получено разрешения
    }
}

void receiver2() {
    Frame r, s;  // буферы для фреймов
    EventType event;  // frame_arrival является единственным возможным событием
    while (true) {
        wait_for_event(&event);  // единственная возможность — событие frame_arrival (упрощение протокола)
        from_physical_layer(&r);  // получить входящий фрейм
        to_network_layer(&r.info);  // передать данные сетевому уровню
        to_physical_layer(&s);  // передать пустой фрейм, чтобы "разбудить" отправителя
    }
}


// Усложнение: порядковые номера и протокол ARQ
void sender3() {
    unsigned int next_frame_to_send = 0;  // порядковый номер следующего исходящего фрейма
    Frame s;  // временная переменная
    Packet buffer;  // буфер для исходящего пакета
    EventType event;
    from_network_layer(&buffer);  // получить первый пакет у сетевого уровня
    while (true) {
        s.info = buffer;  // сформировать фрейм для передачи
        s.seq = next_frame_to_send;  // вставить порядковый номер во фрейм
        to_physical_layer(&s);  // послать фрейм по каналу
        start_timer(s.seq);  // запустить таймер ожидания подтверждения
        wait_for_event(&event);  // ждать событие frame_arrival, cksum_err или timeout
        if (event == EventType::frame_arrival) {
            from_physical_layer(&s);  //  получить подтверждение
            if (s.ack == next_frame_to_send) {
                stop_timer(s.ack);  // остановить таймер
                from_network_layer(&buffer);  // получить следующий исходящий пакет
                inc(next_frame_to_send);  // инвертировать значение переменной next_frame_to_send (следующий номер)
            }
        }
    }
}

void receiver3() {
    unsigned int frame_expected = 0;
    Frame r, s;
    EventType event;
    while (true) {
        wait_for_event(&event);  // ожидание возможных событий: frame_arrival, cksum_err
        if (event == EventType::frame_arrival) {  // пришел неповрежденный фрейм
            from_physical_layer(&r);  // получить пришедший фрейм
            if (r.seq == frame_expected) {  // именно этот фрейм и ожидался
                to_network_layer(&r.info);  // передать данные сетевому уровню
                inc(frame_expected);  // в следующий раз ожидать фрейм с другим порядковым номером
            }
            s.ack = 1 - frame_expected;  // номер фрейма, для которого посылается подтверждение
            to_physical_layer(&s);  // отправить подтверждение
        }
    }
}


// Усложнение: дуплексное однобитное раздвижное окно
// так как протокол дуплексный, то нет разделения на отправителя и получателя
// только одна сторона может начать передачу => только у одного устройства to_physical_layer и start_timer должны быть перед циклом
// MAX_SEQ = 1
void protocol4() {
    unsigned int next_frame_to_send = 0;
    unsigned int frame_expected = 0;
    Frame r, s;  // временные переменные
    EventType event;
    Packet buffer;  // текущий отправленный пакет
    from_network_layer(&buffer);  // получить первый пакет у сетевого уровня
    s.info = buffer;  // подготовить первый фрейм для передачи
    s.seq = next_frame_to_send;  // вставить порядковый номер во фрейм
    s.ack = 1 - frame_expected;  // подтверждение, вложенное во фрейм данных
    to_physical_layer(&s);  // передать фрейм
    start_timer(s.seq);  // запустить таймер ожидания подтверждения
    while (true) {
        wait_for_event(&event);  // ждать события frame_arrival, cksum_err или timeout
        if (event == EventType::frame_arrival) {  // фрейм пришел в целости
            from_physical_layer(&r);  // получить пришедший фрейм
            if (r.seq == frame_expected) {  // обработать входящий поток фреймов
                to_network_layer(&r.info);  // передать пакет сетевому уровню
                inc(frame_expected);  // инвертировать порядковый номер фрейма, ожидаемого в следующий раз
            }
            if (r.ack == next_frame_to_send) {  // обработать исходящий поток фреймов
                stop_timer(r.ack);  // остановить таймер
                from_network_layer(&buffer);  // получить следующий пакет у сетевого уровня
                inc(next_frame_to_send);  // * инвертировать порядковый номер посылаемого фрейма
            }
        }
        s.info = buffer;  // подготовить фрейм для передачи
        s.seq = next_frame_to_send;  // вставить порядковый номер во фрейм
        s.ack = 1 - frame_expected;  // порядковый номер последнего полученного фрейма
        to_physical_layer(&s);  // передать фрейм
        start_timer(s.seq);  // запустить таймер ожидания подтверждения
    }
}


// Усложнение: конвейерный метод (MAX_SEQ > 1)
// отправитель может отправить до MAX_SEQ фреймов, не ожидая подтверждения
// окно - номера фреймов от ack_expected до next_frame_to_send
// если фрейм с номером x не пришёл или повредился, то все фреймы начиная с x отправляются заново
bool between(unsigned int a, unsigned int b, unsigned int c) {  // Возвращает true, если a <= b < c циклично; иначе false (попал ли пришедший фрейм в окно)
    return ((a <= b) && (b < c)) || ((c < a) && (a <= b)) || ((b < c) && (c < a));
}

void send_data(unsigned int next_frame_to_send, unsigned int frame_expected, Packet buffer[]) {  // Подготовить и послать информационный фрейм
    Frame s;  // временная переменная
    s.info = buffer[next_frame_to_send];  // вставить пакет во фрейм
    s.seq = next_frame_to_send;  // вставить порядковый номер во фрейм
    s.ack = (frame_expected + MAX_SEQ) % (MAX_SEQ + 1);  // подтверждение, вкладываемое во фрейм данных
    to_physical_layer(&s);  // передать фрейм
    start_timer(next_frame_to_send);  // запустить таймер ожидания подтверждения
}

void protocol5() {
    unsigned int next_frame_to_send = 0;  // номер следующего посылаемого фрейма
    unsigned int ack_expected = 0;  //  номер следующего ожидаемого входящего подтверждения
    unsigned int frame_expected = 0;  // номер ожидаемого входящего фрейма
    Frame r;  // временная переменная
    Packet buffer[MAX_SEQ + 1];  // буферы для исходящего потока
    unsigned int nbuffered = 0;  // количество использующихся в данный момент выходных буферов; вначале буфер пуст
    EventType event;
    enable_network_layer();  // разрешить события network_layer_ready
    while (true) {
        wait_for_event(&event);  // все 4 возможных события
        switch (event) {
            case EventType::network_layer_ready: {  // у сетевого уровня есть пакет для передачи
                // Получить, сохранить и передать новый фрейм
                from_network_layer(&buffer[next_frame_to_send]);  // получить новый пакет у сетевого уровня
                nbuffered++;  // увеличить окно отправителя
                send_data(next_frame_to_send, frame_expected, buffer);  // передать фрейм
                inc(next_frame_to_send);  // увеличить верхний край окна отправителя
                break;
            }
            case EventType::frame_arrival: {  // пришел фрейм с данными или с подтверждением
                from_physical_layer(&r);  // получить пришедший фрейм у физического уровня
                if (r.seq == frame_expected) {  // Фреймы принимаются только по порядку номеров
                    to_network_layer(&r.info);  // передать пакет сетевому уровню
                    inc(frame_expected);  // передвинуть нижний край окна получателя
                }
                // Подтверждение для фрейма n подразумевает также фреймы n - 1, n - 2 и т.д.
                while (between(ack_expected, r.ack, next_frame_to_send)) {
                    // Отправить подтверждение вместе с информационным фреймом
                    nbuffered--;  // в буфере на один фрейм меньше
                    stop_timer(ack_expected);  // фрейм пришел в целости; остановить таймер
                    inc(ack_expected);
                }
                break;
            }
            case EventType::cksum_err: break;  // плохие фреймы просто игнорируются
            case EventType::timeout: {  // время истекло; передать повторно все неподтвержденные фреймы
                next_frame_to_send = ack_expected;  // номер первого посылаемого повторно фрейма
                for (unsigned int i = 1; i <= nbuffered; i++) {
                    send_data(next_frame_to_send, frame_expected, buffer);  // переслать повторно 1 фрейм
                    inc(next_frame_to_send);  // приготовиться к пересылке следующего фрейма
                }
                break;
            }
        }
        if (nbuffered < MAX_SEQ)
            enable_network_layer();
        else
            disable_network_layer();
    }
}


// Усложнение: выборочный повтор фреймов
//  принимает фреймы в любом порядке, но передает их сетевому уровню, соблюдая порядок
// С каждым неподтвержденным фреймом связан таймер
// При срабатывании таймера передается повторно только этот фрейм, а не все неподтвержденные фреймы

// MAX_SEQ = 2^n - 1, например, 7
unsigned int NR_BUFS = (MAX_SEQ + 1) / 2;  // размер окна?
bool no_nak = true;  // отрицательное подтверждение (nak) еще не посылалось
unsigned int oldest_frame = MAX_SEQ + 1;  // начальное значение для симулятора

void send_frame(FrameKind fk, unsigned int next_frame_to_send, unsigned int frame_expected, Packet buffer[]) {  // Сформировать и послать данные, а также положительное или отрицательное подтверждение
    Frame s;  // временная переменная
    s.kind = fk;  // kind == data, ack или nak
    if (fk == FrameKind::data)
        s.info = buffer[next_frame_to_send % NR_BUFS];
    s.seq = next_frame_to_send;  // имеет значение только для информационных фреймов
    s.ack = (frame_expected + MAX_SEQ) % (MAX_SEQ + 1);
    if (fk == FrameKind::nak)
        no_nak = false;  // один nak на фрейм, пожалуйста
    to_physical_layer(&s);  // передать фрейм
    if (fk == FrameKind::data)
        start_timer(next_frame_to_send % NR_BUFS);
    stop_ack_timer();  // отдельный фрейм с подтверждением не нужен
}

void protocol6() {
    unsigned int ack_expected = 0;  // нижний край окна отправителя; номер следующего ожидаемого входящего подтверждения
    unsigned int next_frame_to_send = 0;  // верхний край окна отправителя + 1; номер следующего посылаемого фрейма
    unsigned int frame_expected = 0;  // нижний край окна получателя
    unsigned int too_far = NR_BUFS;  // верхний край окна получателя + 1
    Frame r;  // временная переменная
    Packet out_buf[NR_BUFS];  // буферы для исходящего потока
    Packet in_buf[NR_BUFS];  // буферы для входящего потока
    bool arrived[NR_BUFS];  // входящая битовая карта
    unsigned int nbuffered = 0;  // количество использующихся в данный момент выходных буферов; вначале буфер пуст
    EventType event;
    enable_network_layer();  // инициализация
    for (int i = 0; i < NR_BUFS; i++) {
        arrived[i] = false;
    }
    while (true) {
        wait_for_event(&event);  // пять возможных событий
        switch (event) {
            case EventType::network_layer_ready: {  // получить, сохранить и передать новый фрейм
                nbuffered++;  // увеличить окно отправителя
                from_network_layer(&out_buf[next_frame_to_send % NR_BUFS]);  // получить новый пакет у сетевого уровня
                send_frame(FrameKind::data, next_frame_to_send, frame_expected, out_buf);  // передать фрейм
                inc(next_frame_to_send);  // увеличить верхний край окна отправителя
                break;
            }
            case EventType::frame_arrival: {  // пришел фрейм данных или с подтверждением
                from_physical_layer(&r);  // получить пришедший фрейм у физического уровня
                if (r.kind == FrameKind::data) {
                    if ((r.seq != frame_expected) && no_nak)
                        send_frame(FrameKind::nak, 0, frame_expected, out_buf);
                    else
                        start_ack_timer();
                    if (between(frame_expected, r.seq, too_far) && (arrived[r.seq % NR_BUFS] == false)) {  // Фреймы могут приниматься в любом порядке
                        arrived[r.seq % NR_BUFS] = true;  // пометить буфер как занятый
                        in_buf[r.seq % NR_BUFS] = r.info;  // поместить данные в буфер
                        while (arrived[frame_expected % NR_BUFS]) {
                            // Передать пакет сетевому уровню и сдвинуть окно
                            to_network_layer(&in_buf[frame_expected % NR_BUFS]);
                            no_nak = true;
                            arrived[frame_expected % NR_BUFS] = false;
                            inc(frame_expected);  // передвинуть нижний край окна получателя
                            inc(too_far);  // передвинуть верхний край окна получателя
                            start_ack_timer();  // запустить вспомогательный таймер на случай, если потребуется пересылка подтверждения отдельным фреймом
                        }
                    }
                }
                if ((r.kind == FrameKind::nak) && between(ack_expected, (r.ack + 1) % (MAX_SEQ + 1), next_frame_to_send)) {
                    send_frame(FrameKind::data, (r.ack + 1) % (MAX_SEQ + 1), frame_expected, out_buf);
                    while (between(ack_expected, r.ack, next_frame_to_send)) {
                        nbuffered--;  // отправить подтверждение вместе с информационным фреймом
                        stop_timer(ack_expected % NR_BUFS);  // фрейм пришел в целости
                        inc(ack_expected);  // передвинуть нижний край окна отправителя
                    }
                }
                break;
            }
            case EventType::cksum_err: {  // поврежденный фрейм
                if (no_nak)
                    send_frame(FrameKind::nak, 0, frame_expected, out_buf);
                break;
            }
            case EventType::timeout: {  // время истекло
                send_frame(FrameKind::data, oldest_frame, frame_expected, out_buf);
                break;
            }
            case EventType::ack_timeout: {  // истек период ожидания подтверждения; послать подтверждение
                send_frame(FrameKind::ack, 0, frame_expected, out_buf);
                break;
            }
        }
        if (nbuffered < NR_BUFS)
            enable_network_layer();
        else
            disable_network_layer();
    }
}

// ПРОТОКОЛЫ УПРАВЛЕНИЕМ ДОСТУПА К КАНАЛУ
// Для того, чтобы станции не отправляли фреймы одновременно (это привод к коллизии и искажению фреймов), используются протоколы управлением доступа к каналу
// ALOHA - старый и малоэффективный протокол
// Настойчивые и ненастойчивые CSMA - улучшенный вариант. Ещё лучше - CSMA/CD (с отслеживанием коллизий).
// В CSMA устройство прослушивает канал перед отправкой своих фреймов
// В настойчивых CSMA устройство отправляет данные (в свободный канал) с какой-то вероятностью p.
// Также существуют протоколы без коллизий: базовый метод битовой карты, маркерное кольцо, двоичный обратный отсчет (простой и эффективный)
