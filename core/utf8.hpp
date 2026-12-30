#pragma once

#include "utf8_sequence.hpp"

namespace core
{
    struct utf8
    {
        [[nodiscard]] static constexpr std::u32string decode(const std::string_view text)
        {
            std::size_t index { };
            std::u32string characters;

            while (index < text.size())
            {
                const auto start = utf8_sequence::read(static_cast<unsigned char>(text[index]));

                if (!start)
                {
                    characters.push_back(replacement_character);
                    index += 1;
                    continue;
                }

                // Each following byte holds 6 more bits. Each is from 80 to BF, except the second, whose range is
                // narrower after some lead bytes.
                auto character = start->character;
                std::size_t offset = 1;

                while (offset < start->length && index + offset < text.size())
                {
                    const auto next = static_cast<unsigned char>(text[index + offset]);

                    const unsigned char lowest  = offset == 1 ? start->second_min : 0x80;
                    const unsigned char highest = offset == 1 ? start->second_max : 0xBF;

                    if (next < lowest || next > highest)
                    {
                        break;
                    }

                    character = character << 6 | (next & 0x3F);

                    ++offset;
                }

                characters.push_back(offset == start->length ? character : replacement_character);

                index += offset;
            }

            return characters;
        }

        [[nodiscard]] static constexpr std::string encode(const std::u32string_view characters)
        {
            std::string text;

            for (auto character : characters)
            {
                if (character > last_character || (character >= first_surrogate && character <= last_surrogate))
                {
                    character = replacement_character;
                }

                // The lead byte says how many bytes follow, and each following byte starts with the bits 10 and holds 6
                // more bits.
                if (character < 0x80)
                {
                    text.push_back(static_cast<char>(character));
                }
                else if (character < 0x800)
                {
                    text.push_back(static_cast<char>(0xC0 | character >> 6));
                    text.push_back(static_cast<char>(0x80 | (character & 0x3F)));
                }
                else if (character < 0x10000)
                {
                    text.push_back(static_cast<char>(0xE0 | character >> 12));
                    text.push_back(static_cast<char>(0x80 | (character >> 6 & 0x3F)));
                    text.push_back(static_cast<char>(0x80 | (character & 0x3F)));
                }
                else
                {
                    text.push_back(static_cast<char>(0xF0 | character >> 18));
                    text.push_back(static_cast<char>(0x80 | (character >> 12 & 0x3F)));
                    text.push_back(static_cast<char>(0x80 | (character >> 6 & 0x3F)));
                    text.push_back(static_cast<char>(0x80 | (character & 0x3F)));
                }
            }

            return text;
        }

        // INFO Unlike path.string(), it never throws for a character the ANSI code page doesn't have.
        [[nodiscard]] static std::string to_string(const std::filesystem::path& path)
        {
            const auto& units = path.native();

            std::u32string characters;
            characters.reserve(units.size());

            for (std::size_t index = 0; index < units.size(); ++index)
            {
                const auto unit = static_cast<char32_t>(units[index]);
                const auto high = unit >= first_surrogate &&
                                  unit <  first_low_surrogate;

                if (high && index + 1 < units.size())
                {
                    if (const auto next = static_cast<char32_t>(units[index + 1]); next >= first_low_surrogate && next <= last_surrogate)
                    {
                        characters.push_back(0x10000 + ((unit - first_surrogate) << 10) + (next - first_low_surrogate));
                        ++index;

                        continue;
                    }
                }

                // A surrogate left on its own becomes U+FFFD in encode.
                characters.push_back(unit);
            }

            return encode(characters);
        }

        [[nodiscard]] static std::filesystem::path to_path(const std::string_view text)
        {
            // Windows keeps paths in UTF-16: characters past U+FFFF take a pair of surrogates.
            std::filesystem::path::string_type units;
            units.reserve(text.size());

            for (const auto character : decode(text))
            {
                if (character < 0x10000)
                {
                    units.push_back(static_cast<wchar_t>(character));
                }
                else
                {
                    const char32_t above = character - 0x10000;

                    units.push_back(static_cast<wchar_t>(first_surrogate + (above >> 10)));
                    units.push_back(static_cast<wchar_t>(first_low_surrogate + (above & 0x3FF)));
                }
            }

            return std::filesystem::path { std::move(units) };
        }

        utf8() = delete;

    private:
        static_assert(sizeof(std::filesystem::path::value_type) == 2, "paths are UTF-16 here, as on Windows");

        // Stands in for broken or impossible characters.
        static constexpr char32_t replacement_character { 0xFFFD };

        // UTF-16 keeps these for its surrogate pairs, so they aren't characters. The first of a pair is below
        // first_low_surrogate, and the second is from there on.
        static constexpr char32_t first_surrogate     { 0xD800 };
        static constexpr char32_t first_low_surrogate { 0xDC00 };
        static constexpr char32_t last_surrogate      { 0xDFFF };

        // The highest value Unicode gives to a character.
        static constexpr char32_t last_character { 0x10FFFF };
    };
}