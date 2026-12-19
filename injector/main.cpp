#include <windows.h>
#include <tlhelp32.h>
#include <conio.h>
#include <fcntl.h>
#include <io.h>

#include <cstdio>
#include <string>
#include <string.h>
#include <wchar.h>

namespace
{
	constexpr const wchar_t* kGameProcess = L"GTA5_Enhanced.exe";
	constexpr const wchar_t* kModulePrefix = L"YimMenu";

	void Pause()
	{
		wprintf(L"按任意键退出…");
		_getwch();
	}

	std::wstring GetExeDirectory()
	{
		wchar_t path[MAX_PATH]{};
		const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
		std::wstring directory{path, length};
		const size_t slash = directory.find_last_of(L"\\/");
		if (slash != std::wstring::npos)
			directory.resize(slash);
		return directory;
	}

	std::wstring FindNewestDll(const std::wstring& directory)
	{
		WIN32_FIND_DATAW data{};
		const std::wstring pattern = directory + L"\\YimMenuV2*.dll";
		const HANDLE find = FindFirstFileW(pattern.c_str(), &data);
		if (find == INVALID_HANDLE_VALUE)
			return {};

		std::wstring newest;
		ULONGLONG newestStamp{};
		do
		{
			if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
				continue;

			const ULONGLONG stamp = (static_cast<ULONGLONG>(data.ftLastWriteTime.dwHighDateTime) << 32) | data.ftLastWriteTime.dwLowDateTime;
			if (newest.empty() || stamp > newestStamp)
			{
				newest = directory + L"\\" + data.cFileName;
				newestStamp = stamp;
			}
		} while (FindNextFileW(find, &data));
		FindClose(find);
		return newest;
	}

	DWORD FindGameProcess()
	{
		DWORD pid{};
		const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
		if (snapshot == INVALID_HANDLE_VALUE)
			return 0;

		PROCESSENTRY32W entry{};
		entry.dwSize = sizeof(entry);
		if (Process32FirstW(snapshot, &entry))
		{
			do
			{
				if (_wcsicmp(entry.szExeFile, kGameProcess) == 0)
				{
					pid = entry.th32ProcessID;
					break;
				}
			} while (Process32NextW(snapshot, &entry));
		}

		CloseHandle(snapshot);
		return pid;
	}

	struct WindowSearch
	{
		DWORD pid;
		HWND found;
	};

	BOOL CALLBACK FindMainWindowProc(HWND window, LPARAM parameter)
	{
		auto* search = reinterpret_cast<WindowSearch*>(parameter);
		DWORD pid{};
		GetWindowThreadProcessId(window, &pid);
		if (pid != search->pid || !IsWindowVisible(window) || GetWindow(window, GW_OWNER))
			return TRUE;

		search->found = window;
		return FALSE;
	}

	bool HasMainWindow(DWORD pid)
	{
		WindowSearch search{pid, nullptr};
		EnumWindows(FindMainWindowProc, reinterpret_cast<LPARAM>(&search));
		return search.found != nullptr;
	}

	bool IsModuleLoaded(DWORD pid, const wchar_t* prefix)
	{
		bool loaded{};
		const HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
		if (snapshot == INVALID_HANDLE_VALUE)
			return false;

		MODULEENTRY32W entry{};
		entry.dwSize = sizeof(entry);
		if (Module32FirstW(snapshot, &entry))
		{
			const size_t prefixLength = wcslen(prefix);
			do
			{
				if (_wcsnicmp(entry.szModule, prefix, prefixLength) == 0)
				{
					loaded = true;
					break;
				}
			} while (Module32NextW(snapshot, &entry));
		}

		CloseHandle(snapshot);
		return loaded;
	}

