/***************************************************************************
 *
 * Copyright 2015-2023 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "partition.h"
#include "hal_trace.h"
#include "stdio.h"
#include "string.h"
#include "card.h"

#define ROUNDUP(a, b) (((a) + ((b)-1)) & ~((b)-1))

/* Partition gpt header define */
typedef struct partition_gpt_header {
    uint64_t signature; // 0x5452415020494645
    uint32_t revision;
    uint32_t header_size; // 0x5C
    uint32_t header_crc32;
    uint32_t reserved1; // 00 00 00 00
    uint64_t my_lba; // 0x1->LBA1 The LBA that contains this data structure
    uint64_t alternate_lba; // the last LBA
    uint64_t first_usable_lba; //0x22 the LBA34
    uint64_t last_usable_lba; // the last LBA34
    uint8_t disk_guid[16];
    uint64_t partition_entry_lba;
    uint32_t num_partition_entries;
    uint32_t sizeof_partition_entry;
    uint32_t partition_entry_array_crc32;
} __attribute__((packed)) gpt_header_t;

/*
 * Parse the gpt header and get the required header fields
 * Return 0 on valid signature
 */
static unsigned int partition_parse_gpt_header(unsigned char *buffer, gpt_header_t *header)
{
    /* Check GPT Signature */
    if (((uint32_t *) buffer)[0] != GPT_SIGNATURE_2 || ((uint32_t *) buffer)[1] != GPT_SIGNATURE_1)
        return 1;

    header->header_size = GET_LWORD_FROM_BYTE(&buffer[HEADER_SIZE_OFFSET]);
    header->first_usable_lba = GET_LLWORD_FROM_BYTE(&buffer[FIRST_USABLE_LBA_OFFSET]);
    header->num_partition_entries = GET_LWORD_FROM_BYTE(&buffer[PARTITION_COUNT_OFFSET]);
    header->sizeof_partition_entry = GET_LWORD_FROM_BYTE(&buffer[PENTRY_SIZE_OFFSET]);
    return 0;
}

int partition_publish(uint8_t *readbuf, struct mmc_host *host, partition_info_t *partition_info, off_t offset)
{
    int err = 0;
    int count = 0;
    unsigned int i, j, n;
    unsigned int blocksize = host->card_info->blocksize;

    /* we support GPT only */
    do {
        err = read_card_dma_mode(host, offset / blocksize, readbuf, LBA_SIZE);
        if (err)
            goto err;

        /* look for the aa55 tag */
        if (readbuf[LBA_SIZE - 2] != 0x55 || readbuf[LBA_SIZE - 1] != 0xaa) {
            err = 1000;
            TRACE(0, "gpt tag error\n");
            break;
        }

        /* check is a protected mbr */
        if (readbuf[TABLE_ENTRY_0 + OFFSET_TYPE] != 0xEE) {
            err = 1001;
            TRACE(0, "it's not a gpt partition\n");
            break;
        }

        TRACE(0, "parse GPT");
        err = read_card_dma_mode(host, (offset + LBA_SIZE) / blocksize, readbuf, LBA_SIZE);
        if (err)
            goto err;

        gpt_header_t gpthdr;
        err = partition_parse_gpt_header(readbuf, &gpthdr);
        if (err) {
            /* Check the backup gpt */
            uint64_t backup_header_lba = host->card_info->blocknbr - 1; //dev->block_count - 1;
            err = read_card_dma_mode(host, (backup_header_lba * LBA_SIZE) / blocksize, readbuf, LBA_SIZE);
            if (err) {
                TRACE(0,  "GPT: Could not read backup gpt from mmc\n");
                break;
            }

            err = partition_parse_gpt_header(readbuf, &gpthdr);
            if (err) {
                TRACE(0, "GPT: Primary and backup signatures invalid\n");
                break;
            }
        }

        uint32_t part_entry_cnt = LBA_SIZE / ENTRY_SIZE;
        uint64_t partition_0 = GET_LLWORD_FROM_BYTE(&readbuf[PARTITION_ENTRIES_OFFSET]);
        offset += partition_0 * LBA_SIZE;
        /* Read GPT Entries */
        for (i = 0; i < (ROUNDUP(gpthdr.num_partition_entries, part_entry_cnt)) / part_entry_cnt && count < PARTITION_NUM; i++) {
            err = read_card_dma_mode(host, offset / blocksize, readbuf, LBA_SIZE);
            offset += LBA_SIZE;
            if (err) {
                TRACE(0, "GPT: mmc read card failed reading partition entries.\n");
                break;
            }

            for (j = 0; j < part_entry_cnt; j++) {
                unsigned char type_guid[PARTITION_TYPE_GUID_SIZE];
                char name[MAX_GPT_NAME_SIZE];
                unsigned char UTF16_name[MAX_GPT_NAME_SIZE];
                uint64_t first_lba, last_lba, size;

                // guid
                memcpy(&type_guid, &readbuf[(j * gpthdr.sizeof_partition_entry)], PARTITION_TYPE_GUID_SIZE);
                if ((type_guid[0] == 0 && type_guid[1] == 0) || ((uint32_t)count == gpthdr.num_partition_entries)) {
                    i = ROUNDUP(gpthdr.num_partition_entries, part_entry_cnt);
                    break;
                }

                // size
                first_lba = GET_LLWORD_FROM_BYTE(&readbuf[(j * gpthdr.sizeof_partition_entry) + FIRST_LBA_OFFSET]);
                last_lba = GET_LLWORD_FROM_BYTE(&readbuf[(j * gpthdr.sizeof_partition_entry) + LAST_LBA_OFFSET]);
                size = last_lba - first_lba + 1;

                // name
                memset(&UTF16_name, 0x00, MAX_GPT_NAME_SIZE);
                memcpy(UTF16_name, &readbuf[(j * gpthdr.sizeof_partition_entry) + PARTITION_NAME_OFFSET], MAX_GPT_NAME_SIZE);

                /*
                * Currently partition names in *.xml are UTF-8 and lowercase
                * Only supporting English for now so removing 2nd byte of UTF-16
                */
                for (n = 0; n < MAX_GPT_NAME_SIZE / 2; n++) {
                    name[n] = UTF16_name[n * 2];
                }

                TRACE(0, "part %-2d %-16s %d MB", count + 1, name, (uint32_t)(size * LBA_SIZE >> 20));
                memcpy(partition_info[count].name, name, MAX_GPT_NAME_SIZE);
                partition_info[count].start_block = first_lba;
                partition_info[count].end_block = last_lba;
                count++;
            }
        }
    } while (0);

err:
    return err;
}

