#include "settings_flash.h"
#include "settings_store.h"
#include "main.h"
#include <string.h>

#define SETTINGS_FLASH_ADDRESS 0x0801FC00u

bool settings_flash_load(settings_t *settings)
{
    return settings_store_decode((const uint8_t *)SETTINGS_FLASH_ADDRESS, SETTINGS_RECORD_SIZE, settings);
}

bool settings_flash_save(const settings_t *settings)
{
    uint8_t record[SETTINGS_RECORD_SIZE]; FLASH_EraseInitTypeDef erase={0}; uint32_t error=0u; uint32_t offset; bool ok=true;
    if (!settings_store_encode(settings,record,sizeof record) || HAL_FLASH_Unlock()!=HAL_OK) return false;
    erase.TypeErase=FLASH_TYPEERASE_PAGES; erase.PageAddress=SETTINGS_FLASH_ADDRESS; erase.NbPages=1u;
    if (HAL_FLASHEx_Erase(&erase,&error)!=HAL_OK) ok=false;
    for(offset=0u;ok && offset<SETTINGS_RECORD_SIZE;offset+=2u) {
        uint16_t half=(uint16_t)record[offset]|((uint16_t)record[offset+1u]<<8);
        if(HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,SETTINGS_FLASH_ADDRESS+offset,half)!=HAL_OK) ok=false;
    }
    (void)HAL_FLASH_Lock();
    return ok && (memcmp((const void *)SETTINGS_FLASH_ADDRESS,record,SETTINGS_RECORD_SIZE)==0);
}
