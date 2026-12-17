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

#include "phytium-cper-parse.h"
#include "phytium-ras-parse.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PS23_64C 1
#if defined PS23_64C
#define DIE_SIZE 4
#elif defined PS23_32C
#define DIE_SIZE 2
#endif

#define MAX_DIE_SIZE 32
#define MAX_MEMORY_CHANNEL_SIZE MAX_DIE_SIZE * 2

#define PCIE_PORT_SIZE 8
#define C2C_PORT_SIZE 4

int printHelp()
{
    printf("\nUsage:\n");
    printf("<BMC Statistics Data>:\n");
    printf("--dump-memory-info <total channel count>\n");
    printf("--dump-processor-info <total die count>\n");
    printf("--dump-processor-nack-count <total die count>\n");
    printf("--dump-pcie-info <total die count>\n");
    printf("--clear-memory  <channel id> <operation type>:\n");
    printf("  <channel id>: 0-255:  channel id    255: all channel\n");
    printf("  <clear type>: 0:ceCount  1:ueCount  255:all type\n");
    printf("--clear-processor  <die id> <operation type>:\n");
    printf("  <die id>: 0-255:  die id    255: all die\n");
    printf("  <clear type>: 0:ceCount  1:ueCount  255:all type\n");
    printf("--clear-pcie-info  <die id> <port id>:\n");
    printf("  <die id>: 0-255:  die id    255: all die\n");
    printf("  <port id>: 0-7: pcie port num   255:all type\n");
    printf("<IPMB Scp Data>:\n");
    printf("--init-die-nack-count <ipmb channel id>:\n");
    printf("--get-die-c2c-count <ipmb channel id>:\n");
    printf("--get-die-pcie-count <ipmb channel id>:\n");
    printf("  <ipmb channel id>:openbmc ipmbbridged channel \"devIndex\"\n");
    printf("<Parse Phytium CPER>:\n");
    printf("--parse-phytium-cper-ps23 <cper file path>: S5000C CPER\n");
    printf("--parse-phytium-cper-tss <cper file path>: S5000E CPER\n");
    printf(" \n");

    return 0;
}

void printBuf(const char* title, const uint8_t* pBuf, size_t size)
{
    printf("%s", title);
    for (size_t i = 0; i < size; i++)
    {
        if (i % 16 == 0)
            printf("\n");

        printf("%02x ", pBuf[i]);
    }
    printf("\n");
    return;
}

int parseRet(int ret, uint64_t value, const char* strTemplate)
{
    if (ret == NO_ERROR_DATA)
        printf("[Uncreated %s]  ", strTemplate);
    else if (ret == SUCCESS)
        printf("[%s = %" PRIu64 "]  ", strTemplate, value);
    else
        printf("[Get %s Fail!]  ", strTemplate);
    return 0;
}

int getAllMemoryChannelData(unsigned char channelSize)
{
    int ret = 0;
    printf("<---------Dump All Memory Channel Data--------->\n");
    for (int channel = 0; channel < channelSize; channel++)
    {
        printf("Channel[%d]:\n", channel);
        uint64_t count;
        ret = getMemoryCeCount(channel, &count);
        parseRet(ret, count, "CeCount");

        ret = getMemoryUceCount(channel, &count);
        parseRet(ret, count, "UeCount");

        ret = getMemoryCeAddress(channel, &count);
        parseRet(ret, count, "Last CeAddress");

        ret = getMemoryUceAddress(channel, &count);
        parseRet(ret, count, "Last UeAddress");

        printf("\n\n");
    }
    printf("<---------Dump All Memory Channel Data End--------->\n\n");
    return 0;
}

int getAllNackCount(unsigned char dieId)
{
    char str[20] = {0};
    for (int port = 0; port < PCIE_PORT_SIZE; port++)
    {
        uint64_t count = 0;
        int ret = 0;
        ret = getPcieNackNum(dieId, port, &count);
        sprintf(str, "PCIe C%d", port);
        parseRet(ret, count, str);
        printf("\n");
    }

    for (int port = 0; port < C2C_PORT_SIZE; port++)
    {
        uint64_t count = 0;
        int ret = 0;
        ret = getC2cNackNum(dieId, port, &count);
        sprintf(str, "C2C C%d", port);
        parseRet(ret, count, str);
        printf("\n");
    }

    return 0;
}

int getAllProcessorDieData(unsigned char dieSize)
{
    int ret = 0;
    printf("<---------Dump All Processor Die Count--------->\n");
    for (int dieId = 0; dieId < dieSize; dieId++)
    {
        uint64_t count;
        printf("Die[%d]:\n", dieId);

        ret = getProcessorCeCount(dieId, &count);
        parseRet(ret, count, "CeCount");

        ret = getProcessorUceCount(dieId, &count);
        parseRet(ret, count, "UeCount");
        printf("\n");
    }
    printf("<---------Dump All Processor Die Count End--------->\n\n");
    return 0;
}

