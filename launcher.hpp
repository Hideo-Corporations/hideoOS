#ifndef HIDEOOS_LAUNCHER_HPP
#define HIDEOOS_LAUNCHER_HPP

#include <stdint.h>
#include <stddef.h>

namespace hideoOS {

    // Function pointer type for a hideoOS application entry point
    using AppEntry = void (*)();

    // Represents a tappable UI icon or list item on screen
    struct AppShortcut {
        const char* name;
        int32_t x;
        int32_t y;
        int32_t width;
        int32_t height;
        AppEntry entry_point;
        bool active;
    };

    class AppLauncher {
    public:
        static constexpr size_t MAX_SHORTCUTS = 16;

        AppLauncher() : shortcut_count_(0), next_pid_(1) {
            for (size_t i = 0; i < MAX_SHORTCUTS; ++i) {
                shortcuts_[i].active = false;
            }
        }

        // Register a program icon/button on the screen
        bool register_app(const char* name, int32_t x, int32_t y, int32_t w, int32_t h, AppEntry entry) {
            if (shortcut_count_ >= MAX_SHORTCUTS || !entry) {
                return false;
            }

            shortcuts_[shortcut_count_] = {
                name, x, y, w, h, entry, true
            };
            shortcut_count_++;
            return true;
        }

        // Call this from your mouse/touchscreen interrupt or input polling loop
        bool handle_tap(int32_t tap_x, int32_t tap_y) {
            for (size_t i = 0; i < shortcut_count_; ++i) {
                const auto& app = shortcuts_[i];
                if (!app.active) continue;

                // Hit-test bounding box check
                if (tap_x >= app.x && tap_x <= (app.x + app.width) &&
                    tap_y >= app.y && tap_y <= (app.y + app.height)) {
                    return open_program(app);
                }
            }
            return false; // Tap did not hit any program
        }

    private:
        AppShortcut shortcuts_[MAX_SHORTCUTS];
        size_t shortcut_count_;
        uint32_t next_pid_;

        // Allocates process slot and transfers execution to the tapped program
        bool open_program(const AppShortcut& app) {
            if (!app.entry_point) {
                return false;
            }

            // Assign a new PID (integrates with your process_table from process.h)
            uint32_t pid = next_pid_++;
            
            // Optional: Register in your C process table here before jumping
            // register_process(pid, app.name, app.entry_point);

            // Launch the application
            app.entry_point();

            return true;
        }
    };

} // namespace hideoOS

#endif // HIDEOOS_LAUNCHER_HPP
