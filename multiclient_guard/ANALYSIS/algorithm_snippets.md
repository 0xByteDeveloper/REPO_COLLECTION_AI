# Çıkarılan algoritma kod parçaları (ham)


## anti_disasm

kaynak: ayoubfaouzi/al-khaser / antidisassm.cpp
```cpp
#include "pch.h"

#include "AntiDisassm.h"


extern "C" void __AsmConstantCondition();
extern "C" void __AsmJmpSameTarget();
extern "C" void __AsmImpossibleDisassm();
extern "C" void __AsmFunctionPointer(DWORD);
extern "C" void __AsmReturnPointerAbuse(DWORD64);
#ifndef _WIN64
extern "C" void __AsmSEHMisuse();
#endif

/*
	This technique is composed of a single conditional jump instruction placed where the condition
	will always be the same.
*/
VOID AntiDisassmConstantCondition()
{
	__AsmConstantCondition();
}

/*
	The most common anti-disassembly technique seen in the wild is two back-to back
	conditional jump instructions that both point to the same target. For example,
	if a jz XYZ is followed by jnz XYZ, the location XYZ will always be jumped to
*/
VOID AntiDisassmAsmJmpSameTarget()
{
	__AsmJmpSameTarget();
}


/*
	By using a data byte placed strategically after a conditional jump instruction
	with the idea that disassembly starting at this byte will prevent the real instruction
	that follows from being disassembled because the byte that inserted is the opcode for
	a multibyte instruction.

*/
VOID AntiDisassmImpossibleDiasassm()
{
	__AsmImpossibleDisassm();
}


/*
	If function pointers are used in handwritten assembly or crafted in a nonstandard way
	in source code, the results can be difficult to reverse engineer without dynamic analysis.
*/
VOID AntiDisassmFunctionPointer()
{

	DWORD Number = 2;
	__AsmFunctionPointer(Number);
}


/*
	The most obvious result of this techn
```


## anti_dump_erase

kaynak: ayoubfaouzi/al-khaser / erasepeheaderfrommemory.cpp
```cpp
#include "pch.h"

#include "ErasePEHeaderFromMemory.h"

/* This function will erase the current images PE header from memory preventing a successful image if dumped */


VOID ErasePEHeaderFromMemory()
{
	_tprintf(_T("[*] Erasing PE header from memory\n"));
	DWORD OldProtect = 0;

	// Get base address of module
	char *pBaseAddr = (char*)GetModuleHandle(NULL);

	// Change memory protection
	VirtualProtect(pBaseAddr, 4096, // Assume x86 page size
		PAGE_READWRITE, &OldProtect);

	// Erase the header
	SecureZeroMemory(pBaseAddr, 4096);
}




```


## driver_mapper

kaynak: Dy-Baby/ReadWriteDriver / driver.c
```cpp
#include "driver.h"
#include <ntdef.h>
#include <ntifs.h>
#include <intrin.h>
#include <ntimage.h>
#include <minwindef.h>

typedef PVOID(__fastcall* MmAllocateIndependentPages_t)(IN  SIZE_T NumberOfBytes, IN  ULONG Node);
MmAllocateIndependentPages_t MmAllocateIndependentPages;

typedef BOOLEAN(__fastcall* MmSetPageProtection_t)(__in_bcount(NumberOfBytes) PVOID VirtualAddress, __in SIZE_T NumberOfBytes, __in ULONG NewProtect);
MmSetPageProtection_t MmSetPageProtection;

extern NTSYSAPI PVOID RtlPcToFileHeader(PVOID PcValue, PVOID* BaseOfImage);

PVOID allocated_memory;
DWORD32 usermode_module_pid = 0;

void CopyHeadersAndSections(LPVOID source, LPVOID destination, PIMAGE_NT_HEADERS pNTHeader)
{
	// Don't copy PE header - could be detected
	//memcpy(destination, source, pNTHeader->OptionalHeader.SizeOfHeaders);

	PIMAGE_SECTION_HEADER pSectionHeader = IMAGE_FIRST_SECTION(pNTHeader);
	for (WORD i = 0; i < pNTHeader->FileHeader.NumberOfSections; i++)
	{
		if (!pSectionHeader[i].SizeOfRawData)
			continue;

		memcpy((PBYTE)destination + pSectionHeader[i].VirtualAddress, (PBYTE)source + pSectionHeader[i].PointerToRawData, pSectionHeader[i].SizeOfRawData);
	}
}

UNICODE_STRING ASCIIToUnicode(char* ascii, wchar_t* memory, size_t memory_size)
{
	UNICODE_STRING str;
	wchar_t* wchar_meme = memory;
	while (*memory++ = *ascii++)
		memory_size--;

	str.Buffer = wchar_meme;
	str.Length = memory_size * sizeof(wchar_t);
	return str;
}

void FixIAT(LPVOID destination, PIMAGE_NT_HEADERS pNTHea
```


## handle_protection

kaynak: ayoubfaouzi/al-khaser / sethandleinformation_api.cpp
```cpp
#include "pch.h"

#include "SetHandleInformation_API.h"


BOOL SetHandleInformatiom_ProtectedHandle()
{
	/* some vars */
	HANDLE hMutex;

	/* Create a mutex so we can get a handle */
	hMutex = CreateMutex(NULL, FALSE, _T("Random name"));

	if (hMutex) {

		/* Protect our handle */
		SetHandleInformation(hMutex, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_PROTECT_FROM_CLOSE);


		__try {
			/* Then, let's try close it */
			CloseHandle(hMutex);
		}

		__except (EXCEPTION_EXECUTE_HANDLER) {
			return TRUE;
		}

	}

	return FALSE;

}

```


