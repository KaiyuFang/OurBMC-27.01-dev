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

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <json-c/json.h>
#include <libcper/base64.h>
#include <libcper/cper-parse.h>

#define MIN(v1, v2) (((v1) < (v2)) ? (v1) : (v2))

#define CPER_SEVERITY_TYPES_KEYS (uint32_t[]){0, 1, 2, 3}
#define CPER_SEVERITY_TYPES_VALUES                                             \
    (const char*[]){"Recoverable", "Fatal", "Corrected", "Informational"}

#define ARM_ERROR_TRANSACTION_TYPES_KEYS (uint32_t[]){0, 1, 2}
#define ARM_ERROR_TRANSACTION_TYPES_VALUES                                     \
    (const char*[]){"Instruction", "Data Access", "Generic"}
#define ARM_ERROR_INFO_ENTRY_INFO_TYPES_KEYS (uint32_t[]){0, 1, 2, 3}
#define ARM_ERROR_INFO_ENTRY_INFO_TYPES_VALUES                                 \
    (const char*[]){"Cache Error", "TLB Error", "Bus Error",                   \
                    "Micro-Architectural Error"}
#define ARM_CACHE_AND_BUS_OPERATION_TYPES_KEYS                                 \
    (uint32_t[]){0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10}
#define ARM_CACHE_AND_BUS_OPERATION_TYPES_VALUES                               \
    (const char*[]){"Generic Error", "Generic Read", "Generic Write",          \
                    "Data Read",     "Data Write",   "Instruction Fetch",      \
                    "Prefetch",      "Eviction",     "Snooping",               \
                    "Snooped",       "Management"}
#define ARM_TLB_OPERATION_TYPES_KEYS (uint32_t[]){0, 1, 2, 3, 4, 5, 6, 7, 8}
#define ARM_TLB_OPERATION_TYPES_VALUES                                         \
    (const char*[]){"Generic Error",                                           \
                    "Generic Read",                                            \
                    "Generic Write",                                           \
                    "Data Read",                                               \
                    "Data Write",                                              \
                    "Instruction Fetch",                                       \
                    "Prefetch",                                                \
                    "Local Management Operation",                              \
                    "External Management Operation"}

#define MEMORY_ERROR_TYPES_KEYS                                                \
    (uint32_t[]){0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15}
#define MEMORY_ERROR_TYPES_VALUES                                              \
    (const char*[]){"Unknown",                                                 \
                    "No Error",                                                \
                    "Single-bit ECC",                                          \
                    "Multi-bit ECC",                                           \
                    "Single-symbol ChipKill ECC",                              \
                    "Multi-symbol ChipKill ECC",                               \
                    "Master Abort",                                            \
                    "Target Abort",                                            \
                    "Parity Error",                                            \
                    "Watchdog Timeout",                                        \
                    "Invalid Address",                                         \
                    "Mirror Broken",                                           \
                    "Memory Sparing",                                          \
                    "Scrub Corrected Error",                                   \
                    "Scrub Uncorrected Error",                                 \
                    "Physical Memory Map-out Event"}

#define PCIE_ERROR_PORT_TYPES_KEYS (uint32_t[]){0, 1, 4, 5, 6, 7, 8, 9, 10}
#define PCIE_ERROR_PORT_TYPES_VALUES                                           \
    (const char*[]){"PCI Express End Point",                                   \
                    "Legacy PCI End Point Device",                             \
                    "Root Port",                                               \
                    "Upstream Switch Port",                                    \
                    "Downstream Switch Port",                                  \
                    "PCI Express to PCI/PCI-X Bridge",                         \
                    "PCI/PCI-X Bridge to PCI Express Bridge",                  \
                    "Root Complex Integrated Endpoint Device",                 \
                    "Root Complex Event Collector"}

#define PHYTIUM_MODULE_TYPES_KEYS (uint32_t[]){0, 1, 2, 3, 4, 5, 6, 7}
#define PHYTIUM_MODULE_TYPES_VALUES                                            \
    (const char*[]){"Processor", "L3C", "LSD",  "SMMU",                        \
                    "GIC",       "DDR", "PCIE", "C2C"}

