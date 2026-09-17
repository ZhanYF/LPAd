#include "mbim.h"
#include "mbimmodem.h"

bool MBIMDriver::usable()
{
    return g_file_test("/dev/wwan0mbim0", G_FILE_TEST_EXISTS);
}

MBIMDriver::MBIMDriver()
{
    m_modems.push_back(std::make_shared<MBIMModem>());
}

std::vector<std::shared_ptr<ModemInterface>> MBIMDriver::getModems() const
{
    return m_modems;
}