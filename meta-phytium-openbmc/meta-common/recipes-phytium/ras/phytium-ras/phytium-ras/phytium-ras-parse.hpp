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

#include <cstdint>
#include <iostream>
#include <map>
#include <numeric>
#include <optional>
#include <typeinfo>
#include <variant>
#include <vector>

extern "C"
{
#include "phytium-ras-parse.h"
}

// replay counts occurred on the C2C or PCIe bus.
// dict[uint16,uint64]:
//     CPU Number and Port Number
//        [15:8]: CPU Number - CPU on which the PCIE bus belongs
//        [7:0]: PortID - C2C or PCIe port Number
//     Count - C2C or PCIe link Nack counts.
using CountType = std::map<uint16_t, uint64_t>;

// An array of Physical Address,
// correctable or uncorrectable events Count tuples where:
// dict[uint16,struct[uint64,uint64]]:
//     Channel - Memory Channel Number
//     Physical Address - Correctable physical address
//     Count - Number of current address errors
using CeUeAddressType = std::map<uint16_t, std::tuple<uint64_t, uint64_t>>;

// Correctable or Uncorrectable error count statistics:
// dict[uint16,uint64]:
//     Var1: CPU Number or Memory Channel Number
//     Var2: Count of Correctable or Uncorrectable events detected.
using CeUeCountType = std::map<uint16_t, uint64_t>;

// Error data of pcie root
// dict[uint16,dict[uint16,array[byte]]]:
//     Var1: Die Number:
//     Var2: PortID - PCIe port Number
//     Var3: - struct PCIeErrorInfo
using PCIeRootInfoType =
    std::map<uint16_t, std::map<uint16_t, std::vector<uint8_t>>>;

using rasValue = std::variant<CeUeAddressType, CountType, PCIeRootInfoType>;
using IpmbMethodType =
    std::tuple<int, uint8_t, uint8_t, uint8_t, uint8_t, std::vector<uint8_t>>;

#define IPMI_OEM_NETFN 0x30

enum oemIpmiCmd : uint8_t
{
    IPMI_GET_ERROR_COUNT_CMD = 0xfe,     // IPMI GetErrorCountCmd
    IPMI_CLEAR_MODULE_COUNT_CMD = 0xfd,  // IPMI ClearModuleCountCmd
    IPMI_INIT_DIE_COUNT_CMD = 0xfc,      // IPMI InitDieCountCmd
    IPMI_GET_C2C_ERROR_COUNT_CMD = 0xfb, // IPMI GetC2cErrorCountCmd
};

enum sensorType : uint8_t
{
    PROCESSOR,
    MEMORY,
    PCIE,
};

enum ipmbRespIndex : uint8_t
{
    IPMB_BRIDGED_RET = 0,
    IPMI_COMPLETION_CODE = 4,
    IPMI_DATA = 5,
};

enum Group8Type : uint16_t
{
    ALMP_REPLICATION = 0x0800,
    UNEXPECTED_ALMP = 0x0801,
    RETRY_REACHED = 0x0802,
};

enum Group07Type : uint16_t
{
    // GROUP 0
    EBUF_OVERFLOW = 0x0000,
    EBUF_UNDERRUN = 0x0001,
    DECODE_ERROR = 0x0002,
    RUNNING_DISPARITY = 0x0003,
    SKP_OS_PARITY = 0x0004,
    SYNC_HEADER = 0x0005,
    RX_VALID_DEASSERTION = 0x0006,
    CTL_SKP_OS_PARITY = 0x0007,
    ST1_RETIMER_PARITY = 0x0008,
    ST2_RETIMER_PARITY = 0x0009,
    MARGIN_CRC_PARITY = 0x000A,

    // GROUP 1
    DETECT_EI_INFER = 0x0105,
    RECEIVER_ERROR = 0x0106,
    RX_RECOVERY_REQUEST = 0x0107,
    N_FTS_TIMEOUT = 0x0108,
    FRAMING_ERROR = 0x0109,
    DESKEW_ERROR = 0x010A,
    RECEIVER_EIOS = 0x010B,
    FRAME_ERROR_IN_L0 = 0x010C,
    DESKEW_UNCOMPLETED = 0x010D,

