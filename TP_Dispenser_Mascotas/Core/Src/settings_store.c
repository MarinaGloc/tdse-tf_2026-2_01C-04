#include "settings_store.h"

#include <string.h>

#define SETTINGS_MAGIC 0x31544550u

static void put32(uint8_t *p, uint32_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24); }
static void put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
static uint16_t get16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8)); }
static uint32_t crc32(const uint8_t *data, size_t size)
{
    uint32_t crc=0xFFFFFFFFu;
    size_t i; uint8_t bit;
    for (i=0u;i<size;i++) { crc^=data[i]; for(bit=0u;bit<8u;bit++) crc=(crc>>1)^((crc&1u)?0xEDB88320u:0u); }
    return ~crc;
}

bool settings_store_encode(const settings_t *settings, uint8_t *record, size_t size)
{
    if (!settings_valid(settings) || (record==0) || (size<SETTINGS_RECORD_SIZE)) return false;
    memset(record,0,SETTINGS_RECORD_SIZE); put32(record,SETTINGS_MAGIC); put16(record+4,1u); put16(record+6,8u);
    put32(record+8,settings->response_timeout_ms); record[12]=settings->difficulty; put16(record+14,settings->reward_limit);
    put32(record+16,crc32(record,16u)); return true;
}

bool settings_store_decode(const uint8_t *record, size_t size, settings_t *settings)
{
    settings_t decoded;
    if ((record==0)||(settings==0)||(size<SETTINGS_RECORD_SIZE)||(get32(record)!=SETTINGS_MAGIC)||
        (get16(record+4)!=1u)||(get16(record+6)!=8u)||(get32(record+16)!=crc32(record,16u))) return false;
    decoded.response_timeout_ms=get32(record+8); decoded.difficulty=record[12]; decoded.reward_limit=get16(record+14);
    if (!settings_valid(&decoded)) return false;
    *settings=decoded;
    return true;
}
