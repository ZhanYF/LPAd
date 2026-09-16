#ifndef ATRPARSER_H
#define ATRPARSER_H

#include <cstdint>
#include <string>
#include <vector>

constexpr uint8_t T_MASK = 0b00001111;
constexpr uint8_t T_GLOBAL_IDENTIFIER = 15;

class ATRParser
{
public:
    ATRParser(const std::string& atrHex)
    {
        m_atr.reserve(atrHex.length() / 2);

        for (auto i = 0; i < atrHex.length(); i += 2)
        {
            std::string byteString = atrHex.substr(i, 2);
            uint8_t byte = static_cast<uint8_t>(std::stoi(byteString, nullptr, 16));
            m_atr.push_back(byte);
        }
        process();
    }

    ATRParser(const uint8_t* atr, size_t length)
    {
        m_atr.reserve(length);
        for (size_t i = 0; i < length; ++i)
        {
            m_atr.push_back(atr[i]);
        }
        process();
    }

    // todo: maybe expose TA/TB/TC/TDi too?
    void process()
    {
        int index = 1;
        while (index < m_atr.size())
        {
            uint8_t tai, tbi, tci;
            uint8_t t0 = m_atr[index];
            uint8_t type = t0 & T_MASK;
            bool hasTAi = false, hasTBi = false, hasTCi = false;

            // Has TAi
            if ((t0 | 0xEF) == 0xFF)
            {
                tai = m_atr[++index];
                hasTAi = true;
            }

            // Has TBi
            if ((t0 | 0xDF) == 0xFF)
            {
                tbi = m_atr[++index];
                hasTBi = true;

                if (type == T_GLOBAL_IDENTIFIER)
                {
                    uint8_t gID = m_atr[index];
                    // Check if eUICC is supported
                    m_euiccSupported = (gID & (1 << 1) && (gID & (1 << 7)));
                    m_mepSupported = ((gID & (1 << 0)) && (gID & (1 << 7)));
                }
            }

            // Has TCi
            if ((t0 | 0xBF) == 0xFF)
            {
                tci = m_atr[++index];
                hasTCi = true;
            }

            // Has TDi
            if ((t0 | 0x7F) == 0xFF)
            {
                t0 = m_atr[++index];
            }
            else
            {
                break;
            }
        }
    }

    bool euiccSupported() const { return m_euiccSupported; }
    bool mepSupported() const { return m_mepSupported; }

private:
    std::vector<uint8_t> m_atr;

    bool m_euiccSupported = false;
    bool m_mepSupported = false;
};

#endif