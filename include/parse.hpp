#pragma once

#include <expected>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "types.hpp"

namespace stdx::details {

// Функция для парсинга значения с учетом спецификатора формата
template <typename T>
std::expected<T, scan_error>
parse_value_with_format(std::string_view input, std::string_view fmt) {
    /*
    d — в исходной строке на месте плейсхолдера находится целое число;
    s — в исходной строке на месте плейсхолдера находится строка;
    u — в исходной строке на месте плейсхолдера находится натуральное число;
    f — в исходной строке на месте плейсхолдера находится число с плавающей точкой.
    */
    try {
        if (fmt == "%d") {
            if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
                return static_cast<T>(std::stoll(std::string(input)));
            }
        } else if (fmt == "%u") {
            if constexpr (std::is_integral_v<T> && std::is_unsigned_v<T>) {
                return static_cast<T>(std::stoull(std::string(input)));
            }
        } else if (fmt == "%f") {
            if constexpr (std::is_floating_point_v<T>) {
                return static_cast<T>(std::stod(std::string(input)));
            }
        } else if (fmt == "%s") {
            if constexpr (std::is_constructible_v<T, std::string_view>) {
                return T(input);
            }
        }
    } catch (...) {
        return std::unexpected(scan_error{"Conversion error"});
    }
    return std::unexpected(scan_error{"Unsupported format specifier or type"});
}

template <size_t I>
std::expected<std::tuple<>, details::scan_error>
parse_format(const std::vector<std::string_view>& inputs,
          const std::vector<std::string_view>& formats) {
    return std::tuple<>{};
}

template <size_t I, typename T, typename... Ts>
std::expected<std::tuple<T, Ts...>, details::scan_error>
parse_format(const std::vector<std::string_view>& inputs,
          const std::vector<std::string_view>& formats) {
    auto first = parse_value_with_format<T>(inputs[I], formats[I]);
    if (!first) {
        return std::unexpected(first.error());
    }
    auto tail = parse_format<I + 1, Ts...>(inputs, formats);
    if (!tail) {
        return std::unexpected(tail.error());
    }
    return std::tuple_cat(std::make_tuple(*first), *tail);
}




// Функция для проверки корректности входных данных и выделения из обеих строк интересующих данных для парсинга
template <typename... Ts>
std::expected<std::pair<std::vector<std::string_view>, std::vector<std::string_view>>, scan_error>
parse_sources(std::string_view input, std::string_view format) {
    std::vector<std::string_view> format_parts;  // Части формата между {}
    std::vector<std::string_view> input_parts;
    size_t start = 0;
    while (true) {
        size_t open = format.find('{', start);
        if (open == std::string_view::npos) {
            break;
        }
        size_t close = format.find('}', open);
        if (close == std::string_view::npos) {
            break;
        }

        // Если между предыдущей } и текущей { есть текст,
        // проверяем его наличие во входной строке
        if (open > start) {
            std::string_view between = format.substr(start, open - start);
            auto pos = input.find(between);
            if (input.size() < between.size() || pos == std::string_view::npos) {
                return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
            }
            if (start != 0) {
                input_parts.emplace_back(input.substr(0, pos));
            }

            input = input.substr(pos + between.size());
        }

        // Сохраняем спецификатор формата (то, что между {})
        format_parts.push_back(format.substr(open + 1, close - open - 1));
        start = close + 1;
    }

    // Проверяем оставшийся текст после последней }
    if (start < format.size()) {
        std::string_view remaining_format = format.substr(start);
        auto pos = input.find(remaining_format);
        if (input.size() < remaining_format.size() || pos == std::string_view::npos) {
            return std::unexpected(scan_error{"Unformatted text in input and format string are different"});
        }
        input_parts.emplace_back(input.substr(0, pos));
        input = input.substr(pos + remaining_format.size());
    } else {
        input_parts.emplace_back(input);
    }
    return std::pair{format_parts, input_parts};
}

} // namespace stdx::details