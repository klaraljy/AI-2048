// GUI desktop launcher for AI-2048-2.
//
// It deliberately keeps the existing C++ host and web UI: the launcher starts the host as a
// hidden child, waits for loopback HTTP, opens the default browser, and lives in the tray so
// the hidden host can be opened again or stopped. There is no console window for the user.

// clang-format off
#include <winsock2.h>
#include <windows.h>
#include <shellapi.h>
// clang-format on

#include <cstdint>
#include <string>
#include <vector>

namespace {

constexpr UINT kTrayMessage = WM_APP + 1U;
constexpr UINT kMenuOpen = 1001U;
constexpr UINT kMenuExit = 1002U;
constexpr UINT_PTR kHostTimer = 1U;
constexpr int kIconId = 101;
constexpr int kDefaultPort = 47800;
constexpr int kPortRange = 30;
constexpr DWORD kStartupWaitMs = 12000;

HINSTANCE g_instance = nullptr;
HWND g_window = nullptr;
NOTIFYICONDATAW g_tray{};
HANDLE g_host_process = nullptr;
std::wstring g_active_url;
std::wstring g_active_url_path;
std::wstring g_log_path;
bool g_tray_added = false;
bool g_exiting = false;

[[nodiscard]] std::wstring JoinPath(const std::wstring& directory, const std::wstring& name) {
  if (directory.empty()) {
    return name;
  }
  const wchar_t last = directory.back();
  if (last == L'\\' || last == L'/') {
    return directory + name;
  }
  return directory + L"\\" + name;
}

[[nodiscard]] std::wstring DirectoryOf(const std::wstring& path) {
  const std::size_t separator = path.find_last_of(L"\\/");
  return separator == std::wstring::npos ? std::wstring() : path.substr(0U, separator);
}

[[nodiscard]] bool FileExists(const std::wstring& path) {
  const DWORD attributes = GetFileAttributesW(path.c_str());
  return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0U;
}

[[nodiscard]] bool DirectoryExists(const std::wstring& path) {
  const DWORD attributes = GetFileAttributesW(path.c_str());
  return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0U;
}

[[nodiscard]] std::wstring FullPath(const std::wstring& path) {
  wchar_t buffer[32768] = {};
  const DWORD length = GetFullPathNameW(path.c_str(), 32768, buffer, nullptr);
  return length > 0U && length < 32768U ? std::wstring(buffer, length) : path;
}

[[nodiscard]] std::wstring Environment(const wchar_t* name) {
  const DWORD required = GetEnvironmentVariableW(name, nullptr, 0U);
  if (required == 0U) {
    return {};
  }
  std::wstring value(required, L'\0');
  const DWORD copied = GetEnvironmentVariableW(name, value.data(), required);
  if (copied == 0U || copied >= required) {
    return {};
  }
  value.resize(copied);
  return value;
}

[[nodiscard]] std::wstring ExecutableDirectory() {
  wchar_t buffer[32768] = {};
  const DWORD length = GetModuleFileNameW(nullptr, buffer, 32768U);
  if (length == 0U || length >= 32768U) {
    return {};
  }
  return DirectoryOf(std::wstring(buffer, length));
}

[[nodiscard]] std::wstring LocalAppDataDirectory() {
  std::wstring base = Environment(L"LOCALAPPDATA");
  if (base.empty()) {
    base = Environment(L"TEMP");
  }
  const std::wstring directory = JoinPath(base, L"AI-2048-2");
  if (!directory.empty()) {
    CreateDirectoryW(directory.c_str(), nullptr);
  }
  return directory;
}

[[nodiscard]] std::wstring ReadTextFile(const std::wstring& path) {
  HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                            OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) {
    return {};
  }
  wchar_t buffer[2048] = {};
  DWORD read = 0U;
  const BOOL ok =
      ReadFile(file, buffer, static_cast<DWORD>(sizeof(buffer) - sizeof(wchar_t)), &read, nullptr);
  CloseHandle(file);
  if (!ok || read == 0U) {
    return {};
  }
  return std::wstring(buffer, read / sizeof(wchar_t));
}

