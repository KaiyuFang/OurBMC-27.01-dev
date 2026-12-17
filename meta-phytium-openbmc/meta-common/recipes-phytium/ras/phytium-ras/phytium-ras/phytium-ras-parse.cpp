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

#include "phytium-ras-parse.hpp"

#include <sdbusplus/bus.hpp>

static const uint16_t c2cNackGroupEvent[] = {ALMP_REPLICATION, UNEXPECTED_ALMP,
                                             RETRY_REACHED};

static const uint16_t pcieNackGroupEvent[] = {
    BAD_TLP,        L_CRC_ERROR,  BAD_DLLP,     REPLAY_NUMBER_ROLLOVER,
    REPLAY_TIMEOUT, RX_NACK_DLLP, TX_NACK_DLLP, RETRY_TLP};

int getCperSensorDbus(std::string sensorInterface, std::string& objPath,
                      std::string& sensorPath)
{
    auto dbus = sdbusplus::bus::new_default_system();

    // get interface
    std::vector<std::string> sensorsPath;
    auto method = dbus.new_method_call("xyz.openbmc_project.ObjectMapper",
                                       "/xyz/openbmc_project/object_mapper",
                                       "xyz.openbmc_project.ObjectMapper",
                                       "GetSubTreePaths");

    method.append("", 0, std::array<const char*, 1>{sensorInterface.c_str()});

    try
    {
        auto reply = dbus.call(method);

        reply.read(sensorsPath);
    }
    catch (const sdbusplus::exception::exception& e)
    {
        std::cerr << "Error in getting get Sensor SubTreePaths: PATH= "
                  << sensorsPath.front() << ",INTF=" << sensorInterface
                  << ",WHAT=" << e.what() << "\n";
        return FAIL;
    }

    // get object server
    std::vector<std::pair<std::string, std::vector<std::string>>> getObjectType;
    method =
        dbus.new_method_call("xyz.openbmc_project.ObjectMapper",
                             "/xyz/openbmc_project/object_mapper",
                             "xyz.openbmc_project.ObjectMapper", "GetObject");

    method.append(sensorsPath.front(),
                  std::array<const char*, 1>{sensorInterface.c_str()});

    try
    {
        auto reply = dbus.call(method);

        reply.read(getObjectType);
    }
    catch (const sdbusplus::exception::exception& e)
    {
        std::cerr << "Error in getting get Sensor Object: PATH= "
                  << sensorsPath.front() << ",INTF=" << sensorInterface
                  << ",WHAT=" << e.what() << "\n";
        return FAIL;
    }

    sensorPath = sensorsPath.front();
    objPath = getObjectType.begin()->first;

    return 0;
}

std::map<std::string, rasValue>
    getAllRasInformationProperties(const char* obj, const char* path,
                                   const char* interface)
{
    std::map<std::string, rasValue> properties;

    auto dbus = sdbusplus::bus::new_default_system();
    auto method = dbus.new_method_call(
        obj, path, "org.freedesktop.DBus.Properties", "GetAll");
    method.append(interface);
    try
    {
        auto reply = dbus.call(method);
        reply.read(properties);
    }
    catch (const sdbusplus::exception::exception& e)
    {
        std::cerr << "Error in getting RasInformation Properties: PATH= "
                  << path << ",INTF=" << interface << ",WHAT=" << e.what()
                  << "\n";
    }

    return properties;
}

rasValue getRasInformationProperties(
    const char* obj, const char* path, const char* interface,
    const char* property, std::optional<rasValue> setProperties = std::nullopt)
{
    rasValue properties;
    std::string dbusType(setProperties ? "Set" : "Get");
    auto dbus = sdbusplus::bus::new_default_system();
    auto method = dbus.new_method_call(
        obj, path, "org.freedesktop.DBus.Properties", dbusType.c_str());

    method.append(interface, property);
    if (setProperties)
    {
        method.append(*setProperties);
    }

    try
    {
        auto reply = dbus.call(method);
        if (!setProperties)
        {
            reply.read(properties);
        }
    }
    catch (const sdbusplus::exception::exception& e)
    {
        std::cerr << "Error in getting RasInformation Properties: PATH= "
                  << path << ",INTF=" << interface << ",WHAT=" << e.what()
                  << "\n";
    }

    return properties;
}

