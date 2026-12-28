# Wassel C++ guest SDK

Implement `wassel::handle` in a C++23 translation unit:

```cpp
#include <wassel/guest.hpp>

wassel::Response wassel::handle(Request request) {
    if (request.path != "/name")
        return {404, "text/plain", "Not found"};
    auto rows = sql::query("SELECT current_database()::text");
    if (!rows || rows->empty() || rows->front().empty() || !rows->front()[0])
        return {500, "text/plain", "Missing name"};
    return {200, "text/plain", *rows->front()[0]};
}
```

Request views are valid until `handle` returns. Responses and database results
own their strings. `sql::query` returns `std::expected<Rows, std::string>`:
errors contain the database message, and each row contains nullable UTF-8
strings in query order. Pass `$1`, `$2`, … as placeholders and bind the
values in a `std::array<std::string_view, N>` or another contiguous range of
string views. Parameters only need to live for the duration of the call.

## Building

The [Rust SDK's `p3` directory](https://github.com/wasselteam/sdk-rust/tree/article/p3)
provides the shared `wassel:guest/guest@0.1.0` world, the SQL interface, and
the transport linker. Check out its `article` branch alongside `sdk-cpp`.
Save the example above as `app.cpp` in `sdk-cpp` and run the commands below
from there.

The build uses Zig 0.17.1 for Clang and libc++, `wit-bindgen` 0.64.1 with
the C generator, and `wasm-tools` 1.264.0. The linker also requires Bash,
`flock`, Cargo, and Rust with the `wasm32-unknown-unknown` target installed.

```sh
P3=../sdk-rust/p3
mkdir -p build
wit-bindgen c --world guest --out-dir build "$P3/guest-wit"
zig cc -target wasm32-wasi -O3 -c build/guest.c -o build/guest.o
zig c++ -target wasm32-wasi -std=c++23 -O3 -fno-exceptions -mexec-model=reactor \
    -Iinclude -Ibuild src/guest.cpp app.cpp build/guest.o build/guest_component_type.o \
    -Wl,--strip-all,-z,stack-size=131072 -o build/core.wasm
wasm-tools component new build/core.wasm \
    --adapt wasi_snapshot_preview1=no-fds.wat -o build/guest.wasm
"$P3/link.sh" build/guest.wasm build/plugin.wasm
wasm-tools component wit build/plugin.wasm
```

The intermediate component imports only SQL and exports
`wassel:guest/application@0.1.0`. `no-fds.wat` returns the WASI bad-descriptor
error for the three stdio functions linked by libc++. The guest world has no
filesystem or console access. The link step supplies the native WASI HTTP 0.3
transport.