int getAllProcessorDieNackData(unsigned char dieSize)
{
    printf("<---------Dump All Processor Die Nack Count--------->\n");
    for (int dieId = 0; dieId < dieSize; dieId++)
    {
        printf("Die[%d]:\n", dieId);
        getAllNackCount(dieId);
        printf("\n");
    }
    printf("<---------Dump All Processor Die Nack Count End--------->\n\n");
    return 0;
}

int getAllPCIeRootData(unsigned char dieSize)
{
    int ret = 0;

    printf("<---------Dump All PCIe Root Data--------->\n");
    for (unsigned char dieId = 0; dieId < dieSize; dieId++)
    {
        struct PCIeErrorInfo info;
        printf("Die[%d]:\n", dieId);
        for (unsigned char port = 0; port < PCIE_PORT_SIZE; port++)
        {
            printf("*)PCIe Port[%d]: ", port);
            ret = getPcieRootError(dieId, port, &info);
            if (ret == NO_ERROR_DATA)
                printf("[Uncreated Pcie Root Error]\n");
            else if (ret == SUCCESS)
            {
                printf("\n   |PCIeInfo: Slot[%d]  Port Type[%d]  "
                       "vendorID[0x%04x]  deviceID[0x%04x]\n",
                       info.slotNumber, info.portType, info.vendorID,
                       info.deviceID);
                printf("   |AerInfo:CE[0x%08x]  UE[0x%08x]  RUE[0x%08x]\n",
                       info.cePCIeErrorType, info.uePCIeErrorType,
                       info.ruePCIeErrorType);
                printf("   |CountInfo:CE[%d]  UE[%d]\n", info.ceCount,
                       info.ueCount);
            }
            else
            {
                printf(" [Get Fail]\n");
            }
        }
        printf("\n");
    }
    printf("<---------Dump All PCIe Root Data End--------->\n\n");
    return 0;
}

int getDiePCIeNackCount(unsigned char ipmbChannel)
{
    for (unsigned char moduleID = PCIE5_X16_P0; moduleID <= PCIE3_X1_P3;
         moduleID++)
    {
        unsigned int moduleCount = 0;
        int ret = getPCIeErrorCount(ipmbChannel, moduleID, &moduleCount);
        if (ret)
        {
            printf("get moduleID %d Fail\n", moduleID);
        }
        else
        {
            printf("get moduleID %d = %d\n", moduleID, moduleCount);
        }
    }
    return 0;
}