int getErrorCount(unsigned char sensorType, const char* targetProperty,
                  unsigned short id, uint64_t* count,
                  unsigned char operationType = GET_VALUE)
{
    std::string sensorInterface = "xyz.openbmc_project.Inventory.RAS.";
    switch (sensorType)
    {
        case PROCESSOR:
            sensorInterface += "Processor";
            break;
        case MEMORY:
            sensorInterface += "Memory";
            break;
        case PCIE:
            sensorInterface += "PCIe";
            break;
    }

    std::string obj, path;
    if (getCperSensorDbus(sensorInterface, obj, path) == FAIL)
    {
        return FAIL;
    }

    rasValue properties = getRasInformationProperties(
        obj.c_str(), path.c_str(), sensorInterface.c_str(), targetProperty);

    if (auto allChannelCount = std::get_if<CountType>(&properties))
    {
        switch (operationType)
        {
            case SET_VALUE:
                (*allChannelCount)[id] = *count;
                getRasInformationProperties(obj.c_str(), path.c_str(),
                                            sensorInterface.c_str(),
                                            targetProperty, properties);
                return SUCCESS;
            case GET_VALUE:
                try
                {
                    auto channelValue = allChannelCount->find(id);
                    if (channelValue != allChannelCount->end())
                    {
                        *count = channelValue->second;
                    }
                    else
                    {
                        *count = 0;
                        return NO_ERROR_DATA;
                    }
                }
                catch (const std::exception& e)
                {
                    std::cerr << "Write returned buffer exception, possibly "
                                 "not enough space.["
                              << __FUNCTION__ << ":" << __LINE__ << "]:"
                              << ",WHAT=" << e.what() << "\n";
                    return FAIL;
                }

                return SUCCESS;
            case CLEAR_ALL:
                allChannelCount->clear();
                getRasInformationProperties(obj.c_str(), path.c_str(),
                                            sensorInterface.c_str(),
                                            targetProperty, properties);
                return SUCCESS;
            case CLEAR_VALUE:
                allChannelCount->erase(id);
                getRasInformationProperties(obj.c_str(), path.c_str(),
                                            sensorInterface.c_str(),
                                            targetProperty, properties);
                return SUCCESS;
        }
    }
    else
    {
        std::cerr << "No [" << targetProperty << "] property was found from "
                  << sensorInterface << "\n";
        return FAIL;
    }

    return SUCCESS;
}

int getMemoryCeUeAddress(unsigned short channel, uint64_t* address,
                         const char* targetProperty,
                         unsigned char operationType = GET_VALUE)
{
    std::string sensorInterface = "xyz.openbmc_project.Inventory.RAS.Memory";

    std::string obj, path;
    getCperSensorDbus(sensorInterface, obj, path);

    rasValue properties = getRasInformationProperties(
        obj.c_str(), path.c_str(), sensorInterface.c_str(), targetProperty);

    if (auto allChannelAddress = std::get_if<CeUeAddressType>(&properties))
    {
        switch (operationType)
        {
            case GET_VALUE:
            {
                auto channelValue = allChannelAddress->find(channel);
                if (channelValue != allChannelAddress->end())
                {
                    try
                    {
                        *address = std::get<0>(channelValue->second);
                    }
                    catch (const std::exception& e)
                    {
                        std::cerr << "Write returned buffer exception, "
                                     "possibly not enough space.["
                                  << __FUNCTION__ << ":" << __LINE__ << "]:"
                                  << ",WHAT=" << e.what() << "\n";
                        return FAIL;
                    }
                    return SUCCESS;
                }
                else
                {
                    return NO_ERROR_DATA;
                }
            }
            case CLEAR_ALL:
                allChannelAddress->clear();
                getRasInformationProperties(obj.c_str(), path.c_str(),
                                            sensorInterface.c_str(),
                                            targetProperty, properties);
                return SUCCESS;
            case CLEAR_VALUE:
                allChannelAddress->erase(channel);
                getRasInformationProperties(obj.c_str(), path.c_str(),
                                            sensorInterface.c_str(),
                                            targetProperty, properties);
                return SUCCESS;
        }
    }
    else
    {
        std::cerr << "No [" << targetProperty
                  << "] property was found from CPER_Memory"
                  << "\n";
        return FAIL;
    }

    return SUCCESS;
}

