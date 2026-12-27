// Same SDL3 callback lifecycle as GT3R and GT4R.
#define SDL_MAIN_USE_CALLBACKS 1
#include "game/build_revisions.h"
#include "gt4r/app/app.h"
#include "gt4r/app/app_identity.h"
#include "gt4r/settings/run_mode.h"
#include "net/join_link.h"
#include <SDL3/SDL_main.h>
#include <cstdio>
#include <string_view>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

// Last-resort crash log for the Windows build: ttr_crash.log next to ttr.exe.
static LONG WINAPI ttr_crash_filter(EXCEPTION_POINTERS* pointers) {
    wchar_t exe[MAX_PATH] = {};
    if (!GetModuleFileNameW(nullptr, exe, MAX_PATH)) return EXCEPTION_EXECUTE_HANDLER;
    wchar_t log[MAX_PATH + 16] = {};
    wcscpy(log, exe);
    wchar_t* slash = wcsrchr(log, L'\\');
    if (slash) slash[1] = 0; else log[0] = 0;
    wcscat(log, L"ttr_crash.log");
    FILE* file = _wfopen(log, L"a");
    if (!file) return EXCEPTION_EXECUTE_HANDLER;

    SYSTEMTIME now = {};
    GetLocalTime(&now);
    const EXCEPTION_RECORD* rec = pointers ? pointers->ExceptionRecord : nullptr;
    const void* address = rec ? rec->ExceptionAddress : nullptr;
    char module[1024] = "?";
    unsigned long long base = 0;
    HMODULE image = nullptr;
    if (address && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(address), &image) && image) {
        wchar_t wide[MAX_PATH] = {};
        if (GetModuleFileNameW(image, wide, MAX_PATH))
            WideCharToMultiByte(CP_UTF8, 0, wide, -1, module, sizeof(module), nullptr, nullptr);
        base = reinterpret_cast<unsigned long long>(image);
    }
    const unsigned long long at = reinterpret_cast<unsigned long long>(address);
    std::fprintf(file, "time=%04u-%02u-%02u %02u:%02u:%02u.%03u\n",
        now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, now.wMilliseconds);
    std::fprintf(file, "exception=0x%08lx address=0x%016llx\n",
        rec ? static_cast<unsigned long>(rec->ExceptionCode) : 0ul, at);
    if (rec && rec->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && rec->NumberParameters >= 2)
        std::fprintf(file, "access=%s address=0x%016llx\n",
            rec->ExceptionInformation[0] == 0 ? "read" : rec->ExceptionInformation[0] == 1 ? "write" : "execute",
            static_cast<unsigned long long>(rec->ExceptionInformation[1]));
    std::fprintf(file, "module=%s base=0x%016llx offset=0x%llx\n",
        module, base, at >= base ? at - base : 0ull);
    std::fflush(file);
    std::fclose(file);
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

SDL_AppResult SDL_AppInit(void** state, int argc, char** argv) {
#ifdef _WIN32
    SetUnhandledExceptionFilter(ttr_crash_filter);
#endif
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "--help" || arg == "-h" || arg == "--version") {
            std::printf("%s %s\n", gt4r::kAppName, GT4R_VERSION);
            if (arg == "--version") {
                for (const auto& [name, revision] : tt::game::build_revisions())
                    std::printf("%s  %s\n", name, revision.c_str());
            } else
                std::puts("usage: ttr [disc.iso|disc.chd] [options]\n"
                          "  --screen game|title|hub|career|theater|quickrace|online|eventcreator|race|controls|settings|saves|saveeditor|database|cars|courses|cameraeditor\n"
                          "  --browse path\n"
                          "  --keys script  --shot file.png  --shot-frame number  --fast  --headless\n"
                          "  --host  --join CODE  ttr://join/CODE\n"
                          "  --record video.mp4  --record-frames number  --stats path\n"
                          "  --benchmark ride.ttrp --benchmark-out result.json [--benchmark-warmup frames]\n"
                          "Supported discs: US 1.00, Europe 1.00, Japan 1.02.\n"
                          "TTR_LANGUAGE sets the initial European language (GB, FR, DE, ES or IT).\n"
                          "Set TTR_DATA_DIR for a separate folder with settings and saves.");
            return SDL_APP_SUCCESS;
        }
    }
    gt3r::net::set_join_link_config({"ttr", 47652});
    // Scripts and benchmarks run in a separate profile, even when an
    // interactive instance is already listening for desktop join links.
    const std::vector<std::string> args(argv + 1, argv + argc);
    const auto mode = gt4r::settings::RunMode::of(args, SDL_getenv);
    if (!mode.scripted && !SDL_getenv("TTR_NET_LOOPBACK"))
        for (const auto& arg : args)
            if (gt3r::net::is_join_link(arg) && gt3r::net::hand_over_join_link(arg)) return SDL_APP_SUCCESS;
    auto* app = new gt4r::App;
    *state = app;
    return app->init(argc, argv) ? SDL_APP_CONTINUE : SDL_APP_FAILURE;
}

SDL_AppResult SDL_AppIterate(void* state) { return static_cast<gt4r::App*>(state)->iterate(); }

SDL_AppResult SDL_AppEvent(void* state, SDL_Event* event) { return static_cast<gt4r::App*>(state)->event(*event); }

void SDL_AppQuit(void* state, SDL_AppResult) {
    if (auto* app = static_cast<gt4r::App*>(state)) {
        app->shutdown();
        delete app;
    }
}
