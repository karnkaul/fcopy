module;

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <sys/ioctl.h>
#include <unistd.h>
#endif

module fcopy.util;

namespace fcopy {
namespace util {
namespace {
[[nodiscard]] auto elide_filename(std::string_view const filename, std::size_t const max_width) -> std::string {
	if (filename.length() <= max_width) {
		return std::string{filename};
	}

	static constexpr std::string_view midfix_v{"..."};
	auto const total_length = max_width - midfix_v.length();
	auto const prefix_length = total_length / 2;
	auto const suffix_length = total_length - prefix_length;

	auto const prefix = filename.substr(0, prefix_length);
	auto const suffix = filename.substr(filename.size() - suffix_length);

	return std::format("{}{}{}", prefix, midfix_v, suffix);
}

[[nodiscard]] constexpr auto is_ascii(char const c) -> bool { return c >= 32 && c <= 126; }

[[nodiscard]] constexpr auto is_ascii(std::string_view const text) -> bool {
	return std::ranges::all_of(text, [](char const c) {
		return is_ascii(c);
	});
}

class PathElider {
  public:
	static constexpr auto min_width_v{10uz};
	static constexpr std::string_view overflow_prefix_v{".../"};

	[[nodiscard]] auto operator()(fs::path const& path, std::size_t const max_width) -> std::optional<std::string> {
		if (max_width < min_width_v) {
			return {};
		}

		auto full_path = path.generic_string();
		if (!is_ascii(full_path)) {
			return {};
		}

		if (full_path.length() <= max_width) {
			return full_path;
		}

		m_input = Input::create(path);
		auto const min_elided_length =
			std::string_view{".../"}.size() + std::min(std::string_view{"f...e"}.size(), m_input.filename.size());
		if (min_elided_length > max_width) {
			return {};
		}

		m_reverse_output.clear();
		m_remaining_width = max_width - overflow_prefix_v.size();

		fill_output();
		auto ret = std::string{overflow_prefix_v};
		for (auto const& component : std::views::reverse(m_reverse_output)) {
			ret.append(component);
		}

		return ret;
	}

  private:
	struct Input {
		[[nodiscard]] static auto create(fs::path const& path) -> Input {
			auto ret = Input{.filename = path.filename().generic_string()};
			if (path.has_parent_path()) {
				for (auto const& component : path.parent_path()) {
					ret.parent.push_back(component.generic_string());
				}
			}
			return ret;
		}

		std::vector<std::string> parent{};
		std::string filename{};
	};

	void fill_output() {
		if (!push_output(m_input.filename)) {
			push_output(elide_filename(m_input.filename, m_remaining_width));
			return;
		}

		for (auto& component : std::views::reverse(m_input.parent)) {
			if (!push_output(std::move(component))) {
				return;
			}
		}
	}

	auto push_output(std::string component) -> bool {
		auto const length = m_reverse_output.empty() ? component.size() : component.size() + 1;
		if (length > m_remaining_width) {
			return false;
		}

		if (!m_reverse_output.empty() && component != "/") {
			--m_remaining_width;
			m_reverse_output.emplace_back("/");
		}
		m_remaining_width -= component.length();
		m_reverse_output.push_back(std::move(component));
		return true;
	}

	Input m_input{};

	std::vector<std::string> m_reverse_output{};
	std::size_t m_remaining_width{};
};
} // namespace
} // namespace util

auto util::get_terminal_width() -> int {
#ifdef _WIN32
	auto const handle = ::GetStdHandle(STD_OUTPUT_HANDLE);
	auto info = CONSOLE_SCREEN_BUFFER_INFO{};
	if (handle != nullptr && handle != INVALID_HANDLE_VALUE && ::GetConsoleScreenBufferInfo(handle, &info)) {
		return info.srWindow.Right - info.srWindow.Left + 1;
	}
#elif defined(__unix__) || defined(__APPLE__)
	auto ws = winsize{};
	// NOLINTNEXTLINE(cppcoreguidelines-pro-type-vararg)
	if (::ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0) {
		return ws.ws_col;
	}
#endif

	return 0;
}

auto util::build_elided(fs::path const& path, std::size_t const max_width) -> std::optional<std::string> {
	return PathElider{}(path, max_width);
}
} // namespace fcopy
