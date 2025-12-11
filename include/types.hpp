#pragma once

#include <tuple>
#include <string>
#include <string_view>
#include <type_traits>
#include <cstdint>

namespace stdx::details {

// Класс для хранения ошибки неуспешного сканирования

struct scan_error {
    std::string message;
    
    scan_error(std::string m = {}) : message(std::move(m)) {}
};

// Шаблонный класс для хранения результатов успешного сканирования

template <typename... Ts>
struct scan_result {
    std::tuple<Ts...> vals;

    template <size_t I>
    decltype(auto) values() const {
        return std::get<I>(vals);
    }
};

} // namespace stdx::details
