#ifndef FLASH_STORAGE_H
#define FLASH_STORAGE_H

#include <stdint.h>
#include <stddef.h>
#include <zephyr/sys/util.h>

struct log_entry {
    uint32_t timestamp;
    uint32_t data;
    uint8_t reserved;
    uint8_t event_type;
    uint16_t crc;
};

BUILD_ASSERT(sizeof(struct log_entry) == 12);
BUILD_ASSERT(offsetof(struct log_entry, crc) == 10);

enum log_event_type {
    LOG_EVENT_BOOT        = 0x01,
    LOG_EVENT_TEMPERATURE = 0x02,
};

int flash_storage_init(void);
int flash_storage_write(const struct log_entry *entry);
int flash_storage_read(uint32_t index, struct log_entry *entry);

uint32_t flash_storage_get_count(void);
uint32_t flash_storage_get_capacity(void);
uint32_t flash_storage_get_used_slots(void);

int flash_storage_erase(void);

#endif // FLASH_STORAGE_H