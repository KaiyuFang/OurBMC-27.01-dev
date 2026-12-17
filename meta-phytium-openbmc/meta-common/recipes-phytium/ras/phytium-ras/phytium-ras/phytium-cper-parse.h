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

#ifndef _PHYTIUM_CPER_PARSE_H
#define _PHYTIUM_CPER_PARSE_H

#include <stdint.h>
#include <stdio.h>

#include <json-c/json.h>

typedef enum processorType
{
    PS23_16 = 1,
    PS23_32 = 2,
    PS23_64 = 4,
    TSS_1S,
    TSS_2S,
    TSS_4S,
    UNKNOWN_TYPE = 0xff,
} processorType;

enum ParseString
{
    CPER_SEVERITY_TYPES = 0,
    ARM_ERROR_TRANSACTION_TYPES,
    ARM_ERROR_INFO_ENTRY_INFO_TYPES,
    ARM_CACHE_AND_BUS_OPERATION_TYPES,
    ARM_TLB_OPERATION_TYPES,
    MEMORY_ERROR_TYPES,
    PCIE_ERROR_PORT_TYPES,
    PHYTIUM_MODULE_TYPES,
};

enum returnParseResults
{
    PARSE_SUCCESS = 0,
    INVALID_CPER_DATA = 1,
    INVALID_SECTION_INDEX = 2,
    WRONG_ARG = 3,
};

// Common
#define TIMESTAMP_STRING_SIZE 32
#define BIT(x) (1 << (x))

typedef enum
{
    CPER_ARM_PROCESSOR,
    CPER_MEMORY,
    CPER_PCIE,
    CPER_PHYTIUM,
    CPER_UNKNOWN = 0xffff,
} SectionType;

typedef struct oem_header
{
    uint16_t section_count;
    uint8_t severity;
    SectionType section_type;
    char timestamp_string[TIMESTAMP_STRING_SIZE];
} OemHeader;

// ARM Processor Section
#define ERROR_INFO_TYPE_VALID BIT(0)
#define ERROR_INFO_TRANSACTION_VALID BIT(1)
#define ERROR_INFO_OPERATION_VALID BIT(2)
#define ERROR_INFO_CORRECTED_VALID BIT(3)

typedef struct error_info
{
    uint8_t validation_bits;
    uint8_t type;
    uint8_t transaction;
    uint8_t operation;
    uint8_t corrected;
} ErrorInfo;

#define DIE_ID_VALID BIT(0)
#define ERRORINFO_COUNT_VALID BIT(1)
#define FIRST_ERROR_INFO_VALID BIT(2)

typedef struct arm_processor_section
{
    uint8_t validation_bits;
    uint8_t die_id;
    uint8_t core_id;
    uint16_t errinfo_count;
    ErrorInfo first_error_info;
} ArmProcessorSection;

// Memory Section
#define ERROR_TYPE_VALID BIT(0)
#define MODULE_SMBIOS_HANDLE_VALID BIT(1)
#define PHYSICAL_ADDRESS_VALID BIT(2)
#define NODE_VALID BIT(3)
#define CARD_VALID BIT(4)
#define RANK_NUMBER_VALID BIT(5)

typedef struct memory_section
{
    uint8_t validation_bits;
    uint8_t error_type;
    uint16_t module_smbios_handle;
    uint64_t physical_address;
    uint8_t node_id;
    uint8_t card_id;
    uint8_t rank_number;
} MemorySection;

// PCIe Section
#define PORT_TYPE_VALID BIT(0)
#define DEVICE_INFO_VALID BIT(1)
#define AER_INFO_VALID BIT(2)

typedef struct aer_capability_regs
{
    uint32_t header;
    uint32_t uncor_status;
    uint32_t uncor_mask;
    uint32_t uncor_severity;
    uint32_t cor_status;
    uint32_t cor_mask;
    uint32_t cap_control;
    uint32_t dw0;
    uint32_t dw1;
    uint32_t dw2;
    uint32_t dw3;
    uint32_t root_command;
    uint32_t root_status;
    uint16_t cor_errsource;
    uint16_t uncor_err_source;
} aerCapabilityRegs;

