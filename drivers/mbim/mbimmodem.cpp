#include "mbimmodem.h"
#include "mbiminterface.h"
#include <libmbim-glib.h>
#include <iostream>

MBIMModem::MBIMModem()
{
    g_autoptr(GError) error = nullptr;

    m_context = g_main_context_new();
    m_device = mbim_device_new_from_path(g_file_new_for_path("/dev/wwan0mbim0"), m_context, &error);
    mbim_device_open_sync(m_device, MBIM_DEVICE_OPEN_FLAGS_NONE, m_context, &error);

    auto message = mbim_message_ms_basic_connect_extensions_sys_caps_query_new(nullptr);
    g_autoptr(MbimMessage) syscaps = mbim_device_command_sync(m_device, m_context, message, &error);
    if (!syscaps)
    {
        std::cout << "Failed to get sys caps: " << error->message << std::endl;
        return;
    }

    guint32 logicalSlotCount, physicalSlotCount;

    mbim_message_ms_basic_connect_extensions_sys_caps_response_parse(syscaps, &logicalSlotCount, &physicalSlotCount, nullptr, nullptr, &error);

    message = mbim_message_ms_basic_connect_extensions_device_slot_mappings_query_new(nullptr);
    g_autoptr(MbimMessage) mappings = mbim_device_command_sync(m_device, m_context, message, &error);
    if (!mappings)
    {
        std::cout << "Failed to get slot mappings: " << error->message << std::endl;
        return;
    }

    g_autoptr(MbimSlotArray) slotArray = nullptr;
    guint32 mapCount = 0;
    mbim_message_ms_basic_connect_extensions_device_slot_mappings_response_parse(mappings, &mapCount, &slotArray, &error);

    m_logicalSlots.reserve(logicalSlotCount);
    m_physicalSlots.reserve(physicalSlotCount);

    for (auto i = 0; i < physicalSlotCount; ++i)
    {
        auto message = mbim_message_ms_basic_connect_extensions_slot_info_status_query_new(i, &error);
        g_autoptr(MbimMessage) slotInfo = mbim_device_command_sync(m_device, m_context, message, &error);
        if (!slotInfo)
        {
            std::cout << "Failed to get slot info for physical slot " << i << ": " << error->message << std::endl;
            continue;
        }

        MbimUiccSlotState state;
        mbim_message_ms_basic_connect_extensions_slot_info_status_response_parse(slotInfo, nullptr, &state, &error);

        std::cout << "Physical slot " << i << " state: " << state << std::endl;

        PhysicalSlot slot;
        slot.slotId = i;
        slot.type = (state == MBIM_UICC_SLOT_STATE_ACTIVE_ESIM || state == MBIM_UICC_SLOT_STATE_ACTIVE_ESIM_NO_PROFILES) ? SlotType::SLOT_TYPE_EUICC : SlotType::SLOT_TYPE_UICC;
        m_physicalSlots.push_back(slot);
    }

    for (auto i = 0; i < mapCount; ++i)
    {
        LogicalSlot slot;
        slot.slotId = i;
        slot.physicalSlotId = slotArray[i]->slot;
        m_logicalSlots.push_back(slot);

        std::cout << "Logical slot " << i << " mapped to physical slot " << slot.physicalSlotId << std::endl;
    }

    for (const auto& logicalSlot : m_logicalSlots)
    {
        if (m_physicalSlots[logicalSlot.physicalSlotId].type == SlotType::SLOT_TYPE_EUICC)
        {
            m_euiccInterfaces.push_back(std::make_shared<MBIMInterface>(m_device, m_context, logicalSlot.physicalSlotId));
        }
    }
}

MBIMModem::MEPMode MBIMModem::supportedMEPMode() const
{
    return MEPMode::NONE;
}

std::vector<PhysicalSlot> MBIMModem::getPhysicalSlots() const
{
    return m_physicalSlots;
}

std::vector<LogicalSlot> MBIMModem::getLogicalSlots() const
{
    return m_logicalSlots;
}

void MBIMModem::setSlotMapping(int logicalSlotId, int physicalSlotId)
{
    g_autoptr(GError) error = nullptr;

    g_autoptr(GPtrArray) new_slot_array = g_ptr_array_new_with_free_func(g_free);
    MbimSlot *new_slot = g_new(MbimSlot, 1);
    new_slot->slot = physicalSlotId;
    g_ptr_array_add(new_slot_array, new_slot);

    auto message = mbim_message_ms_basic_connect_extensions_device_slot_mappings_set_new(new_slot_array->len, (const MbimSlot **)new_slot_array->pdata, &error);
    if (!message)
    {
        std::cout << "Failed to create set slot mapping message: " << error->message << std::endl;
        return;
    }

    g_autoptr(MbimMessage) response = mbim_device_command_sync(m_device, m_context, message, &error);
    if (!response)
    {
        std::cout << "Failed to get set slot mapping response: " << error->message << std::endl;
        return;
    }

    guint32 slot_count;
    g_autoptr(MbimSlotArray) updated_slots = NULL;
    if (!mbim_message_ms_basic_connect_extensions_device_slot_mappings_response_parse(response, &slot_count,
                                                                                      &updated_slots, &error)) {
        std::cout << "Failed to parse set slot mapping response: " << error->message << std::endl;
        return;
    }

    m_logicalSlots[logicalSlotId].physicalSlotId = physicalSlotId;
}

std::vector<std::shared_ptr<EuiccInterface>> MBIMModem::euiccInterfaces() const
{
    return m_euiccInterfaces;
}