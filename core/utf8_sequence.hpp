#pragma once

namespace core
{
    struct utf8_sequence
    {
        [[nodiscard]] static constexpr std::optional<utf8_sequence> read(const unsigned char lead)
        {
            // INFO 80 to BF only follow a lead byte, C0 and C1 could only start a character that fits in one byte, and F5 to FF one above U+10FFFF.
            if ((lead >= 0x80 && lead < 0xC2) || lead > 0xF4)
            {
                return std::nullopt;
            }

            if (lead < 0x80)
            {
                return utf8_sequence { .length = 1, .character = lead };
            }

            if (lead < 0xE0)
            {
                return utf8_sequence { .length = 2, .character = static_cast<char32_t>(lead & 0x1F) };
            }

            if (lead < 0xF0)
            {
                // INFO After E0, below A0 would fit in two bytes. After ED, above 9F would be a surrogate.
                const unsigned char second_lowest  = lead == 0xE0 ? 0xA0 : 0x80;
                const unsigned char second_highest = lead == 0xED ? 0x9F : 0xBF;

                return utf8_sequence { .length = 3, .character = static_cast<char32_t>(lead & 0x0F), .second_min = second_lowest, .second_max = second_highest };
            }

            // INFO After F0, below 90 would fit in three bytes. After F4, above 8F would be past U+10FFFF.
            const unsigned char second_lowest  = lead == 0xF0 ? 0x90 : 0x80;
            const unsigned char second_highest = lead == 0xF4 ? 0x8F : 0xBF;

            return utf8_sequence { .length = 4, .character = static_cast<char32_t>(lead & 0x07), .second_min = second_lowest, .second_max = second_highest };
        }

        std::size_t   length     { };
        char32_t      character  { };
        unsigned char second_min { 0x80 };
        unsigned char second_max { 0xBF };
    };
}