const char* c_get_cper_string(uint32_t value, int len, uint32_t keys[],
                              const char* values[], const char* default_value)
{
    const char* name = default_value;
    for (int i = 0; i < len; i++)
    {
        if (keys[i] == value)
        {
            name = values[i];
            break;
        }
    }
    return name;
}

static processorType hostProcessorType = UNKNOWN_TYPE;

int set_host_processor_type(processorType type)
{
    switch (type)
    {
        case PS23_16:
        case PS23_32:
        case PS23_64:
        case TSS_1S:
        case TSS_2S:
        case TSS_4S:
            hostProcessorType = type;
            break;
        default:
            printf("The CoreId cannot be obtained for an unknown processor "
                   "type.\n");
            return -1;
    }

    return 0;
}

const char* get_cper_string(uint64_t value, int value_type,
                            const char* default_value)
{
    switch (value_type)
    {
        case CPER_SEVERITY_TYPES:
            return c_get_cper_string(value, 4, CPER_SEVERITY_TYPES_KEYS,
                                     CPER_SEVERITY_TYPES_VALUES, default_value);
        case ARM_ERROR_TRANSACTION_TYPES:
            return c_get_cper_string(value, 3, ARM_ERROR_TRANSACTION_TYPES_KEYS,
                                     ARM_ERROR_TRANSACTION_TYPES_VALUES,
                                     default_value);
        case ARM_ERROR_INFO_ENTRY_INFO_TYPES:
            return c_get_cper_string(
                value, 4, ARM_ERROR_INFO_ENTRY_INFO_TYPES_KEYS,
                ARM_ERROR_INFO_ENTRY_INFO_TYPES_VALUES, default_value);
        case ARM_CACHE_AND_BUS_OPERATION_TYPES:
            return c_get_cper_string(
                value, 11, ARM_CACHE_AND_BUS_OPERATION_TYPES_KEYS,
                ARM_CACHE_AND_BUS_OPERATION_TYPES_VALUES, default_value);
        case ARM_TLB_OPERATION_TYPES:
            return c_get_cper_string(value, 9, ARM_TLB_OPERATION_TYPES_KEYS,
                                     ARM_TLB_OPERATION_TYPES_VALUES,
                                     default_value);
        case MEMORY_ERROR_TYPES:
            return c_get_cper_string(value, 16, MEMORY_ERROR_TYPES_KEYS,
                                     MEMORY_ERROR_TYPES_VALUES, default_value);
        case PCIE_ERROR_PORT_TYPES:
            return c_get_cper_string(value, 10, PCIE_ERROR_PORT_TYPES_KEYS,
                                     PCIE_ERROR_PORT_TYPES_VALUES,
                                     default_value);
        case PHYTIUM_MODULE_TYPES:
            return c_get_cper_string(value, 8, PHYTIUM_MODULE_TYPES_KEYS,
                                     PHYTIUM_MODULE_TYPES_VALUES,
                                     default_value);
    }
    return default_value;
}

int get_processor_error_information(json_object* j_error_infos, uint16_t index,
                                    ErrorInfo* error_info)
{
    json_object* j_single_error_info =
        json_object_array_get_idx(j_error_infos, index);
    if (j_single_error_info == NULL)
    {
        printf("(LIB)error_infos[%d] does not exist.\n", index);
        return -1;
    }

    json_object* j_errorType =
        json_object_object_get(j_single_error_info, "errorType");
    if (j_errorType != NULL)
    {
        error_info->type =
            json_object_get_int(json_object_object_get(j_errorType, "value"));
        error_info->validation_bits |= ERROR_INFO_TYPE_VALID;
    }

    if (json_object_object_get(j_single_error_info, "errorInformation") != NULL)
    {
        json_object* j_error_information =
            json_object_object_get(j_single_error_info, "errorInformation");
        if (j_error_information == NULL)
        {
            printf("(LIB)error_infos[%d].errorInformation does not exist.\n",
                   index);
            return -1;
        }


        if (json_object_object_get(j_error_information, "transactionType") !=
            NULL)
        {
            error_info->transaction =
                json_object_get_int(json_object_object_get(
                    json_object_object_get(j_error_information,
                                           "transactionType"),
                    "value"));
            error_info->validation_bits |= ERROR_INFO_TRANSACTION_VALID;
        }

        if (json_object_object_get(j_error_information, "operation") != NULL)
        {
            error_info->operation = json_object_get_int(json_object_object_get(
                json_object_object_get(j_error_information, "operation"),
                "value"));
            error_info->validation_bits |= ERROR_INFO_OPERATION_VALID;
        }

        if (json_object_object_get(j_error_information, "corrected") != NULL)
        {
            error_info->corrected = json_object_get_boolean(
                json_object_object_get(j_error_information, "corrected"));
            error_info->validation_bits |= ERROR_INFO_CORRECTED_VALID;
        }
    }

    return 0;
}

