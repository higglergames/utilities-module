#pragma once

#include "utf8.hpp"

namespace core
{
    class File
    {
    public:
        template <typename T>
        [[nodiscard]] static T read(const std::filesystem::path& path)
        {
            static_assert(sizeof(typename T::value_type) == 1, "file is read into a buffer of single bytes");

            std::ifstream file { path, std::ios::binary | std::ios::ate };

            if (!file)
            {
                throw std::runtime_error(std::format("failed to open file '{}'", utf8::to_string(path)));
            }

            const std::streamoff size = file.tellg();

            if (size < 0 || !file.seekg(0))
            {
                throw std::runtime_error(std::format("failed to read file '{}'", utf8::to_string(path)));
            }

            T content;
              content.resize(static_cast<std::size_t>(size));

            if (!file.read(reinterpret_cast<char*>(content.data()), size))
            {
                throw std::runtime_error(std::format("failed to read file '{}'", utf8::to_string(path)));
            }

            return content;
        }

        File() = delete;
    };
}