int getPcieRootErrorInformation(unsigned short id, unsigned short pciePort,
                                struct PCIeErrorInfo* info,
                                unsigned char operationType = GET_PCIE)
{

    std::string sensorInterface = "xyz.openbmc_project.Inventory.RAS.PCIe";

    std::string obj, path;
    getCperSensorDbus(sensorInterface, obj, path);

    rasValue properties = getRasInformationProperties(
        obj.c_str(), path.c_str(), sensorInterface.c_str(), "pcieRootInfo");

    if (auto allPcieRootError = std::get_if<PCIeRootInfoType>(&properties))
    {
        if (operationType == CLEAR_ALL_DIE)
        {
            allPcieRootError->clear();
            getRasInformationProperties(obj.c_str(), path.c_str(),
                                        sensorInterface.c_str(), "pcieRootInfo",
                                        properties);
            return SUCCESS;
        }
        auto allPortError = allPcieRootError->find(id);
        if (allPortError != allPcieRootError->end())
        {
            if (operationType == CLEAR_DIE)
            {
                allPcieRootError->erase(id);
                getRasInformationProperties(obj.c_str(), path.c_str(),
                                            sensorInterface.c_str(),
                                            "pcieRootInfo", properties);
                return SUCCESS;
            }

            auto rootPortError = allPortError->second.find(pciePort);
            if (rootPortError != allPortError->second.end())
            {
                if (operationType == CLEAR_PORT)
                {
                    allPortError->second.erase(pciePort);
                    getRasInformationProperties(obj.c_str(), path.c_str(),
                                                sensorInterface.c_str(),
                                                "pcieRootInfo", properties);
                    return SUCCESS;
                }

                size_t errorDataSize = rootPortError->second.size();
                if (errorDataSize != sizeof(struct PCIeErrorInfo))
                {
                    std::cerr << "Die[" << static_cast<int>(id) << "],Port["
                              << static_cast<int>(pciePort)
                              << "]:Invalid pcie root error Data" << std::endl;
                    return NO_ERROR_DATA;
                }

                try
                {
                    memcpy(reinterpret_cast<uint8_t*>(info),
                           rootPortError->second.data(),
                           rootPortError->second.size());
                }
                catch (const std::exception& e)
                {
                    std::cerr << "Write returned buffer exception, possibly "
                                 "not enough space.["
                              << __FUNCTION__ << ":" << __LINE__ << "]:"
                              << ",WHAT=" << e.what() << "\n";
                    return FAIL;
                }

                return SUCCESS;
            }
        }
        return NO_ERROR_DATA;
    }
    else
    {
        std::cerr << "No [pcieRootInfo] property was found from "
                  << sensorInterface << "\n";
        return FAIL;
    }

    return SUCCESS;
}

int getProcessorCeCount(unsigned char dieId, uint64_t* count)
{
    return getErrorCount(PROCESSOR, "ceCount", dieId, count);
}

int getProcessorUceCount(unsigned char dieId, uint64_t* count)
{
    return getErrorCount(PROCESSOR, "ueCount", dieId, count);
}

int getC2cNackNum(unsigned char dieId, unsigned char port, uint64_t* count)
{
    unsigned short id = dieId << 8 | port;
    return getErrorCount(PROCESSOR, "C2CNackCount", id, count);
}

int getPcieNackNum(unsigned char dieId, unsigned char port, uint64_t* count)
{
    unsigned short id = dieId << 8 | port;
    return getErrorCount(PCIE, "PCIeNackCount", id, count);
}

