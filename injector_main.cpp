#include <iostream>
#include <Windows.h>
#include <TlHelp32.h>
#include <filesystem>

class Program {

public:
	static DWORD CheckPID(const std::wstring& processName) {
		DWORD pid = 0;
		HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

		try {
			if (snapshot == INVALID_HANDLE_VALUE) {
				throw std::invalid_argument("INVALID_HANDLE_VALUE");
			}

			PROCESSENTRY32W pe;
			pe.dwSize = sizeof(PROCESSENTRY32W);

			if (Process32First(snapshot, &pe)) {
				do
				{
					if (_wcsicmp(pe.szExeFile, processName.c_str()) == 0) {
						pid = pe.th32ProcessID;
						break;
					}
				} while (Process32Next(snapshot, &pe));
			}

			CloseHandle(snapshot);
			return pid;
		}

		catch (const std::exception& e) {
			std::cerr << "Program error: " << e.what() << std::endl;
			return 0;
		}
	}

	static bool CheckDLL(const std::wstring& dllPath) {
		return !dllPath.empty() && std::filesystem::exists(dllPath);
	}
	
	static bool Inject(DWORD pid, const std::wstring& dllPath) {
		HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid); // Открываем процесс
		LPVOID mem = VirtualAllocEx(hProcess, NULL, dllPath.size() * sizeof(wchar_t), MEM_COMMIT, PAGE_READWRITE); // Выделяем память под процесс
		
		WriteProcessMemory(hProcess, mem, dllPath.c_str(), dllPath.size() * sizeof(wchar_t), NULL); // Записываем путь DLL в память процессора
		HANDLE hThread = CreateRemoteThread(hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)LoadLibraryW, mem, 0, NULL); // Создаем поток для загрузки DLL

		WaitForSingleObject(hThread, INFINITE); // Ждем завершения
		CloseHandle(hThread); // Закрываем поток
		CloseHandle(hProcess); // Закрываем процесс

		return true;
	}

};

int main() {
	SetConsoleTitle(L"DLL INJECTOR");

	int num;
	std::wstring processName, dllPath;

	do {
		std::wcout << "[1]: Inject\n[0]: Exit\n\n" << std::endl;
		std::wcout << "Select option: ";
		std::wcin >> num;

		switch (num) {

		case 1: {
			std::wcout << "\nPlease, input process name: ";
			std::getline(std::wcin >> std::ws, processName);

			if (processName.empty()) {
				std::wcerr << L"Process name cannot be empty!" << std::endl;
				break;
			}

			DWORD pid = Program::CheckPID(processName);

			if (!pid)
			{
				std::wcerr << L"Process not found" << std::endl;
				break;
			}

			std::wcout << "PID: " << pid << std::endl;
			std::wcout << "Please, input dll path: ";
			std::getline(std::wcin >> std::ws, dllPath);

			bool path = Program::CheckDLL(dllPath);

			if (!path) {
				std::wcerr << L"Dll path not exists" << std::endl;
				break;
			}

			std::wcout << "\nProgram result:\n";
			std::wcout << "PID: " << pid << std::endl;
			std::wcout << "DLL_PATH: " << dllPath << std::endl;

			bool inject = Program::Inject(pid, dllPath);

			if (inject)	{
				std::wcout << "\n\nDLL injected!\n\n";
			}
			else {
				std::wcout << "\n\nDLL not injected :(\n\n";
			}

			break;
		}

		case 0:
			std::wcout << "Bye";
			break;

		default:
			std::wcout << "Input number, [1-0]" << std::endl;
			break;
		}
	} while (num != 0);
}
