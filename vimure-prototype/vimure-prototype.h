#pragma once

#include <Windows.h>
#include <iostream>
#include <string_view>
#include <type_traits>

constexpr int hk_clip = 1;
constexpr int hk_test = 2;
constexpr int hk_run = 3;

class settings {
public: 
	int fps;
	int dur;

	settings() : fps(60), dur(60) {};
	settings(int fps, int dur) : fps(fps), dur(dur) {};
};

class util {
public:
	template <typename T> requires (std::is_same_v<T, HRESULT> || std::is_same_v<T, BOOL>)
	static bool log(T result, const std::string_view m) {
		bool is_fail = std::is_same_v<T, HRESULT> ? result < 0 : !result;

		std::string_view result_str = is_fail ? "failure: " : "success: ";
		std::ostream& stream = is_fail ? std::cerr : std::cout;

		stream << result_str << m << '\n';

		return !is_fail;
	}
};

class graphics {
public:
	bool init();
};