int parse_cper_arm_processor(json_object* section, void* processor_section)
{
#define FIRST_ERROR_INFORMATION 0

    ArmProcessorSection* processor = (ArmProcessorSection*)processor_section;

    if (json_object_object_get(section, "mpidrEl1") != NULL)
    {
        uint64_t mpidrEl1 =
            json_object_get_uint64(json_object_object_get(section, "mpidrEl1"));
        processor->die_id = (mpidrEl1 >> 32) & 0xff;
        switch (hostProcessorType)
        {
            case PS23_16:
            case PS23_32:
            case PS23_64:
                processor->core_id = (mpidrEl1 >> 16) & 0xff;
                processor->validation_bits |= DIE_ID_VALID;
                break;
            case TSS_1S:
            case TSS_2S:
            case TSS_4S:
                processor->core_id =
                    ((mpidrEl1 >> 8) & 0xff) + (((mpidrEl1 >> 16) & 0xff) * 4);
                processor->validation_bits |= DIE_ID_VALID;
                break;
            default:
                printf("The CoreId cannot be obtained for an unknown processor "
                       "type.\n");
                break;
        }
    }

    processor->errinfo_count = (uint16_t)json_object_get_int(
        json_object_object_get(section, "errorInfoNum"));
    processor->validation_bits |= ERRORINFO_COUNT_VALID;

    json_object* errorInfos = json_object_object_get(section, "errorInfo");
    // get first errorInfo
    if (processor->errinfo_count != 0 &&
        !get_processor_error_information(errorInfos, FIRST_ERROR_INFORMATION,
                                         &processor->first_error_info))
    {
        processor->validation_bits |= FIRST_ERROR_INFO_VALID;
    }

    return 0;
}

int parse_cper_memory(json_object* section, void* memory_section)
{
    MemorySection* memory = (MemorySection*)memory_section;

    if (json_object_object_get(section, "memoryErrorType") != NULL)
    {
        memory->error_type = json_object_get_uint64(json_object_object_get(
            json_object_object_get(section, "memoryErrorType"), "value"));
        memory->validation_bits |= ERROR_TYPE_VALID;
    }

    if (json_object_object_get(section, "moduleSmbiosHandle") != NULL)
    {
        memory->module_smbios_handle = json_object_get_uint64(
            json_object_object_get(section, "moduleSmbiosHandle"));
        memory->validation_bits |= MODULE_SMBIOS_HANDLE_VALID;
    }

    if (json_object_object_get(section, "physicalAddress") != NULL)
    {
        memory->physical_address = json_object_get_uint64(
            json_object_object_get(section, "physicalAddress"));
        memory->validation_bits |= PHYSICAL_ADDRESS_VALID;
    }

    if (json_object_object_get(section, "node") != NULL)
    {
        memory->node_id = (uint8_t)json_object_get_uint64(
            json_object_object_get(section, "node"));
        memory->validation_bits |= NODE_VALID;
    }

    if (json_object_object_get(section, "card") != NULL)
    {
        memory->card_id = (uint8_t)json_object_get_uint64(
            json_object_object_get(section, "card"));
        memory->validation_bits |= CARD_VALID;
    }

    if (json_object_object_get(section, "rankNumber") != NULL)
    {
        memory->rank_number = (uint8_t)json_object_get_uint64(
            json_object_object_get(section, "rankNumber"));
        memory->validation_bits |= RANK_NUMBER_VALID;
    }

    return 0;
}

