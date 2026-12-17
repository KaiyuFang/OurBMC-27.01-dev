/*
 * Copyright (c) 2024-2026, Phytium Technology Co., Ltd.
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

#include "phytium-ras-monitor.hpp"

#include "phytium-ras-statistics.hpp"

#include <fmt/format.h>

#include <boost/asio/io_context.hpp>
#include <phosphor-logging/elog-errors.hpp>
#include <phosphor-logging/elog.hpp>
#include <phosphor-logging/log.hpp>
#include <sdbusplus/asio/connection.hpp>
#include <sdbusplus/asio/sd_event.hpp>

#include <chrono>
#include <filesystem>
#include <string>

extern "C"
{
#include <inttypes.h>
#include <libcper/cper-parse.h>
#include <phytium-cper-parse.h>
}

namespace fs = std::filesystem;

extern const std::map<uint8_t, std::string> rasSeverityMap{
    {RECOVERABLE, "Recoverable"},
    {FATAL, "Fatal"},
    {CORRECTED, "Corrected"},
    {INFORMATIONAL, "Informational"}};

extern const std::map<uint8_t, std::string> redfishSeverityMap{
    {RECOVERABLE, "Warning"},
    {FATAL, "Critical"},
    {CORRECTED, "OK"},
    {INFORMATIONAL, "OK"}};

extern const std::map<uint8_t, uint8_t> ipmiSelSeverityMap{
    {RECOVERABLE, 1},    // transition to Non-Critical from OK
    {FATAL, 6},          // transition to Non-recoverable
    {CORRECTED, 0},      // transition to OK
    {INFORMATIONAL, 8}}; // Informational

processorType hostProcessorType = UNKNOWN_TYPE;

// The reserved memory size for each Die of the ps23 is 16TB
#define DIE_MEMORY_SIZE (16ULL * 1024 * 1024 * 1024 * 1024) // 16TB
// The ps23 has 2 memory channels per Die
const uint8_t ps23MemChannelCount = 2;
// The tss has 8 memory channels per Die (Socket)
const uint8_t tssMemChannelCount = 8;

uint8_t dieMemoryCount = ps23MemChannelCount;

// dieMemoryInfoMap:
//  cpu type ->   channel id  -> dimm id -> SMBIOS
// |---cpu---|--hm-controller--|---pin---|--memory--|
// Note:
// These parameters are used to identify memory channels and
// DIMMs by their physical memory addresses.
// The memory channel is the CPU memory controller (HM),
// dimm id is the CPU Memory Pin Name.
// The UEFI default SMBIOS configuration is as follows (SMBIOS = Dimm ID).
// The SMBIOS can be customized by a vendor. If so, the BMC may also need
// to add the mapping between the Dimm ID and SMBIOS.
const std::map<uint8_t, uint8_t> ps23tx16MemoryInfoMap{{CH0, DIMM1},
                                                       {CH1, DIMM0}};

const std::map<uint8_t, uint8_t> ps23tx32MemoryInfoMap{
    {CH0, DIMM0}, {CH1, DIMM1}, {CH2, DIMM2}, {CH3, DIMM3}};

const std::map<uint8_t, uint8_t> ps23tx64MemoryInfoMap{
    {CH0, DIMM1}, {CH1, DIMM0}, {CH2, DIMM6}, {CH3, DIMM7},
    {CH4, DIMM2}, {CH5, DIMM3}, {CH6, DIMM5}, {CH7, DIMM4}};

const std::map<uint8_t, uint8_t> tssMemoryInfoMap{
    {CH0, DIMM0}, {CH1, DIMM1}, {CH2, DIMM2}, {CH3, DIMM3},
    {CH4, DIMM4}, {CH5, DIMM5}, {CH6, DIMM6}, {CH7, DIMM7}};

// If the Host BIOS cannot send the SMBIOS and CPU version,
// select the CPU type of the host. (ps23-64 is used by default)
const std::map<uint8_t, uint8_t>* dieMemoryInfoMap = &ps23tx64MemoryInfoMap;

bool isHexSame(const uint8_t* compare1, const uint8_t* compare2,
               size_t compareLen)
{
    for (size_t i = 0; i < compareLen; ++i)
    {
        if (compare1[i] != compare2[i])
        {
            return false;
        }
    }
    return true;
}

const char* aerCorrectableErrorString[] = {
    "[RxErr] ", /* Bit Position 0 */
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    "[BadTLP] ",   /* Bit Position 6 */
    "[BadDLLP] ",  /* Bit Position 7 */
    "[Rollover] ", /* Bit Position 8 */
    NULL,
    NULL,
    NULL,
    "[Timeout] ",     /* Bit Position 12 */
    "[NonFatalErr] ", /* Bit Position 13 */
    "[CorrIntErr] ",  /* Bit Position 14 */
    "[HeaderOF] ",    /* Bit Position 15 */
};

const char* aerUncorrectableErrorString[] = {
    "[Undefined] ", /* Bit Position 0 */
    NULL,
    NULL,
    NULL,
    "[DLP] ",  /* Bit Position 4 */
    "[SDES] ", /* Bit Position 5 */
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    "[TLP] ",              /* Bit Position 12 */
    "[FCP] ",              /* Bit Position 13 */
    "[CmpltTO] ",          /* Bit Position 14 */
    "[CmpltAbrt] ",        /* Bit Position 15 */
    "[UnxCmplt] ",         /* Bit Position 16 */
    "[RxOF] ",             /* Bit Position 17 */
    "[MalfTLP] ",          /* Bit Position 18 */
    "[ECRC] ",             /* Bit Position 19 */
    "[UnsupReq] ",         /* Bit Position 20 */
    "[ACSViol] ",          /* Bit Position 21 */
    "[UncorrIntErr] ",     /* Bit Position 22 */
    "[BlockedTLP] ",       /* Bit Position 23 */
    "[AtomicOpBlocked] ",  /* Bit Position 24 */
    "[TLPBlockedErr] ",    /* Bit Position 25 */
    "[PoisonTLPBlocked] ", /* Bit Position 26 */
};

const char* getAerErrorTypeString(uint8_t severity, uint32_t status)
{
    const char** strings;
    bool haveRsvdZ = false;
    static char strAer[256];
    char strRsvdZ[64] = "[ReservedAndZeroBits:";
    size_t pos = 0;
    memset(strAer, 0, sizeof(strAer));
    int stringsSize;

    if (severity == CORRECTED)
    {
        strings = aerCorrectableErrorString;
        stringsSize = sizeof(aerCorrectableErrorString) /
                      sizeof(aerCorrectableErrorString[0]);
    }
    else
    {
        strings = aerUncorrectableErrorString;
        stringsSize = sizeof(aerUncorrectableErrorString) /
                      sizeof(aerUncorrectableErrorString[0]);
    }

    for (int i = 0; i < stringsSize; i++)
    {
        if ((status >> i) & 0x1)
        {
            if (strings[i] == nullptr)
            {
                char tmp[8];
                sprintf(tmp, "%d,", i);
                strncat(strRsvdZ, tmp, sizeof(strRsvdZ) - 1);
                haveRsvdZ = true;
                continue;
            }

            pos += strlen(strings[i]);
            if (pos > sizeof(strAer))
            {
                return strAer;
            }
            strncat(strAer, strings[i], sizeof(strAer) - 1);
        }
    }

    if (haveRsvdZ)
    {
        // Replace ',' at the end of the string with ']'
        strRsvdZ[strlen(strRsvdZ) - 1] = ']';
        if (pos + strlen(strRsvdZ) < sizeof(strAer))
        {
            strncat(strAer, strRsvdZ, sizeof(strAer) - 1);
        }
    }

    if (strlen(strAer) == 0)
    {
        strcpy(strAer, "No Error");
    }
    return strAer;
}

