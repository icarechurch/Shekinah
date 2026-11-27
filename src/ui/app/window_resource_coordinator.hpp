#pragma once

#include <cstddef>
#include <functional>
#include <memory>

namespace shekinah::ui {

class WindowResourceCoordinator final {
public:
    WindowResourceCoordinator();
    ~WindowResourceCoordinator();

    WindowResourceCoordinator(const WindowResourceCoordinator&) = delete;
    WindowResourceCoordinator& operator=(const WindowResourceCoordinator&) = delete;
    WindowResourceCoordinator(WindowResourceCoordinator&&) = delete;
    WindowResourceCoordinator& operator=(WindowResourceCoordinator&&) = delete;

    void set_purge_callback(std::function<void()> purge_callback);
    void sample(std::size_t working_set_bytes);

    [[nodiscard]] std::size_t last_working_set_bytes() const noexcept;
    [[nodiscard]] bool live_media_admitted() const noexcept;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace shekinah::ui
