/*
 * Copyright (c) 2024-2025, Phytium Technology Co., Ltd.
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

#pragma once

#include <cstdint>
#include <iostream>
#include <map>
#include <typeinfo>
#include <variant>
#include <vector>

#define CPER_LOG_DIR "/var/log/ras/"

#define PACKET_ID_OFFSET 0

#define SMBIOS_FILE_PATH "/var/lib/smbios/smbios2"
#define memoryDeviceType 17

//There are two memory controller solutions: 1DPC and 2DPC.
//1DPC supports up to 16 DIMMs.
#define MEMORY_1DPC_CHANNEL_NUM 16
#define MAX_2DPC_RANK_NUM 3

static constexpr uint8_t separateLen = 2;

enum lmuCfgChannelType : uint8_t
{
    DISABLE_ALL_CHANNEL = 0x0,
    ENABLE_CHANNEL1 = 0x1,
    ENABLE_CHANNEL2 = 0x2,
    ENABLE_ALL_CHANNEL = 0x3,
};

enum smbiosDDRType : uint8_t
{
    SM_DDR4 = 0x1a,
    SM_LPDDR4 = 0x1e,
    SM_DDR5 = 0x22,
    SM_LPDDR5 = 0x23,
};

struct MemoryInfo
{
    uint8_t type;
    uint8_t length;
    uint16_t handle;
    uint16_t phyArrayHandle;
    uint16_t errInfoHandle;
    uint16_t totalWidth;
    uint16_t dataWidth;
    uint16_t size;
    uint8_t formFactor;
    uint8_t deviceSet;
    uint8_t deviceLocator;
    uint8_t bankLocator;
    uint8_t memoryType;
    uint16_t typeDetail;
    uint16_t speed;
    uint8_t manufacturer;
    uint8_t serialNum;
    uint8_t assetTag;
    uint8_t partNum;
    uint8_t attributes;
    uint32_t extendedSize;
    uint16_t confClockSpeed;
    uint16_t minimumVoltage;
    uint16_t maximumVoltage;
    uint16_t configuredVoltage;
    uint8_t memoryTechnology;
    uint16_t memoryOperatingModeCap;
    uint8_t firmwareVersion;
    uint16_t modelManufId;
    uint16_t modelProdId;
    uint16_t memSubConManufId;
    uint16_t memSubConProdId;
    uint64_t nvSize;
    uint64_t volatileSize;
    uint64_t cacheSize;
    uint64_t logicalSize;
} __attribute__((packed));

struct MDRSMBIOSHeader
{
    uint8_t dirVer;
    uint8_t mdrType;
    uint32_t timestamp;
    uint32_t dataSize;
} __attribute__((packed));

#define MemoryBufCount 32
#define deviceLocatorBufSize 20
struct OemMemoryInfo
{
    uint8_t channel;
    uint8_t memoryType;
    uint16_t handle;
    char deviceLocator[deviceLocatorBufSize];
    uint64_t memorySize; // Unit: KB
};

// IPMI Discrete sensor DBUS path
#define ProcessorInventoryPath                                                 \
    "/xyz/openbmc_project/ras/processorSeverity/CPER_Processor"
#define MemoryInventoryPath                                                    \
    "/xyz/openbmc_project/ras/memorySeverity/CPER_Memory"
#define PCIeInventoryPath "/xyz/openbmc_project/ras/pcieSeverity/CPER_PCIe"

enum channelId : uint8_t
{
    CH0 = 0,
    CH1,
    CH2,
    CH3,
    CH4,
    CH5,
    CH6,
    CH7,
    CH8,
    CH9,
    CH10,
    CH11,
    CH12,
    CH13,
    CH14,
    CH15,
};

enum ddrPinId : uint8_t
{
    DIMM0 = 0,
    DIMM1,
    DIMM2,
    DIMM3,
    DIMM4,
    DIMM5,
    DIMM6,
    DIMM7,
    DIMM8,
    DIMM9,
    DIMM10,
    DIMM11,
    DIMM12,
    DIMM13,
    DIMM14,
    DIMM15,
};

enum packetID : uint8_t
{
    FIRST_PACKET = 0,
    LAST_PACKET = 0xFF,
};

enum sensorList : uint8_t
{
    Processor,
    Memory,
    PCIe,
};

enum severityCPER : uint8_t
{
    RECOVERABLE = 0,
    FATAL,
    CORRECTED,
    INFORMATIONAL,
};
