export module fcopy.util;

export import std;

export namespace fcopy::util {
namespace fs = std::filesystem;

[[nodiscard]] auto get_terminal_width() -> int;
[[nodiscard]] auto build_elided(fs::path const& path, std::size_t max_width) -> std::optional<std::string>;
} // namespace fcopy::util
