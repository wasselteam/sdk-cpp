#pragma once

#include <cstdint>
#include <expected>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace wassel {

// Views borrow the current call's UTF-8 input. Copy anything kept after handle.
struct Request {
    std::string_view method;
    std::string_view path;
    std::string_view body;
};

struct Response {
    std::uint16_t status;
    std::string content_type;
    std::string body;
};

// Implement this function in the guest application.
Response handle(Request request);

namespace sql {

using Row = std::vector<std::optional<std::string>>;
using Rows = std::vector<Row>;

// Positional text parameters ($1, $2, ...); SQL NULL is std::nullopt.
[[nodiscard]] std::expected<Rows, std::string>
query(std::string_view statement, std::span<const std::string_view> params = {});

} // namespace sql
} // namespace wassel
