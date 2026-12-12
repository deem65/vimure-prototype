#include "prot2.hh"
#include <queue>

using namespace std::chrono;

void v_interface::worker_graphics(std::stop_token stop) try {
    v_com com{ COINIT_MULTITHREADED };

    using hns = duration<long long, std::ratio<1, 10'000'000>>;

    auto start_time = steady_clock::now();

    while (!stop.stop_requested()) {
        if (!g->next()) break;
        if (!g->conv()) break;

        ComPtr<ID3D11Texture2D> texture;

        if (!g->copy(texture)) break;

        auto now = steady_clock::now();
        auto timestamp = duration_cast<hns>(now - start_time).count();

        v_frame frame{ std::move(texture), timestamp };
        {
            std::lock_guard lock(mutex);
            if (closed) break;
            queue.push(std::move(frame));
        }
        cv.notify_one();
    }
    close();
} catch (const std::exception& e) {
    std::cerr << "graphics: " << e.what() << '\n';
    close();
} catch (...) {
    close();
}

void v_interface::worker_media() try {
    v_com com{ COINIT_MULTITHREADED };

    while (true) {
        v_frame frame;
        {
            std::unique_lock lock(mutex);
            cv.wait(lock, [this] { return !queue.empty() || closed; });
            if (queue.empty()) break;
            frame = std::move(queue.front());
            queue.pop();
        }

        if (!m->encode(frame.texture)) {
            close();
            break;
        }
    }
} catch (const std::exception& e) {
    std::cerr << "media: " << e.what() << '\n';
    close();
} catch (...) {
    close();
}

void v_interface::start() {
    if (!g || !m)
        return;

    if (graphics_thread.joinable() || media_thread.joinable())
        return;

	open();

    media_thread = std::jthread([this] { worker_media(); });
    graphics_thread = std::jthread([this](std::stop_token stop) { worker_graphics(stop); });
}

void v_interface::stop() {
	if (graphics_thread.joinable()) {
		graphics_thread.request_stop();
		graphics_thread.join();
	}

	close();

	if (media_thread.joinable())
		media_thread.join();
}

void v_interface::open() {
    mutex.lock();
    closed = false;
    queue = {};
    mutex.unlock();
}

void v_interface::close() {
	mutex.lock();
	closed = true;
	mutex.unlock();
	cv.notify_all();
}

bool v_interface::init() {
    if (inited)
        return false;

    if (!util::log(g->init(), "INIT: graphics"))
        return false;
    if (!util::log(m->init(g->device.Get()), "INIT: media"))
        return false;

    inited = true;
    return true;
}