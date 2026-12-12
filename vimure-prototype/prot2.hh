#pragma once

#include <iostream>
#include <string_view>
#include <type_traits>
#include <mutex>
#include <condition_variable>
#include <queue>
#include <optional>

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
		MONITORINFO mi{};
		mi.cbSize = sizeof(mi);

		if (!util::log(GetMonitorInfoW(monitor, &mi), "fetch monitor info"))
			return false;

		RECT rect = mi.rcMonitor;

		w = rect.right - rect.left;
		h = rect.bottom - rect.top;

		return true;
	}
	inline static bool hr_to_bool(HRESULT hr) {
		return hr >= 0;
	}
};

class v_hotkeys {
public:
	v_hotkeys() {
		try {
			bool stop = add(hk_stop, MOD_ALT | MOD_NOREPEAT, 'D');
			bool start = add(hk_start, MOD_ALT | MOD_NOREPEAT, 'S');
			bool init = add(hk_init, MOD_ALT | MOD_SHIFT | MOD_NOREPEAT, 'A');

			util::log(stop, "hotkey-stop registration");
			util::log(start, "hotkey-start registration");
			util::log(init, "hotkey-init registration");

			if (!(stop && start && init))
				throw std::runtime_error("hotkey registration failed");
		}
		catch (...) {
			clear();
			throw;
		}
	}

	v_hotkeys(const v_hotkeys&) = delete;
	v_hotkeys& operator=(const v_hotkeys&) = delete;

	bool add(const int id, const unsigned int modifiers, const unsigned int key) {
		ids.push_back(id);

		if (!RegisterHotKey(nullptr, id, modifiers, key)) {
			ids.pop_back();
			return false;
		}

		return true;
	}

	bool remove(const int id) {
		for (auto it = ids.begin(); it != ids.end(); ++it) {
			if (*it == id) {
				if (!UnregisterHotKey(nullptr, id))
					return false;

				ids.erase(it);
				return true;
			}
		}

		return false;
	}

	std::optional<int> wait() {
		MSG msg{};

		while (true) {
			int res = GetMessageW(&msg, nullptr, 0, 0);

			if (res == -1)
				throw std::runtime_error("GetMessageW failed");

			if (res == 0)
				return std::nullopt;

			if (msg.message == WM_HOTKEY)
				return static_cast<int>(msg.wParam);
		}
	}

	~v_hotkeys() {
		clear();
	}

private:
	std::vector<int> ids;

	void clear() noexcept {
		for (int id : ids)
			UnregisterHotKey(nullptr, id);

		ids.clear();
	}
};

struct v_frame {
	ComPtr<ID3D11Texture2D> texture;
	long long timestamp_hns{};
};

class v_settings {
public: 
	int fps;
	int dur;
	int bitrate{ 12'000'000 };

	v_settings() : fps(60), dur(60) {};
	v_settings(int fps, int dur) : fps(fps), dur(dur) {};
};

class v_com {
public:
	explicit v_com(tagCOINIT apartment) {
		if (CoInitializeEx(nullptr, apartment) < 0)
			throw std::runtime_error("com init failed");
	}

	~v_com() {
		CoUninitialize();
	}

	v_com(const v_com&) = delete;
	v_com& operator=(const v_com&) = delete;
	v_com(v_com&&) = delete;
	v_com& operator=(v_com&&) = delete;
};

class v_duplication_wrapper {
public:
	DXGI_OUTDUPL_FRAME_INFO info{};

	D3D11_TEXTURE2D_DESC acquired_desc{};
	D3D11_TEXTURE2D_DESC copied_desc{};

	ComPtr<IDXGIOutputDuplication>* duplication;

	inline bool check() const {
		return util::hr_to_bool(success);
	}

	v_duplication_wrapper(ComPtr<IDXGIOutputDuplication>& duplication, ComPtr<IDXGIResource>& copy, UINT timeout_ms) {
		success = duplication->AcquireNextFrame(timeout_ms, &info, &copy);

		// com is a terrible terrible terrible api
		this->duplication = std::addressof(duplication);
	}
	~v_duplication_wrapper() {
		if (util::hr_to_bool(success))
			(*duplication)->ReleaseFrame();
	}

private:
	HRESULT success{};
};

class v_graphics {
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

class v_media {
public:
	v_settings& s;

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
	UINT32 reset_token{ 0 };

	bool init(ID3D11Device* device);
	bool encode(ComPtr<ID3D11Texture2D>& texture);

	explicit v_media(v_settings& s) : s(s) {
		mf_init = util::log(MFStartup(MF_VERSION), "mf initialization");
	}

	~v_media() {
		input_t.Reset();
		output_t.Reset();
		encoder.Reset();
		if (mf_init)
			util::log(MFShutdown(), "mf shutdown");
	}

	v_media(const v_media&) = delete;
	v_media& operator=(const v_media&) = delete;
	v_media(v_media&&) = delete;
	v_media& operator=(v_media&&) = delete;
};

class v_interface {
public:
	explicit v_interface(v_graphics* g, v_media* m) : g(g), m(m) {}

	bool init();
	void start();
	void stop();
	//void deinit();

private:
	v_graphics* g;
	v_media* m;

	void worker_graphics(std::stop_token stop);
	void worker_media();

	void close();
	void open();

	std::queue<v_frame> queue;

	std::jthread graphics_thread;
	std::jthread media_thread;

	std::mutex mutex;
	std::condition_variable cv;

	bool inited{ false };
	bool closed{};
};

class v_lua {
public:
	v_lua(v_settings* setttings, v_interface* api) : settings(settings), api(api) {}

private:
	v_settings* settings{};
	v_interface* api{};
};