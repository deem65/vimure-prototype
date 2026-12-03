#include <iostream>
#include <string>	
#include <type_traits>

#include <windows.h>

#include "vimure-prototype.h"

int main() {
	settings settings{};

	HINSTANCE instance = GetModuleHandleW(nullptr);

	util::log(RegisterHotKey(nullptr, hk_clip, MOD_ALT | MOD_NOREPEAT, 'A'), "hotkey-clip registration");
	util::log(RegisterHotKey(nullptr, hk_test, MOD_ALT | MOD_NOREPEAT, 'D'), "hotkey-test registration");
	util::log(RegisterHotKey(nullptr, hk_run, MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'A'), "hotkey-run registration");

	MSG m{};

	while (true) {
		BOOL res = GetMessageW(&m, nullptr, 0, 0);

		if (res == -1)
			return 1;

		if (res == 0)
			break;

		if (m.message == WM_HOTKEY) {
			switch (m.wParam) {
			case hk_run: 
				std::cout << "hk_run triggered\n"; 
				util::log(static_cast<BOOL>(init_graphics()), "graphics init");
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
