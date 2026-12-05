#include <iostream>
#include <string>	
#include <type_traits>

#include <windows.h>

#include "vimure-prototype.h"
int main() {
	settings s{};

	HINSTANCE instance = GetModuleHandleW(nullptr);

	util::log(RegisterHotKey(nullptr, hk_clip, MOD_ALT | MOD_NOREPEAT, 'A'), "hotkey-clip registration");
	util::log(RegisterHotKey(nullptr, hk_test, MOD_ALT | MOD_NOREPEAT, 'D'), "hotkey-test registration");
	util::log(RegisterHotKey(nullptr, hk_init, MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'A'), "hotkey-init registration");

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
			case hk_init: 
				util::log(init(&g, &m), "INIT: vimure");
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

bool init(graphics* g, media* m) {
	if (vimure_init)
		return false;

	if (!util::log(g->init(), "INIT: graphics"))
		return false;
	if (!util::log(m->init(), "INIT: media"))
		return false;

	vimure_init = true;
	return true;
}