#ifndef MBIMMODEM_H
#define MBIMMODEM_H

#include <modem_interface.h>
#include "mbim.h"

class MBIMModem : public ModemInterface
{
public:
    MBIMModem();
    ~MBIMModem() = default;

    std::string modemName() const override { return "mbim0"; }

    MEPMode supportedMEPMode() const override;

    std::vector<PhysicalSlot> getPhysicalSlots() const override;

    std::vector<LogicalSlot> getLogicalSlots() const override;

    void setSlotMapping(int logicalSlotId, int physicalSlotId) override;

    std::vector<std::shared_ptr<EuiccInterface>> euiccInterfaces() const override;

    void addEuiccInterfacesChangedCallbacks(std::function<void(std::shared_ptr<EuiccInterface>)> addedCallback, std::function<void(int)> removedCallback) override
    {
    }

private:
    MbimDevice* m_device;
    GMainContext* m_context;

    std::vector<PhysicalSlot> m_physicalSlots;
    std::vector<LogicalSlot> m_logicalSlots;
    std::vector<std::shared_ptr<EuiccInterface>> m_euiccInterfaces;
};

#endif