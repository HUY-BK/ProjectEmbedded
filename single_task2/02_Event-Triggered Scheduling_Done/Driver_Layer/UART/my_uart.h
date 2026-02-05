/*
 * my_uart.h
 *
 *  Created on: Jul 1, 2025
 *      Author: dangm
 */
#include "stm32f1xx_hal.h"  // Thay đổi tùy dòng chip


#ifndef UART_MY_UART_H_
#define UART_MY_UART_H_

// 1. Định nghĩa enum và struct dùng chung ở đây
typedef enum {
    EVENT_NONE = 0,
    EVENT_UART,
    EVENT_LCD,
    EVENT_TEMP
} EventType;

#define EVENT_QUEUE_SIZE 10
typedef struct {
    EventType buffer[EVENT_QUEUE_SIZE];
    uint8_t head;
    uint8_t tail;
} EventQueue;

// 2. Khai báo hàm để main.c có thể gọi
void UART_SendString(UART_HandleTypeDef *huart, const char *str);
void UART_StartReceive_IT(void);
void UART_ProcessReceivedData(char *data);

// 3. Khai báo prototype cho queue (để sửa lỗi implicit declaration)
void event_queue_push(EventQueue *q, EventType event);
EventType event_queue_pop(EventQueue *q);
#endif /* UART_MY_UART_H_ */
