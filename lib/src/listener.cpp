module fcopy.listener;

import fcopy.util;

namespace fcopy {
namespace {
constexpr std::string_view wrap_v{"[100%]  [1023.4KiB/s]"};
} // namespace

void ProgressPrinterListener::pre_file_copy([[maybe_unused]] Entry const& source, fs::path const& destination) {
	auto const terminal_width = util::get_terminal_width();
	auto const max_width = terminal_width - static_cast<int>(wrap_v.size());
	if (max_width <= 0) {
		m_path = destination.generic_string();
	} else {
		auto path = util::build_elided(destination, static_cast<std::size_t>(max_width));
		m_path = std::move(path).value_or(destination.generic_string());
	}
}

void ProgressPrinterListener::on_file_copy_progress(Progress const& progress) {
	if (!m_line.empty()) {
		clear_line();
	}

	populate_line(progress);
	std::print("{}", m_line);
	std::flush(std::cout);
}

void ProgressPrinterListener::post_file_copy(Progress const& progress, Result<void> const& result) {
	on_file_copy_progress(progress);
	std::println("");

	if (result) {
		return;
	}
	std::println(std::cerr, "{}", result.error().message);
}

void ProgressPrinterListener::clear_line() {
	m_line.assign(m_line.size(), ' ');
	std::print("\r{}\r", m_line);
}

void ProgressPrinterListener::populate_line(Progress const& progress) {
	m_line.clear();
	auto const percent = progress.to_percent();
	std::format_to(std::back_inserter(m_line), "[{}%] {}", percent, m_path);
	if (!progress.transfer_rate.unit.empty()) {
		std::format_to(std::back_inserter(m_line), " [{}/s]", progress.transfer_rate);
	}
}
} // namespace fcopy