## hyperv_detect

kaynak: DevMatheusPontes/NoMercy / antihypervisor.cpp
```cpp
#include "NM_Index.h"
#include "NM_Main.h"
#include "AntiDebug.h"

bool CAntiDebug::CheckCPUId()
{
	INT CPUInfo[4] = { -1 };

	/* Query hypervisor precense using CPUID (EAX=1), BIT 31 in ECX */
	__cpuid(CPUInfo, 1);
	return ((CPUInfo[2] >> 31) & 1);
}

bool CAntiDebug::HypervisorCheckTriggered()
{
	auto bRet = FALSE;
#ifndef _M_X64
	__asm
	{
		pushad
			pushfd
			pop eax
			or eax, 0x00200000
			push eax
			popfd
			pushfd
			pop eax
			and eax, 0x00200000
			jz CPUID_NOT_SUPPORTED
			xor eax, eax
			xor edx, edx
			xor ecx, ecx
			xor ebx, ebx
			inc eax
			cpuid
			test ecx, 0x80000000
			jnz Hypervisor
			mov bRet, 0
			jmp bye
		Hypervisor :
		mov bRet, 1
			jmp bye
		CPUID_NOT_SUPPORTED :
		mov bRet, 2
		bye :
			popad
	}
#endif
	return (bRet == TRUE);
}

bool CAntiDebug::CheckUdpPorts()
{
	auto bRet = false;
	auto pUdpTable = (PMIB_UDPTABLE)g_nmApp->DynamicWinapiInstance()->NTHelper()->Alloc(sizeof(PMIB_UDPTABLE), __FUNCTION__);

	auto dwNeedSize = 0UL;
	auto dwUdpRet = GetUdpTable(pUdpTable, &dwNeedSize, TRUE);

	if (dwUdpRet == ERROR_INSUFFICIENT_BUFFER)
	{
		g_nmApp->DynamicWinapiInstance()->NTHelper()->Free(pUdpTable);
		pUdpTable = (PMIB_UDPTABLE)g_nmApp->DynamicWinapiInstance()->NTHelper()->Alloc(dwNeedSize, __FUNCTION__);

		dwUdpRet = GetUdpTable(pUdpTable, &dwNeedSize, TRUE);
	}

	if (dwUdpRet == NO_ERROR)
	{
		if (pUdpTable->dwNumEntries > 0)
		{
			auto iPortCount = 0UL;
			for (auto i = 0UL; i < pUdpTable->dwNumEntries; i++)
			{
				switch (pUdpTable->table
```


## iat_bypass

kaynak: ayoubfaouzi/al-khaser / moduleboundshookcheck.cpp
```cpp
#include "pch.h"

/*

This check works by asking for the addresses of a whole load of APIs from a library, then checking that the resulting pointer is within that library's memory addrress space.

Note that this is an incomplete set of APIs on purpose. Some APIs are redirected to alternative implementations on Windows 10, and those APIs have been omitted.

*/

char apis_kernel32[] = "ActivateActCtx ActivateActCtxWorker AddAtomA AddAtomW AddConsoleAliasA AddConsoleAliasW AddIntegrityLabelToBoundaryDescriptor AddLocalAlternateComputerNameA AddLocalAlternateComputerNameW AddRefActCtx AddRefActCtxWorker AddResourceAttributeAce AddSIDToBoundaryDescriptor AddScopedPolicyIDAce AddSecureMemoryCacheCallback AdjustCalendarDate AllocConsole AllocateUserPhysicalPages AllocateUserPhysicalPagesNuma ApplicationRecoveryFinished ApplicationRecoveryInProgress AreFileApisANSI AssignProcessToJobObject AttachConsole BackupRead BackupSeek BackupWrite BaseCheckAppcompatCache BaseCheckAppcompatCacheEx BaseCheckAppcompatCacheExWorker BaseCheckAppcompatCacheWorker BaseCheckElevation BaseCleanupAppcompatCacheSupport BaseCleanupAppcompatCacheSupportWorker BaseDestroyVDMEnvironment BaseDllReadWriteIniFile BaseDumpAppcompatCache BaseDumpAppcompatCacheWorker BaseElevationPostProcessing BaseFlushAppcompatCache BaseFlushAppcompatCacheWorker BaseFormatObjectAttributes BaseFormatTimeOut BaseFreeAppCompatDataForProcessWorker BaseGenerateAppCompatData BaseGetNamedObjectDirectory BaseInitAppcompatCacheSupport Bas
```


## injection_ctr

