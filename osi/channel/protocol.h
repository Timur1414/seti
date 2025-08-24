//
// Created by timat on 19.02.2025.
//

#ifndef PROTOCOL_H
#define PROTOCOL_H

const unsigned int MAX_PKT = 1024; // packet size (bytes)
const unsigned int MAX_SEQ = 1;  // max count of frames: 1) номер фрейма увеличивается по mod 2 (0 -> 1; 1 -> 0) 2) любое натуральное число

// seq_nr = unsigned int - порядковые номера фреймов или подтверждений
// boolean = bool

struct Packet {  // пакет от сетевого уровня
    unsigned char data[MAX_PKT]{};
};

enum class FrameKind {
    data,  // фрйм с данными
    ack,  // подтверждение (управляющий фрейм)
    nak  // негативное подтверждение (управляющий фрейм, вызывающий повторную отправку фрейма раньше конца таймера, например, если фрейм пришёл с ошибкой)
};

struct Frame {
    FrameKind kind;  // type of frame
    unsigned int seq{};  // number of frame
    unsigned int ack{};  // confirmation number
    Packet info;  // packet for network level
};

enum class EventType {
    cksum_err,  // контрольная сумма полученного фрейма не совпала
    frame_arrival,  // фрейм получен корректно
    timeout,  // таймер истёк, а фрейм не пришёл или новый таймер не был запущен
    network_layer_ready,  // устанавливается в службе enable_network_layer; означает, что у сетевого уровня появился готовый пакет
    ack_timeout  // истёк таймер ожидания подтверждения
};

void wait_for_event(EventType* event);  // Ожидать события и вернуть тип события в переменной event
void from_network_layer(Packet* packet);  // Получить пакет у сетевого уровня для передачи по каналу
void to_network_layer(Packet* packet);  // Передать информацию из полученного пакета сетевому уровню
void from_physical_layer(Frame* r);  // Получить пришедший пакет у физического уровня и скопировать его в r
void to_physical_layer(Frame* frame);  // Передать фрейм физическому уровню для отправки (SONET / ADSL / DOCSIS)
void start_timer(unsigned int k); // Запустить таймер для фрейма k и разрешить событие timeout
void stop_timer(unsigned int k);  // Остановить таймер для фрейма k и запретить событие timeout
void start_ack_timer();  // Запустить вспомогательный таймер и разрешить событие ack_timeout
void stop_ack_timer();  // Остановить вспомогательный таймер и запретить событие ack_timeout
void enable_network_layer();  // Разрешить сетевому уровню инициировать событие network_layer_ready
void disable_network_layer();  // Запретить сетевому уровню инициировать событие network_layer_ready

void inc(unsigned int& k) {  // Циклически увеличивать переменную k
    if (k < MAX_SEQ)
        k++;
    else
        k = 0;
}

#endif //PROTOCOL_H