void WriteTextFile(const std::wstring& path, const std::wstring& text) {
  HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) {
    return;
  }
  DWORD written = 0U;
  WriteFile(file, text.data(), static_cast<DWORD>(text.size() * sizeof(wchar_t)), &written,
            nullptr);
  CloseHandle(file);
}

[[nodiscard]] bool PortOpen(int port) {
  SOCKET socket_handle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (socket_handle == INVALID_SOCKET) {
    return false;
  }
  sockaddr_in address{};
  address.sin_family = AF_INET;
  address.sin_port = htons(static_cast<u_short>(port));
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  const int result = connect(socket_handle, reinterpret_cast<const sockaddr*>(&address),
                             static_cast<int>(sizeof(address)));
  closesocket(socket_handle);
  return result == 0;
}

[[nodiscard]] int ChoosePort() {
  for (int port = kDefaultPort; port < kDefaultPort + kPortRange; ++port) {
    if (!PortOpen(port)) {
      return port;
    }
  }
  return kDefaultPort;
}

[[nodiscard]] bool WaitForPort(int port, DWORD timeout_ms) {
  const ULONGLONG start = GetTickCount64();
  while (GetTickCount64() - start < timeout_ms) {
    if (PortOpen(port)) {
      return true;
    }
    if (g_host_process != nullptr && WaitForSingleObject(g_host_process, 0U) == WAIT_OBJECT_0) {
      return false;
    }
    Sleep(100U);
  }
  return false;
}