kaynak: ayoubfaouzi/al-khaser / createremotethread.cpp
```cpp
#include "pch.h"

#include "CreateRemoteThread.h"

BOOL CreateRemoteThread_Injection()
{
	/* Some vars */
	DWORD dwProcessId;
	HANDLE hProcess = NULL, hRemoteThread = NULL;
	HMODULE hKernel32;
	FARPROC LoadLibraryAddress;
	LPVOID lpBaseAddress = NULL;
	TCHAR lpDllName[] = _T("InjectedDLL.dll");
	TCHAR lpDllPath[MAX_PATH];
	SIZE_T dwSize;
	BOOL bStatus = FALSE, bDebugPrivilegeEnabled;
	
	/* Get Process ID from Process name */
	dwProcessId = GetProcessIdFromName(_T("notepad.exe"));
	if (dwProcessId == NULL)
		return FALSE;
	_tprintf(_T("\t[+] Getting proc id: %u\n"), dwProcessId);

	/* Set Debug privilege */
	bDebugPrivilegeEnabled = SetDebugPrivileges();
	_tprintf(_T("\t[+] Setting Debug Privileges [%d]\n"), bDebugPrivilegeEnabled);
	if (!bDebugPrivilegeEnabled)
		return FALSE;

	/* Obtain a handle the process */
	hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, dwProcessId);
	if (hProcess == NULL) {
		print_last_error(_T("OpenProcess"));
		goto Cleanup;
	}

	/* Obtain a handle to kernel32 */
	hKernel32 = GetModuleHandle(_T("kernel32.dll"));
	if (hKernel32 == NULL) {
		print_last_error(_T("GetModuleHandle"));
		goto Cleanup;
	}

	/* Get LoadLibrary address */
	_tprintf(_T("\t[+] Looking for LoadLibrary in kernel32\n"));
	LoadLibraryAddress = GetProcAddress(hKernel32, "LoadLibraryW");
	if (LoadLibraryAddress == NULL) {
		print_last_error(_T("GetProcAddress"));
		goto Cleanup;
	}
	_tprintf(_T("\t[+] Found at 0x%p\n"), LoadLibraryAddress);

	/* Get the full path of the dll */
	G
```


## kernel_debugger

kaynak: ayoubfaouzi/al-khaser / ntquerysysteminformation_systemkerneldebuggerinformation.cpp
```cpp
#include "pch.h"

#include "NtQuerySystemInformation_SystemKernelDebuggerInformation.h"

/*
When NtQuerySystemInformation is called with the SystemKernelDebuggerInformation class, the function will return
a SYSTEM_KERNEL_DEBUGGER_INFORMATION struct which will reveal the presence of a kernel debugger.
*/

BOOL NtQuerySystemInformation_SystemKernelDebuggerInformation()
{
   	// SystemKernelDebuggerInformation
	const int SystemKernelDebuggerInformation = 0x23;

	// The debugger information struct
	SYSTEM_KERNEL_DEBUGGER_INFORMATION KdDebuggerInfo;

	auto NtQuerySystemInformation = static_cast<pNtQuerySystemInformation>(API::GetAPI(API_IDENTIFIER::API_NtQuerySystemInformation));

	// Call NtQuerySystemInformation
	NTSTATUS Status = NtQuerySystemInformation(SystemKernelDebuggerInformation, &KdDebuggerInfo, sizeof(SYSTEM_KERNEL_DEBUGGER_INFORMATION), NULL);
	if (Status >= 0)
	{
		// KernelDebuggerEnabled almost always implies !KernelDebuggerNotPresent. KernelDebuggerNotPresent can sometimes
		// change if the debugger is temporarily disconnected, but either of these means a debugger is enabled.
		if (KdDebuggerInfo.KernelDebuggerEnabled || !KdDebuggerInfo.KernelDebuggerNotPresent)
			return TRUE;
	}
	return FALSE;
}

```


## lfh_front_end_heap

kaynak: ayoubfaouzi/al-khaser / lowfragmentationheap.cpp
```cpp
#include "pch.h"
#include "LowFragmentationHeap.h"


BOOL
LowFragmentationHeap(
	VOID
)
/*++

Routine Description:
	Originally found by Souhail Hammou:
	http://rce4fun.blogspot.com/2014/02/anti-debugging-trick-checking-for-low.html
	Under a debugger, the process does not have a Low Fragmentation Heap (LFH)
	The routine simply checks whether the nt!_HEAP.FrontEndHeap is NULL.

Arguments:

	None

Return Value:

	TRUE - if debugger was detected
	FALSE - otherwise
--*/
{

	PINT_PTR FrontEndHeap = NULL;

	// Get the default process heap.
	HANDLE hHeap = GetProcessHeap();

	// The FrontEndHeap offset of the _HEAP structure
	// is found on different locations depending of the OS.

	if (IsWindowsVista() || IsWindows7()) {
#if defined (ENV64BIT)
		FrontEndHeap = (PINT_PTR)((CHAR*)hHeap + 0x178);

#elif defined(ENV32BIT)
		FrontEndHeap = (PINT_PTR)((CHAR*)hHeap + 0xd4);
#endif
	}

	if (IsWindows8or8PointOne()) {
#if defined (ENV64BIT)
		FrontEndHeap = (PINT_PTR)((CHAR*)hHeap + 0x170);

#elif defined(ENV32BIT)
		FrontEndHeap = (PINT_PTR)((CHAR*)hHeap + 0xd0);
#endif
	}

	// In Windows 10. the offset changes very often.
	// Ignoring it from now.
	if (FrontEndHeap && *FrontEndHeap == NULL) {
		return TRUE;
	}

	return FALSE;
}

```


## module_bounds_hook

