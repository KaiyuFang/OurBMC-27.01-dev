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

#include <stdint.h>

enum returnType
{
    OPENBMC_DBUS_ERROR = -21,
    OPENBMC_INVALID_IPMB_CHANNEL = -20,
    IPMI_ERROR = -4,
    NO_ERROR_DATA = -2,
    FAIL = -1,
    SUCCESS = 0,
};

struct PCIeErrorInfo
{
    unsigned char portType;
    char slotNumber;
    unsigned short vendorID;
    unsigned short deviceID;
    unsigned int cePCIeErrorType;
    unsigned int uePCIeErrorType;
    unsigned int ruePCIeErrorType;
    unsigned int ceCount;
    unsigned int ueCount;
} __attribute__((packed));

enum moduleID
{
    PCIE5_X16_P0 = 0,
    PCIE5_X8_P0 = 1,
    PCIE5_X4_P0 = 2,
    PCIE5_X4_P1 = 3,
    PCIE3_X1_P0 = 4,
    PCIE3_X1_P1 = 5,
    PCIE3_X1_P2 = 6,
    PCIE3_X1_P3 = 7,
    C2C_PCIE5_X8_P0 = 8, // External channel
    C2C_P1 = 9,
    C2C_P2 = 10,
    C2C_P3 = 11,
};

struct C2cCountInfo
{
    unsigned int C2cPort0;
    unsigned int C2cPort1;
    unsigned int C2cPort2;
    unsigned int C2cPort3;
};

/*
 * @func Gets the correctable error count on memory channel
 *
 * @param[in] channel - Memory channel number
 * @param[out] count - Buffer for writing Error Count (guaranteed to be large
 * enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getMemoryCeCount(unsigned short channel, uint64_t* count);

/*
 * @func Gets the uncorrectable error count on memory channel
 *
 * @param[in] channel - Memory channel number
 * @param[out] count - Buffer for writing Error Count (guaranteed to be large
 * enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getMemoryUceCount(unsigned short channel, uint64_t* count);

/*
 * @func Gets the last correctable error physical address of memory on a memory
 * channel
 *
 * @param[in] channel - Memory channel number
 * @param[out] address - Buffer for writing Error address (guaranteed to be
 * large enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getMemoryCeAddress(unsigned short channel, uint64_t* address);

/*
 * @func Gets the last uncorrectable error physical address of memory on a
 * memory channel
 *
 * @param[in] channel - Memory channel number
 * @param[out] address - Buffer for writing Error address (guaranteed to be
 * large enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getMemoryUceAddress(unsigned short channel, uint64_t* address);

/*
 * @func Gets the correctable error count on processor die
 *
 * @param[in] dieId - processor die number
 * @param[out] count - Buffer for writing Error Count (guaranteed to be large
 * enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getProcessorCeCount(unsigned char dieId, uint64_t* count);

/*
 * @func Gets the uncorrectable error count on processor die
 *
 * @param[in] dieId - processor die number
 * @param[out] count - Buffer for writing Error Count (guaranteed to be large
 * enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getProcessorUceCount(unsigned char dieId, uint64_t* count);

/*
 * @func Get NACK error count on the C2C bus of the specified die and port
 * (BMC caches data locally)
 *
 * @param[in] dieId - processor die number
 * @param[in] port - C2C Port number
 * @param[out] count - Buffer for writing Error Count (guaranteed to be large
 * enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getC2cNackNum(unsigned char dieId, unsigned char port, uint64_t* count);

/*
 * @func Get NACK error count on the PCIe Controller of the specified die and
 * port (BMC caches data locally)
 *
 * @param[in] dieId - processor die number
 * @param[in] port - PCIe Root Controller Port number
 * @param[out] count - Buffer for writing Error Count (guaranteed to be large
 * enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getPcieNackNum(unsigned char dieId, unsigned char port, uint64_t* count);

/*
 * @func Get the error information of PCIe Root Controller
 *
 * @param[in] dieId - processor die number
 * @param[in] port - Pcie port number
 * @param[out] info - Return the specific information of the PCIE device error,
 * the content refers to the structure.(guaranteed to be large enough)
 *
 * @return
 *  0 : Successfully get data
 * -1 : Invalid parameter or empty data
 * -2 : Exception failed
 */
int getPcieRootError(unsigned char dieId, unsigned char port,
                     struct PCIeErrorInfo* info);

/*
 * @func Clear the memory channel error count and physical address
 *
 * @param[in] channel - Memory channel number,if 0xff, clear all channels
 * @param[in] type - clear count type
 *            0 : clear correctable count
 *            1 : clear uncorrectable count
 *         0xff : clear all
 *
 * @return
 *  0 : Successfully get data
 * -2 : Exception failed
 */
int clearMemInfo(unsigned char channel, unsigned char type);

/*
 * @func Clear the processor die error count
 *
 * @param[in] die - processor die number,if 0xff, clear all die count
 * @param[in] type - clear count type
 *            0 : clear correctable count
 *            1 : clear uncorrectable count
 *         0xff : clear all
 *
 * @return
 *  0 : Successfully get data
 * -2 : Exception failed
 */
int clearProcessorCount(unsigned char die, unsigned char type);

/*
 * @func Clear the processor die error count
 *
 * @param[in] die - processor die number,if 0xff, clear all die
 * @param[in] port - pcie controller port number,if 0xff, clear all port
 *
 * @return
 *  0 : Successfully get data
 * -2 : Exception failed
 */
int clearPCIeInfo(unsigned char die, unsigned char port);

/*
 * @func Enable Die to start counting the number of errors
 *
 * @param[in] ipmbChannel - The "devIndex" parameter in
 * the openbmc ipmbbridged program.
 *
 * @return
 *  0 : Successfully get data
 * -2 : Exception failed
 */
int initDieErrorCount(unsigned char ipmbChannel);

/*
 * @func Clear the error count on the die and module
 *
 * @param[in] ipmbChannel - The "devIndex" parameter in
 * the openbmc ipmbbridged program.
 * @param[in] moduleID - Die on the controller module number
 * @return
 *  0 : Successfully get data
 * -2 : Exception failed
 */
int clearModuleErrorCount(unsigned char ipmbChannel, unsigned char moduleID);

/*
 * @func Obtain the C2C error count on the die directly through IPMB
 *
 * @param[in] ipmbChannel - The "devIndex" parameter in
 * the openbmc ipmbbridged program.
 * @param[in] moduleID - Die on the controller module number
 * @param[out] moduleCount - Buffer for writing Error Count (guaranteed to be
 * large enough)
 * @return
 *  0 : Successfully get data
 * -2 : Exception failed
 */
int getC2cErrorCount(uint8_t ipmbChannel, struct C2cCountInfo* c2cCount);

/*
 * @func Obtain the PCIe error count on the die directly through IPMB
 *
 * @param[in] ipmbChannel - The "devIndex" parameter in
 * the openbmc ipmbbridged program.
 * @param[in] moduleID - Die on the controller module number
 * @param[out] moduleCount - Buffer for writing Error Count (guaranteed to be
 * large enough)
 * @return
 *  0 : Successfully get data
 * -2 : Exception failed
 */
int getPCIeErrorCount(unsigned char ipmbChannel, unsigned char moduleID,
                      unsigned int* moduleCount);