void OpenBrowser() {
  if (!g_active_url.empty()) {
    ShellExecuteW(nullptr, L"open", g_active_url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
  }
}

[[nodiscard]] std::wstring FindWebRoot(const std::wstring& directory) {
  const std::wstring beside = JoinPath(directory, L"web");
  if (DirectoryExists(beside)) {
    return FullPath(beside);
  }
  const std::wstring parent = FullPath(JoinPath(directory, L"..\\..\\web"));
  if (DirectoryExists(parent)) {
    return parent;
  }
  return {};
}

[[nodiscard]] std::wstring FindWeights(const std::wstring& directory) {
  const std::wstring environment = Environment(L"AI2048_WEIGHTS");
  if (!environment.empty() && FileExists(environment)) {
    return environment;
  }
  const std::wstring candidates[] = {
      JoinPath(directory, L"weights\\4x6patt.w"),
      JoinPath(directory, L"4x6patt.w"),
      JoinPath(directory, L"weights\\4x6patt-q8-b16.bin"),
      JoinPath(directory, L"4x6patt-q8-b16.bin"),
  };
  for (const std::wstring& candidate : candidates) {
    if (FileExists(candidate)) {
      return candidate;
    }
  }
  return {};
}

[[nodiscard]] std::wstring QuoteArgument(const std::wstring& value) {
  return L"\"" + value + L"\"";
}

[[nodiscard]] bool StartHost(const std::wstring& directory, int port) {
  const std::wstring host = JoinPath(directory, L"ai2048-host.exe");
  const std::wstring web_root = FindWebRoot(directory);
  if (!FileExists(host) || web_root.empty()) {
    MessageBoxW(nullptr,
                L"AI-2048-2 desktop files are incomplete: ai2048-host.exe and web/ are required.",
                L"AI-2048-2", MB_ICONERROR | MB_OK);
    return false;
  }
  const std::wstring weights = FindWeights(directory);
  const std::wstring local = LocalAppDataDirectory();
  g_log_path = JoinPath(local, L"host.log");
  SECURITY_ATTRIBUTES security{};
  security.nLength = sizeof(security);
  security.bInheritHandle = TRUE;
  HANDLE log_file =
      CreateFileW(g_log_path.c_str(), GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &security,
                  CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (log_file == INVALID_HANDLE_VALUE) {
    log_file = nullptr;
  }

  std::wstring command = QuoteArgument(host) + L" --port " + std::to_wstring(port) +
                         L" --web-root " + QuoteArgument(web_root);
  if (!weights.empty()) {
    command += L" --weights " + QuoteArgument(weights);
  }
  std::vector<wchar_t> mutable_command(command.begin(), command.end());
  mutable_command.push_back(L'\0');

  STARTUPINFOW startup{};
  startup.cb = sizeof(startup);
  startup.dwFlags = STARTF_USESTDHANDLES;
  startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  startup.hStdOutput = log_file != nullptr ? log_file : GetStdHandle(STD_OUTPUT_HANDLE);
  startup.hStdError = log_file != nullptr ? log_file : GetStdHandle(STD_ERROR_HANDLE);
  PROCESS_INFORMATION process{};
  const BOOL created =
      CreateProcessW(host.c_str(), mutable_command.data(), nullptr, nullptr, log_file != nullptr,
                     CREATE_NO_WINDOW, nullptr, directory.c_str(), &startup, &process);
  if (log_file != nullptr) {
    CloseHandle(log_file);
  }
  if (!created) {
    MessageBoxW(nullptr, L"Could not start ai2048-host.exe.", L"AI-2048-2", MB_ICONERROR | MB_OK);
    return false;
  }
  CloseHandle(process.hThread);
  g_host_process = process.hProcess;

  if (!WaitForPort(port, kStartupWaitMs)) {
    MessageBoxW(
        nullptr,
        L"ai2048-host.exe did not start listening. Check the host.log in LocalAppData\\AI-2048-2.",
        L"AI-2048-2", MB_ICONERROR | MB_OK);
    if (g_host_process != nullptr) {
      TerminateProcess(g_host_process, 1U);
      CloseHandle(g_host_process);
      g_host_process = nullptr;
    }
    return false;
  }
  g_active_url = L"http://127.0.0.1:" + std::to_wstring(port) + L"/";
  g_active_url_path = JoinPath(local, L"active-url.txt");
  WriteTextFile(g_active_url_path, g_active_url);
  return true;
}

void OpenExistingInstance() {
  const std::wstring path = JoinPath(LocalAppDataDirectory(), L"active-url.txt");
  std::wstring url;
  for (int attempt = 0; attempt < 30 && url.empty(); ++attempt) {
    url = ReadTextFile(path);
    if (url.empty()) {
      Sleep(100U);
    }
  }
  if (url.empty()) {
    url = L"http://127.0.0.1:47800/";
  }
  ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

void RemoveTrayIcon() {
  if (g_tray_added) {
    Shell_NotifyIconW(NIM_DELETE, &g_tray);
    g_tray_added = false;
  }
}

void ShowTrayMenu(HWND window) {
  HMENU menu = CreatePopupMenu();
  if (menu == nullptr) {
    return;
  }
  AppendMenuW(menu, MF_STRING, kMenuOpen, L"打开 AI-2048-2");
  AppendMenuW(menu, MF_SEPARATOR, 0U, nullptr);
  AppendMenuW(menu, MF_STRING, kMenuExit, L"退出");
  POINT cursor{};
  GetCursorPos(&cursor);
  SetForegroundWindow(window);
  TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN, cursor.x, cursor.y, 0U,
                 window, nullptr);
  DestroyMenu(menu);
  PostMessageW(window, WM_NULL, 0U, 0);
}

void AddTrayIcon(HWND window) {
  g_tray.cbSize = sizeof(g_tray);
  g_tray.hWnd = window;
  g_tray.uID = 1U;
  g_tray.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
  g_tray.uCallbackMessage = kTrayMessage;
  g_tray.hIcon = static_cast<HICON>(
      LoadImageW(g_instance, MAKEINTRESOURCEW(kIconId), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE));
  if (g_tray.hIcon == nullptr) {
    g_tray.hIcon = LoadIconW(nullptr, MAKEINTRESOURCEW(32512));
  }
  lstrcpynW(g_tray.szTip, L"AI-2048-2", static_cast<int>(sizeof(g_tray.szTip) / sizeof(wchar_t)));
  g_tray_added = Shell_NotifyIconW(NIM_ADD, &g_tray) != FALSE;
}

LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param) {
  switch (message) {
    case kTrayMessage:
      if (l_param == WM_LBUTTONUP || l_param == WM_LBUTTONDBLCLK) {
        OpenBrowser();
      } else if (l_param == WM_RBUTTONUP) {
        ShowTrayMenu(window);
      }
      return 0;
    case WM_COMMAND:
      if (LOWORD(w_param) == kMenuOpen) {
        OpenBrowser();
      } else if (LOWORD(w_param) == kMenuExit) {
        PostQuitMessage(0);
      }
      return 0;
    case WM_TIMER:
      if (w_param == kHostTimer && g_host_process != nullptr &&
          WaitForSingleObject(g_host_process, 0U) == WAIT_OBJECT_0) {
        if (!g_exiting) {
          MessageBoxW(nullptr,
                      L"AI-2048-2 host exited unexpectedly. See LocalAppData\\AI-2048-2\\host.log.",
                      L"AI-2048-2", MB_ICONERROR | MB_OK);
        }
        PostQuitMessage(0);
      }
      return 0;
    case WM_ENDSESSION:
      if (w_param != 0U) {
        g_exiting = true;
      }
      return 0;
    case WM_DESTROY:
      RemoveTrayIcon();
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(window, message, w_param, l_param);
  }
}

}  // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE /*previous*/, LPSTR /*command_line*/,
                   int /*show_command*/) {
  g_instance = instance;
  HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\AI2048-2-Launcher");
  if (mutex == nullptr) {
    MessageBoxW(nullptr, L"Could not create the AI-2048-2 single-instance lock.", L"AI-2048-2",
                MB_ICONERROR | MB_OK);
    return 1;
  }
  if (GetLastError() == ERROR_ALREADY_EXISTS) {
    CloseHandle(mutex);
    OpenExistingInstance();
    return 0;
  }

  WSADATA winsock{};
  if (WSAStartup(MAKEWORD(2, 2), &winsock) != 0) {
    MessageBoxW(nullptr, L"Could not initialize Winsock.", L"AI-2048-2", MB_ICONERROR | MB_OK);
    CloseHandle(mutex);
    return 1;
  }
  const std::wstring directory = ExecutableDirectory();
  const int port = ChoosePort();
  if (!StartHost(directory, port)) {
    WSACleanup();
    CloseHandle(mutex);
    return 1;
  }

  WNDCLASSEXW window_class{};
  window_class.cbSize = sizeof(window_class);
  window_class.lpfnWndProc = WindowProcedure;
  window_class.hInstance = instance;
  window_class.lpszClassName = L"AI2048TrayWindow";
  if (RegisterClassExW(&window_class) == 0U) {
    if (g_host_process != nullptr) {
      TerminateProcess(g_host_process, 1U);
      CloseHandle(g_host_process);
    }
    WSACleanup();
    CloseHandle(mutex);
    return 1;
  }
  g_window = CreateWindowExW(0U, window_class.lpszClassName, L"AI-2048-2", WS_OVERLAPPED, 0, 0, 0,
                             0, nullptr, nullptr, instance, nullptr);
  if (g_window == nullptr) {
    if (g_host_process != nullptr) {
      TerminateProcess(g_host_process, 1U);
      CloseHandle(g_host_process);
    }
    WSACleanup();
    CloseHandle(mutex);
    return 1;
  }
  AddTrayIcon(g_window);
  SetTimer(g_window, kHostTimer, 1000U, nullptr);
  OpenBrowser();

  MSG message{};
  while (GetMessageW(&message, nullptr, 0U, 0U) > 0) {
    TranslateMessage(&message);
    DispatchMessageW(&message);
  }
  RemoveTrayIcon();
  if (g_host_process != nullptr) {
    if (!g_exiting) {
      TerminateProcess(g_host_process, 0U);
    }
    WaitForSingleObject(g_host_process, 1000U);
    CloseHandle(g_host_process);
    g_host_process = nullptr;
  }
  if (!g_active_url_path.empty()) {
    DeleteFileW(g_active_url_path.c_str());
  }
  WSACleanup();
  CloseHandle(mutex);
  return 0;
}