kaynak: ayoubfaouzi/al-khaser / moduleboundshookcheck.cpp
```cpp
#include "pch.h"

/*

This check works by asking for the addresses of a whole load of APIs from a library, then checking that the resulting pointer is within that library's memory addrress space.

Note that this is an incomplete set of APIs on purpose. Some APIs are redirected to alternative implementations on Windows 10, and those APIs have been omitted.

*/

char apis_kernel32[] = "ActivateActCtx ActivateActCtxWorker AddAtomA AddAtomW AddConsoleAliasA AddConsoleAliasW AddIntegrityLabelToBoundaryDescriptor AddLocalAlternateComputerNameA AddLocalAlternateComputerNameW AddRefActCtx AddRefActCtxWorker AddResourceAttributeAce AddSIDToBoundaryDescriptor AddScopedPolicyIDAce AddSecureMemoryCacheCallback AdjustCalendarDate AllocConsole AllocateUserPhysicalPages AllocateUserPhysicalPagesNuma ApplicationRecoveryFinished ApplicationRecoveryInProgress AreFileApisANSI AssignProcessToJobObject AttachConsole BackupRead BackupSeek BackupWrite BaseCheckAppcompatCache BaseCheckAppcompatCacheEx BaseCheckAppcompatCacheExWorker BaseCheckAppcompatCacheWorker BaseCheckElevation BaseCleanupAppcompatCacheSupport BaseCleanupAppcompatCacheSupportWorker BaseDestroyVDMEnvironment BaseDllReadWriteIniFile BaseDumpAppcompatCache BaseDumpAppcompatCacheWorker BaseElevationPostProcessing BaseFlushAppcompatCache BaseFlushAppcompatCacheWorker BaseFormatObjectAttributes BaseFormatTimeOut BaseFreeAppCompatDataForProcessWorker BaseGenerateAppCompatData BaseGetNamedObjectDirectory BaseInitAppcompatCacheSupport Bas
```


## mutex_bypass

kaynak: DevMatheusPontes/NoMercy / mutexhelper.h
```cpp
#pragma once
#include <windows.h> 
#include <string>

class CLimitSingleInstance
{
	public:
		CLimitSingleInstance() = default;
		CLimitSingleInstance(const std::string & szMutexName) :
			m_szMutexName(szMutexName)
		{
		}   
		~CLimitSingleInstance() = default;

		bool CreateInstance()
		{
			SECURITY_ATTRIBUTES sa	= { 0 };
			sa.nLength				= sizeof(sa);

			m_hMutex = CreateMutexA(&sa, FALSE, m_szMutexName.c_str());
			if (!m_hMutex || m_hMutex == INVALID_HANDLE_VALUE)
				return false;

			return true;
		}

		void CloseInstance()
		{
			if (m_hMutex)
			{
				CloseHandle(m_hMutex);
				m_hMutex = NULL;
			}
		}

		bool IsAnotherInstanceRunning() 
		{
			CreateInstance();

			auto dwLastError = GetLastError();

			CloseInstance();
			return (ERROR_ALREADY_EXISTS == dwLastError);
		}

		bool ProtectInstance()
		{
			if (!m_hMutex || m_hMutex == INVALID_HANDLE_VALUE)
				return false;
			return SetHandleInformation(m_hMutex, HANDLE_FLAG_PROTECT_FROM_CLOSE, HANDLE_FLAG_PROTECT_FROM_CLOSE);
		}

	private:
		std::string m_szMutexName;
		HANDLE		m_hMutex;
};

```


## nt_yield_execution

kaynak: ayoubfaouzi/al-khaser / ntyieldexecution.cpp
```cpp
#include "pch.h"
#include "NtYieldExecution.h"

/*
The ntdll function NtYieldExecution or its kernel32 equivalent SwitchToThread function allows the current
thread to offer to give up the rest of its time slice, and allow the next scheduled thread to
execute. If no threads are scheduled to execute (or when the system is busy in particular ways and will
not allow a switch to occur), then the ntdll NtYieldExecution() function returns the
STATUS_NO_YIELD_PERFORMED (0x40000024) status, which causes the kernel32 SwitchToThread() function to
return a zero. When an application is being debugged, the act of single-stepping through the
code causes debug events and often results in no yield being allowed. However, this is a hopelessly
unreliable method for detecting a debugger because it will also detect the presence of a thread that is running with high priority. 
*/


BOOL NtYieldExecutionAPI()
{
	//NOTE: this check is unreliable, don't actually use this in a real environment

	auto NtYieldExecution = static_cast<pNtYieldExecution>(API::GetAPI(API_IDENTIFIER::API_NtYieldExecution));

	INT iDebugged = 0;

	for (int i = 0; i < 0x20; i++)
	{
		Sleep(0xf);

		if (NtYieldExecution() != STATUS_NO_YIELD_PERFORMED)
			iDebugged++;
	}

	if (iDebugged <= 3)
		return FALSE;
	else
		return TRUE;
	

}

```


## ntquery_object_dbg