int parse_cper_pcie(json_object* section, void* pcie_section)
{
    PcieSection* pcie = (PcieSection*)pcie_section;

    if (json_object_object_get(section, "portType") != NULL)
    {
        pcie->port_type = json_object_get_uint64(json_object_object_get(
            json_object_object_get(section, "portType"), "value"));
        pcie->validation_bits |= PORT_TYPE_VALID;
    }

    if (json_object_object_get(section, "deviceID") != NULL)
    {
        pcie->device_info.die_id =
            (uint8_t)json_object_get_uint64(json_object_object_get(
                json_object_object_get(section, "deviceID"), "segmentNumber"));

        pcie->device_info.bus_number = (uint8_t)json_object_get_uint64(
            json_object_object_get(json_object_object_get(section, "deviceID"),
                                   "primaryOrDeviceBusNumber"));

        pcie->device_info.device_number =
            (uint8_t)json_object_get_uint64(json_object_object_get(
                json_object_object_get(section, "deviceID"), "deviceNumber"));

        pcie->device_info.function_number =
            (uint8_t)json_object_get_uint64(json_object_object_get(
                json_object_object_get(section, "deviceID"), "functionNumber"));

        pcie->device_info.vendor_id =
            (uint16_t)json_object_get_uint64(json_object_object_get(
                json_object_object_get(section, "deviceID"), "vendorID"));

        pcie->device_info.device_id =
            (uint16_t)json_object_get_uint64(json_object_object_get(
                json_object_object_get(section, "deviceID"), "deviceID"));

        pcie->device_info.slot_number =
            (uint16_t)json_object_get_uint64(json_object_object_get(
                json_object_object_get(section, "deviceID"), "slotNumber"));

        pcie->device_info.class_code =
            (uint16_t)json_object_get_uint64(json_object_object_get(
                json_object_object_get(section, "deviceID"), "classCode"));

        pcie->validation_bits |= DEVICE_INFO_VALID;
    }

    if (json_object_object_get(section, "aerInfo") != NULL)
    {
        json_object* aerInfo = json_object_object_get(
            json_object_object_get(section, "aerInfo"), "data");

        int aer_size = 0;
        uint8_t* decoded =
            base64_decode(json_object_get_string(aerInfo),
                          json_object_get_string_len(aerInfo), &aer_size);
        if (decoded != NULL)
        {
            size_t min_size = MIN((int)sizeof(aerCapabilityRegs), aer_size);
            memcpy((uint8_t*)&pcie->aer_info, decoded, min_size);
            free(decoded);
        }
        pcie->validation_bits |= AER_INFO_VALID;
    }
    return 0;
}

int parse_cper_phytium(json_object* section, void* phytium_section)
{
    PhytiumSection* phytium = (PhytiumSection*)phytium_section;

    phytium->module_type =
        (uint8_t)json_object_get_uint64(json_object_object_get(
            json_object_object_get(section, "Type"), "value"));

    phytium->error_code = (uint8_t)json_object_get_uint64(
        json_object_object_get(section, "Subtype"));

    uint16_t ID =
        (uint16_t)json_object_get_uint64(json_object_object_get(section, "ID"));
    phytium->die_id = ID >> 8;
    phytium->module_id = ID & 0xff;

    phytium->error_status = (uint32_t)json_object_get_uint64(
        json_object_object_get(section, "ErrorStatus"));
    phytium->physical_address = json_object_get_uint64(
        json_object_object_get(section, "PhysicalAddress"));

    phytium->misc0 =
        json_object_get_uint64(json_object_object_get(section, "Misc0"));
    phytium->misc1 =
        json_object_get_uint64(json_object_object_get(section, "Misc1"));
    phytium->misc2 =
        json_object_get_uint64(json_object_object_get(section, "Misc2"));
    phytium->misc3 =
        json_object_get_uint64(json_object_object_get(section, "Misc3"));
    return 0;
}

