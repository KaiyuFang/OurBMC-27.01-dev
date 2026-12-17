#!/bin/sh

# Set mctpi2c link up and assign local address.
readonly LOCAL_EID=8

# The NICs are on the i2c bus${I2C_START} to bus${I2C_END}.
bus_num="${I2C_START}"
while [ "${bus_num}" -le "${I2C_END}" ]
do
    mctp link set "mctpi2c${bus_num}" up
    mctp addr add "${LOCAL_EID}" dev "mctpi2c${bus_num}"
    bus_num=$((bus_num + 1))
done