kaynak: ayoubfaouzi/al-khaser / ntqueryobject_alltypesinformation.cpp
```cpp
#include "pch.h"

#include "NtQueryObject_ObjectInformation.h"

/*
Windows XP introduced a "debug object". When a debugging session begins, a debug object is created,
and a handle is associated with it. Using the ntdll NtQueryObject() function  with class: ObjectAllTypesInformation.
ObjectAllTypesInformation (3) will return a list with all existing object type, we should iterate over objects to 
locate "DebugObject". Todo: Support for Win10
*/


BOOL NtQueryObject_ObjectAllTypesInformation()
{
	//NOTE this check is unreliable, a debugger present on the system doesn't mean it's attached to you

	auto NtQueryObject = static_cast<pNtQueryObject>(API::GetAPI(API_IDENTIFIER::API_NtQueryObject));

	// Some vars
	ULONG size;
	PVOID pMemory = NULL;
	POBJECT_ALL_INFORMATION pObjectAllInfo = NULL;
	NTSTATUS Status;

	// Get the size of the information needed
	Status = NtQueryObject(NULL, 3, &size, sizeof(ULONG), &size);

	// Alocate memory for the list
	pMemory = VirtualAlloc(NULL, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
	if (pMemory == NULL)
		return FALSE;

	// Now we can actually retrieve the list
	Status = NtQueryObject((HANDLE)-1, 3, pMemory, size, NULL);

	// Status != STATUS_SUCCESS
	if (Status != 0x00000000)
	{
		VirtualFree(pMemory, 0, MEM_RELEASE);
		return FALSE;
	}

	// We have the information we need
	pObjectAllInfo = (POBJECT_ALL_INFORMATION)pMemory;
	UCHAR *pObjInfoLocation = (UCHAR*)pObjectAllInfo->ObjectTypeInformation;
	ULONG NumObjects = pObjectAllInfo->Numb
```


## page_guard_breakpoint

kaynak: ayoubfaouzi/al-khaser / memorybreakpoints_pageguard.cpp
```cpp
#include "pch.h"

#include "MemoryBreakpoints_PageGuard.h"

/*
In essence, what occurs is that we allocate a dynamic buffer and write a RET to the buffer.
We then mark the page as a guard page and push a potential return address onto the stack. Next, we jump to our page,
and if we're under a debugger, specifically OllyDBG, then we will hit the RET instruction and return to the address we pushed onto
the stack before we jumped to our page. Otherwise, a STATUS_GUARD_PAGE_VIOLATION exception will occur, and we know we're not being
debugged by OllyDBG.
*/

BOOL MemoryBreakpoints_PageGuard()
{
	UCHAR *pMem = NULL;
	SYSTEM_INFO SystemInfo = { 0 };
	DWORD OldProtect = 0;
	PVOID pAllocation = NULL; // Get the page size for the system 

	// Retrieves information about the current system.
	GetSystemInfo(&SystemInfo);

	// Allocate memory 
	pAllocation = VirtualAlloc(NULL, SystemInfo.dwPageSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
	if (pAllocation == NULL)
		return FALSE;

	// Write a ret to the buffer (opcode 0xc3)
	RtlFillMemory(pAllocation, 1, 0xC3);

	// Make the page a guard page         
	if (VirtualProtect(pAllocation, SystemInfo.dwPageSize, PAGE_EXECUTE_READWRITE | PAGE_GUARD, &OldProtect) == 0)
		return FALSE;

	__try
	{
		((void(*)())pAllocation)(); // Exception or execution, which shall it be :D?
	}
	__except (GetExceptionCode() == STATUS_GUARD_PAGE_VIOLATION ? EXCEPTION_EXECUTE_HANDLER : EXCEPTION_CONTINUE_SEARCH)
	{
		VirtualFree(pAllocation, 0, MEM_RELEASE);
```


## parallels_detect

kaynak: ayoubfaouzi/al-khaser / parallels.cpp
```cpp
#include "pch.h"

#include "Parallels.h"

/*
Check against Parallels registry keys
*/
VOID parallels_reg_keys()
{
	/* Array of strings of blacklisted registry keys */
	const TCHAR* szKeys[] = {
		_T("SYSTEM\\CurrentControlSet\\Enum\\PCI\\VEN_1AB8*"),
	};

	WORD dwlength = sizeof(szKeys) / sizeof(szKeys[0]);

	/* Check one by one */
	for (int i = 0; i < dwlength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking reg key %s "), szKeys[i]);

		if (Is_RegKeyExists(HKEY_LOCAL_MACHINE, szKeys[i]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}

/*
Check for process list
*/

VOID parallels_process()
{
	const TCHAR *szProcesses[] = {
		_T("prl_cc.exe"),
		_T("prl_tools.exe"),
	};

	WORD iLength = sizeof(szProcesses) / sizeof(szProcesses[0]);
	for (int i = 0; i < iLength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking Parallels processes: %s"), szProcesses[i]);
		if (GetProcessIdFromName(szProcesses[i]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}


/*
Check Parallels NIC MAC address
*/
BOOL parallels_check_mac()
{
	// Parallels, Inc. 
	return check_mac_addr(_T("\x00\x1C\x42"));
}

```


## peb_patch

kaynak: ayoubfaouzi/al-khaser / beingdebugged.cpp
```cpp
#include "pch.h"
#include "BeingDebugged.h"


BOOL
IsDebuggerPresentPEB(
	VOID
)
/*++

Routine Description:

	Checks if the BeingDebugged flag is set in the Process Environment Block (PEB).
	This is effectively the same code that IsDebuggerPresent() executes internally.
	The PEB pointer is fetched from DWORD FS:[0x30] on x86_32 and QWORD GS:[0x60] on x86_64.

Arguments:

	None

Return Value:

	TRUE - if debugger was detected
	FALSE - otherwise
--*/
{
#if defined (ENV64BIT)
	PPEB pPeb = (PPEB)__readgsqword(0x60);

#elif defined(ENV32BIT)
	PPEB pPeb = (PPEB)__readfsdword(0x30);

#endif

	return pPeb->BeingDebugged == 1;
}

```


