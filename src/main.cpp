#include "core/app.hpp"

int main(int /*argc*/, char* /*argv*/[]) {
    aos::App app;
    if (!app.Initialize()) {
        return 1;
    }
    int exitCode = app.Run();
    app.Shutdown();
    return exitCode;
}
