#include "flash_storage.h"

#include <errno.h>
#include <stdbool.h>
#include <string.h>

#include <zephyr/storage/flash_map.h>
#include <zephyr/sys/crc.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(flash_storage, LOG_LEVEL_INF);

#define LOGGER_PARTITION_ID PARTITION_ID(logger_partition)
#define ENTRY_SIZE sizeof(struct log_entry)

static const struct flash_area *logger_area;

static uint32_t write_offset;
static uint32_t entry_count;
static uint32_t capacity;

static bool initialized;

static uint16_t calculate_crc(const struct log_entry *entry)
{
    return crc16_ccitt(
        0xFFFF,
        (const uint8_t *)entry,
        offsetof(struct log_entry, crc));
}

static bool is_erased(const struct log_entry *entry)
{
    const uint8_t *bytes = (const uint8_t *)entry;

    for (size_t i = 0; i < ENTRY_SIZE; i++) {
        if (bytes[i] != 0xFF) {
            return false;
        }
    }

    return true;
}

static bool is_valid(const struct log_entry *entry)
{
    if (entry->event_type == 0xFF) {
        return false;
    }

    return entry->crc == calculate_crc(entry);
}

static int scan_flash(void)
{
    struct log_entry entry;
    uint32_t corrupted_count = 0;
    int ret;

    write_offset = 0;
    entry_count = 0;

    for (uint32_t i = 0; i < capacity; i++) {
        uint32_t offset = i * ENTRY_SIZE;

        ret = flash_area_read(logger_area,
                              offset,
                              &entry,
                              ENTRY_SIZE);

        if (ret != 0) {
            return ret;
        }

        if (is_erased(&entry)) {
            continue;
        }

        /* Track the last occupied slot. */
        write_offset = offset + ENTRY_SIZE;

        if (is_valid(&entry)) {
            entry_count++;
        } else {
            corrupted_count++;
        }
    }

    LOG_INF("Valid entries: %u", entry_count);
    LOG_INF("Corrupted entries: %u", corrupted_count);
    LOG_INF("Write offset: 0x%x", write_offset);

    return 0;
}

int flash_storage_init(void)
{
    int ret;

    if (initialized) {
        return 0;
    }

    ret = flash_area_open(LOGGER_PARTITION_ID,
                          &logger_area);

    if (ret != 0) {
        LOG_ERR("Failed to open logger partition: %d", ret);
        return ret;
    }

    uint32_t alignment = flash_area_align(logger_area);

    if (alignment == 0 ||
        ENTRY_SIZE % alignment != 0 ||
        flash_area_erased_val(logger_area) != 0xFF) {
        flash_area_close(logger_area);
        logger_area = NULL;
        return -ENOTSUP;
    }

    capacity = logger_area->fa_size / ENTRY_SIZE;

    LOG_INF("Logger partition offset: 0x%x",
            (unsigned int)logger_area->fa_off);

    LOG_INF("Logger partition size: %u bytes",
            (unsigned int)logger_area->fa_size);

    LOG_INF("Logger capacity: %u entries", capacity);

    ret = scan_flash();

    if (ret != 0) {
        LOG_ERR("Flash scan failed: %d", ret);
        flash_area_close(logger_area);
        logger_area = NULL;
        return ret;
    }

    initialized = true;

    return 0;
}

int flash_storage_write(const struct log_entry *entry)
{
    struct log_entry stored_entry;
    int ret;

    if (!initialized) {
        return -ENODEV;
    }

    if (entry == NULL || entry->event_type == 0xFF) {
        return -EINVAL;
    }

    if (write_offset / ENTRY_SIZE >= capacity) {
        return -ENOSPC;
    }

    stored_entry = *entry;
    stored_entry.reserved = 0;
    stored_entry.crc = calculate_crc(&stored_entry);

    ret = flash_area_write(logger_area,
                           write_offset,
                           &stored_entry,
                           ENTRY_SIZE);

    if (ret != 0) {
        LOG_ERR("Flash write failed: %d", ret);

        /* Recover the write position after a failed write. */
        if (scan_flash() != 0) {
            initialized = false;
            flash_area_close(logger_area);
            logger_area = NULL;
        }

        return ret;
    }

    write_offset += ENTRY_SIZE;
    entry_count++;

    return 0;
}

int flash_storage_read(uint32_t index,
                       struct log_entry *entry)
{
    int ret;

    if (!initialized) {
        return -ENODEV;
    }

    if (entry == NULL) {
        return -EINVAL;
    }

    if (index >= flash_storage_get_used_slots()) {
        return -ENOENT;
    }

    ret = flash_area_read(logger_area,
                          index * ENTRY_SIZE,
                          entry,
                          ENTRY_SIZE);

    if (ret != 0) {
        return ret;
    }

    if (is_erased(entry)) {
        return -ENOENT;
    }

    if (!is_valid(entry)) {
        return -EBADMSG;
    }

    return 0;
}

uint32_t flash_storage_get_count(void)
{
    return initialized ? entry_count : 0;
}

uint32_t flash_storage_get_capacity(void)
{
    return initialized ? capacity : 0;
}

uint32_t flash_storage_get_used_slots(void)
{
    return initialized ? write_offset / ENTRY_SIZE : 0;
}

int flash_storage_erase(void)
{
    int ret;

    if (!initialized) {
        return -ENODEV;
    }

    ret = flash_area_erase(logger_area,
                           0,
                           logger_area->fa_size);

    if (ret != 0) {
        LOG_ERR("Flash erase failed: %d", ret);

        if (scan_flash() != 0) {
            initialized = false;
            flash_area_close(logger_area);
            logger_area = NULL;
        }

        return ret;
    }

    write_offset = 0;
    entry_count = 0;

    LOG_INF("Logger partition erased");

    return 0;
}