## process_job_object

kaynak: ayoubfaouzi/al-khaser / processjob.cpp
```cpp
#include "pch.h"

#include "ProcessJob.h"

/*
 * ProcessJob  -  Contributed by Graham Sutherland (https://github.com/gsuberland)
 * 
 * Checks whether the process is part of a job object and, if so, any non-whitelisted processes are part of that job.
 * 
 * Debuggers and other analysis applications usually place processes inside a job so that child processes will exit
 * when the parent process exits.
 * You can observe this with Visual Studio by running al-khaser with Debug -> Start Without Debugging.
 *
 */

BOOL ProcessJob()
{
	BOOL foundProblem = FALSE;

	DWORD jobProcessStructSize = sizeof(JOBOBJECT_BASIC_PROCESS_ID_LIST) + sizeof(ULONG_PTR) * 1024;
	JOBOBJECT_BASIC_PROCESS_ID_LIST* jobProcessIdList = static_cast<JOBOBJECT_BASIC_PROCESS_ID_LIST*>(malloc(jobProcessStructSize));

	if (jobProcessIdList) {

		SecureZeroMemory(jobProcessIdList, jobProcessStructSize);

		jobProcessIdList->NumberOfProcessIdsInList = 1024;

		if (QueryInformationJobObject(NULL, JobObjectBasicProcessIdList, jobProcessIdList, jobProcessStructSize, NULL))
		{
			int ok_processes = 0;
			for (DWORD i = 0; i < jobProcessIdList->NumberOfAssignedProcesses; i++)
			{
				ULONG_PTR processId = jobProcessIdList->ProcessIdList[i];

				// is this the current process? if so that's ok
				if (processId == (ULONG_PTR)GetCurrentProcessId())
				{
					ok_processes++;
				}
				else
				{

					// find the process name for this job process
					HANDLE hJobProcess = OpenProcess(PROCESS_QUERY_INFORMATION, FALSE, 
```


## qemu_detect

kaynak: ayoubfaouzi/al-khaser / qemu.cpp
```cpp
#include "pch.h"

#include "Qemu.h"

/*
Registry key values
*/

VOID qemu_reg_key_value()
{
	/* Array of strings of blacklisted registry key values */
	const TCHAR *szEntries[][3] = {
		{ _T("HARDWARE\\DEVICEMAP\\Scsi\\Scsi Port 0\\Scsi Bus 0\\Target Id 0\\Logical Unit Id 0"), _T("Identifier"), _T("QEMU") },
		{ _T("HARDWARE\\Description\\System"), _T("SystemBiosVersion"), _T("QEMU") },
	};

	WORD dwLength = sizeof(szEntries) / sizeof(szEntries[0]);

	for (int i = 0; i < dwLength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking reg key %s "), szEntries[i][0]);
		if (Is_RegKeyValueExists(HKEY_LOCAL_MACHINE, szEntries[i][0], szEntries[i][1], szEntries[i][2]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}


/*
Check against QEMU registry keys
*/
VOID qemu_reg_keys()
{
	/* Array of strings of blacklisted registry keys */
	const TCHAR* szKeys[] = {
		_T("SYSTEM\\CurrentControlSet\\Enum\\PCI\\VEN_1B36*"),
	};

	WORD dwlength = sizeof(szKeys) / sizeof(szKeys[0]);

	/* Check one by one */
	for (int i = 0; i < dwlength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking reg key %s "), szKeys[i]);

		if (Is_RegKeyExists(HKEY_LOCAL_MACHINE, szKeys[i]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}

/*
Check for process list
*/

VOID qemu_processes()
{
	const TCHAR *szProcesses[] = {
		_T("qemu-ga.exe"),		// QEMU guest agent.
		_T("vdagent.exe"),	
```


## software_bp_scan

kaynak: ayoubfaouzi/al-khaser / scanformodules.cpp
```cpp
#include "pch.h"

#define NUMCHARS(a) (sizeof(a)/sizeof(*a))

static HRESULT NormalizeNTPathOld(wchar_t* pszPath, size_t nMax)
// Normalizes the path returned by GetProcessImageFileName
{
	wchar_t* pszSlash = wcschr(&pszPath[1], '\\');
	if (pszSlash) pszSlash = wcschr(pszSlash + 1, '\\');
	if (!pszSlash)
		return E_FAIL;
	wchar_t cSave = *pszSlash;
	*pszSlash = 0;

	wchar_t szNTPath[_MAX_PATH];
	wchar_t szDrive[_MAX_PATH] = L"A:";
	// We'll need to query the NT device names for the drives to find a match with pszPath
	for (wchar_t cDrive = 'A'; cDrive < 'Z'; ++cDrive)
	{
		szDrive[0] = cDrive;
		szNTPath[0] = 0;
		if (0 != QueryDosDevice(szDrive, szNTPath, NUMCHARS(szNTPath)) &&
			0 == _wcsicmp(szNTPath, pszPath))
		{
			// Match
			wcscat_s(szDrive, NUMCHARS(szDrive), L"\\");
			wcscat_s(szDrive, NUMCHARS(szDrive), pszSlash + 1);
			wcscpy_s(pszPath, nMax, szDrive);
			return S_OK;
		}
	}
	*pszSlash = cSave;
	return E_FAIL;
}

static HRESULT NormalizeNTPath(TCHAR* pszPath, size_t nMax)
// Normalizes the path returned by GetProcessImageFileName
{
	TCHAR* pszSlash = StrChr(&pszPath[1], '\\');
	if (pszSlash) pszSlash = StrChr(pszSlash + 1, '\\');
	if (!pszSlash)
		return E_FAIL;
	TCHAR cSave = *pszSlash;
	*pszSlash = 0;

	TCHAR szNTPath[_MAX_PATH];
	TCHAR szDrive[_MAX_PATH] = L"A:";
	// We'll need to query the NT device names for the drives to find a match with pszPath
	for (TCHAR cDrive = 'A'; cDrive < 'Z'; ++cDrive)
	{
		szDrive[0] = cDrive;
		szNTPath[0] = 0;
		if (0 != Que
```


