#pragma once

#include <cstddef>
#include <functional>
#include <memory>

namespace shekinah::ui {

class OperatorPage;
class WindowResourceCoordinator;

class WindowResourceServices final {
public:
    explicit WindowResourceServices(OperatorPage& operator_page);
    ~WindowResourceServices();

    WindowResourceServices(const WindowResourceServices&) = delete;
    WindowResourceServices& operator=(const WindowResourceServices&) = delete;

    void set_purge_callback(std::function<void()> purge_callback);
    void sample(std::size_t working_set_bytes);

    [[nodiscard]] std::size_t last_working_set_bytes() const noexcept;
    [[nodiscard]] bool live_media_admitted() const noexcept;

private:
    OperatorPage& operator_page_;
    std::unique_ptr<WindowResourceCoordinator> coordinator_;
};

}  // namespace shekinah::ui
