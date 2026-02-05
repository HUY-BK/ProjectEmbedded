/*
 * my_uart.c
 *
 * Created on: Jul 1, 2025
 * Author: dangm
 * Updated: Removed Frequency Task references
 */

#include "my_uart.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include "cmsis_os.h"

#define UART_RX_BUFFER_SIZE 64

static uint8_t uart_rx_buffer[UART_RX_BUFFER_SIZE];
static uint8_t uart_rx_data;
static uint16_t uart_rx_index = 0;

/* --- EXTERN VARIABLES FROM MAIN.C --- */
// Chỉ giữ lại các biến còn tồn tại trong main.c
extern uint32_t delayTaskDHT;
extern uint32_t delayTaskLCD;
extern uint32_t delayTaskUART;

extern osThreadId Task_Sensor_DhtHandle;
extern osThreadId Task_LcdHandle;
extern osThreadId TaskUartHandle;

// Khai báo bên ngoài của huart2
extern UART_HandleTypeDef huart2;

// --- UART SEND FUNCTIONS ---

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

    // Tạo chuỗi format kiểu: "%.2f", "%.3f", v.v.
    sprintf(format, "%%.%df", decimal);
    sprintf(buffer, format, num);
    UART_SendString(huart, buffer);
}

// --- UART RECEIVE FUNCTIONS ---

void UART_StartReceive_IT(void) {
    uart_rx_index = 0;
    memset(uart_rx_buffer, 0, UART_RX_BUFFER_SIZE);
    HAL_UART_Receive_IT(&huart2, &uart_rx_data, 1);
}

// Hàm callback ngắt nhận dữ liệu
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART2) {
        if (uart_rx_index < UART_RX_BUFFER_SIZE - 1) {
            uart_rx_buffer[uart_rx_index++] = uart_rx_data;

            // Kiểm tra ký tự kết thúc lệnh (dấu chấm '.')
            if (uart_rx_data == '.') {
                uart_rx_buffer[uart_rx_index] = '\0'; // Kết thúc chuỗi
                UART_ProcessReceivedData((char *)uart_rx_buffer);
                uart_rx_index = 0;
                memset(uart_rx_buffer, 0, UART_RX_BUFFER_SIZE);
            }
        } else {
            uart_rx_index = 0; // Reset nếu tràn buffer
        }

        HAL_UART_Receive_IT(&huart2, &uart_rx_data, 1); // Tiếp tục nhận
    }
}

// Hàm xử lý dữ liệu nhận được
void UART_ProcessReceivedData(char *data) {
    uint32_t value;
    char buffer[64];

    // --- XỬ LÝ LỆNH THAY ĐỔI DELAY ---

    // Cú pháp: "Change_DHT: 1000."
    if (sscanf(data, "Change_DHT: %lu.", &value) == 1) {
        delayTaskDHT = value;
        UART_SendString(&huart2, "Changed DHT delay!\r\n");
    }

    else if (sscanf(data, "Change_LCD: %lu.", &value) == 1) {
        delayTaskLCD = value;
        UART_SendString(&huart2, "Changed LCD delay!\r\n");
    }
    else if (sscanf(data, "Change_UART: %lu.", &value) == 1) {
        delayTaskUART = value;
        UART_SendString(&huart2, "Changed UART delay!\r\n");
    }

    // --- XỬ LÝ LỆNH LẤY PRIORITY ---

    else if (strncmp(data, "GetPriority.", 12) == 0) {
        // Lấy mức ưu tiên các task hiện có
        sprintf(buffer, "DHT Priority: %d\r\n", osThreadGetPriority(Task_Sensor_DhtHandle));
        UART_SendString(&huart2, buffer);

        sprintf(buffer, "LCD Priority: %d\r\n", osThreadGetPriority(Task_LcdHandle));
        UART_SendString(&huart2, buffer);

        sprintf(buffer, "UART Priority: %d\r\n", osThreadGetPriority(TaskUartHandle));
        UART_SendString(&huart2, buffer);
    }

    // --- LỆNH KHÔNG HỢP LỆ ---
    else {
        UART_SendString(&huart2, "Invalid command or Task removed.\r\n");
    }
}
