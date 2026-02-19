#pragma once

#include "parameters.hpp"
#include "pca9554.hpp"

class Nv3052c {
public:
    explicit Nv3052c(Pca9554 &pca);

    void hardwareReset(int pulse_ms, int after_reset_ms);
    void initialize(const ParameterSet &params);

private:
    void writeCommand(uint8_t cmd, uint8_t data);
    void applyDynamicRegisters(const ParameterSet &params);

    Pca9554 &pca_;
};
