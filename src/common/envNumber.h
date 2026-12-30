#ifndef KYTY_COMMON_ENV_NUMBER_H_
#define KYTY_COMMON_ENV_NUMBER_H_

#include <cstdint>
#include <cstdlib>
#include <limits>
#include <optional>
#include <string_view>

namespace Common {

// A whole number as it is written in a KYTY_* variable: decimal digits only, no sign, no spaces,
// no suffix and no overflow. Empty and malformed values are rejected, so a typo falls back to the
// default instead of silently becoming 0 or the largest value.
[[nodiscard]] inline std::optional<uint64_t> ParseWhole(std::string_view text) noexcept {
	if (text.empty()) {
		return std::nullopt;
	}
	uint64_t value = 0;
	for (const char c: text) {
		if (c < '0' || c > '9') {
			return std::nullopt;
		}
		const auto digit = static_cast<uint64_t>(c - '0');
		if (value > (std::numeric_limits<uint64_t>::max() - digit) / 10) {
			return std::nullopt;
		}
		value = value * 10 + digit;
	}
	return value;
}

// The value of a KYTY_* variable, or nothing if it is unset, empty or malformed.
[[nodiscard]] inline std::optional<uint64_t> EnvWhole(const char* name) noexcept {
	const char* value = std::getenv(name);
	return value != nullptr ? ParseWhole(value) : std::nullopt;
}

} // namespace Common

#endif /* KYTY_COMMON_ENV_NUMBER_H_ */
