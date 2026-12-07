#include "core/app.hpp"

#include <cstring>
#include <string>

int main(int argc, char* argv[]) {
    std::string captureDir;
    for (int i = 1; i < argc; ++i) {
        if (std::strcmp(argv[i], "--capture-screenshots") == 0 && i + 1 < argc) {
            captureDir = argv[++i];
        }
    }

    aos::App app;
    if (!captureDir.empty()) {
        app.SetScreenshotCaptureDir(captureDir);
    }
    if (!app.Initialize()) {
        return 1;
    }
    int exitCode = app.Run();
    app.Shutdown();
    return exitCode;
}
