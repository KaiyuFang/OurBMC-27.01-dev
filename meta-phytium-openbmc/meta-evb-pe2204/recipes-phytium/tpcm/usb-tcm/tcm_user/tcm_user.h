/*
 * Copyright (c) 2025, Phytium Technology Co., Ltd.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef USB_TCM_H
#define USB_TPM_H

#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#ifdef TCM_DEBUG
#define DEBUG(fmt, args...)                                                    \
    printf("USB_TCM_USER_DEBUG: [%s:%d]\n" fmt, __func__, __LINE__, ##args)
#else
#define DEBUG(fmt, args...)
#endif

#define TCM_DEVNAME "/dev/tpmrm0"
#define USB_DEVNAME "/dev/usb_tcm_g0"
#define COMMAND_MAX_SIZE 4096
#define RESPONSE_MAX_SIZE 4096
#define USB_READ_WRITE_MAX_SIZE 512
#define TCM_HEADER_SIZE 10

struct tcm_header
{
    uint16_t tag;
    uint32_t length;
    union
    {
        uint32_t ordinal;
        uint32_t return_code;
    };
} __packed;


#endif
