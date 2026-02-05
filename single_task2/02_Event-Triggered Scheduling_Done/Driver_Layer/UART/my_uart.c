/*
 * my_uart.c
 *
 * Created on: Jul 1, 2025
 * Author: dangm
 */

#include "my_uart.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

// Lưu ý: Đảm bảo file my_uart.h hoặc main.h đã chứa định nghĩa của EventType và EventQueue.
// Nếu chưa, bạn nên đưa chúng vào một file header chung.

#define UART_RX_BUFFER_SIZE 64

static uint8_t uart_rx_buffer[UART_RX_BUFFER_SIZE];
static uint8_t uart_rx_data;
static uint16_t uart_rx_index = 0;

extern UART_HandleTypeDef huart2;

/* * QUAN TRỌNG: Xóa định nghĩa EventType và EventQueue tại đây
 * để tránh lỗi "multiple definition". Chúng ta chỉ dùng extern.
 */
extern EventQueue uart_event_queue;

// Gửi chuỗi
void UART_SendString(UART_HandleTypeDef *huart, const char *str) {
    HAL_UART_Transmit(huart, (uint8_t*)str, strlen(str), HAL_MAX_DELAY);
}

// Gửi số nguyên
void UART_SendInt(UART_HandleTypeDef *huart, int32_t num) {
    char buffer[16];
    sprintf(buffer, "%ld", (long)num);
    UART_SendString(huart, buffer);
}

// Gửi số thực
void UART_SendFloat(UART_HandleTypeDef *huart, float num, uint8_t decimal) {
    char format[10];
    char buffer[32];
    sprintf(format, "%%.%df", decimal);
    sprintf(buffer, format, num);
    UART_SendString(huart, buffer);
}

void UART_StartReceive_IT(void) {
    uart_rx_index = 0;
    memset(uart_rx_buffer, 0, UART_RX_BUFFER_SIZE);
    HAL_UART_Receive_IT(&huart2, &uart_rx_data, 1);
}

/* * XÓA các hàm event_queue_push và event_queue_pop tại đây
 * vì chúng đã được định nghĩa trong main.c
 */

// Hàm callback ngắt nhận UART
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART2) {
        if (uart_rx_index < UART_RX_BUFFER_SIZE - 1) {
            uart_rx_buffer[uart_rx_index++] = uart_rx_data;

            // Kết thúc lệnh bằng dấu chấm '.'
            if (uart_rx_data == '.') {
                uart_rx_buffer[uart_rx_index] = '\0';
                UART_ProcessReceivedData((char *)uart_rx_buffer);
                uart_rx_index = 0;
                memset(uart_rx_buffer, 0, UART_RX_BUFFER_SIZE);
            }
        } else {
            uart_rx_index = 0; // Reset nếu tràn buffer
        }
        HAL_UART_Receive_IT(&huart2, &uart_rx_data, 1);
    }
}

// Hàm xử lý dữ liệu nhận được và đẩy vào queue
void UART_ProcessReceivedData(char *data) {

    if (strstr(data, "task: uart") != NULL) {
        event_queue_push(&uart_event_queue, EVENT_UART);
        UART_SendString(&huart2, "Queued: UART event\r\n");
    }
    else if (strstr(data, "task: lcd") != NULL) {
        event_queue_push(&uart_event_queue, EVENT_LCD);
        UART_SendString(&huart2, "Queued: LCD event\r\n");
    }
    else if (strstr(data, "task: temp") != NULL) {
        event_queue_push(&uart_event_queue, EVENT_TEMP);
        UART_SendString(&huart2, "Queued: TEMP event\r\n");
    }
    else {
        UART_SendString(&huart2, "Invalid command format.\r\n");
    }
}
void event_queue_push(EventQueue *q, EventType event) {
    uint8_t next = (q->tail + 1) % EVENT_QUEUE_SIZE;
    if (next != q->head) {
        q->buffer[q->tail] = event;
        q->tail = next;
    }
}

EventType event_queue_pop(EventQueue *q) {
    if (q->head == q->tail) return EVENT_NONE;
    EventType event = q->buffer[q->head];
    q->head = (q->head + 1) % EVENT_QUEUE_SIZE;
    return event;
}