int getPcieRootError(unsigned char dieId, unsigned char port,
                     struct PCIeErrorInfo* info)
{
    return getPcieRootErrorInformation(dieId, port, info);
}

int getMemoryCeCount(unsigned short channel, uint64_t* count)
{
    return getErrorCount(MEMORY, "ceCount", channel, count);
}

int getMemoryUceCount(unsigned short channel, uint64_t* count)
{
    return getErrorCount(MEMORY, "ueCount", channel, count);
}

int getMemoryCeAddress(unsigned short channel, uint64_t* address)
{
    return getMemoryCeUeAddress(channel, address, "cePhysicalAddress");
}

int getMemoryUceAddress(unsigned short channel, uint64_t* address)
{
    return getMemoryCeUeAddress(channel, address, "uePhysicalAddress");
}

int clearMemInfo(unsigned char channel, unsigned char type)
{
    uint64_t count = 0;
    unsigned char operationCount = (channel == 0xff) ? CLEAR_ALL : SET_VALUE;
    unsigned char operationAddress =
        (channel == 0xff) ? CLEAR_ALL : CLEAR_VALUE;

    if (type == 0xff)
    {
        int ret =
            getErrorCount(MEMORY, "ueCount", channel, &count, operationCount);
        ret |=
            getErrorCount(MEMORY, "ceCount", channel, &count, operationCount);
        ret |= getMemoryCeUeAddress(channel, &count, "cePhysicalAddress");
        ret |= getMemoryCeUeAddress(channel, &count, "uePhysicalAddress",
                                    operationAddress);
        return ret;
    }
    else if (type == 0x0)
    {
        int ret =
            getErrorCount(MEMORY, "ceCount", channel, &count, operationCount);
        ret |= getMemoryCeUeAddress(channel, &count, "cePhysicalAddress",
                                    operationAddress);
        return ret;
    }
    else if (type == 0x1)
    {
        int ret =
            getErrorCount(MEMORY, "ueCount", channel, &count, operationCount);
        ret |= getMemoryCeUeAddress(channel, &count, "uePhysicalAddress",
                                    operationAddress);
        return ret;
    }

    return FAIL;
}

int clearProcessorCount(unsigned char die, unsigned char type)
{
    uint64_t count = 0;
    unsigned char operationCount = (die == 0xff) ? CLEAR_ALL : SET_VALUE;

    if (type == 0xff)
    {
        int ret =
            getErrorCount(PROCESSOR, "ueCount", die, &count, operationCount);
        ret |= getErrorCount(PROCESSOR, "ceCount", die, &count, operationCount);
        return ret;
    }
    else if (type == 0x0)
    {
        return getErrorCount(PROCESSOR, "ceCount", die, &count, operationCount);
    }
    else if (type == 0x1)
    {
        return getErrorCount(PROCESSOR, "ueCount", die, &count, operationCount);
    }
    return 0;
}

int clearPCIeInfo(unsigned char die, unsigned char port)
{
    return getPcieRootErrorInformation(
        die, port, nullptr,
        (die == 0xff) ? CLEAR_ALL_DIE
                      : ((port == 0xff) ? CLEAR_DIE : CLEAR_PORT));
}

int sendIpmbCmd(uint8_t ipmbChannel, uint8_t netfn, uint8_t command,
                std::vector<uint8_t>& sendData, IpmbMethodType& resData)
{
    uint8_t lun = 0x1;

    auto dbus = sdbusplus::bus::new_default_system();
    auto method = dbus.new_method_call("xyz.openbmc_project.Ipmi.Channel.Ipmb",
                                       "/xyz/openbmc_project/Ipmi/Channel/Ipmb",
                                       "org.openbmc.Ipmb", "sendRequest");
    method.append(ipmbChannel, netfn, lun, command, sendData);
    try
    {
        auto reply = dbus.call(method);
        reply.read(resData);
    }
    catch (const sdbusplus::exception::exception& e)
    {
        std::cerr << "Error in getting getCountDataByScpIpmb: ipmbChannel = "
                  << static_cast<int>(ipmbChannel) << ",WHAT=" << e.what()
                  << "\n";
        return OPENBMC_DBUS_ERROR;
    }

    if (std::get<IPMB_BRIDGED_RET>(resData))
    {
        std::cerr << "Invalid ipmbChannel:" << static_cast<int>(ipmbChannel)
                  << "\n";
        return OPENBMC_INVALID_IPMB_CHANNEL;
    }

    if (std::get<IPMI_COMPLETION_CODE>(resData) != 0)
    {
        std::cerr << "IPMI:GetCountCmd fail,CompletionCode = "
                  << static_cast<int>(std::get<IPMI_COMPLETION_CODE>(resData))
                  << "\n";
        return IPMI_ERROR;
    }

    return SUCCESS;
}

