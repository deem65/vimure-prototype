#include <iostream>
#include <Windows.h>
#include <mfapi.h>

#include "vimure-prototype.h"

#pragma comment(lib, "mfplat.lib") 
#pragma comment(lib, "mfuuid.lib")

bool media::init() {
	if (!util::log(MFStartup(MF_VERSION), "mf initialization"))
		return false;

	if (!util::log(MFCreateMediaType(&video_type), "create media type"))
		return false;

	if (!util::log(video_type->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video), "assign major media type: video"))
		return false;

	if (!util::log(video_type->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_NV12), "assign sub media type: nv12"))
		return false;

	int h{}, w{};
	if (!util::log(res(h, w), "find user resolution"))
		return false;

	if (!util::log(MFSetAttributeSize(video_type.Get(), MF_MT_FRAME_SIZE, w, h), "set frame size"))
		return false;

	if (!util::log(MFSetAttributeRatio(video_type.Get(), MF_MT_FRAME_RATE, s.fps, 1), "set frame rate"))
		return false;

	return true;
}
bool media::res(int& h, int& w) {
	HMONITOR monitor = MonitorFromWindow(nullptr, MONITOR_DEFAULTTOPRIMARY);
	MONITORINFO monitor_info{};
	monitor_info.cbSize = sizeof(monitor_info);

	if (!util::log(GetMonitorInfoW(monitor, &monitor_info), "fetch monitor info"))
		return false;

	RECT rect = monitor_info.rcMonitor;

	w = rect.right - rect.left;
	h = rect.bottom - rect.top;

	return true;
}