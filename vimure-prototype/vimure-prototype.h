#pragma once

#include <iostream>
#include <string_view>
#include <type_traits>

#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>
#include <mfapi.h>
#include <mfidl.h>

#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "mfplat.lib") 
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")

using Microsoft::WRL::ComPtr;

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
	template <typename T> requires (std::is_same_v<T, HRESULT> || std::is_same_v<T, BOOL> || std::is_same_v<T, bool>)
	static bool log(T result, const std::string_view m) {
		bool is_fail = std::is_same_v<T, HRESULT> ? result < 0 : !result;

		std::string_view result_str = is_fail ? "FAILURE: " : "SUCCESS: ";
		std::ostream& stream = is_fail ? std::cerr : std::cout;

		stream << result_str << m << '\n';

		return !is_fail;
	}
};

class graphics {
public:
	bool init();

	ComPtr<IDXGIFactory1> factory;
	ComPtr<IDXGIAdapter1> adapter;
	ComPtr<IDXGIOutput> output;
	ComPtr<IDXGIOutput1> output1;
	ComPtr<IDXGIOutputDuplication> duplication;

	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> immediate;
};
class media {
public:
	settings s;

	ComPtr<IMFMediaType> video_type;

	bool init();
	bool res(int& l, int& w);

	media(settings s) : s(s) {
		CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	}
	~media() {
		CoUninitialize();
	}
};