uint8_t get_cha_select_val(uint64_t check_addr, uint8_t cha_num)
{
    uint8_t cha_select_val = 0;
    uint8_t cha_select[4] = {0};
    uint16_t i;

    if (cha_num == 16)
    {
        for (i = 6; i < 48; i += 4)
        {
            cha_select[0] ^= (check_addr >> (i + 0)) & 0x1;
            cha_select[1] ^= (check_addr >> (i + 1)) & 0x1;
            cha_select[2] ^= (check_addr >> (i + 2)) & 0x1;
            cha_select[3] ^= (check_addr >> (i + 3)) & 0x1;
        }
        cha_select_val = cha_select[3] * 8 + cha_select[2] * 4 +
                         cha_select[1] * 2 + cha_select[0];
    }
    else if (cha_num == 8)
    {
        for (i = 6; i < 48; i += 3)
        {
            cha_select[0] ^= (check_addr >> (i + 0)) & 0x1;
            cha_select[1] ^= (check_addr >> (i + 1)) & 0x1;
            cha_select[2] ^= (check_addr >> (i + 2)) & 0x1;
        }
        cha_select_val = cha_select[2] * 4 + cha_select[1] * 2 + cha_select[0];
    }
    return cha_select_val;
}

uint64_t sysaddr_check_ch(uint64_t sys_addr, uint8_t lmu_cfg_channel,
                          uint8_t dram_type)
{
    uint8_t hnf_num = 16;
    uint8_t snf_num = 2;
    uint8_t cal_mode = 1;
    uint8_t die_id = static_cast<uint8_t>(sys_addr / DIE_MEMORY_SIZE);
    uint8_t die_in_lmu;
    uint8_t cha_select_val;
    uint8_t snf_select_val;
    uint8_t ch_subch_val; // bit[0] = ddr5 sub ch. bit[1] = ch id(hm)

    die_in_lmu = (lmu_cfg_channel >> (die_id * 2)) & 0x3;
    if (die_in_lmu == 0x0)
    {
        std::cerr << "Error sys_addr,die drr is non-existent." << std::endl;
        return 0;
    }

    if (dram_type == SM_DDR5 || dram_type == SM_LPDDR5)
    {
        hnf_num = 16;
        if (die_in_lmu != 0x3)
            snf_num = 2;
        else
            snf_num = 4;
    }
    else
    {
        if (die_in_lmu != 0x3)
        {
            hnf_num = 8;
            snf_num = 1;
        }
        else
        {
            hnf_num = 16;
            snf_num = 2;
        }
    }

    cha_select_val = get_cha_select_val(sys_addr, hnf_num);

    if (snf_num == 1)
    {
        ch_subch_val = (die_id << 2) + ((die_in_lmu - 1) << 1);
    }
    else if (snf_num == 2)
    {
        snf_select_val = (cha_select_val >> (3 - cal_mode)) & 0x1;
        if (dram_type == SM_DDR5 || dram_type == SM_LPDDR5)
        {
            ch_subch_val =
                (die_id << 2) + ((die_in_lmu - 1) << 1) + snf_select_val;
        }
        else
        {
            ch_subch_val = (die_id << 2) + (snf_select_val << 1);
        }
    }
    else
    {
        snf_select_val = (cha_select_val >> (2 - cal_mode)) & 0x3;
        ch_subch_val = (die_id << 2) + snf_select_val;
    }

    std::cout << fmt::format("sys_addr = 0x{:x},dram_type = {},chan = {}",
                             sys_addr, dram_type, ch_subch_val)
                     .c_str()
              << std::endl;

    return (ch_subch_val >> 1);
}

static uint8_t memoryTotalNumber = 0;
static struct OemMemoryInfo oemMemoryInfoMap[MemoryBufCount];
static size_t mdrSMBIOSSize = 0;

static inline uint8_t* smbiosNextPtr(uint8_t* smbiosDataIn)
{
    if (smbiosDataIn == nullptr)
    {
        return nullptr;
    }
    uint8_t* smbiosData = smbiosDataIn + *(smbiosDataIn + 1);
    size_t len = 0;
    while ((*smbiosData | *(smbiosData + 1)) != 0)
    {
        smbiosData++;
        len++;
        if (len >= mdrSMBIOSSize) // To avoid endless loop
        {
            return nullptr;
        }
    }
    return smbiosData + separateLen;
}

static inline uint8_t* getSMBIOSTypePtr(uint8_t* smbiosDataIn, uint8_t typeId,
                                        size_t size = 0)
{
    if (smbiosDataIn == nullptr)
    {
        return nullptr;
    }
    char* smbiosData = reinterpret_cast<char*>(smbiosDataIn);
    while ((*smbiosData != '\0') || (*(smbiosData + 1) != '\0'))
    {
        uint32_t len = *(smbiosData + 1);
        if (*smbiosData != typeId)
        {
            smbiosData += len;
            while ((*smbiosData != '\0') || (*(smbiosData + 1) != '\0'))
            {
                smbiosData++;
                len++;
                if (len >= mdrSMBIOSSize) // To avoid endless loop
                {
                    return nullptr;
                }
            }
            smbiosData += separateLen;
            continue;
        }
        if (len < size)
        {
            std::cerr << "Record size mismatch!" << std::endl;
            return nullptr;
        }
        return reinterpret_cast<uint8_t*>(smbiosData);
    }
    return nullptr;
}

static int positionToString(uint8_t positionNum, char* result,
                            uint8_t structLen, uint8_t* dataIn)
{
    if (dataIn == nullptr)
    {
        return -1;
    }
    uint16_t limit = mdrSMBIOSSize; // set a limit to avoid endless loop

    char* target = reinterpret_cast<char*>(dataIn + structLen);
    for (uint8_t index = 1; index < positionNum; index++)
    {
        for (; *target != '\0'; target++)
        {
            limit--;
            // When target = dataIn + structLen + limit,
            // following target++ will be nullptr
            if (limit < 1 || target == nullptr)
            {
                return -1;
            }
        }
        target++;
        if (target == nullptr || *target == '\0')
        {
            return -1; // 0x00 0x00 means end of the entry.
        }
    }
    strncpy(result, target, deviceLocatorBufSize);
    return 0;
}

// Sorted according to the value of smbios handle
int sortOemMemoryInfoMap()
{
    int i, j;

    if (memoryTotalNumber <= 1)
    {
        return 0;
    }

    for (i = 1; i < memoryTotalNumber; i++)
    {
        for (j = 0; j < memoryTotalNumber - i; j++)
        {
            if (oemMemoryInfoMap[j].handle > oemMemoryInfoMap[j + 1].handle)
            {
                struct OemMemoryInfo tmpInfo = oemMemoryInfoMap[j];
                oemMemoryInfoMap[j] = oemMemoryInfoMap[j + 1];
                oemMemoryInfoMap[j + 1] = tmpInfo;
            }
        }
    }

    // Note:
    // Motherboard Manufacturer Design:
    // SMBIOS handle value from low to high is the memory channel number.
    for (int i = 0; i < memoryTotalNumber; i++)
    {
        oemMemoryInfoMap[i].channel = i;
    }
    return 0;
}

