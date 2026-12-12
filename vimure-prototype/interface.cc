#include "prot2.hh"
#include <queue>

void VInterface::gloop(VGraphics* g, std::stop_token stop) {
    VCOM com{ COINIT_MULTITHREADED };

    if (!com.check()) {
        close();
        return;
    }

    using hns = std::chrono::duration<long long, std::ratio<1, 10'000'000>>;

    auto start_time = std::chrono::steady_clock::now();

    while (!stop.stop_requested()) {
        if (!g->next())
            break;

        if (!g->conv())
            break;

        ComPtr<ID3D11Texture2D> texture;

		if (!g->copy(texture))
			break;

        auto now = std::chrono::steady_clock::now();

        long long timestamp = std::chrono::duration_cast<hns>(now - start_time).count();

        VFrame frame{ std::move(texture), timestamp };

		mutex.lock();
        if (closed) {
            mutex.unlock();
            break;
        }
		queue.push(std::move(frame));
		mutex.unlock();
		cv.notify_one();
    }

    close();
}


void VInterface::mloop(VMedia* m) {
    VCOM com{ COINIT_MULTITHREADED };

    if (!com.check()) {
        close();
        return;
    }

    while (true) {
        VFrame frame;
        {
            std::unique_lock lock(mutex);

            cv.wait(lock, [this] { return !queue.empty() || closed; });
            if (queue.empty()) break;

            frame = std::move(queue.front());
            queue.pop();
        }

        if (!m->encode(frame.texture)) {
            std::cerr << "encoding failed\n";
            close();
            break;
        }
    }

    // drain and finalize encoder
}

void VInterface::start(VGraphics* g, VMedia* m) {
    if (!g || !m)
        return;

    if (graphics_thread.joinable() || media_thread.joinable())
        return;

	open();

    media_thread = std::jthread([this, m] { mloop(m); });
    graphics_thread = std::jthread([this, g](std::stop_token stop) { gloop(g, stop); });
}

void VInterface::stop() {
	if (graphics_thread.joinable()) {
		graphics_thread.request_stop();
		graphics_thread.join();
	}

	close();

	if (media_thread.joinable())
		media_thread.join();
}

void VInterface::open() {
    mutex.lock();
    closed = false;
    queue = {};
    mutex.unlock();
}

void VInterface::close() {
	mutex.lock();

	closed = true;

	mutex.unlock();

	cv.notify_all();
}