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
constexpr int hk_init = 3;

inline bool vimure_init = false;

class settings {
public: 
	int fps;
	int dur;
	int bitrate{ 12'000'000 };

	settings() : fps(60), dur(60) {};
	settings(int fps, int dur) : fps(fps), dur(dur) {};
};

class util {
public:
	template <typename T> requires (std::is_same_v<T, HRESULT> || std::is_same_v<T, BOOL> || std::is_same_v<T, bool>)
	static bool log(T result, const std::string_view m) {
		bool is_fail = std::is_same_v<T, HRESULT> ? result < 0 : static_cast<bool>(!result);

		std::string_view result_str = is_fail ? "FAILURE: " : "SUCCESS: ";
		std::ostream& stream = is_fail ? std::cerr : std::cout;

		stream << result_str << m << '\n';

		return !is_fail;
	}
	static bool res(int& h, int& w) {
		HMONITOR monitor = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);
		MONITORINFO monitor_info{};
		monitor_info.cbSize = sizeof(monitor_info);

		if (!util::log(GetMonitorInfoW(monitor, &monitor_info), "fetch monitor info"))
			return false;

		RECT rect = monitor_info.rcMonitor;

		w = rect.right - rect.left;
		h = rect.bottom - rect.top;

		return true;
	}
	inline static bool hr_to_bool(HRESULT hr) {
		return hr >= 0;
	}
};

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

class graphics {
public:
	bool init();
	bool tape();
	bool acquire_next();

	UINT timeout_ms{60};

	ComPtr<IDXGIFactory1> factory;
	ComPtr<IDXGIAdapter1> adapter;
	ComPtr<IDXGIOutput> output;
	ComPtr<IDXGIOutput1> output1;
	ComPtr<IDXGIOutputDuplication> duplication;
	ComPtr<IDXGIResource> acquired_rsc;
	ComPtr<ID3D11Texture2D> acquired_tex;
	ComPtr<ID3D11Texture2D> copied_tex;

	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> immediate;
};

class media {
public:
	settings s{};

	bool mf_init{};

	GUID vid_input_format{ MFVideoFormat_NV12 };
	GUID vid_output_format{ MFVideoFormat_H264 };
	GUID video{ MFMediaType_Video };
	GUID audio{ MFMediaType_Audio };
	GUID encoder_id{ MFT_CATEGORY_VIDEO_ENCODER };

	ComPtr<IMFMediaType> input_t;
	ComPtr<IMFMediaType> output_t;
	ComPtr<IMFTransform> encoder;
	ComPtr<IMFAttributes> attributes;

	UINT32 enc_flags{ MFT_ENUM_FLAG_HARDWARE | MFT_ENUM_FLAG_SORTANDFILTER };

	bool init();

	explicit media(settings s) : s(s) {
		mf_init = util::log(MFStartup(MF_VERSION), "mf initialization");
	}
	~media() {
		input_t.Reset();
		output_t.Reset();
		encoder.Reset();
		if (mf_init)
			util::log(MFShutdown(), "mf shutdown");
	}

	media(const media&) = delete;
	media& operator=(const media&) = delete;
	media(media&&) = delete;
	media& operator=(media&&) = delete;
};

bool init(graphics* g, media* m);