int parse_cper_section(json_object* ir, uint16_t section_index,
                       CperParseData* cper_info)
{
    static const SectionMap section_map[] = {
        {"ARM", CPER_ARM_PROCESSOR, "ArmProcessor", parse_cper_arm_processor},
        {"Platform Memory", CPER_MEMORY, "Memory", parse_cper_memory},
        {"PCIe", CPER_PCIE, "Pcie", parse_cper_pcie},
        {"Phytium", CPER_PHYTIUM, "Phytium", parse_cper_phytium}
    };

    json_object* header = json_object_object_get(ir, "header");
    if (json_object_object_get(header, "timestamp") != NULL)
    {
        const char* cper_timestamp_str =
            json_object_get_string(json_object_object_get(header, "timestamp"));

        // get timestamp_string
        strncpy(cper_info->header.timestamp_string, cper_timestamp_str,
                TIMESTAMP_STRING_SIZE);
    }

    json_object* section_descriptors =
        json_object_object_get(ir, "sectionDescriptors");

    json_object* sections = json_object_object_get(ir, "sections");

    cper_info->header.section_count =
        json_object_array_length(section_descriptors);
    if (section_index >= cper_info->header.section_count)
    {
        printf("section_index(%d) out of range(%d)\n", section_index,
               cper_info->header.section_count);
        return -INVALID_SECTION_INDEX;
    }

    json_object* sd =
        json_object_array_get_idx(section_descriptors, section_index);
    json_object* section = json_object_array_get_idx(sections, section_index);

    cper_info->header.severity = (uint8_t)json_object_get_int(
        json_object_object_get(json_object_object_get(sd, "severity"), "code"));

    const char* sectionType = json_object_get_string(json_object_object_get(
        json_object_object_get(sd, "sectionType"), "type"));

    for (size_t i = 0; i < sizeof(section_map)/sizeof(SectionMap); i++) {
        if (strcmp(sectionType, section_map[i].name) == 0) {
            cper_info->header.section_type = section_map[i].type;
            json_object *obj = json_object_object_get(section, section_map[i].json_key);
            if (obj == NULL)
                return -INVALID_CPER_DATA;
            section_map[i].parser(obj, &cper_info->section);
            return PARSE_SUCCESS;
        }
    }
    cper_info->header.section_type = CPER_UNKNOWN;
    return PARSE_SUCCESS;
}

int get_arm_processor_errorinfos(FILE* fp_cper, uint16_t section_index,
                                 ErrorInfo* error_infos,
                                 uint16_t error_infos_buf_count)
{
    if (error_infos == NULL || !error_infos_buf_count)
        return -WRONG_ARG;

    json_object* ir = cper_to_ir(fp_cper);
    if (ir == NULL)
        return -INVALID_CPER_DATA;

    json_object* section_descriptors =
        json_object_object_get(ir, "sectionDescriptors");

    json_object* sections = json_object_object_get(ir, "sections");

    int section_count = json_object_array_length(section_descriptors);
    if (section_index >= section_count)
    {
        printf("section_index(%d) out of range(%d)\n", section_index,
               section_count);
        return -INVALID_SECTION_INDEX;
    }

    json_object* sd =
        json_object_array_get_idx(section_descriptors, section_index);
    json_object* section = json_object_array_get_idx(sections, section_index);

    const char* sectionType = json_object_get_string(json_object_object_get(
        json_object_object_get(sd, "sectionType"), "type"));
    if (strcmp(sectionType, "ARM") != 0)
    {
        printf("[ERROR]:section_index(%d) is not a processor error type\n",
               section_index);
        json_object_put(ir);
        return -WRONG_ARG;
    }

    json_object* armProcessor = json_object_object_get(section, "ArmProcessor");
    if (armProcessor == NULL)
        return -INVALID_CPER_DATA;

    json_object* errorInfos = json_object_object_get(armProcessor, "errorInfo");
    int errorinfos_count = MIN(
        json_object_get_int(json_object_object_get(armProcessor, "errorInfoNum")),
        (int)json_object_array_length(errorInfos));

    uint16_t find_count = MIN(errorinfos_count, error_infos_buf_count);
    for (uint16_t i = 0; i < find_count; i++)
    {
        get_processor_error_information(errorInfos, i, &error_infos[i]);
    }

    json_object_put(ir);

    return find_count;
}

int parse_cper_event(FILE* fp_cper, CperParseData* cper_info,
                     uint16_t section_index)
{
    if (cper_info == NULL)
        return -WRONG_ARG;

    json_object* ir = cper_to_ir(fp_cper);
    if (ir == NULL)
        return -INVALID_CPER_DATA;

    // clear buf
    memset((uint8_t*)cper_info, 0, sizeof(CperParseData));

    int ret = parse_cper_section(ir, section_index, cper_info);

    json_object_put(ir);

    return ret;
}
