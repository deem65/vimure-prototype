#pragma once

#include <iostream>
#include <string_view>
#include <type_traits>
#include <mutex>
#include <condition_variable>
#include <queue>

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

constexpr int hk_stop = 1;
constexpr int hk_start = 2;
constexpr int hk_init = 3;

struct VFlags {
	bool vimure_init = false;
	bool vimure_exec = true;
};

struct VFrame {
	ComPtr<ID3D11Texture2D> texture;
	LONGLONG timestamp_hns{};
};

class VSettings {
public: 
	int fps;
	int dur;
	int bitrate{ 12'000'000 };

	VSettings() : fps(60), dur(60) {};
	VSettings(int fps, int dur) : fps(fps), dur(dur) {};
};

class util {
public:
	template <typename T> requires (std::is_same_v<T, HRESULT> || std::is_same_v<T, BOOL> || std::is_same_v<T, bool>)
	static bool log(const T result, const std::string_view m) {
		bool is_fail = std::is_same_v<T, HRESULT> ? result < 0 : static_cast<bool>(!result);
		std::ostream& stream = is_fail ? std::cerr : std::cout;

		stream << (is_fail ? "FAILURE: " : "SUCCESS: ") << m << '\n';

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

class VCOM {
public:
	inline bool check() const {
		return success;
	}

	VCOM(tagCOINIT apartment) {
		success = util::log(CoInitializeEx(nullptr, apartment), "com initialization");
	}

	~VCOM() {
		if (success)
			CoUninitialize();
	}

	VCOM(const VCOM&) = delete;
	VCOM& operator=(const VCOM&) = delete;
	VCOM(VCOM&&) = delete;
	VCOM& operator=(VCOM&&) = delete;

private:
	bool success{ false };
};

class VGraphics {
public:
	bool init();
	bool tape();
	bool next();
	bool conv();
	bool copy(ComPtr<ID3D11Texture2D>& dest);

	D3D11_TEXTURE2D_DESC src{};
	D3D11_TEXTURE2D_DESC dst{};

	D3D11_VIDEO_PROCESSOR_CONTENT_DESC vp_content{};
	D3D11_VIDEO_PROCESSOR_CAPS vp_caps{};
	D3D11_VIDEO_PROCESSOR_OUTPUT_VIEW_DESC vp_output_desc{};
	D3D11_VIDEO_PROCESSOR_INPUT_VIEW_DESC input_desc{};

	DXGI_OUTPUT_DESC output_desc{};

	UINT vp_input_flags{};
	UINT vp_output_flags{};
	UINT timeout_ms{ 60 };
	UINT output_frame_index{ 0 };

	ComPtr<IDXGIFactory1> factory;
	ComPtr<IDXGIAdapter1> adapter;
	ComPtr<IDXGIOutput> output;
	ComPtr<IDXGIOutput1> output1;
	ComPtr<IDXGIOutputDuplication> duplication;
	ComPtr<IDXGIResource> acquired_rsc;
	ComPtr<ID3D11Texture2D> acquired_tex;
	ComPtr<ID3D11Texture2D> copied_tex;
	ComPtr<ID3D11Texture2D> nv12_texture;

	ComPtr<ID3D11VideoDevice> video_device;
	ComPtr<ID3D11VideoContext> video_context;
	ComPtr<ID3D11VideoProcessorEnumerator> vp_enum;
	ComPtr<ID3D11VideoProcessor> video_processor;
	ComPtr<ID3D11VideoProcessorOutputView> nv12_view;
	ComPtr<ID3D11VideoProcessorInputView> input_view;

	ComPtr<ID3D11Device> device;
	ComPtr<ID3D11DeviceContext> immediate;

private:
	bool conv_init();
	void all_desc();
};

class VMedia {
public:
	VSettings s{};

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
	ComPtr<IMFDXGIDeviceManager> manager;
	ComPtr<IMFSample> sample;
	ComPtr<IMFMediaBuffer> buffer;

	UINT32 enc_flags{ MFT_ENUM_FLAG_HARDWARE | MFT_ENUM_FLAG_SORTANDFILTER };
	UINT32 d3d11_aware{ FALSE };
	UINT reset_token{ 0 };

	bool init(ID3D11Device* device);
	bool encode(ComPtr<ID3D11Texture2D>& texture);

	explicit VMedia(VSettings s, ComPtr<ID3D11Texture2D>& texture) : s(s) {
		mf_init = util::log(MFStartup(MF_VERSION), "mf initialization");
	}
	~VMedia() {
		input_t.Reset();
		output_t.Reset();
		encoder.Reset();
		if (mf_init)
			util::log(MFShutdown(), "mf shutdown");
	}

	VMedia(const VMedia&) = delete;
	VMedia& operator=(const VMedia&) = delete;
	VMedia(VMedia&&) = delete;
	VMedia& operator=(VMedia&&) = delete;
};

class VInterface {
public:
	void start(VGraphics* g, VMedia* m);
	void stop();

private:
	void gloop(VGraphics* g, std::stop_token stop);
	void mloop(VMedia* m);

	void close();
	void open();

	std::queue<VFrame> queue;

	std::jthread graphics_thread;
	std::jthread media_thread;

	std::mutex mutex;
	std::condition_variable cv;

	bool closed{};
};

bool init(VFlags* flags, VGraphics* g, VMedia* m);
void exec(VFlags* flags, VGraphics* g, VMedia* m);