## timing_attacks

kaynak: ayoubfaouzi/al-khaser / timing.cpp
```cpp
#include "pch.h"
#include "timing.h"

/* Timing attacks or sleepy malwares are used to bypass sandboxed in general
Every system which run in a timeout is vulnerable to this types of attacks */

BOOL timing_NtDelayexecution(UINT delayInMillis)
{
	// In this example, I will demonstrate NtDelayExecution because it is the lowest user mode
	// api to delay execution Sleep -> SleepEx -> NtDelayExecution.
	LARGE_INTEGER DelayInterval;
	LONGLONG llDelay = delayInMillis * 10000LL;
	DelayInterval.QuadPart = -llDelay;

	if (!API::IsAvailable(API_IDENTIFIER::API_NtDelayExecution))
		return TRUE; // TODO: make this a warning (NtDelayExecution should always exist)

	auto NtDelayExecution = static_cast<pNtDelayExecution>(API::GetAPI(API_IDENTIFIER::API_NtDelayExecution));
	NtDelayExecution(FALSE, &DelayInterval);

	return FALSE;
}

BOOL bProcessed = FALSE;

VOID CALLBACK TimerProc(HWND hwnd, UINT message, UINT_PTR iTimerID, DWORD dwTime)
{
	// Malicious code is place here ....
	bProcessed = TRUE;
}


BOOL timing_SetTimer(UINT delayInMillis)
{
	MSG Msg;
	UINT_PTR iTimerID;

	// Set our timer without window handle
	iTimerID = SetTimer(NULL, 0, delayInMillis, TimerProc);

	if (iTimerID == NULL)
		return TRUE;

	// Because we are running in a console app, we should get the messages from
	// the queue and check if msg is WM_TIMER
	while (GetMessage(&Msg, NULL, 0, 0) & !bProcessed)
	{
		TranslateMessage(&Msg);
		DispatchMessage(&Msg);
	}

	// Kill the timer
	KillTimer(NULL, iTimerID);

	return FA
```


## trap_flag_step

kaynak: ayoubfaouzi/al-khaser / trapflag.cpp
```cpp
#include "pch.h"

#include "TrapFlag.h"

/*
	This technique is similar to exceptions based debugger detections.
	You enable the trap flag in the current process and check whether
	an exception is raised or not. If an exception is not raised, you
	can assume that a debugger has “swallowed” the exception for us,
	and that the program is being traced. The beauty of this approach
	is that it detects every debugger, user mode or kernel mode,
	because they all use the trap flag for tracing a program.

	Vectored Exception Handling is used here because SEH is an
	anti-debug trick in itself.
*/

static BOOL SwallowedException = TRUE;

static LONG CALLBACK VectoredHandler(
	_In_ PEXCEPTION_POINTERS ExceptionInfo
)
{
	SwallowedException = FALSE;
	
	if (ExceptionInfo->ExceptionRecord->ExceptionCode == EXCEPTION_SINGLE_STEP)
		return EXCEPTION_CONTINUE_EXECUTION;
		
	return EXCEPTION_CONTINUE_SEARCH;
}



BOOL TrapFlag()
{
	PVOID Handle = AddVectoredExceptionHandler(1, VectoredHandler);
	SwallowedException = TRUE;

#ifdef _WIN64
	UINT64 eflags = __readeflags();
#else
	UINT eflags = __readeflags();
#endif

	//  Set the trap flag
	eflags |= 0x100;
	__writeeflags(eflags);

	RemoveVectoredExceptionHandler(Handle);
	return SwallowedException;
}

```


## virtualpc_detect

kaynak: ayoubfaouzi/al-khaser / virtualpc.cpp
```cpp
#include "pch.h"

#include "VirtualPC.h"

/*
Check for process list
*/

VOID virtual_pc_process()
{
	const TCHAR *szProcesses[] = {
		_T("VMSrvc.exe"),
		_T("VMUSrvc.exe"),
	};

	WORD iLength = sizeof(szProcesses) / sizeof(szProcesses[0]);
	for (int i = 0; i < iLength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking Virtual PC processes %s "), szProcesses[i]);
		if (GetProcessIdFromName(szProcesses[i]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}



VOID virtual_pc_reg_keys()
{
	/* Array of strings of blacklisted registry keys */
	const TCHAR* szKeys[] = {
		_T("SOFTWARE\\Microsoft\\Virtual Machine\\Guest\\Parameters"),
		_T("SYSTEM\\CurrentControlSet\\Enum\\PCI\\VEN_5333*"),
	};

	WORD dwlength = sizeof(szKeys) / sizeof(szKeys[0]);

	/* Check one by one */
	for (int i = 0; i < dwlength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking reg key %s "), szKeys[i]);
		if (Is_RegKeyExists(HKEY_LOCAL_MACHINE, szKeys[i]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}

```