bool isModifyFile(FILE* smbiosFile)
{
    static long int oldModifyTime = 0;
    struct stat fileStat;

    int fd = fileno(smbiosFile);
    fstat(fd, &fileStat);

    if (fileStat.st_mtime != oldModifyTime)
    {
        oldModifyTime = fileStat.st_mtime;
        return true;
    }
    return false;
}

int syncOemMemoryInfoBySMBIOS(bool checkFileModify)
{
    FILE* smbiosFile = fopen(SMBIOS_FILE_PATH, "r");
    if (smbiosFile == nullptr)
    {
        std::cerr << "Could not open provided smbios file " << SMBIOS_FILE_PATH
                  << ", file handle returned null." << std::endl;
        return -1;
    }

    if (checkFileModify && !isModifyFile(smbiosFile))
    {
        return memoryTotalNumber;
    }

    fseek(smbiosFile, 0, SEEK_END);
    mdrSMBIOSSize = ftell(smbiosFile);
    fseek(smbiosFile, 0, SEEK_SET);

    uint8_t* storage = (uint8_t*)malloc(mdrSMBIOSSize);
    if (!storage)
    {
        return -1;
    }
    int size = fread(storage, 1, mdrSMBIOSSize, smbiosFile);
    fclose(smbiosFile);
    if (size < 0)
    {
        free(storage);
        return -1;
    }

    // Note:
    // If your SMBIOS file is raw data,
    // there is no need to increase the MDRSMBIOSHeader offset.
    uint8_t* dataIn = storage + sizeof(struct MDRSMBIOSHeader);
    uint8_t index = 0;
    do
    {
        dataIn = getSMBIOSTypePtr(dataIn, memoryDeviceType);
        if (dataIn == nullptr || index >= MemoryBufCount)
        {
            break;
        }

        auto memoryInfo = reinterpret_cast<MemoryInfo*>(dataIn);
        oemMemoryInfoMap[index].handle = memoryInfo->handle;
        oemMemoryInfoMap[index].memoryType = memoryInfo->memoryType;
        int ret = positionToString(memoryInfo->deviceLocator,
                                   oemMemoryInfoMap[index].deviceLocator,
                                   memoryInfo->length, dataIn);
        if (ret < 0)
        {
            strcpy(oemMemoryInfoMap[index].deviceLocator, "DIMM X");
        }

        if (memoryInfo->size == 0x7fff)
        {
            oemMemoryInfoMap[index].memorySize =
                memoryInfo->extendedSize * 1024;
        }
        else
        {
            oemMemoryInfoMap[index].memorySize = memoryInfo->size & 0x7fff;
            if (0 == (size & 0x8000))
            {
                oemMemoryInfoMap[index].memorySize *= 1024;
            }
        }

        ++index;

    } while ((dataIn = smbiosNextPtr(dataIn)) != nullptr);

    free(storage);

    memoryTotalNumber = index;
    sortOemMemoryInfoMap();

    for (int i = 0; i < memoryTotalNumber; i++)
    {
        std::cout << fmt::format("[{}]:channel = {},handle = 0x{:x},Size = {} "
                                 "KB,dimmName = {}",
                                 i, oemMemoryInfoMap[i].channel,
                                 oemMemoryInfoMap[i].handle,
                                 oemMemoryInfoMap[i].memorySize,
                                 oemMemoryInfoMap[i].deviceLocator)
                         .c_str()
                  << std::endl;
    }
    return 0;
}

const struct OemMemoryInfo* getMemoryInfoByChannel(uint8_t channel)
{
    syncOemMemoryInfoBySMBIOS(true);

    for (int i = 0; i < memoryTotalNumber; i++)
    {
        if (oemMemoryInfoMap[i].channel == channel)
        {
            return &oemMemoryInfoMap[i];
        }
    }
    return nullptr;
}

const struct OemMemoryInfo* getMemoryInfoByHandle(uint16_t handle)
{
    syncOemMemoryInfoBySMBIOS(true);

    for (int i = 0; i < memoryTotalNumber; i++)
    {
        if (oemMemoryInfoMap[i].handle == handle)
        {
            return &oemMemoryInfoMap[i];
        }
    }
    return nullptr;
}

class RasMonitor
{
  public:
    RasMonitor(boost::asio::io_context& io)
    {
        conn = std::make_shared<sdbusplus::asio::connection>(io);
        objServer = std::make_shared<sdbusplus::asio::object_server>(conn);
        conn->request_name("xyz.openbmc_project.PhytiumRas");
        objManager = std::make_shared<sdbusplus::server::manager::manager>(
            *conn, "/xyz/openbmc_project/ras");

        rasStatistics[Processor] =
            std::make_shared<RasStatistics>(ProcessorInventoryPath, objServer);
        rasStatistics[Memory] =
            std::make_shared<RasStatistics>(MemoryInventoryPath, objServer);
        rasStatistics[PCIe] =
            std::make_shared<RasStatistics>(PCIeInventoryPath, objServer);

        startRasMonitorMatch();
    }

    void startRasMonitorMatch()
    {
        fs::path saveCperDir(std::string(CPER_LOG_DIR));
        if (!fs::is_directory(saveCperDir))
        {
            if (fs::exists(saveCperDir))
            {
                fs::remove_all(saveCperDir);
            }
            fs::create_directories(saveCperDir);
        }

        rasMonitorMatch = std::make_unique<sdbusplus::match>(
            static_cast<sdbusplus::bus_t&>(*conn),
            "type='signal', member='CperRasEvent'",
            [this](sdbusplus::message::message& msg) {
                std::string CperLogId;
                msg.read(CperLogId);
                if (CperLogId.empty())
                {
                    std::cerr << "Not CperLogId!" << std::endl;
                    return;
                }
                parseCperRecord(CperLogId);
            });

        auto setDieMemoryInfoMap = [&](std::string& version) {
            std::cout << "Smbios Get CPU Version:" << version << std::endl;
            if (version == "Phytium S5000C-16")
            {
                hostProcessorType = PS23_16;
                dieMemoryInfoMap = &ps23tx16MemoryInfoMap;
            }
            else if (version == "Phytium S5000C-32")
            {
                hostProcessorType = PS23_32;
                dieMemoryInfoMap = &ps23tx16MemoryInfoMap;
            }
            else if (version == "Phytium S5000C-64")
            {
                hostProcessorType = PS23_64;
                dieMemoryInfoMap = &ps23tx64MemoryInfoMap;
            }
            else if (version == "Phytium S5000C-E")
            {
                hostProcessorType = TSS_2S;
                dieMemoryInfoMap = &tssMemoryInfoMap;
                dieMemoryCount = tssMemChannelCount;
            }
            else
            {
                std::cerr << "Unsupported CPU Version!" << std::endl;
            }
            set_host_processor_type(hostProcessorType);
        };

        smbiosMatch = std::make_unique<sdbusplus::match>(
            static_cast<sdbusplus::bus_t&>(*conn),
            "type='signal',"
            "interface='org.freedesktop.DBus.Properties',"
            "path='/xyz/openbmc_project/inventory/system/chassis/motherboard/"
            "cpu0',"
            "arg0='xyz.openbmc_project.Inventory.Decorator.Revision'",
            [&](sdbusplus::message::message& message) {
                std::string objectName;
                std::unordered_map<std::string, std::variant<std::string>>
                    dbusValues;
                message.read(objectName, dbusValues);
                auto findValue = dbusValues.find("Version");
                if (findValue != dbusValues.end())
                {
                    std::string version =
                        std::get<std::string>(findValue->second);
                    setDieMemoryInfoMap(version);
                    return;
                }
            });

        conn->async_method_call(
            [&](boost::system::error_code ec,
                const std::variant<std::string>& dbusValues) {
                if (ec)
                {
                    return;
                }
                std::string version = std::get<std::string>(dbusValues);
                setDieMemoryInfoMap(version);
                return;
            },
            "xyz.openbmc_project.Smbios.MDR_V2",
            "/xyz/openbmc_project/inventory/system/chassis/motherboard/cpu0",
            "org.freedesktop.DBus.Properties", "Get",
            "xyz.openbmc_project.Inventory.Decorator.Revision", "Version");

        pgoodMatch = std::make_unique<sdbusplus::match>(
            static_cast<sdbusplus::bus_t&>(*conn),
            "type='signal',member='PropertiesChanged',path='/org/openbmc/"
            "control/power0',arg0='org.openbmc.control.Power'",
            [this](sdbusplus::message::message& message) {
                std::string objectName;
                std::unordered_map<std::string, std::variant<int>> dbusValues;
                message.read(objectName, dbusValues);
                auto pgood = dbusValues.find("pgood");
                if (pgood != dbusValues.end() && !std::get<int>(pgood->second))
                {
                    // power off or reset, clear all ipmi ras sensor severity
                    for (auto& iter : rasStatistics)
                    {
                        iter.second->sensorSeverity =
                            "xyz.openbmc_project.Inventory.RAS.Level.OK";
                    }
                }
            });
    }
    std::map<sensorList, std::shared_ptr<RasStatistics>> rasStatistics;

