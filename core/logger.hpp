#pragma once

namespace core
{
    class Logger
    {
    public:
        template <typename... Arguments>
        static void info(const std::format_string<Arguments...> format, Arguments&&... arguments) noexcept
        {
            write(stdout, format, std::forward<Arguments>(arguments)...);
        }

        template <typename... Arguments>
        static void error(const std::format_string<Arguments...> format, Arguments&&... arguments) noexcept
        {
            write(stderr, format, std::forward<Arguments>(arguments)...);
        }

        Logger() = delete;

    private:
        template <typename... Arguments>
        static void write(FILE* const stream, const std::format_string<Arguments...> format, Arguments&&... arguments) noexcept
        {
            try
            {
                std::println(stream, format, std::forward<Arguments>(arguments)...);
            }
            catch (...)
            {
            }
        }
    };
}