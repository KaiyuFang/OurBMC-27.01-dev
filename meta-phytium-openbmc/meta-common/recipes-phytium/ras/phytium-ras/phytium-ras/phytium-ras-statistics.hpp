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

#include "phytium-ras-monitor.hpp"
#include "phytium-ras-parse.hpp"

#include <filesystem>
#include <fstream>

#include <boost/asio/io_context.hpp>
#include <cereal/archives/binary.hpp>
#include <cereal/archives/json.hpp>
#include <cereal/cereal.hpp>
#include <cereal/types/map.hpp>
#include <cereal/types/tuple.hpp>
#include <cereal/types/unordered_map.hpp>
#include <cereal/types/variant.hpp>
#include <cereal/types/vector.hpp>
#include <sdbusplus/asio/connection.hpp>
#include <sdbusplus/asio/object_server.hpp>
#include <sdbusplus/asio/sd_event.hpp>
#include <sdbusplus/vtable.hpp>

namespace fs = std::filesystem;

extern const std::map<uint8_t, std::string> rasSeverityMap;

#define RAS_STATISTICS_PATH "/usr/share/phytium-ras/statistics/"

class RasInfoIntf
{
  public:
    RasInfoIntf(std::string objPath,
                std::shared_ptr<sdbusplus::asio::object_server> objServer) :
        objServer(objServer)
    {
        iface = objServer->add_interface(objPath,
                                         "xyz.openbmc_project.Inventory.RAS");

        iface->register_property(
            "Severity", sensorSeverity,
            [this](const std::string& reqProperty,
                   [[maybe_unused]] std::string& property) {
                auto it =
                    std::find_if(rasSeverityMap.begin(), rasSeverityMap.end(),
                                 [&reqProperty](const auto& iter) {
                                     return !iter.second.compare(reqProperty);
                                 });

                if (it == rasSeverityMap.end())
                {
                    return 0;
                }

                sensorSeverity = reqProperty;
                return 1;
            },
            [this]([[maybe_unused]] const std::string& property) {
                return sensorSeverity;
            });

        iface->initialize();
    }
    ~RasInfoIntf()
    {
        objServer->remove_interface(iface);
    }

    void updateDiscreteSensorSeverity(uint8_t cperSeverity)
    {
        if (rasSeverityMap.count(cperSeverity))
        {
            sensorSeverity = "xyz.openbmc_project.Inventory.RAS.Level." +
                             rasSeverityMap.at(cperSeverity);
        }
    }

    std::string sensorSeverity = "xyz.openbmc_project.Inventory.RAS.Level.OK";

  private:
    std::shared_ptr<sdbusplus::asio::dbus_interface> iface;

    std::shared_ptr<sdbusplus::asio::object_server> objServer;
};

class RasStatistics : public RasInfoIntf
{
  public:
    ~RasStatistics()
    {
        objServer->remove_interface(iface);
    }

    RasStatistics(std::string objPath,
                  std::shared_ptr<sdbusplus::asio::object_server> objServer) :
        RasInfoIntf(objPath, objServer), objServer(objServer),
        saveRasValuePath(RAS_STATISTICS_PATH / fs::path(objPath).filename())
    {
        fs::create_directories(RAS_STATISTICS_PATH);

        if (objPath.find("processorSeverity") != std::string::npos)
        {
            addProcessorInterface(objPath);
        }
        else if (objPath.find("memorySeverity") != std::string::npos)
        {
            addMemoryInterface(objPath);
        }
        else if (objPath.find("pcieSeverity") != std::string::npos)
        {
            addPCIeInterface(objPath);
        }
        getStatisticsValue();
    }

    int updateStatisticsValue(std::map<std::string, rasValue>& mapUpdateValue)
    {
        for (auto& propertyMap : mapUpdateValue)
        {
            auto originalValue = rasProperties.find(propertyMap.first);
            if (originalValue != rasProperties.end())
            {
                auto indexRasType = propertyMap.second.index();
                switch (indexRasType)
                {
                    case 0: // CeUeAddressType
                        handleRasValue<CeUeAddressType>(originalValue->second,
                                                        propertyMap.second);
                        break;
                    case 1: // CeUeCountType
                        handleRasValue<CeUeCountType>(originalValue->second,
                                                      propertyMap.second);
                        break;
                    case 2: // PCIeRootInfoType
                        handleRasValue<PCIeRootInfoType>(originalValue->second,
                                                         propertyMap.second);
                        break;
                }
            }
            else
            {
                rasProperties.emplace(propertyMap);
            }
        }

        saveStatisticsValue();
        return 0;
    }

  private:
    std::shared_ptr<sdbusplus::asio::object_server> objServer;

    std::shared_ptr<sdbusplus::asio::dbus_interface> iface;

    std::map<std::string, rasValue> rasProperties;

    fs::path saveRasValuePath;

