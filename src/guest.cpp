#include <wassel/guest.hpp>

#include "guest.h"

#include <memory>
#include <utility>

namespace {

std::string_view view(const guest_string_t& string) {
    if (!string.len)
        return {};
    return {reinterpret_cast<const char*>(string.ptr), string.len};
}

// The C ABI takes mutable pointers even for read-only import arguments.
guest_string_t borrow(std::string_view string) {
    return {reinterpret_cast<uint8_t*>(const_cast<char*>(string.data())), string.size()};
}

} // namespace

std::expected<wassel::sql::Rows, std::string>
wassel::sql::query(std::string_view statement, std::span<const std::string_view> params) {
    auto sql = borrow(statement);
    std::vector<guest_string_t> strings;
    strings.reserve(params.size());
    for (auto param : params)
        strings.push_back(borrow(param));
    guest_list_string_t args{strings.data(), strings.size()};
    guest_list_list_option_string_t result{};
    guest_string_t error{};
    if (!wassel_database_sql_query(&sql, &args, &result, &error)) {
        std::string message(view(error));
        guest_string_free(&error);
        return std::unexpected(std::move(message));
    }

    std::unique_ptr<guest_list_list_option_string_t, decltype(&guest_list_list_option_string_free)>
        release(&result, guest_list_list_option_string_free);
    Rows rows;
    rows.reserve(result.len);
    for (const auto& source : std::span(result.ptr, result.len)) {
        auto& row = rows.emplace_back();
        row.reserve(source.len);
        for (const auto& field : std::span(source.ptr, source.len)) {
            if (field.is_some)
                row.emplace_back(view(field.val));
            else
                row.emplace_back(std::nullopt);
        }
    }
    return rows;
}

extern "C" void exports_wassel_guest_application_handle(
    guest_string_t* method, guest_string_t* path, guest_string_t* body,
    exports_wassel_guest_application_response_t* result) {
    auto response = wassel::handle({view(*method), view(*path), view(*body)});
    guest_string_free(method);
    guest_string_free(path);
    guest_string_free(body);
    // The generated post-return function releases these two copies.
    result->status = response.status;
    guest_string_dup_n(&result->content_type, response.content_type.data(), response.content_type.size());
    guest_string_dup_n(&result->body, response.body.data(), response.body.size());
}
