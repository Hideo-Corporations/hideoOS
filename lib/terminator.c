#include "launcher.hpp"

// Example program entry point
extern "C" void terminal_app_main();

void init_desktop() {
    static hideoOS::AppLauncher launcher;

    // Place a 64x64 tappable icon at (20, 40)
    launcher.register_app("Terminal", 20, 40, 64, 64, terminal_app_main);

    // Inside your input/mouse event handler when a click/tap occurs at (mx, my):
    // launcher.handle_tap(mx, my);
}