int parseCPER(FILE* fpCper, uint16_t section_index)
{
#define CHECK_BIT_VALID(bits, bit) (bits & bit ? "+" : "-")
    CperParseData CperInfo;
    if (parse_cper_event(fpCper, &CperInfo, section_index) != 0)
    {
        printf("Parse CPER Section [%d] Fail.\n", section_index);
        return -1;
    }
    printf("[Header]:\n");
    printf("section_count = %d,severity = %s\n", CperInfo.header.section_count,
           get_cper_string(CperInfo.header.severity, CPER_SEVERITY_TYPES,
                           "Unknown Severity"));
    printf("section_type = %d,timestamp_string = %s\n",
           CperInfo.header.section_type, CperInfo.header.timestamp_string);
    int bits = 0;
    switch (CperInfo.header.section_type)
    {
        case CPER_ARM_PROCESSOR:
            bits = CperInfo.section.processor.validation_bits;
            printf("[CPER_ARM_PROCESSOR]:\n");
            printf("[validation_bits]:die_id [%s],errinfo_count "
                   "[%s],first_error_info [%s]\n",
                   CHECK_BIT_VALID(bits, DIE_ID_VALID),
                   CHECK_BIT_VALID(bits, ERRORINFO_COUNT_VALID),
                   CHECK_BIT_VALID(bits, FIRST_ERROR_INFO_VALID));
            printf("die_id = %d,core_id = %d,errinfo_count = %d\n",
                   CperInfo.section.processor.die_id,
                   CperInfo.section.processor.core_id,
                   CperInfo.section.processor.errinfo_count);
            printf("[FIRST ERROR INFO]:\n");
            bits = CperInfo.section.processor.first_error_info.validation_bits;
            printf("[validation_bits]:type [%s],transaction "
                   "[%s],operation [%s],corrected [%s]\n",
                   CHECK_BIT_VALID(bits, ERROR_INFO_TYPE_VALID),
                   CHECK_BIT_VALID(bits, ERROR_INFO_TRANSACTION_VALID),
                   CHECK_BIT_VALID(bits, ERROR_INFO_OPERATION_VALID),
                   CHECK_BIT_VALID(bits, ERROR_INFO_CORRECTED_VALID));
            printf("ErrorType = %d,TransactionType = %d\n",
                   CperInfo.section.processor.first_error_info.type,
                   CperInfo.section.processor.first_error_info.transaction);
            printf("OperationType = %d,CorrectedType = %d\n",
                   CperInfo.section.processor.first_error_info.operation,
                   CperInfo.section.processor.first_error_info.corrected);

            printf("OperationType = %s,TransactionType = %s\n",
                   get_cper_string(
                       CperInfo.section.processor.first_error_info.operation,
                       ARM_CACHE_AND_BUS_OPERATION_TYPES, "Unknown (Reserved)"),
                   get_cper_string(
                       CperInfo.section.processor.first_error_info.transaction,
                       ARM_ERROR_TRANSACTION_TYPES, "Unknown (Reserved)"));
            break;
        case CPER_MEMORY:
            bits = CperInfo.section.memory.validation_bits;
            printf("[CPER_MEMORY]:\n");
            printf("[validation_bits]:error_type "
                   "[%s],module_smbios_handle [%s],physical_address "
                   "[%s]\n",
                   CHECK_BIT_VALID(bits, ERROR_TYPE_VALID),
                   CHECK_BIT_VALID(bits, MODULE_SMBIOS_HANDLE_VALID),
                   CHECK_BIT_VALID(bits, PHYSICAL_ADDRESS_VALID));
            printf("error type = %s,module_smbios_handle = "
                   "0x%x,physical_address = 0x%" PRIx64 "\n",
                   get_cper_string(CperInfo.section.memory.error_type,
                                   MEMORY_ERROR_TYPES, "Unknown (Reserved)"),
                   CperInfo.section.memory.module_smbios_handle,
                   CperInfo.section.memory.physical_address);
            break;
        case CPER_PCIE:
            bits = CperInfo.section.pcie.validation_bits;
            printf("[CPER_PCIE]:\n");
            printf("[validation_bits]:port_type [%s],device_info "
                   "[%s],aer_info [%s]\n",
                   CHECK_BIT_VALID(bits, PORT_TYPE_VALID),
                   CHECK_BIT_VALID(bits, DEVICE_INFO_VALID),
                   CHECK_BIT_VALID(bits, AER_INFO_VALID));
            printf("port type = %s,device_id = 0x%04x,vendor_id = "
                   "0x%04x,class code = 0x%04x\n",
                   get_cper_string(CperInfo.section.pcie.port_type,
                                   PCIE_ERROR_PORT_TYPES, "Unknown (Reserved)"),
                   CperInfo.section.pcie.device_info.device_id,
                   CperInfo.section.pcie.device_info.vendor_id,
                   CperInfo.section.pcie.device_info.class_code);
            printf("PCIe info:%04x:%02x:%02x.%d\n",
                   CperInfo.section.pcie.device_info.die_id,
                   CperInfo.section.pcie.device_info.bus_number,
                   CperInfo.section.pcie.device_info.device_number,
                   CperInfo.section.pcie.device_info.function_number);
            printBuf(
                "Aer Data:", (unsigned char*)&CperInfo.section.pcie.aer_info,
                sizeof(aerCapabilityRegs));
            break;
        case CPER_PHYTIUM:
            printf("[CPER_PHYTIUM]:\n");
            printf("Type = %s,die_id = 0x%x,module_id = "
                   "%d,physical_address = 0x%" PRIx64 "\n",
                   get_cper_string(CperInfo.section.phytium.module_type,
                                   PHYTIUM_MODULE_TYPES, "Unknown"),
                   CperInfo.section.phytium.die_id,
                   CperInfo.section.phytium.module_id,
                   CperInfo.section.phytium.physical_address);
            printf("error code = 0x%02x,error_status = 0x%x\n",
                   CperInfo.section.phytium.error_code,
                   CperInfo.section.phytium.error_status);
            printf(
                "Misc[0-3]:\n0x%" PRIx64 "\n0x%" PRIx64 "\n0x%" PRIx64 "\n0x%" PRIx64 "\n",
                CperInfo.section.phytium.misc0, CperInfo.section.phytium.misc1,
                CperInfo.section.phytium.misc2, CperInfo.section.phytium.misc3);
            break;
        default:
            printf("[CPER_UNKNOWN SECTION TYPE]\n");
            break;
    }

    return CperInfo.header.section_count;
}