	bool InjectDll(DWORD pid, const std::wstring& dllPath, DWORD& error)
	{
		const HANDLE process = OpenProcess(PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION | PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ, FALSE, pid);
		if (!process)
		{
			error = GetLastError();
			return false;
		}

		const SIZE_T bytes = (dllPath.size() + 1) * sizeof(wchar_t);
		void* remote = VirtualAllocEx(process, nullptr, bytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
		if (!remote)
		{
			error = GetLastError();
			CloseHandle(process);
			return false;
		}

		bool ok = WriteProcessMemory(process, remote, dllPath.c_str(), bytes, nullptr) != FALSE;
		if (!ok)
		{
			error = GetLastError();
		}
		else
		{
			const auto loadLibrary = reinterpret_cast<LPTHREAD_START_ROUTINE>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "LoadLibraryW"));
			const HANDLE thread = loadLibrary ? CreateRemoteThread(process, nullptr, 0, loadLibrary, remote, 0, nullptr) : nullptr;
			if (!thread)
			{
				error = GetLastError();
				ok = false;
			}
			else
			{
				const DWORD wait = WaitForSingleObject(thread, 15000);
				DWORD exitCode{};
				GetExitCodeThread(thread, &exitCode);
				if (wait != WAIT_OBJECT_0)
				{
					error = wait == WAIT_TIMEOUT ? ERROR_TIMEOUT : GetLastError();
					ok = false;
				}
				else if (exitCode == 0)
				{
					// the remote LoadLibraryW failed; the real reason is only in the game's own log
					error = ERROR_MOD_NOT_FOUND;
					ok = false;
				}

				CloseHandle(thread);
			}
		}

		VirtualFreeEx(process, remote, 0, MEM_RELEASE);
		CloseHandle(process);
		return ok;
	}
}

int wmain(int argc, wchar_t** argv)
{
	_setmode(_fileno(stdout), _O_U16TEXT);
	setvbuf(stdout, nullptr, _IONBF, 0);
	SetConsoleTitleW(L"YimMenuV2 注入器");

	std::wstring dllPath;
	for (int i = 1; i < argc; ++i)
	{
		if (argv[i][0] != L'-')
		{
			dllPath = argv[i];
			break;
		}
	}

	if (dllPath.empty())
	{
		const auto directory = GetExeDirectory();
		dllPath = FindNewestDll(directory);
		if (dllPath.empty())
		{
			wprintf(L"未在程序目录找到 YimMenuV2*.dll：\n  %ls\n请把本程序与 DLL 放在同一目录，或把 DLL 路径作为参数传入：\n  YimMenuV2-Injector.exe \"D:\\路径\\YimMenuV2-zh-CN.dll\"\n", directory.c_str());
			Pause();
			return 1;
		}
	}

	if (GetFileAttributesW(dllPath.c_str()) == INVALID_FILE_ATTRIBUTES)
	{
		wprintf(L"DLL 不存在：%ls\n", dllPath.c_str());
		Pause();
		return 1;
	}

	wprintf(L"已选定 DLL：%ls\n", dllPath.c_str());
	wprintf(L"等待 GTA5 Enhanced 启动（请从 Steam 启动游戏，本程序会自动检测并注入）…\n");

	DWORD lastPid{};
	DWORD pid{};
	for (;;)
	{
		pid = FindGameProcess();
		if (pid != lastPid)
		{
			lastPid = pid;
			if (pid)
				wprintf(L"找到游戏进程，PID %lu，等待主窗口出现…\n", pid);
			else
				wprintf(L"等待 GTA5 Enhanced 启动…\n");
		}

		if (pid && HasMainWindow(pid))
			break;

		Sleep(250);
	}

	wprintf(L"主窗口已出现，等待渲染器初始化…\n");
	Sleep(5000);

	if (IsModuleLoaded(pid, kModulePrefix))
	{
		wprintf(L"游戏进程里已经加载了 YimMenu 模块，跳过本次注入。\n");
		Pause();
		return 0;
	}

	wprintf(L"正在注入…\n");
	DWORD error{};
	if (!InjectDll(pid, dllPath, error))
	{
		wprintf(L"注入失败（Win32 错误 %lu）。\n", error);
		if (error == ERROR_ACCESS_DENIED)
			wprintf(L"提示：错误 5 通常是没有权限，试试右键本程序“以管理员身份运行”。\n");
		else if (error == ERROR_MOD_NOT_FOUND)
			wprintf(L"提示：DLL 已写入但游戏侧 LoadLibrary 返回失败，确认 DLL 是 64 位且没有被占用/删除。\n");
		Pause();
		return 1;
	}

	Sleep(1500);
	if (IsModuleLoaded(pid, kModulePrefix))
		wprintf(L"注入成功，已确认 YimMenu 模块加载进游戏进程。\n");
	else
		wprintf(L"LoadLibrary 已返回，但模块列表里暂未看到 YimMenu，请检查游戏内是否出现菜单。\n");

	wprintf(L"3 秒后自动关闭…\n");
	Sleep(3000);
	return 0;
}