## write_watch

kaynak: ayoubfaouzi/al-khaser / writewatch.cpp
```cpp
#include "pch.h"
#include "WriteWatch.h"

/*
 * This check uses the MEM_WRITE_WATCH feature of VirtualAlloc to test for additional memory writes by debuggers, sandboxing, etc.
 * There are a few ways that we can exploit this:
 *  (1) Allocate a buffer, write it once, get the count, see if it's >1
 *  (2) Allocate a buffer, pass it to an API where we know the buffer isn't touched (e.g. call with invalid parameter) and see if the count is >0
 *  (3) Allocate a buffer, use it to store a result of a call we care about (e.g. IsDebuggerPresent) and see if the memory was hit exactly once
 *  (4) Allocate an executable buffer, copy a debug check routine to it, run the check, see if any writes were performed after ours.
 *
 * Reference: https://msdn.microsoft.com/en-us/library/windows/desktop/aa366887.aspx
 * GetWriteWatch: https://msdn.microsoft.com/en-us/library/windows/desktop/aa366573.aspx
 * 
 */

BOOL VirtualAlloc_WriteWatch_BufferOnly()
{
	ULONG_PTR hitCount;
	DWORD granularity;
	BOOL result = FALSE;

	PVOID* addresses = static_cast<PVOID*>(VirtualAlloc(NULL, 4096 * sizeof(PVOID), MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
	if (addresses == NULL) {
		printf("VirtualAlloc failed. Last error: %u\n", GetLastError());
		return result;
	}

	int* buffer = static_cast<int*>(VirtualAlloc(NULL, 4096 * 4096, MEM_RESERVE | MEM_COMMIT | MEM_WRITE_WATCH, PAGE_READWRITE));
	if (buffer == NULL) {
		VirtualFree(addresses, 0, MEM_RELEASE);
		printf("VirtualAlloc failed. Last error: %u\n", GetL
```


## wudf_debugger

kaynak: ayoubfaouzi/al-khaser / wudf_isdebuggerpresent.cpp
```cpp
#include "pch.h"
#include "WUDF_IsDebuggerPresent.h"

BOOL WUDF_IsAnyDebuggerPresent()
{
	if (API::IsAvailable(API_IDENTIFIER::API_WudfIsAnyDebuggerPresent))
	{
		auto WudfIsAnyDebuggerPresent = static_cast<pWudfIsAnyDebuggerPresent>(API::GetAPI(API_IDENTIFIER::API_WudfIsAnyDebuggerPresent));
		return WudfIsAnyDebuggerPresent() == 0 ? FALSE : TRUE;
	}
	else
		return FALSE;
}

BOOL WUDF_IsKernelDebuggerPresent()
{
	if (API::IsAvailable(API_IDENTIFIER::API_WudfIsKernelDebuggerPresent))
	{
		auto WudfIsKernelDebuggerPresent = static_cast<pWudfIsKernelDebuggerPresent>(API::GetAPI(API_IDENTIFIER::API_WudfIsKernelDebuggerPresent));
		return WudfIsKernelDebuggerPresent() == 0 ? FALSE : TRUE;
	}
	else
		return FALSE;
}

BOOL WUDF_IsUserDebuggerPresent()
{
	if (API::IsAvailable(API_IDENTIFIER::API_WudfIsUserDebuggerPresent))
	{
		auto WudfIsUserDebuggerPresent = static_cast<pWudfIsKernelDebuggerPresent>(API::GetAPI(API_IDENTIFIER::API_WudfIsUserDebuggerPresent));
		return WudfIsUserDebuggerPresent() == 0 ? FALSE : TRUE;
	}
	else
		return FALSE;
}

```


## xen_detect

kaynak: ayoubfaouzi/al-khaser / xen.cpp
```cpp
#include "pch.h"

#include "Xen.h"

/*
Check against Xen registry keys
*/
VOID xen_reg_keys()
{
	/* Array of strings of blacklisted registry keys */
	const TCHAR* szKeys[] = {
		_T("SYSTEM\\CurrentControlSet\\Enum\\PCI\\VEN_5853*"),
	};

	WORD dwlength = sizeof(szKeys) / sizeof(szKeys[0]);

	/* Check one by one */
	for (int i = 0; i < dwlength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking reg key %s "), szKeys[i]);
		if (Is_RegKeyExists(HKEY_LOCAL_MACHINE, szKeys[i]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}

/*
Check for process list
*/

VOID xen_process()
{
	const TCHAR *szProcesses[] = {
		_T("xenservice.exe"),
	};

	WORD iLength = sizeof(szProcesses) / sizeof(szProcesses[0]);
	for (int i = 0; i < iLength; i++)
	{
		TCHAR msg[256] = _T("");
		_stprintf_s(msg, sizeof(msg) / sizeof(TCHAR), _T("Checking Citrix Xen process %s"), szProcesses[i]);
		if (GetProcessIdFromName(szProcesses[i]))
			print_results(TRUE, msg);
		else
			print_results(FALSE, msg);
	}
}



/*
Check Xen NIC MAC address
*/
BOOL xen_check_mac()
{
	// Xensource, Inc. 
	return check_mac_addr(_T("\x00\x16\x3E"));
}

```