int main(int argc, char* argv[])
{
    if (argc < 3)
    {
        printHelp();
        return FAIL;
    }
    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--dump-memory-info") == 0 && i + 1 < argc)
        {
            unsigned char channelSize = (unsigned char)atoi(argv[++i]);
            if (channelSize > MAX_MEMORY_CHANNEL_SIZE)
            {
                printf("Invalid Channel Size,use default maximum:[%d]\n",
                       channelSize);
            }
            getAllMemoryChannelData(channelSize);
        }
        else if (strcmp(argv[i], "--dump-processor-info") == 0 && i + 1 < argc)
        {
            unsigned char die = (unsigned char)atoi(argv[++i]);
            if (die > MAX_DIE_SIZE)
            {
                die = MAX_DIE_SIZE;
                printf("Invalid Die Size,use default maximum:[%d]\n", die);
            }
            getAllProcessorDieData(die);
        }
        else if (strcmp(argv[i], "--dump-processor-nack-count") == 0 &&
                 i + 1 < argc)
        {
            unsigned char die = (unsigned char)atoi(argv[++i]);
            if (die > MAX_DIE_SIZE)
            {
                die = MAX_DIE_SIZE;
                printf("Invalid Die Size,use default maximum:[%d]\n", die);
            }
            getAllProcessorDieNackData(die);
        }
        else if (strcmp(argv[i], "--dump-pcie-info") == 0 && i + 1 < argc)
        {
            unsigned char die = (unsigned char)atoi(argv[++i]);
            if (die > MAX_DIE_SIZE)
            {
                die = MAX_DIE_SIZE;
                printf("Invalid Die Size,use default maximum:[%d]\n", die);
            }
            getAllPCIeRootData(die);
        }
        else if (strcmp(argv[i], "--clear-memory") == 0 && i + 2 < argc)
        {
            unsigned char channelId = (unsigned char)atoi(argv[++i]);
            unsigned char type = (unsigned char)atoi(argv[++i]);
            clearMemInfo(channelId, type);
        }
        else if (strcmp(argv[i], "--clear-processor") == 0 && i + 2 < argc)
        {
            unsigned char die = (unsigned char)atoi(argv[++i]);
            unsigned char type = (unsigned char)atoi(argv[++i]);
            clearProcessorCount(die, type);
        }
        else if (strcmp(argv[i], "--clear-pcie-info") == 0 && i + 2 < argc)
        {
            unsigned char die = (unsigned char)atoi(argv[++i]);
            unsigned char port = (unsigned char)atoi(argv[++i]);
            clearPCIeInfo(die, port);
        }
        else if (strcmp(argv[i], "--init-die-nack-count") == 0 && i + 1 < argc)
        {
            unsigned char ipmbChannel = (unsigned char)atoi(argv[++i]);
            if (initDieErrorCount(ipmbChannel))
            {
                printf("init Die Error Count Fail\n");
                return FAIL;
            }
        }
        else if (strcmp(argv[i], "--get-die-pcie-count") == 0 && i + 1 < argc)
        {
            unsigned char ipmbChannel = (unsigned char)atoi(argv[++i]);
            getDiePCIeNackCount(ipmbChannel);
        }
        else if (strcmp(argv[i], "--get-die-c2c-count") == 0 && i + 1 < argc)
        {
            unsigned char ipmbChannel = (unsigned char)atoi(argv[++i]);

            struct C2cCountInfo c2cCount;
            if (getC2cErrorCount(ipmbChannel, &c2cCount))
            {
                printf("Get Die C2C Error Count Fail\n");
                return FAIL;
            }
            printf("C2C P0 = %u, P1 = %u, P2 = %u, P3 = %u\n",
                   c2cCount.C2cPort0, c2cCount.C2cPort1, c2cCount.C2cPort2,
                   c2cCount.C2cPort3);
        }
        else if (strncmp(argv[i], "--parse-phytium-cper",
                         strlen("--parse-phytium-cper")) == 0 &&
                 i + 1 < argc)
        {
            if (strcmp(argv[i], "--parse-phytium-cper-tss") == 0)
            {
                set_host_processor_type(TSS_1S);
            }
            else if (strcmp(argv[i], "--parse-phytium-cper-ps23") == 0)
            {
                set_host_processor_type(PS23_16);
            }
            else
            {
                printHelp();
                return 0;
            }

            FILE* fpCper = fopen(argv[++i], "r");
            if (fpCper == NULL)
            {
                printf("Could not open provided CPER file %s.\n", argv[++i]);
                return -1;
            }
            parseCPER(fpCper, 0);
        }
        else
        {
            printHelp();
            return 0;
        }
    }
    return 0;
}
