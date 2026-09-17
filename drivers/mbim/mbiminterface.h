#ifndef MBIMINTERFACE_H
#define MBIMINTERFACE_H

#include <euicc_interface.h>
#include <libmbim-glib.h>
#include "mbim.h"

class MBIMInterface : public EuiccInterface
{
public:
    MBIMInterface(MbimDevice* device, GMainContext* context, int slotId);

    int slotId() const override { return m_slotId; }

    bool needsChannelDrop() override { return false; }
    void setupRefresh() override {}
    void waitForRefresh() override {}

    int connect() override;
    void disconnect() override;
    int logicalChannelOpen(Uint8Ptr aid) override;
    void logicalChannelClose(int channel) override;
    Uint8Ptr transmit(Uint8Ptr data) override;

private:
    MbimDevice* m_device;
    GMainContext* m_context;
    int m_slotId;
    int m_channelId = -1;
};

#endif