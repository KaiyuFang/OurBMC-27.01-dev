#!/bin/bash

pcie_path="/sys/kernel/config/pci_ep"
pcie_ep="$1"

if [ ! -d ${pcie_path} ]; then
    echo "pcie ep driver not loaded"
    exit 1
fi

cd ${pcie_path}

if [ ! -d "functions/pci_epf_vnet/func1" ]; then
    mkdir -p functions/pci_epf_vnet/func1
    echo 0x16c3 > functions/pci_epf_vnet/func1/vendorid
    echo 0xedda > functions/pci_epf_vnet/func1/deviceid
    echo 32 > functions/pci_epf_vnet/func1/msi_interrupts
fi

if [ ! -d "controllers/${pcie_ep}.ep" ]; then
    echo "controller ${pcie_ep}.ep not found"
    exit 1
fi

ln -s functions/pci_epf_vnet/func1 controllers/${pcie_ep}.ep/
echo 1 > controllers/${pcie_ep}.ep/function_num_map
echo 1 > controllers/${pcie_ep}.ep/start

exit 0