typedef struct pcie_device_info
{
    uint8_t die_id;
    uint8_t bus_number;
    uint8_t device_number;
    uint8_t function_number;
    uint16_t class_code;
    uint16_t vendor_id;
    uint16_t device_id;
    uint16_t slot_number;
} pcieDeviceInfo;

typedef struct pcie_section
{
    uint8_t validation_bits;
    uint8_t port_type;
    pcieDeviceInfo device_info;
    aerCapabilityRegs aer_info;
} PcieSection;

// Phytium Section
enum moduleType
{
    PHYTIUM_PROCESSOR_MODULE = 0,
    PHYTIUM_L3C_MODULE,
    PHYTIUM_LSD_MODULE,
    PHYTIUM_SMMU_MODULE,
    PHYTIUM_GIC_MODULE,
    PHYTIUM_DDR_MODULE,
    PHYTIUM_PCIE_MODULE,
    PHYTIUM_C2C_MODULE,
    PHYTIUM_NOC_MODULE,
    PHYTIUM_ISS_MODULE,
};

typedef struct phytium_section
{
    uint8_t module_type;
    uint8_t error_code;
    uint8_t die_id;
    uint8_t module_id;
    uint32_t error_status;
    uint64_t physical_address;
    uint64_t misc0;
    uint64_t misc1;
    uint64_t misc2;
    uint64_t misc3;
} PhytiumSection;

typedef struct CPER_Parse_Data
{
    OemHeader header;
    union
    {
        ArmProcessorSection processor;
        MemorySection memory;
        PcieSection pcie;
        PhytiumSection phytium;
    } section;
} CperParseData;

typedef int (*SectionParser)(json_object*, void*);
typedef struct {
    const char *name;
    SectionType type;
    const char *json_key;
    SectionParser parser;
} SectionMap;

/*
 * @func Get error information for CPER ARM processor type
 *
 * @param[in] fpCper - FILE* handle of CPER's raw data
 * @param[in] section_index - Parse the section index of the CPER file
 * @param[out] ErrorInfos - An array of error information
 * @param[in] buf_count - Buffer for writing Error Count (guaranteed to
 *  be large enough)
 * @return
 *  If successful, the number of error messages returned,
 *  and failure returns:
 * -1 : Invalid CPER data
 * -2 : section_index Out of range
 * -3 : Input parameter is incorrect
 */
int get_arm_processor_errorinfos(FILE* fp_cper, uint16_t section_index,
                                 ErrorInfo* error_infos,
                                 uint16_t error_infos_buf_count);

/*
 * @func Parse phytium processor platform CPER events
 *
 * @param[in] fpCper - FILE* handle of CPER's raw data
 * @param[out] CperInfo - The parsed CPER data structure
 * @param[in] section_index - Parse the section index of the CPER file
 * @return
 *  If successful, the number of error messages returned,
 *  and failure returns:
 * -1 : Invalid CPER data
 * -2 : section_index Out of range
 * -3 : Input parameter is incorrect
 */
int parse_cper_event(FILE* fp_cper, CperParseData* cper_info,
                     uint16_t section_index);

/*
 * @func Converts the given 64 bit bitfield to string
 *
 * @param[in] value - The value of the conversion
 * @param[in] value_type - The key of the parsed value
 * @param[in] default_value - The string returned by the match failure
 * @return
 * If successful, the string corresponding to the value is returned
 *  and Failure returns default_value.
 */
const char* get_cper_string(uint64_t value, int value_type,
                            const char* default_value);

/*
 * @func Set Host Processor Type
 *
 * @param[in] processorType - Host Processor Type
 * @return
 *  If successful, the return 0,
 *  and failure returns:
 * -1 : Invalid Processor Type
 */
int set_host_processor_type(processorType type);

#endif
