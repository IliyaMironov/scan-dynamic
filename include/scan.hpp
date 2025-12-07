#pragma once

#include "parse.hpp"
#include "types.hpp"

namespace stdx {

// замените болванку функции scan на рабочую версию
template <typename... Ts>
std::expected<details::scan_result<Ts...>, details::scan_error> scan(std::string_view input, std::string_view format) {
    auto res = stdx::details::parse_sources<Ts...>(input, format);
    if (!res) {
        return std::unexpected(res.error());
    }

    auto [format_parts, input_parts] = *res;

    if (format_parts.size() != sizeof...(Ts) ||
        input_parts.size()  != sizeof...(Ts)) {
        return std::unexpected(details::scan_error{"Number of parsed parts mismatch"});
    }

    auto out = stdx::details::parse_format<0, Ts...>(input_parts, format_parts);
    if(!out) {
        return std::unexpected(out.error());
    }
    details::scan_result<Ts...> result{*out};
    return result;
}

} // namespace stdx
