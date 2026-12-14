// vmd — tools/conread.cpp (D20)
// Kullanici istegi: "PID'ini girdigin process'in konsolunda ne yaziyor" araci.
// Hedef surecin KONSOL EKRAN TAMponunu okur — pencere arkada/minimize olsa bile
// calisir (buffer pencere gorunurlugunden bagimsizdir).
//
// Kullanim:
//   conread.exe <pid>              -> tamponun gorunur kismi (tamami)
//   conread.exe <pid> <satir>      -> son N satir
//   conread.exe <pid> <satir> out  -> aynisi + conread_out.txt kopyasi
//
// Teknik: FreeConsole (varsa kendi konsolumuzdan ayri) -> AttachConsole(pid)
// -> STD_OUTPUT handle = CONOUT$ screen buffer -> GetConsoleScreenBufferInfo
// -> ReadConsoleOutputCharacterA (satir satir) -> FreeConsole.
// Stdout pipe'a yazilir (ZBX agent sh ile ciktiyi uzaktan okur).
// D20 gercek-VM (ZBX) testleri icin yazildi.
#include "vmd/platform.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#if defined(VMD_OS_WINDOWS)
  #include <windows.h>
#endif

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr,
            "conread <pid> [son_kac_satir] [out]\n"
            "Hedef surecin konsol ekran tamponunu okur (arka planda olsa bile).\n");
        return 2;
    }

#if defined(VMD_OS_WINDOWS)
    const DWORD pid = (DWORD)std::strtoul(argv[1], nullptr, 10);
    const int tail = (argc >= 3) ? std::atoi(argv[2]) : 0;   // 0 = gorunur tampon
    const bool tofile = (argc >= 4 && std::strcmp(argv[3], "out") == 0);

    // Kendi konsolumuz varsa once ayri (bir surec tek konsola bagli olabilir).
    FreeConsole();

    if (!AttachConsole(pid)) {
        const DWORD e = GetLastError();
        std::fprintf(stderr, "HATA: AttachConsole(%lu) basarisiz (err=%lu)",
                     (unsigned long)pid, (unsigned long)e);
        if (e == 5)
            std::fprintf(stderr, " — hedefin konsolu yok (DETACHED/GUI) veya erisim engelli\n");
        else if (e == 87)
            std::fprintf(stderr, " — boyle bir PID yok / surec kapandi\n");
        else
            std::fprintf(stderr, "\n");
        return 1;
    }

    HANDLE out_h = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out_h == INVALID_HANDLE_VALUE || out_h == nullptr) {
        std::fprintf(stderr, "HATA: konsol cikti handle alinamadi\n");
        FreeConsole();
        return 1;
    }

    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(out_h, &info)) {
        std::fprintf(stderr, "HATA: buffer info alinamadi (err=%lu)\n",
                     (unsigned long)GetLastError());
        FreeConsole();
        return 1;
    }

    const SHORT w = info.dwSize.X;
    const SHORT top = info.srWindow.Top;
    const SHORT bot = info.srWindow.Bottom;
    SHORT first = top;
    if (tail > 0 && (bot - top + 1) > tail)
        first = (SHORT)(bot + 1 - tail);   // son N gorunur satir

    std::string result;
    result.reserve((size_t)(bot - first + 2) * (size_t)(w + 2));
    std::string row;
    row.resize((size_t)w);

    bool any = false;
    for (SHORT r = first; r <= bot; ++r) {
        DWORD n = 0;
        COORD org{0, r};
        if (ReadConsoleOutputCharacterA(out_h, &row[0], (DWORD)w, org, &n) && n > 0) {
            while (n > 0 && (row[n - 1] == ' ' || row[n - 1] == '\0')) --n;
            if (n > 0) any = true;
            result.append(row, 0, (size_t)n);
        }
        result.push_back('\n');
    }
    FreeConsole();

    if (!any) {
        std::printf("(konsol tamponu bos — hedef henuz bir sey yazmamis)\n");
        return 0;
    }

    size_t start = 0;
    while (start < result.size() && result[start] == '\n') ++start;
    const std::string out_str = result.substr(start);

    std::fwrite(out_str.data(), 1, out_str.size(), stdout);
    std::fflush(stdout);

    if (tofile) {
        FILE* f = std::fopen("conread_out.txt", "wb");
        if (f) {
            std::fwrite(out_str.data(), 1, out_str.size(), f);
            std::fclose(f);
            std::fprintf(stderr, "\n[conread] kopya: conread_out.txt (%zu bayt)\n", out_str.size());
        }
    }
    return 0;
#else
    (void)argc; (void)argv;
    std::fprintf(stderr, "conread yalniz Windows (AttachConsole API)\n");
    return 2;
#endif
}