    void addProcessorInterface(std::string objPath)
    {
        iface = objServer->add_interface(
            objPath, "xyz.openbmc_project.Inventory.RAS.Processor");

        registerRasIntf<CeUeCountType>("C2CNackCount");
        registerRasIntf<CeUeCountType>("ceCount");
        registerRasIntf<CeUeCountType>("ueCount");

        iface->initialize();
    }

    void addMemoryInterface(std::string objPath)
    {
        iface = objServer->add_interface(
            objPath, "xyz.openbmc_project.Inventory.RAS.Memory");

        registerRasIntf<CeUeCountType>("ceCount");
        registerRasIntf<CeUeCountType>("ueCount");
        registerRasIntf<CeUeAddressType>("cePhysicalAddress");
        registerRasIntf<CeUeAddressType>("uePhysicalAddress");

        iface->initialize();
    }

    void addPCIeInterface(std::string objPath)
    {
        iface = objServer->add_interface(
            objPath, "xyz.openbmc_project.Inventory.RAS.PCIe");

        registerRasIntf<CeUeCountType>("PCIeNackCount");
        registerRasIntf<PCIeRootInfoType>("pcieRootInfo");

        iface->initialize();
    }

    int saveStatisticsValue()
    {
        std::ofstream statisticsFile(saveRasValuePath.c_str());
        cereal::JSONOutputArchive oarchive(
            statisticsFile, cereal::JSONOutputArchive::Options::NoIndent());
        oarchive(rasProperties);

        return 0;
    }

    int getStatisticsValue()
    {
        if (fs::exists(saveRasValuePath))
        {
            std::ifstream statisticsFile(saveRasValuePath.c_str());
            cereal::JSONInputArchive iarchive(statisticsFile);
            iarchive(rasProperties);
        }

        return 0;
    }

    template <typename T>
    int registerRasIntf(const std::string& propertyName)
    {
        rasProperties[propertyName] = T{};
        T* iter = std::get_if<T>(&rasProperties[propertyName]);
        iface->register_property(
            propertyName, T{},
            [this, iter](const T& reqProperty, [[maybe_unused]] T& property) {
                *iter = reqProperty;
                saveStatisticsValue();
                return 1;
            },
            [iter]([[maybe_unused]] const T& property) { return *iter; });
        return 0;
    }

    // Correctable or Uncorrectable error count statistics
    int handleSumValue(uint64_t& originalValue, uint64_t& newValue)
    {
        originalValue += newValue;
        return 0;
    }

    // Update the memory physical address and number when the last UE or CE is
    // used
    int handleSumValue(std::tuple<uint64_t, uint64_t>& originalValue,
                       std::tuple<uint64_t, uint64_t>& newValue)
    {
        originalValue = newValue;
        return 0;
    }

    // Error statistics on PCIe root nodes
    int handleSumValue(std::map<uint16_t, std::vector<uint8_t>>& originalValue,
                       std::map<uint16_t, std::vector<uint8_t>>& newValue)
    {
        for (auto& [key, vec] : newValue)
        {
            if (originalValue.count(key) > 0)
            {
                struct PCIeErrorInfo* pOriginalPCIeRasValue =
                    reinterpret_cast<PCIeErrorInfo*>(originalValue[key].data());
                struct PCIeErrorInfo* pNewPCIeRasValue =
                    reinterpret_cast<PCIeErrorInfo*>(vec.data());

                if ((pOriginalPCIeRasValue->deviceID !=
                     pNewPCIeRasValue->deviceID) ||
                    (pOriginalPCIeRasValue->vendorID !=
                     pNewPCIeRasValue->vendorID))
                {
                    // The device in the PCIE slot is changed.
                    // The original value should be discarded and overwritten.
                    originalValue[key] = vec;
                }
                else
                {
                    pOriginalPCIeRasValue->portType =
                        pNewPCIeRasValue->portType;
                    pOriginalPCIeRasValue->cePCIeErrorType |=
                        pNewPCIeRasValue->cePCIeErrorType;
                    pOriginalPCIeRasValue->uePCIeErrorType |=
                        pNewPCIeRasValue->uePCIeErrorType;
                    pOriginalPCIeRasValue->ruePCIeErrorType |=
                        pNewPCIeRasValue->ruePCIeErrorType;
                    pOriginalPCIeRasValue->ceCount += pNewPCIeRasValue->ceCount;
                    pOriginalPCIeRasValue->ueCount += pNewPCIeRasValue->ueCount;
                }
            }
            else
            {
                originalValue.emplace(key, vec);
            }
        }
        return 0;
    }

    template <typename T>
    int handleRasValue(rasValue& vOriginalMapValue, rasValue& vNewMapValue)
    {
        auto& originalMapValue = std::get<T>(vOriginalMapValue);
        auto& newMapValue = std::get<T>(vNewMapValue);

        for (auto& newPairValue : newMapValue)
        {
            auto singlePair = originalMapValue.find(newPairValue.first);
            if (singlePair != originalMapValue.end())
            {
                handleSumValue(singlePair->second, newPairValue.second);
            }
            else
            {
                originalMapValue.insert(newPairValue);
            }
        }

        return 0;
    }
};
