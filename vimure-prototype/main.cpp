#include <iostream>
#include <string>	
#include <type_traits>

#include <windows.h>

#include "vimure-prototype.h"
class com_wrapper {
public:
	bool success;

	com_wrapper(tagCOINIT apartment) {
		success = util::log(CoInitializeEx(nullptr, apartment), "com initialization");
	}
	~com_wrapper() {
		if (success)
			CoUninitialize();
	}
	com_wrapper(const com_wrapper&) = delete;
	com_wrapper& operator=(const com_wrapper&) = delete;
	com_wrapper(com_wrapper&&) = delete;
	com_wrapper& operator=(com_wrapper&&) = delete;

};
int main() {
	settings s{};

	HINSTANCE instance = GetModuleHandleW(nullptr);

	util::log(RegisterHotKey(nullptr, hk_clip, MOD_ALT | MOD_NOREPEAT, 'A'), "hotkey-clip registration");
	util::log(RegisterHotKey(nullptr, hk_test, MOD_ALT | MOD_NOREPEAT, 'D'), "hotkey-test registration");
	util::log(RegisterHotKey(nullptr, hk_run, MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'A'), "hotkey-run registration");

	com_wrapper com{ COINIT_MULTITHREADED };
	if (!com.success)
		return 1;
	graphics g{};
	media m{s};

	MSG wmsg{};

	while (true) {
		BOOL res = GetMessageW(&wmsg, nullptr, 0, 0);

		if (res == -1)
			return 1;

		if (res == 0)
			break;

		if (wmsg.message == WM_HOTKEY) {
			switch (wmsg.wParam) {
			case hk_run: 
				std::cout << "hk_run triggered\n"; 
				if (!util::log(g.init(), "init graphics"))
					return 1;
				if (!util::log(m.init(), "init media"))
					return 1;
				break;
			case hk_test:
				std::cout << "hk_test triggered\n";
				break;
			case hk_clip:
				std::cout << "hk_clip triggered\n";
				break;
			}
		}
	}
}