    // GROUP 2
    BAD_TLP = 0x0200,
    L_CRC_ERROR = 0x0201,
    BAD_DLLP = 0x0202,
    REPLAY_NUMBER_ROLLOVER = 0x0203,
    REPLAY_TIMEOUT = 0x0204,
    RX_NACK_DLLP = 0x0205,
    TX_NACK_DLLP = 0x0206,
    RETRY_TLP = 0x0207,

    // GROUP 3
    FC_TIMEOUT = 0x0300,
    POISONED_TLP = 0x0301,
    ECRC_ERROR = 0x0302,
    UNSUPPORTED_REQUEST = 0x0303,
    COMPLETER_ABORT = 0x0304,
    COMPLETION_TIMEOUT = 0x0305,

    // GROUP 4
    EBUF_SKP_ADD = 0x0400,
    EBUF_SKP_DEL = 0x0401,

    // GROUP 5
    L0_TO_RECOVERY = 0x0500,
    L1_TO_RECOVERY = 0x0501,
    TX_L0S = 0x0502,
    RX_L0S = 0x0503,
    ASPM_L1_REJECT = 0x0504,
    L1_ENTRY = 0x0505,
    L1_CPM = 0x0506,
    L1_1_ENTRY = 0x0507,
    L1_2_ENTRY = 0x0508,
    L1_SHORT_DURATION = 0x0509,
    L1_2_ABORT = 0x050A,
    L2_ENTRY = 0x050B,
    SPEED_CHANGE = 0x050C,
    LINK_WIDTH_CHANGE = 0x050D,

    // GROUP 6
    TX_ACK_DLLP = 0x0600,
    TX_UPDATE_FC_DLLP = 0x0601,
    RX_ACK_DLLP = 0x0602,
    RX_UPDATE_FC_DLLP = 0x0603,
    RX_NULLIFIED_TLP = 0x0604,
    TX_NULLIFIED_TLP = 0x0605,
    RX_DUPLICATE_TLP = 0x0606,

    // GROUP 7
    TX_MEMORY_WRITE = 0x0700,
    TX_MEMORY_READ = 0x0701,
    TX_CONFIGURATION_WRITE = 0x0702,
    TX_CONFIGURATION_READ = 0x0703,
    TX_IO_WRITE = 0x0704,
    TX_IO_READ = 0x0705,
    TX_COMPLETION_WITHOUT_DATA = 0x0706,
    TX_COMPLETION_W_DATA = 0x0707,
    TX_MESSAGE_TLP = 0x0708,
    TX_ATOMIC = 0x0709,
    TX_TLP_WITH_PREFIX = 0x070A,
    RX_MEMORY_WRITE = 0x070B,
    RX_MEMORY_READ = 0x070C,
    RX_IO_WRITE = 0x070F,
    RX_IO_READ = 0x0710,
    RX_COMPLETION_WITHOUT_DATA = 0x0711,
    RX_COMPLETION_W_DATA = 0x0712,
    RX_MESSAGE_TLP = 0x0713,
    RX_ATOMIC = 0x0714,
    RX_TLP_WITH_PREFIX = 0x0715,
    TX_CCIX_TLP = 0x0716,
    RX_CCIX_TLP = 0x0717,
    TX_DEFERRABLE_MEMORY_WRITE_TLP = 0x0718,
    RX_DEFERRABLE_MEMORY_WRITE_TLP = 0x0719,

};

enum operationType : uint8_t
{
    GET_VALUE = 0,
    SET_VALUE,
    CLEAR_VALUE,
    CLEAR_ALL,
};

enum PCIeOperationType : uint8_t
{
    GET_PCIE = 0,
    CLEAR_DIE,
    CLEAR_PORT,
    CLEAR_ALL_DIE,
};