int initDieErrorCount(uint8_t ipmbChannel)
{
    IpmbMethodType resData;
    uint8_t netfn = 0x30;   // RAS IPMI OEM netfn
    uint8_t command = 0xfc; // IPMI InitDieCountCmd
    std::vector<uint8_t> sendData;

    int ret = sendIpmbCmd(ipmbChannel, netfn, command, sendData, resData);
    if (ret && std::get<IPMI_COMPLETION_CODE>(resData))
    {
        std::cerr << "Die is not initialized, try again later." << std::endl;
    }

    return ret;
}

int clearModuleErrorCount(uint8_t ipmbChannel, uint8_t moduleID)
{
    IpmbMethodType resData;
    std::vector<uint8_t> sendData = {moduleID};

    return sendIpmbCmd(ipmbChannel, IPMI_OEM_NETFN, IPMI_CLEAR_MODULE_COUNT_CMD,
                       sendData, resData);
}

int getNackCountData(uint8_t ipmbChannel, uint8_t moduleID, uint16_t eventType,
                     uint32_t* moduleCount)
{
    IpmbMethodType resData;

    std::vector<uint8_t> sendData = {moduleID,
                                     static_cast<uint8_t>(eventType >> 8),
                                     static_cast<uint8_t>(eventType & 0xff)};

    int ret = sendIpmbCmd(ipmbChannel, IPMI_OEM_NETFN, IPMI_GET_ERROR_COUNT_CMD,
                          sendData, resData);
    if (ret)
    {
        return ret;
    }
    uint32_t* laneData =
        reinterpret_cast<uint32_t*>(std::get<IPMI_DATA>(resData).data());
    size_t dataSize = std::get<IPMI_DATA>(resData).size() / sizeof(uint32_t);

    for (size_t i = 0; i < dataSize; i++)
    {
        *moduleCount += laneData[i];
    }

    return SUCCESS;
}

int getC2cErrorCount(uint8_t ipmbChannel, struct C2cCountInfo* c2cCount)
{
    IpmbMethodType resData;

    std::vector<uint8_t> sendData;

    int ret = sendIpmbCmd(ipmbChannel, IPMI_OEM_NETFN,
                          IPMI_GET_C2C_ERROR_COUNT_CMD, sendData, resData);
    if (ret)
    {
        return ret;
    }
    else if (std::get<IPMI_DATA>(resData).size() != sizeof(struct C2cCountInfo))
    {
        return FAIL;
    }

    memcpy(c2cCount, std::get<IPMI_DATA>(resData).data(),
           sizeof(struct C2cCountInfo));

    return SUCCESS;
}

int getPCIeErrorCount(uint8_t ipmbChannel, uint8_t moduleID,
                      uint32_t* moduleCount)
{
    if (moduleID > C2C_PCIE5_X8_P0)
        return FAIL;

    int eventSize = sizeof(pcieNackGroupEvent) / sizeof(pcieNackGroupEvent[0]);

    for (int i = 0; i < eventSize; i++)
    {
        uint32_t eventCount = 0;

        if (getNackCountData(ipmbChannel, moduleID, pcieNackGroupEvent[i],
                             &eventCount))
            return FAIL;

        *moduleCount += eventCount;
    }

    return SUCCESS;
}
