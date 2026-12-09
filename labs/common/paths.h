#pragma once
// Общие помощники для всех лаб: поиск файлов конфигурации и "пауза" в конце.
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <system_error>

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
  #endif
  #include <windows.h>
#endif

namespace lab_utils  {

namespace fs = std::filesystem;

inline fs::path exe_dir() {
#ifdef _WIN32
    wchar_t buf[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (n > 0 && n < MAX_PATH) return fs::path(buf).parent_path();
#endif
    return fs::current_path();
}

// Ищет файл в таком порядке:
//  1) <папка лабы в исходниках>/data  (всегда свежая копия, если собирали на этом ПК)
//  2) рядом с exe                     (так работает перенесённая готовая папка)
//  3) текущая рабочая папка
// Если не нашёл, возвращает пустой путь и печатает, где искал.
inline fs::path find_file(const std::string& name) {
    std::vector<fs::path> dirs;
#ifdef LAB_DIR
    dirs.push_back(fs::u8path(LAB_DIR) / "data");
#endif
    dirs.push_back(exe_dir());
    dirs.push_back(fs::current_path());

    std::error_code ec;
    for (const auto& d : dirs) {
        fs::path p = d / name;
        if (fs::is_regular_file(p, ec)) return p;
    }
    std::cout << "File '" << name << "' not found. Looked in:\n";
    for (const auto& d : dirs) std::cout << "  " << d.string() << "\n";
    return {};
}

// Не даёт консоли закрыться сразу после ошибки
inline void wait_enter() {
    std::cout << "\nPress Enter to exit...\n";
    std::cin.get();
}

} // namespace labs
