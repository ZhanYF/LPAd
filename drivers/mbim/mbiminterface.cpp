#include "mbiminterface.h"
#include <iostream>

MBIMInterface::MBIMInterface(MbimDevice* device, GMainContext* context, int slotId):
  m_device(device),
  m_context(context),
  m_slotId(slotId)
{
}

int MBIMInterface::connect()
{
    return 0;
}

void MBIMInterface::disconnect()
{
}

int MBIMInterface::logicalChannelOpen(MBIMInterface::Uint8Ptr aid)
{
    g_autoptr(GError) error = NULL;

    auto message = mbim_message_ms_uicc_low_level_access_open_channel_set_new(aid.second, aid.first.get(), 0, 1, &error);
    if (!message)
    {
        std::cout << "Failed to create open channel message: " << error->message << std::endl;
        return -1;
    }

    g_autoptr(MbimMessage) response = mbim_device_command_sync(m_device, m_context, message, &error);
    if (!response)
    {
        std::cout << "Failed to get open channel response: " << error->message << std::endl;
        return -1;
    }

    guint32 channel;
    mbim_message_ms_uicc_low_level_access_open_channel_response_parse(response, nullptr, &channel, nullptr, nullptr, &error);
    if (error)
    {
        std::cout << "Failed to parse open channel response: " << error->message << std::endl;
        return -1;
    }

    m_channelId = channel;

    return channel;
}

void MBIMInterface::logicalChannelClose(int channel)
{
    g_autoptr(GError) error = NULL;

    auto message = mbim_message_ms_uicc_low_level_access_close_channel_set_new(channel, 1, &error);
    if (!message)
    {
        std::cout << "Failed to create close channel message: " << error->message << std::endl;
        return;
    }

    g_autoptr(MbimMessage) response = mbim_device_command_sync(m_device, m_context, message, &error);
    if (!response)
    {
        std::cout << "Failed to get close channel response: " << error->message << std::endl;
        return;
    }

    guint32 status;
    mbim_message_ms_uicc_low_level_access_close_channel_response_parse(response, &status, &error);
    if (error)
    {
        std::cout << "Failed to parse close channel response: " << error->message << std::endl;
        return;
    }

    if (channel == m_channelId)
        m_channelId = -1;
}

MBIMInterface::Uint8Ptr MBIMInterface::transmit(MBIMInterface::Uint8Ptr data)
{
    g_autoptr(GError) error = NULL;

    auto message = mbim_message_ms_uicc_low_level_access_apdu_set_new(m_channelId, MBIM_UICC_SECURE_MESSAGING_NONE, MBIM_UICC_CLASS_BYTE_TYPE_INTER_INDUSTRY, data.second, data.first.get(), &error);
    if (!message)
    {
        std::cout << "Failed to create transmit message: " << error->message << std::endl;
        return {nullptr, 0};
    }

    g_autoptr(MbimMessage) response = mbim_device_command_sync(m_device, m_context, message, &error);
    if (!response)
    {
        std::cout << "Failed to get transmit response: " << error->message << std::endl;
        return {nullptr, 0};
    }

    guint32 status = 0;
    guint32 response_size;
    const guint8* response_data;
    mbim_message_ms_uicc_low_level_access_apdu_response_parse(response, &status, &response_size, &response_data, &error);
    if (error)
    {
        std::cout << "Failed to parse transmit response: " << error->message << std::endl;
        return {nullptr, 0};
    }

    uint8_t* response_copy = (uint8_t*)malloc(response_size + 2);
    memcpy(response_copy, response_data, response_size);
    response_copy[response_size] = status & 0xff;
    response_copy[response_size + 1] = (status >> 8) & 0xff;

    return MBIMInterface::make_uint8_ptr(response_copy, response_size + 2);
}