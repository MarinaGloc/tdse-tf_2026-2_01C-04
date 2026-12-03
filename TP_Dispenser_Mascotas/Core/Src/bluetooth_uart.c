#include "bluetooth_uart.h"
#include <string.h>

#define LINE_MAX 79u
static UART_HandleTypeDef *port;
static char buffer[LINE_MAX+1u];
static size_t length;
static bool dropping;

void bluetooth_uart_init(UART_HandleTypeDef *uart) { port=uart; length=0u; dropping=false; }

bool bluetooth_uart_poll_line(char *line, size_t capacity)
{
    uint8_t byte;
    if ((port==0)||(line==0)||(capacity==0u)) return false;
    while(HAL_UART_Receive(port,&byte,1u,0u)==HAL_OK) {
        if ((byte=='\r')||(byte=='\n')) {
            if (dropping) { dropping=false; length=0u; strncpy(line,"?",capacity); line[capacity-1u]='\0'; return true; }
            if (length==0u) continue;
            buffer[length]='\0';
            strncpy(line,buffer,capacity);
            line[capacity-1u]='\0';
            length=0u;
            return true;
        }
        if (dropping) continue;
        if (length<LINE_MAX) buffer[length++]=(char)byte; else dropping=true;
    }
    return false;
}

bool bluetooth_uart_send_line(const char *line)
{
    static const uint8_t newline[2]={'\r','\n'}; size_t length_out;
    if ((port==0)||(line==0)) return false;
    length_out=strlen(line);
    return (HAL_UART_Transmit(port,(const uint8_t *)line,(uint16_t)length_out,100u)==HAL_OK) &&
           (HAL_UART_Transmit(port,newline,2u,100u)==HAL_OK);
}