    std::shared_ptr<sdbusplus::asio::connection> conn;
    std::shared_ptr<sdbusplus::asio::object_server> objServer;
    std::shared_ptr<sdbusplus::server::manager::manager> objManager;
    std::unique_ptr<sdbusplus::match> rasMonitorMatch;
    std::unique_ptr<sdbusplus::match> pgoodMatch;
    std::unique_ptr<sdbusplus::match> smbiosMatch;

  private:
    void addIpmiSelLog(std::string sensorPath, std::vector<uint8_t>& eventData);
    void addRedfishLog(std::string& primaryLogId, std::string& message,
                       std::string& messageArgs, std::string& redfishSeverity,
                       std::string& cperTimestamp);

    int parseCperRecord(std::string& cperFilePath);
    int parsePhytiumErrorEvent(std::string& primaryLogId,
                               CperParseData& cperInfo);
    int parsePCIeEvent(std::string& primaryLogId, CperParseData& cperInfo);
    int parsePlatformMemoryEvent(std::string& primaryLogId,
                                 CperParseData& cperInfo);
    int parseArmProcessorSingleErrorInfo(std::string& primaryLogId,
                                         CperParseData& cperInfo);
    bool isCompareOldCper = false;
};

void RasMonitor::addIpmiSelLog(std::string sensorPath,
                               std::vector<uint8_t>& eventData)
{
    bool assert = true;
    std::string message = "IPMI SEL RAS Event";
    uint16_t generatorID = 0x0020;

    std::cout
        << fmt::format(
               "[Generate SEL events]:event data 1-3 = 0x{:x} 0x{:x} 0x{:x}\n",
               eventData[0], eventData[1], eventData[2])
               .c_str();

    sdbusplus::bus_t& bus = static_cast<sdbusplus::bus_t&>(*conn);
    try
    {
        auto method = bus.new_method_call("xyz.openbmc_project.Logging.IPMI",
                                          "/xyz/openbmc_project/Logging/IPMI",
                                          "xyz.openbmc_project.Logging.IPMI",
                                          "IpmiSelAdd");
        method.append(message, sensorPath, eventData, assert, generatorID);

        auto selReply = bus.call(method);
        if (selReply.is_method_error())
        {
            std::cerr << "add SEL log error\n";
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "call SEL log error: " << e.what() << "\n";
    }
    return;
}

void RasMonitor::addRedfishLog(std::string& primaryLogId, std::string& message,
                               std::string& messageArgs,
                               std::string& redfishSeverity,
                               std::string& cperTimestamp)
{
    sdbusplus::bus_t& bus = static_cast<sdbusplus::bus_t&>(*conn);
    std::map<std::string, std::variant<std::string, uint64_t>> params;

    params["Type"] = "CPER";
    params["PrimaryLogId"] = primaryLogId; // file name: cper-log-id(time)
    params["Severity"] = redfishSeverity;
    params["Message"] = message;
    params["MessageArgs"] = messageArgs;
    params["CperTimestamp"] = cperTimestamp;

    std::cout << fmt::format("[Generate Redfish events]:redfishSeverity = {}\n"
                             "Message: {}\nMessageArgs: {}\n",
                             redfishSeverity.c_str(), message.c_str(),
                             messageArgs.c_str())
                     .c_str();

    try
    {
        auto method = bus.new_method_call("xyz.openbmc_project.Dump.Manager",
                                          "/xyz/openbmc_project/dump/faultlog",
                                          "xyz.openbmc_project.Dump.Create",
                                          "CreateDump");
        method.append(params);

        auto response = bus.call(method);
        if (response.is_method_error())
        {
            std::cerr << "createDump error\n";
        }
    }
    catch (const std::exception& e)
    {
        std::cerr << "call createDump error: " << e.what() << "\n";
    }

    return;
}

int RasMonitor::parseArmProcessorSingleErrorInfo(std::string& primaryLogId,
                                                 CperParseData& cperInfo)
{
    OemHeader* header = &cperInfo.header;
    ArmProcessorSection* processor = &cperInfo.section.processor;
    ErrorInfo* error_info = &processor->first_error_info;

    // BMC time is used when CPER time is not available
    std::string cperTimestamp =
        strlen(header->timestamp_string)
            ? header->timestamp_string
            : primaryLogId.substr(0, primaryLogId.find("@") - 1);

    // RAS statistical Args
    uint64_t ceCount = 0;
    uint64_t ueCount = 0;

    std::string moduleTypeString("Processor");
    if (processor->validation_bits & DIE_ID_VALID)
    {
        moduleTypeString += fmt::format(" Die {} Core {}", processor->die_id,
                                        processor->core_id)
                                .c_str();
    }

    // Redfish Log Args
    std::string redfishSeverity(redfishSeverityMap.at(header->severity));
    std::string redfishMessage(fmt::format("{} occurred {} event.",
                                           moduleTypeString,
                                           rasSeverityMap.at(header->severity))
                                   .c_str());
    std::string redfishMessageArgs;
    std::string errorType;
    std::string errorSubtype;

    if (error_info->validation_bits & ERROR_INFO_CORRECTED_VALID)
    {
        error_info->corrected ? ++ceCount : ++ueCount;
    }

    if (error_info->validation_bits & ERROR_INFO_TYPE_VALID)
    {
        std::string strDefault("Unknown Processor ErrorType(" +
                               std::to_string(error_info->type) + ")");
        errorType =
            get_cper_string(error_info->type, ARM_ERROR_INFO_ENTRY_INFO_TYPES,
                            strDefault.c_str());
    }

    if (error_info->validation_bits & ERROR_INFO_TRANSACTION_VALID)
    {
        std::string strDefault("Unknown Transaction Type(" +
                               std::to_string(error_info->transaction) + ")");
        errorSubtype +=
            get_cper_string(error_info->transaction,
                            ARM_ERROR_TRANSACTION_TYPES, strDefault.c_str());
    }

    if (error_info->validation_bits & ERROR_INFO_OPERATION_VALID)
    {
        std::string strDefault("Unknown Operation Type(" +
                               std::to_string(error_info->operation) + ")");
        if (errorSubtype.size())
        {
            errorSubtype += ",";
        }
        errorSubtype += get_cper_string(error_info->operation,
                                        ARM_CACHE_AND_BUS_OPERATION_TYPES,
                                        strDefault.c_str());
    }

    if (errorType.size())
    {
        redfishMessageArgs = "[" + errorType + "]";
        if (errorSubtype.size())
        {
            redfishMessageArgs += ": " + errorSubtype;
        }
    }

    addRedfishLog(primaryLogId, redfishMessage, redfishMessageArgs,
                  redfishSeverity, cperTimestamp);

    // Construct the ipmi sel field
    // and generate sel events
    std::vector<uint8_t> eventData(3, 0);
    uint8_t ipmiSeverity = ipmiSelSeverityMap.at(header->severity);

    eventData[0] = 0xA0 | (ipmiSeverity & 0x0f);

    if (processor->validation_bits &
        (ERROR_INFO_TYPE_VALID | ERROR_INFO_TRANSACTION_VALID))
    {
        eventData[1] |= (error_info->type & 0xf); // Processor Error Type
        eventData[1] |= (error_info->transaction & 0x3) << 4;
    }
    else
    {
        eventData[0] &= ~(0x3 << 6); // unspecified eventData byte 2
    }

    if (processor->validation_bits & DIE_ID_VALID)
    {
        eventData[2] = processor->die_id; // Processor Die ID
    }
    else
    {
        eventData[0] &= ~(0x3 << 4); // unspecified eventData byte 3
    }
    addIpmiSelLog(ProcessorInventoryPath, eventData);
    printf("[%s:%d]validation_bits = 0x%x\n", __func__, __LINE__,
           processor->validation_bits);

    // Update RAS statistics Data
    if (processor->validation_bits & DIE_ID_VALID)
    {
        printf("[%s:%d] ceCount = %" PRIu64 ", ueCount = %" PRIu64 "\n",
               __func__, __LINE__, ceCount, ueCount);

        std::map<std::string, rasValue> updateValue;
        if (ceCount != 0)
        {
            CeUeCountType ce{{processor->die_id, ceCount}};
            updateValue.emplace("ceCount", ce);
        }

        if (ueCount != 0)
        {
            CeUeCountType ue{{processor->die_id, ueCount}};
            updateValue.emplace("ueCount", ue);
        }

        if (!updateValue.empty())
        {
            rasStatistics[Processor]->updateStatisticsValue(updateValue);
        }
        else
        {
            CeUeCountType count{{processor->die_id, 1}};
            updateValue.emplace(
                (header->severity <= FATAL) ? "ueCount" : "ceCount", count);
            rasStatistics[Processor]->updateStatisticsValue(updateValue);
        }
    }
    return 0;
}

int RasMonitor::parsePlatformMemoryEvent(std::string& primaryLogId,
                                         CperParseData& cperInfo)
{
    OemHeader* header = &cperInfo.header;
    MemorySection* memory = &cperInfo.section.memory;

    // BMC time is used when CPER time is not available
    std::string cperTimestamp =
        strlen(header->timestamp_string)
            ? header->timestamp_string
            : primaryLogId.substr(0, primaryLogId.find("@") - 1);

    // IPMI SEL Args
    uint8_t memoryChannel = 0xff;

    std::string moduleTypeString;
    std::string errorType("ErrorType: Unknown");
    std::string errorSubtype;

    if (memory->validation_bits & MODULE_SMBIOS_HANDLE_VALID)
    {
        const struct OemMemoryInfo* pMemoryInfo =
            getMemoryInfoByHandle(memory->module_smbios_handle);
        if (pMemoryInfo)
        {
            moduleTypeString =
                "Memory " + std::string(pMemoryInfo->deviceLocator);
            memoryChannel = pMemoryInfo->channel;
        }
        else
        {
            moduleTypeString = "Memory Smbios Handle(" +
                               std::to_string(memory->module_smbios_handle) +
                               ")";
        }
    }
    else if (memory->validation_bits & CARD_VALID)
    {
        if (memoryTotalNumber <= MEMORY_1DPC_CHANNEL_NUM)
        {
            memoryChannel = memory->card_id;
            // When memoryTotalNumber <= 16, 1DPC memory design
        }
        else if ((memory->rank_number <= MAX_2DPC_RANK_NUM) &&
                 (memory->validation_bits & RANK_NUMBER_VALID))
        {
            // When memoryTotalNumber > 16, it's 2DPC memory design
            // rank_number 0,1 for sub channel 0
            // rank_number 2,3 for sub channel 1
            memoryChannel = static_cast<uint8_t>((memory->card_id << 1) +
                                                 (memory->rank_number >> 1));
        }
        const struct OemMemoryInfo* pMemoryInfo =
            getMemoryInfoByChannel(memoryChannel);
        if (pMemoryInfo)
        {
            moduleTypeString =
                "Memory " + std::string(pMemoryInfo->deviceLocator);
        }
    }

    // when no smbios handle or card id info,
    // use node/card/rank info to describe
    if (moduleTypeString.empty())
    {
        std::string nodeIdString("X");
        std::string cardIdString("X");
        std::string rankNumberString("X");
        if (memory->validation_bits & NODE_VALID)
        {
            nodeIdString = std::to_string(memory->node_id);
        }
        if (memory->validation_bits & CARD_VALID)
        {
            cardIdString = std::to_string(memory->card_id);
        }
        if (memory->validation_bits & RANK_NUMBER_VALID)
        {
            rankNumberString = std::to_string(memory->rank_number);
        }

        // for PS23 series, node means die
        // for TSS series, node means socket
        std::string memoryNodeSuffix =
            (hostProcessorType <= PS23_64) ? " Die " : " Socket ";
        std::string memoryNodeString = std::string("Memory") + memoryNodeSuffix;
        std::ostringstream oss;
        oss << memoryNodeString << nodeIdString << " Card " << cardIdString
            << " Rank " << rankNumberString;
        moduleTypeString = oss.str();
    }

    if (memory->validation_bits & PHYSICAL_ADDRESS_VALID)
    {
        errorSubtype = fmt::format("#physical address is 0x{:x} ",
                                   memory->physical_address)
                           .c_str();

        // Update RAS statistics Data
        if (memoryChannel != 0xff)
        {
            CeUeCountType Count{{memoryChannel, 1}};
            CeUeAddressType Address{
                {memoryChannel, {memory->physical_address, 1}}};
            std::map<std::string, rasValue> updateValue;
            if (header->severity == CORRECTED)
            {
                updateValue.emplace("ceCount", Count);
                updateValue.emplace("cePhysicalAddress", Address);
            }
            else if (header->severity == RECOVERABLE ||
                     header->severity == FATAL)
            {
                updateValue.emplace("ueCount", Count);
                updateValue.emplace("uePhysicalAddress", Address);
            }
            if (!updateValue.empty())
            {
                rasStatistics[Memory]->updateStatisticsValue(updateValue);
            }
        }
    }

    // Redfish Log Args
    std::string redfishSeverity(redfishSeverityMap.at(header->severity));
    std::string redfishMessage(fmt::format("{} occurred {} event.",
                                           moduleTypeString,
                                           rasSeverityMap.at(header->severity))
                                   .c_str());

    if (memory->validation_bits & ERROR_TYPE_VALID)
    {
        errorType = get_cper_string(
            memory->error_type, MEMORY_ERROR_TYPES,
            fmt::format("{}({})", errorType, memory->error_type).c_str());
    }

    std::string messageArgs(errorType + errorSubtype);

    addRedfishLog(primaryLogId, redfishMessage, messageArgs, redfishSeverity,
                  cperTimestamp);

    // Generate data in IPMI SEL format
    std::vector<uint8_t> eventData(3, 0);
    uint8_t ipmiSeverity = ipmiSelSeverityMap.at(header->severity);

    eventData[0] = 0xA0 | (ipmiSeverity & 0x0f);

    if (memory->validation_bits & ERROR_TYPE_VALID)
    {
        eventData[1] = memory->error_type & 0x0f; // Memory Error Type
    }
    else
    {
        eventData[0] &= ~(0x3 << 6); // unspecified eventData byte 2
    }

    if (memoryChannel != 0xff)
    {
        eventData[2] = memoryChannel; // Memory Error Channel
    }
    else
    {
        eventData[0] &= ~(0x3 << 4); // unspecified eventData byte 3
    }

    addIpmiSelLog(MemoryInventoryPath, eventData);

    return 0;
}

int RasMonitor::parsePCIeEvent(std::string& primaryLogId,
                               CperParseData& cperInfo)
{
    OemHeader* header = &cperInfo.header;
    PcieSection* pcie = &cperInfo.section.pcie;

    // BMC time is used when CPER time is not available
    std::string cperTimestamp =
        strlen(header->timestamp_string)
            ? header->timestamp_string
            : primaryLogId.substr(0, primaryLogId.find("@") - 1);

    // Redfish Log Args
    std::string redfishMessage;
    std::string portType, pcieInfo, pcieAerInfo;
    std::string redfishSeverity(redfishSeverityMap.at(header->severity));

    if (pcie->validation_bits & PORT_TYPE_VALID)
    {
        std::string defString(
            fmt::format("Unknown({})", pcie->port_type).c_str());
        portType =
            "PortType: " +
            std::string(get_cper_string(pcie->port_type, PCIE_ERROR_PORT_TYPES,
                                        defString.c_str()));
    }

    if (pcie->validation_bits & DEVICE_INFO_VALID)
    {
        redfishMessage =
            fmt::format("Die {} PCIE Root Port {:d} occurred {} event.",
                        pcie->device_info.die_id, pcie->device_info.slot_number,
                        rasSeverityMap.at(header->severity))
                .c_str();

        pcieInfo =
            fmt::format(
                "#PCIe Info: [{:04X}:{:02X}:{:02X}.{:01d}] "
                "VendorID:{:04X} DeviceID:{:04X} Class:{:X} slotId:{:d}.",
                pcie->device_info.die_id, pcie->device_info.bus_number,
                pcie->device_info.device_number,
                pcie->device_info.function_number, pcie->device_info.vendor_id,
                pcie->device_info.device_id, pcie->device_info.class_code,
                pcie->device_info.slot_number)
                .c_str();
    }

    std::vector<uint8_t> PCIeData;
    if (pcie->validation_bits & AER_INFO_VALID)
    {
        PCIeData.resize(sizeof(struct PCIeErrorInfo));

        struct PCIeErrorInfo* pPCIeRasValue =
            reinterpret_cast<PCIeErrorInfo*>(PCIeData.data());

        uint32_t aerStatus = 0;
        aerCapabilityRegs* aerData = &pcie->aer_info;
        switch (header->severity)
        {
            case CORRECTED:
                aerStatus = aerData->cor_status & ~aerData->cor_mask;
                pPCIeRasValue->cePCIeErrorType = aerStatus;
                pPCIeRasValue->ceCount = __builtin_popcount(aerStatus);
                break;
            case RECOVERABLE:
                aerStatus = aerData->uncor_status & ~aerData->uncor_mask;
                pPCIeRasValue->ruePCIeErrorType = aerStatus;
                pPCIeRasValue->ueCount = __builtin_popcount(aerStatus);
                break;
            case FATAL:
                aerStatus = aerData->uncor_status & ~aerData->uncor_mask &
                            aerData->uncor_severity;
                pPCIeRasValue->uePCIeErrorType = aerStatus;
                pPCIeRasValue->ueCount = __builtin_popcount(aerStatus);
                break;
        }

        pcieAerInfo =
            fmt::format("#PCIeAerInfo:{}",
                        getAerErrorTypeString(header->severity, aerStatus))
                .c_str();
    }

    if (!redfishMessage.size())
    {
        redfishMessage = fmt::format("PCIE Root X occurred {} event.",
                                     rasSeverityMap.at(header->severity))
                             .c_str();
    }
    std::string messageArgs(portType + pcieInfo + pcieAerInfo);

    addRedfishLog(primaryLogId, redfishMessage, messageArgs, redfishSeverity,
                  cperTimestamp);

    // Update RAS statistics Data
    if (pcie->validation_bits & AER_INFO_VALID &&
        pcie->validation_bits & DEVICE_INFO_VALID)
    {
        std::map<std::string, rasValue> updateValue;
        struct PCIeErrorInfo* pPCIeRasValue =
            reinterpret_cast<PCIeErrorInfo*>(PCIeData.data());

        pPCIeRasValue->portType =
            (pcie->validation_bits & AER_INFO_VALID) ? pcie->port_type : 0xff;
        pPCIeRasValue->vendorID = pcie->device_info.vendor_id;
        pPCIeRasValue->deviceID = pcie->device_info.device_id;
        pPCIeRasValue->slotNumber = pcie->device_info.slot_number;

        if (pcie->device_info.bus_number == 0) // root port
        {
            PCIeRootInfoType updatePCIeValue{
                {pcie->device_info.die_id,
                 {{pcie->device_info.device_id, PCIeData}}}};
            updateValue.emplace("pcieRootInfo", updatePCIeValue);
            rasStatistics[PCIe]->updateStatisticsValue(updateValue);
        }
    }

    // Generate data in IPMI SEL format
    std::vector<uint8_t> eventData(3, 0);
    eventData[0] = ipmiSelSeverityMap.at(header->severity) & 0x0f;
    if (pcie->validation_bits & DEVICE_INFO_VALID)
    {
        // OEM code in byte2 and byte3
        eventData[0] |= 0xA0;
        // Die Number
        eventData[1] = pcie->device_info.die_id;
        // PCI Root Number
        eventData[2] = pcie->device_info.device_number;
    }

    addIpmiSelLog(PCIeInventoryPath, eventData);

    return 0;
}

int RasMonitor::parsePhytiumErrorEvent(std::string& primaryLogId,
                                       CperParseData& cperInfo)
{
    OemHeader* header = &cperInfo.header;
    PhytiumSection* phytium = &cperInfo.section.phytium;

    // BMC time is used when CPER time is not available
    std::string cperTimestamp =
        strlen(header->timestamp_string)
            ? header->timestamp_string
            : primaryLogId.substr(0, primaryLogId.find("@") - 1);

    // Redfish Log Args
    std::string errorCode(
        fmt::format("Error Code: 0x{:x}", phytium->error_code).c_str());
    std::string errorStatus(
        fmt::format("#Error Status: 0x{:x}", phytium->error_status).c_str());
    std::string address =
        fmt::format("#Address: 0x{:x} ", phytium->physical_address).c_str();
    std::string moduleType;

    switch (phytium->module_type)
    {
        case PHYTIUM_PROCESSOR_MODULE:
        {
            moduleType = fmt::format("Processor Die {} Core {}",
                                     phytium->die_id, phytium->module_id)
                             .c_str();

            // Construct the ipmi sel field
            // and generate sel events
            std::vector<uint8_t> eventData(3, 0);
            eventData[0] =
                0xA0 | (ipmiSelSeverityMap.at(header->severity) & 0x0f);
            eventData[1] = phytium->error_code | (0x1 << 7);
            eventData[2] = phytium->die_id; // Processor ID
            addIpmiSelLog(ProcessorInventoryPath, eventData);

            // Update IPMI Discrete Sensor Severity
            rasStatistics[Processor]->updateDiscreteSensorSeverity(
                header->severity);

            // Update RAS statistics Data
            std::map<std::string, rasValue> updateValue;
            CeUeCountType count{{phytium->die_id, 1}};
            updateValue.emplace(
                (header->severity <= FATAL) ? "ueCount" : "ceCount", count);

            rasStatistics[Processor]->updateStatisticsValue(updateValue);
            break;
        }
        case PHYTIUM_DDR_MODULE:
        {
            uint8_t errorChannel =
                phytium->die_id * dieMemoryCount + phytium->module_id;

            // The memory module described by
            // the SMBIOS is displayed preferentially.
            // If the SMBIOS channel ID is different from the CPER channel ID,
            // the SMBIOS information is not used.
            if (errorChannel < memoryTotalNumber &&
                oemMemoryInfoMap[errorChannel].channel == errorChannel)
            {
                moduleType =
                    "Memory " +
                    std::string(oemMemoryInfoMap[errorChannel].deviceLocator);
            }
            else if (hostProcessorType >= TSS_1S && hostProcessorType <= TSS_4S)
            {
                moduleType =
                    fmt::format("Socket {} DIMM {}_{}", phytium->die_id,
                                phytium->module_id / 2, phytium->module_id % 2)
                        .c_str();
            }
            else
            {
                uint8_t channelSize = dieMemoryInfoMap->size();
                uint8_t dimmId =
                    dieMemoryInfoMap->at(errorChannel % channelSize) +
                    (errorChannel / channelSize * channelSize);
                moduleType = "Memory DIMM " + std::to_string(dimmId);
            }

            // Update RAS statistics Data
            CeUeCountType Count{{errorChannel, 1}};
            CeUeAddressType Address{
                {errorChannel, {phytium->physical_address, 1}}};

            std::map<std::string, rasValue> updateValue;
            std::string propertyCount =
                (header->severity <= FATAL) ? "ueCount" : "ceCount";
            std::string propertyAddress = (header->severity <= FATAL)
                                              ? "uePhysicalAddress"
                                              : "cePhysicalAddress";

            updateValue.emplace(propertyCount, Count);
            updateValue.emplace(propertyAddress, Address);
            rasStatistics[Memory]->updateStatisticsValue(updateValue);

            // Construct the ipmi sel field
            // and generate sel events
            std::vector<uint8_t> eventData(3, 0);
            eventData[0] =
                0xA0 | (ipmiSelSeverityMap.at(header->severity) & 0x0f);
            eventData[1] = phytium->error_code | (0x1 << 7);
            eventData[2] = errorChannel; // MemoryChannelId
            addIpmiSelLog(MemoryInventoryPath, eventData);

            // Update IPMI Discrete Sensor Severity
            rasStatistics[Memory]->updateDiscreteSensorSeverity(
                header->severity);
            break;
        }
        case PHYTIUM_PCIE_MODULE:
        {
            moduleType = fmt::format("Processor Die {} PCIE Controller {}",
                                     phytium->die_id, phytium->module_id)
                             .c_str();

            // Construct the ipmi sel field
            // and generate sel events
            std::vector<uint8_t> eventData(3, 0);
            eventData[0] =
                0xA0 | (ipmiSelSeverityMap.at(header->severity) & 0x0f);
            eventData[1] = phytium->error_code | (0x1 << 7);
            eventData[2] = phytium->die_id; // Processor ID
            addIpmiSelLog(PCIeInventoryPath, eventData);

            // Update IPMI Discrete Sensor Severity
            rasStatistics[PCIe]->updateDiscreteSensorSeverity(header->severity);
            break;
        }
        case PHYTIUM_ISS_MODULE:
        {
            // Storm Suppression Module
            // Currently only used for memory storm suppression
            moduleType =
                fmt::format("Storm Suppression: Memory Socket {} HM {}",
                            phytium->die_id, phytium->module_id)
                    .c_str();
            break;
        }
        default:
        {
            moduleType = fmt::format("Processor Die {} {} {}", phytium->die_id,
                                     get_cper_string(phytium->module_type,
                                                     PHYTIUM_MODULE_TYPES,
                                                     "Unknown Module"),
                                     phytium->module_id)
                             .c_str();
            break;
        }
    }

    std::string redfishMessage(fmt::format("{} occurred {} event.", moduleType,
                                           rasSeverityMap.at(header->severity))
                                   .c_str());
    std::string redfishSeverity(redfishSeverityMap.at(header->severity));
    std::string messageArgs(errorCode + errorStatus + address);

    addRedfishLog(primaryLogId, redfishMessage, messageArgs, redfishSeverity,
                  cperTimestamp);

    return 0;
}

bool isOldCperFile(CperParseData& cperInfo, fs::path& cperSavePath,
                   uint16_t sectionIndex)
{
#define SAVE_UNIQUE_CPER_FILE_PATH "/tmp/unique_cper/"

    std::string lastCperFile;
    switch (cperInfo.header.section_type)
    {
        case CPER_ARM_PROCESSOR:
        {
            ArmProcessorSection* processor = &cperInfo.section.processor;
            lastCperFile =
                fmt::format("Arm_Processor_Die_{}", processor->die_id).c_str();
            break;
        }
        case CPER_MEMORY:
        {
            MemorySection* memory = &cperInfo.section.memory;
            if (memory->validation_bits & MODULE_SMBIOS_HANDLE_VALID)
            {
                lastCperFile = fmt::format("Memory_SmbiosHandle_{}",
                                           memory->module_smbios_handle)
                                   .c_str();
            }
            else if (memory->validation_bits & PHYSICAL_ADDRESS_VALID)
            {
                uint8_t dieId = static_cast<uint8_t>(memory->physical_address /
                                                     DIE_MEMORY_SIZE);
                lastCperFile =
                    fmt::format("Die_{}_Memory_Channel", dieId).c_str();
            }
            else
            {
                lastCperFile = "Memory_CPER";
            }
            break;
        }
        case CPER_PCIE:
        {
            PcieSection* pcie = &cperInfo.section.pcie;
            if (pcie->validation_bits & DEVICE_INFO_VALID)
            {
                lastCperFile =
                    fmt::format("Pcie_Die{}_Port{}", pcie->device_info.die_id,
                                pcie->device_info.device_id)
                        .c_str();
            }
            else
            {
                lastCperFile = "PCIe_CPER";
            }
            break;
        }
        case CPER_PHYTIUM:
        {
            PhytiumSection* phytium = &cperInfo.section.phytium;
            lastCperFile =
                fmt::format("Phytium_Type{}_Die{}_{}", phytium->module_type,
                            phytium->die_id, phytium->module_id)
                    .c_str();
            break;
        }
        case CPER_UNKNOWN:
        default:
            return false;
    }

    fs::path uniqueCperDir(SAVE_UNIQUE_CPER_FILE_PATH);
    if (!fs::is_directory(uniqueCperDir))
    {
        if (fs::exists(uniqueCperDir))
        {
            fs::remove_all(uniqueCperDir);
        }
        fs::create_directories(uniqueCperDir);
    }

    fs::path cmpSymlink(uniqueCperDir / lastCperFile);

    // Both links and targets are present.
    if (fs::exists(cmpSymlink) && fs::is_symlink(cmpSymlink))
    {
        auto targetPath = fs::read_symlink(cmpSymlink);

        // Get a handle for the old log file.
        FILE* fpCper = fopen(targetPath.c_str(), "rb");
        if (fpCper == nullptr)
        {
            return false;
        }
        CperParseData oldCperInfo;
        if (parse_cper_event(fpCper, &oldCperInfo, sectionIndex))
        {
            std::cerr
                << fmt::format(
                       "[CheckOldCperFile]Parse CPER Section Index {} Fail!",
                       sectionIndex)
                       .c_str()
                << std::endl;
            fclose(fpCper);
            return false;
        }
        fclose(fpCper);

        // Same module event, compare content.
        if (isHexSame(reinterpret_cast<uint8_t*>(&oldCperInfo),
                      reinterpret_cast<uint8_t*>(&cperInfo),
                      sizeof(CperParseData)))
        {
            // Duplicate CPER logs
            return true;
        }
    }

    // The new log
    fs::remove_all(cmpSymlink);
    fs::create_symlink(fs::path(CPER_LOG_DIR) / cperSavePath.filename(),
                       cmpSymlink);

    return false;
}

int RasMonitor::parseCperRecord(std::string& cperPath)
{
    fs::path cperFilePath(cperPath);

    // Get a handle for the log file.
    FILE* fpCper = fopen(cperFilePath.c_str(), "rb");
    if (fpCper == nullptr)
    {
        std::cerr
            << "Could not open provided CPER Buf,FILE handle returned null."
            << std::endl;
        return -1;
    }

    // Parse Cper
    CperParseData cperInfo;
    uint16_t sectionIndex = 0;
    uint16_t duplicateCperCount = 0;
    do
    {
        fseek(fpCper, 0, SEEK_SET);
        int ret = parse_cper_event(fpCper, &cperInfo, sectionIndex);
        if (ret == -INVALID_CPER_DATA)
        {
            std::cerr << "Invalid CPER Event: " << cperFilePath.c_str()
                      << std::endl;

            fs::copy_file(cperFilePath,
                          fs::path(CPER_LOG_DIR +
                                   cperFilePath.filename().string() +
                                   "_Invalid"));
            fs::remove(cperFilePath);
            return -1;
        }
        else if (ret != PARSE_SUCCESS)
        {
            std::cerr << "Parse CPER Section Index " << sectionIndex
                      << " Fail! (ret = " << ret << ")\n";
            ++sectionIndex;
            continue;
        }

        if (isCompareOldCper &&
            isOldCperFile(cperInfo, cperFilePath, sectionIndex))
        {
            std::cerr << fmt::format("[{}]CPER Section Index {} isOldCperFile!",
                                     cperFilePath.string(), sectionIndex)
                             .c_str()
                      << std::endl;
            ++sectionIndex;
            ++duplicateCperCount;
            continue;
        }

        std::string primaryLogId = cperFilePath.filename().string() + "@" +
                                   std::to_string(sectionIndex);
        switch (cperInfo.header.section_type)
        {
            case CPER_ARM_PROCESSOR:
            {
                int errinfo_count = cperInfo.section.processor.errinfo_count;
                ErrorInfo* error_infos = nullptr;
                if (errinfo_count > 1)
                {
                    error_infos = new ErrorInfo[errinfo_count];
                    if (error_infos != nullptr)
                    {
                        fseek(fpCper, 0, SEEK_SET);
                        errinfo_count = get_arm_processor_errorinfos(
                            fpCper, sectionIndex, error_infos, errinfo_count);
                        for (int i = 0; i < errinfo_count; i++)
                        {
                            memcpy((uint8_t*)&cperInfo.section.processor
                                       .first_error_info,
                                   (uint8_t*)&error_infos[i],
                                   sizeof(ErrorInfo));
                            parseArmProcessorSingleErrorInfo(primaryLogId,
                                                             cperInfo);
                        }
                        delete error_infos;
                    }
                }
                else
                {
                    parseArmProcessorSingleErrorInfo(primaryLogId, cperInfo);
                }
                rasStatistics[Processor]->updateDiscreteSensorSeverity(
                    cperInfo.header.severity);
                break;
            }
            case CPER_MEMORY:
                parsePlatformMemoryEvent(primaryLogId, cperInfo);
                rasStatistics[Memory]->updateDiscreteSensorSeverity(
                    cperInfo.header.severity);
                break;
            case CPER_PCIE:
                parsePCIeEvent(primaryLogId, cperInfo);
                rasStatistics[PCIe]->updateDiscreteSensorSeverity(
                    cperInfo.header.severity);
                break;
            case CPER_PHYTIUM:
                parsePhytiumErrorEvent(primaryLogId, cperInfo);
                break;
            case CPER_UNKNOWN:
            default:
                std::string redfishMessage("Unknown Cper Event");
                std::string redfishMessageArgs("Unknown");
                std::string redfishSeverity(
                    redfishSeverityMap.at(cperInfo.header.severity));
                std::string cperTimestamp =
                    strlen(cperInfo.header.timestamp_string)
                        ? cperInfo.header.timestamp_string
                        : primaryLogId.substr(0, primaryLogId.find("@") - 1);
                addRedfishLog(primaryLogId, redfishMessage, redfishMessageArgs,
                              redfishSeverity, cperTimestamp);
                break;
        }
        std::cout << "Generate CPER events: " << primaryLogId << std::endl;
        ++sectionIndex;
    } while (sectionIndex < cperInfo.header.section_count);

    fclose(fpCper);

    if (duplicateCperCount != sectionIndex)
    {
        fs::copy_file(cperFilePath,
                      fs::path(CPER_LOG_DIR) / cperFilePath.filename());
    }
    fs::remove(cperFilePath);

    return 0;
}

int main()
{
    boost::asio::io_context io;

    RasMonitor rasMonitor(io);

    io.run();

    return 0;
}
