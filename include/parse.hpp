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
concept ParseСoncepts =
    std::same_as<std::remove_cvref_t<T>, int8_t>   || std::same_as<std::remove_cvref_t<T>, int16_t>   ||
    std::same_as<std::remove_cvref_t<T>, int32_t>  || std::same_as<std::remove_cvref_t<T>, int64_t>   ||
    std::same_as<std::remove_cvref_t<T>, uint8_t>  || std::same_as<std::remove_cvref_t<T>, uint16_t>  ||
    std::same_as<std::remove_cvref_t<T>, uint32_t> || std::same_as<std::remove_cvref_t<T>, uint64_t>  ||
    std::same_as<std::remove_cvref_t<T>, float>    || std::same_as<std::remove_cvref_t<T>, double>    ||
    std::same_as<std::remove_cvref_t<T>, std::string> || std::same_as<std::remove_cvref_t<T>, std::string_view>;

template <ParseСoncepts T>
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


template <typename... Ts, size_t... I>
std::expected<std::tuple<Ts...>, scan_error>
parse_format_impl(const std::vector<std::string_view>& inputs, const std::vector<std::string_view>& formats, std::index_sequence<I...>) {
    std::tuple<std::expected<std::remove_cvref_t<Ts>, scan_error>...> tmps{
        parse_value_with_format<std::remove_cvref_t<Ts>>(inputs[I], formats[I])...
    };
    if ((... && std::get<I>(tmps).has_value())) {
        return std::make_tuple(*std::get<I>(tmps)...);
    } else {
        scan_error err;
        ((void)((!std::get<I>(tmps).has_value() && (err = std::get<I>(tmps).error(), true))), ...);
        return std::unexpected(err);
    }
}

template <typename... Ts>
std::expected<std::tuple<Ts...>, scan_error>
parse_format(const std::vector<std::string_view>& inputs, const std::vector<std::string_view>& formats) {
    if (inputs.size() != sizeof...(Ts) || formats.size() != sizeof...(Ts))
        return std::unexpected(scan_error{"wrong args count"});
    return parse_format_impl<Ts...>(inputs, formats, std::index_sequence_for<Ts...>{});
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