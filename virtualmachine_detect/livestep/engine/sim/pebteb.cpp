// ============================================================================
//  MVP_GOD_SSS_TIER_SIMULATION — sim/pebteb.cpp
//  Gerçek ofsetlerle TEB/PEB/Ldr kurulumu (birebir simülasyonun "görünür
//  gerçeklik" katmanı — windows.internal yapılarındaki alan ofsetleri).
// ============================================================================
#include "sim/pebteb.h"
#include "core/log.h"
#include <cstring>
#include <algorithm>

namespace gt {

namespace {
// deterministik sahte modül tabanları (gerçek Windows'ta ASLR ile değişir;
// analiz tekrarlanabilirliği için sabit — "kalibre edilmiş gerçekçi bölge")
constexpr u64 kFakeNtdllBase    = 0x7FF800000000ull;
constexpr u64 kFakeKernel32Base = 0x7FF810000000ull;
constexpr u64 kFakeKernelBase   = 0x7FF820000000ull;
constexpr u64 kFakeUser32Base   = 0x7FF830000000ull;
constexpr u64 kFakeWs2_32Base   = 0x7FF840000000ull;
constexpr u64 kFakeUcrtBase     = 0x7FF850000000ull;
constexpr u64 kFakeMsvcrtBase   = 0x7FF860000000ull;
constexpr u64 kFakeAdvapi32Base = 0x7FF870000000ull;

// v10 (D21 — ImguimDemo.vmp.exe, PE32/VMProtect): 32-bit hedeflerde tabanlar
// klasik Win32 bölgesinde (0x7FF8... DllBase'i 32-bit okuyunca 0'a kesiliyordu;
// shadow-IAT 0x77000000 / dyn-stub 0x76000000 bölgeleriyle çakışmaz).
constexpr u64 kFakeNtdllBase32    = 0x7C900000ull;   // klasik XP ntdll
constexpr u64 kFakeKernel32Base32 = 0x7C800000ull;   // klasik XP kernel32
constexpr u64 kFakeKernelBase32   = 0x7B810000ull;   // kernelbase
constexpr u64 kFakeUser32Base32   = 0x77E00000ull;
constexpr u64 kFakeWs2_32Base32   = 0x71AB0000ull;
constexpr u64 kFakeUcrtBase32     = 0x75000000ull;
constexpr u64 kFakeMsvcrtBase32   = 0x78000000ull;
constexpr u64 kFakeAdvapi32Base32 = 0x77DD0000ull;

// v10 (D21): VMP unpacker'ı kernel32/ntdll API'lerini PEB→Ldr→export tablosu
// yürüyüşüyle çözer (hiçbir import çağırmadan). Shim'in ANLAMLI davranış
// verdiği kritik alt küme (bilinmeyenler yine güvenli 0 döner; memcpy/memset
// gibi semantiği olmayanlar bilinçli olarak listede YOK — VMP kendi inline
// kopyalarını kullanır).
const char* kK32Exports[] = {
    "CloseHandle", "CreateEventA", "CreateEventW", "CreateFileA", "CreateFileW",
    "CreateMutexA", "CreateMutexW", "CreateProcessA", "CreateThread",
    "DecodePointer", "DeleteCriticalSection", "DeleteFileA",
    "EnterCriticalSection", "EnumSystemFirmwareTables", "ExitProcess",
    "ExitThread", "FindClose", "FindFirstFileA", "FindNextFileA", "FlushFileBuffers", "FormatMessageA",
    "FreeLibrary", "GetACP", "GetCommandLineA", "GetCommandLineW",
    "GetConsoleCP", "GetConsoleOutputCP", "GetCPInfo", "GetCurrentDirectoryA",
    "GetCurrentProcess", "GetCurrentProcessId", "GetCurrentThreadId",
    "GetDriveTypeA", "GetEnvironmentVariableA", "GetExitCodeProcess",
    "GetExitCodeThread", "GetFileSize", "GetFileType", "GetLastError",
    "GetLocalTime", "GetModuleFileNameA", "GetModuleFileNameW",
    "GetModuleHandleA", "GetModuleHandleExA", "GetModuleHandleExW",
    "GetModuleHandleW", "GetOEMCP", "GetProcAddress", "GetProcessAffinityMask",
    "GetProcessHeap", "GetStartupInfoA", "GetStartupInfoW", "GetStdHandle",
    "GetSystemDirectoryA", "GetSystemFirmwareTable", "GetSystemInfo", "GetSystemTime",
    "GetSystemTimeAsFileTime", "GetTickCount", "GetVersion", "GetVersionExA",
    "GetVersionExW", "GetVolumeInformationA", "GetWindowsDirectoryA",
    "GlobalAlloc", "GlobalFree", "GlobalLock", "GlobalMemoryStatusEx",
    "GlobalUnlock", "HeapAlloc", "HeapCreate", "HeapFree", "HeapReAlloc",
    "InitializeCriticalSection", "InitializeCriticalSectionAndSpinCount",
    "InitializeCriticalSectionEx", "InterlockedCompareExchange",
    "InterlockedDecrement", "InterlockedExchange", "InterlockedIncrement",
    "IsDebuggerPresent", "IsProcessorFeaturePresent", "IsValidCodePage",
    "IsWow64Process", "LeaveCriticalSection", "LoadLibraryA", "LoadLibraryExA",
    "LoadLibraryExW", "LoadLibraryW", "LocalAlloc", "LocalFree", "lstrcatA",
    "lstrcmpA", "lstrcmpiA", "lstrcpyA", "lstrlenA", "lstrlenW",
    "MultiByteToWideChar", "OutputDebugStringA", "OutputDebugStringW",
    "QueryPerformanceCounter", "QueryPerformanceFrequency", "ReadFile",
    "ReleaseMutex", "ResetEvent", "SetConsoleCtrlHandler",
    "SetCurrentDirectoryA", "SetEndOfFile", "SetEnvironmentVariableA",
    "SetErrorMode", "SetEvent", "SetFilePointer", "SetHandleCount",
    "SetLastError", "SetUnhandledExceptionFilter", "Sleep",
    "TerminateProcess", "TlsAlloc", "TlsFree", "TlsGetValue", "TlsSetValue",
    "UnhandledExceptionFilter", "VirtualAlloc", "VirtualAllocEx",
    "VirtualFree", "VirtualProtect", "VirtualQuery",
    "WaitForSingleObject", "WideCharToMultiByte", "WriteFile",
    "WriteProcessMemory",
};
// v10 D21-a NOT: isimler GERÇEK Windows export yazımıyla (karışık harf) —
// VMP ad-hash'i büyük/küçük harf duyarlı olabilir; küçük yazım eşleşmezdi.
const char* kNtdllExports[] = {
    "DbgBreakPoint", "DbgPrint", "DbgPrintEx", "DbgPrintReturnControlC", "DbgPrompt", "DbgUiConnectToDbg",
    "DbgUiContinue", "DbgUiRemoteBreakin", "DbgUserBreakPoint", "KiRaiseUserExceptionDispatcher", "KiUserApcDispatcher", "KiUserCallbackDispatcher",
    "KiUserExceptionDispatcher", "LdrAccessResource", "LdrDisableThreadCalloutsForDll", "LdrEnumResources", "LdrFindEntryForAddress", "LdrFindResourceDirectory_U",
    "LdrFindResource_U", "LdrGetDllHandle", "LdrGetDllHandleEx", "LdrGetProcedureAddress", "LdrGetProcedureAddressEx", "LdrInitializeThunk",
    "LdrLoadDll", "LdrLockLoaderLock", "LdrProcessRelocation", "LdrQueryImageFileExecutionOptions", "LdrQueryProcessModuleInformation", "LdrRegisterDllNotification",
    "LdrResolveDelayLoadedAPI", "LdrSetDllManifest", "LdrShutdownProcess", "LdrShutdownThread", "LdrUnloadDll", "LdrUnlockLoaderLock",
    "LdrUnregisterDllNotification", "NtAcceptConnectPort", "NtAccessCheck", "NtAccessCheckAndAuditAlarm", "NtAddAtom", "NtAdjustGroupsToken",
    "NtAdjustPrivilegesToken", "NtAlertResumeThread", "NtAlertThread", "NtAllocateLocallyUniqueId", "NtAllocateUserPhysicalPages", "NtAllocateUuids",
    "NtAllocateVirtualMemory", "NtAreMappedFilesTheSame", "NtAssignProcessToJobObject", "NtCallbackReturn", "NtCancelIoFile", "NtCancelTimer",
    "NtClearEvent", "NtClose", "NtCloseObjectAuditAlarm", "NtConnectPort", "NtCreateDirectoryObject", "NtCreateEvent",
    "NtCreateFile", "NtCreateIoCompletion", "NtCreateJobObject", "NtCreateKey", "NtCreateMailslotFile", "NtCreateMutant",
    "NtCreateNamedPipeFile", "NtCreatePagingFile", "NtCreatePort", "NtCreateProcess", "NtCreateProcessEx", "NtCreateProfile",
    "NtCreateSection", "NtCreateSemaphore", "NtCreateSymbolicLinkObject", "NtCreateThread", "NtCreateThreadEx", "NtCreateTimer",
    "NtCreateToken", "NtCreateWaitablePort", "NtCurrentTeb", "NtDelayExecution", "NtDeleteAtom", "NtDeleteFile",
    "NtDeviceIoControlFile", "NtDisplayString", "NtDuplicateObject", "NtDuplicateToken", "NtEnumerateBus", "NtEnumerateKey",
    "NtEnumerateValueKey", "NtExtendSection", "NtFilterToken", "NtFindAtom", "NtFlushBuffersFile", "NtFlushInstructionCache",
    "NtFlushKey", "NtFlushVirtualMemory", "NtFlushWriteBuffer", "NtFreeUserPhysicalPages", "NtFreeVirtualMemory", "NtGetContextThread",
    "NtGetCurrentProcessorNumber", "NtGetNlsSectionPtr", "NtGetTickCount", "NtGetWriteWatch", "NtImpersonateAnonymousToken", "NtImpersonateClientOfPort",
    "NtInitializeRegistry", "NtInitiatePowerAction", "NtIsProcessInJob", "NtListenPort", "NtLoadDriver", "NtLoadKey",
    "NtLockFile", "NtLockVirtualMemory", "NtMakePermanentObject", "NtMakeTemporaryObject", "NtMapViewOfSection", "NtMapViewOfSectionEx",
    "NtNotifyChangeDirectoryFile", "NtNotifyChangeKey", "NtOpenDirectoryObject", "NtOpenEvent", "NtOpenFile", "NtOpenIoCompletion",
    "NtOpenJobObject", "NtOpenKey", "NtOpenMutant", "NtOpenObjectAuditAlarm", "NtOpenProcess", "NtOpenProcessToken",
    "NtOpenProcessTokenEx", "NtOpenSection", "NtOpenSemaphore", "NtOpenSymbolicLinkObject", "NtOpenThread", "NtOpenThreadToken",
    "NtOpenThreadTokenEx", "NtOpenTimer", "NtPowerInformation", "NtPrivilegeCheck", "NtPrivilegeObjectAuditAlarm", "NtPrivilegedServiceAuditAlarm",
    "NtProtectVirtualMemory", "NtPulseEvent", "NtQueryAttributesFile", "NtQueryDefaultLocale", "NtQueryDirectoryFile", "NtQueryDirectoryObject",
    "NtQueryEvent", "NtQueryFullAttributesFile", "NtQueryInformationAtom", "NtQueryInformationFile", "NtQueryInformationJobObject", "NtQueryInformationPort",
    "NtQueryInformationProcess", "NtQueryInformationThread", "NtQueryInformationToken", "NtQueryIntervalProfile", "NtQueryIoCompletion", "NtQueryKey",
    "NtQueryLicenseValue", "NtQueryMultipleValueKey", "NtQueryMutant", "NtQueryObject", "NtQueryOpenSubKeys", "NtQueryPerformanceCounter",
    "NtQueryPortInformationProcess", "NtQueryQuotaInformationFile", "NtQuerySection", "NtQuerySecurityAttributesToken", "NtQuerySecurityObject", "NtQuerySemaphore",
    "NtQuerySymbolicLinkObject", "NtQuerySystemEnvironmentValue", "NtQuerySystemInformation", "NtQuerySystemInformationEx", "NtQuerySystemTime", "NtQueryThreadCycleTime",
    "NtQueryTimer", "NtQueryTimerResolution", "NtQueryValueKey", "NtQueryVirtualMemory", "NtQueryVolumeInformationFile", "NtQueueApcThread",
    "NtRaiseException", "NtRaiseHardError", "NtReadFile", "NtReadFileScatter", "NtReadRequestData", "NtReadVirtualMemory",
    "NtRegisterThreadTerminatePort", "NtReleaseMutant", "NtReleaseSemaphore", "NtRemoveIoCompletion", "NtRemoveProcessDebug", "NtRenameKey",
    "NtReplaceKey", "NtReplyPort", "NtReplyWaitReceivePort", "NtReplyWaitReceivePortEx", "NtRequestPort", "NtRequestWaitReplyPort",
    "NtResetEvent", "NtResetWriteWatch", "NtRestoreKey", "NtResumeProcess", "NtResumeThread", "NtSaveKey",
    "NtSetContextThread", "NtSetDefaultLocale", "NtSetDefaultUILanguage", "NtSetEvent", "NtSetHighEventPair", "NtSetHighWaitLowEventPair",
    "NtSetInformationFile", "NtSetInformationJobObject", "NtSetInformationKey", "NtSetInformationObject", "NtSetInformationProcess", "NtSetInformationThread",
    "NtSetInformationToken", "NtSetIntervalProfile", "NtSetIoCompletion", "NtSetLdtEntries", "NtSetLowEventPair", "NtSetLowWaitHighEventPair",
    "NtSetQuotaInformationFile", "NtSetSecurityObject", "NtSetSystemEnvironmentValue", "NtSetSystemInformation", "NtSetSystemPowerState", "NtSetSystemTime",
    "NtSetThreadExecutionTime", "NtSetTimer", "NtSetTimerResolution", "NtSetUuidSeed", "NtSetValueKey", "NtSetVolumeInformationFile",
    "NtShutdownSystem", "NtSignalAndWaitForSingleObject", "NtStartProfile", "NtStopProfile", "NtSuspendProcess", "NtSuspendThread",
    "NtSystemDebugControl", "NtTerminateJobObject", "NtTerminateProcess", "NtTerminateThread", "NtTestAlert", "NtTraceControl",
    "NtTraceEvent", "NtUnloadDriver", "NtUnloadKey", "NtUnlockFile", "NtUnlockVirtualMemory", "NtUnmapViewOfSection",
    "NtVdmControl", "NtWaitForDebugEvent", "NtWaitForMultipleObjects", "NtWaitForSingleObject", "NtWaitHighEventPair", "NtWaitLowEventPair",
    "NtWriteFile", "NtWriteFileGather", "NtWriteRequestData", "NtWriteVirtualMemory", "NtYieldExecution", "RtlAbortRWLock",
    "RtlAcquirePebLock", "RtlAcquirePrivilege", "RtlAcquireResourceExclusive", "RtlAcquireResourceShared", "RtlAcquireSRWLockExclusive", "RtlAcquireSRWLockShared",
    "RtlAddAccessAllowedAce", "RtlAddAccessAllowedAceEx", "RtlAddAccessDeniedAce", "RtlAddAce", "RtlAddAtomToAtomTable", "RtlAddFunctionTable",
    "RtlAddRefActivationContext", "RtlAddVectoredContinueHandler", "RtlAddVectoredExceptionHandler", "RtlAllocateAndInitializeSid", "RtlAllocateHeap", "RtlAnsiCharToUnicodeChar",
    "RtlAnsiStringToUnicodeString", "RtlAppendAsciizToString", "RtlAppendStringToString", "RtlAppendUnicodeStringToString", "RtlAppendUnicodeToString", "RtlApplicationVerifyBuild",
    "RtlAreAllAccessesGranted", "RtlAreAnyAccessesGranted", "RtlAreLongPathsEnabled", "RtlAssert", "RtlCharToInteger", "RtlCheckRegistryKey",
    "RtlClearAllBits", "RtlClearBits", "RtlClearThreadWorkOnBehalfTicket", "RtlCompareMemory", "RtlCompareMemoryUlong", "RtlCompareString",
    "RtlCompareUnicodeString", "RtlCopyMemory", "RtlCopySecurityDescriptor", "RtlCopySid", "RtlCopyString", "RtlCopyUnicodeString",
    "RtlCrc32", "RtlCreateAcl", "RtlCreateAtomTable", "RtlCreateEnvironment", "RtlCreateHeap", "RtlCreateProcessParametersEx",
    "RtlCreateQueryDebugBuffer", "RtlCreateRegistryKey", "RtlCreateSecurityDescriptor", "RtlCreateUnicodeString", "RtlDestroyAtomTable", "RtlDestroyEnvironment",
    "RtlDestroyHeap", "RtlDestroyProcessParameters", "RtlDestroyQueryDebugBuffer", "RtlDetermineDosPathNameType_U", "RtlDosApplyFileIsolationRedirection_U", "RtlDosPathNameToNtPathName_U",
    "RtlDosSearchPath_U", "RtlDowncaseUnicodeChar", "RtlDowncaseUnicodeString", "RtlDumpResource", "RtlEnterCriticalSection", "RtlEnumProcessHeaps",
    "RtlEnumerateGenericTable", "RtlEnumerateGenericTableLikeADirectory", "RtlEnumerateGenericTableWithoutSplaying", "RtlEqualDomainName", "RtlEqualLuid", "RtlEqualPrefixSid",
    "RtlEqualSid", "RtlEqualString", "RtlEqualUnicodeString", "RtlExitUserThread", "RtlExpandEnvironmentStrings_U", "RtlExtendedIntegerMultiply",
    "RtlExtendedLargeIntegerDivide", "RtlExtendedMagicDivideLargeInteger", "RtlFillMemory", "RtlFillMemoryUlong", "RtlFillMemoryUlonglong", "RtlFindActivationContextSectionGuid",
    "RtlFindActivationContextSectionString", "RtlFindCharInUnicodeString", "RtlFindClearBits", "RtlFindClearBitsAndSet", "RtlFindClearRuns", "RtlFindLastBackwardRunClear",
    "RtlFindLeastSignificantBit", "RtlFindLongestRunClear", "RtlFindMessage", "RtlFindMostSignificantBit", "RtlFindNextForwardRunClear", "RtlFindSetBits",
    "RtlFindSetBitsAndClear", "RtlFirstFreeAce", "RtlFlsAlloc", "RtlFlsFree", "RtlFlsGetValue", "RtlFlsSetValue",
    "RtlFormatCurrentUserKeyPath", "RtlFreeAnsiString", "RtlFreeHeap", "RtlFreeOemString", "RtlFreeSid", "RtlFreeThreadActivationContextActivationContext",
    "RtlFreeUnicodeString", "RtlFreeUserThreadStack", "RtlGetActiveActivationContext", "RtlGetCompressionWorkSpaceSize", "RtlGetControlSecurityDescriptor", "RtlGetCurrentPeb",
    "RtlGetCurrentProcessorNumber", "RtlGetCurrentProcessorNumberEx", "RtlGetDaclSecurityDescriptor", "RtlGetElementGenericTable", "RtlGetExePathName", "RtlGetFileMUIPath",
    "RtlGetFullPathName_U", "RtlGetFullPathName_UEx", "RtlGetGroupSecurityDescriptor", "RtlGetLastNtStatus", "RtlGetLastWin32Error", "RtlGetLengthWithoutLastFullStop",
    "RtlGetLongestNtPathLength", "RtlGetNativeSystemInfo", "RtlGetNtGlobalFlags", "RtlGetNtProductType", "RtlGetProcessHeaps", "RtlGetProcessPreferredUILanguages",
    "RtlGetSaclSecurityDescriptor", "RtlGetSearchPath", "RtlGetSystemTimePrecise", "RtlGetThreadLangIDByIndex", "RtlGetThreadPreferredUILanguages", "RtlGetUILanguageInfo",
    "RtlGetUserInfoHeap", "RtlGetVersion", "RtlHashUnicodeString", "RtlIdentifierAuthoritySid", "RtlImageDirectoryEntryToData", "RtlImageNtHeader",
    "RtlImageRvaToSection", "RtlImageRvaToVa", "RtlInitAnsiString", "RtlInitAnsiStringEx", "RtlInitCodePageTable", "RtlInitNlsTables",
    "RtlInitString", "RtlInitUnicodeString", "RtlInitUnicodeStringEx", "RtlInitializeAtomPackage", "RtlInitializeBitMap", "RtlInitializeContext",
    "RtlInitializeCriticalSection", "RtlInitializeCriticalSectionAndSpinCount", "RtlInitializeGenericTable", "RtlInitializeGenericTableAvl", "RtlInitializeHandleTable", "RtlInitializeRXact",
    "RtlInitializeResource", "RtlInitializeSid", "RtlInsertElementGenericTable", "RtlInsertElementGenericTableAvl", "RtlIntegerToChar", "RtlIntegerToUnicodeString",
    "RtlIsDosDeviceName_U", "RtlIsNameLegalDOS8Dot3", "RtlIsTextUnicode", "RtlIsValidHandle", "RtlIsValidIndexHandle", "RtlLeaveCriticalSection",
    "RtlLengthRequiredSid", "RtlLengthSecurityDescriptor", "RtlLengthSid", "RtlLocalTimeToSystemTime", "RtlLockHeap", "RtlLockModuleSection",
    "RtlMakeSelfRelativeSD", "RtlMapGenericMask", "RtlMoveMemory", "RtlMultiAppendUnicodeStringToString", "RtlNtPathNameToDosPathName", "RtlNtStatusToDosError",
    "RtlNtStatusToDosErrorNoTeb", "RtlNumberGenericTableElements", "RtlNumberOfClearBits", "RtlNumberOfSetBits", "RtlOemStringToUnicodeString", "RtlOemToUnicodeN",
    "RtlOpenCurrentUser", "RtlPcToFileHeader", "RtlPinAtomInAtomTable", "RtlPrefixString", "RtlPrefixUnicodeString", "RtlQueryAtomInAtomTable",
    "RtlQueryEnvironmentVariable_U", "RtlQueryInformationActivationContext", "RtlQueryPerformanceCounter", "RtlQueryProcessBackTraceInformation", "RtlQueryProcessDebugInformation", "RtlQueryProcessLockInformation",
    "RtlQueryRegistryValues", "RtlQueryTagHeap", "RtlQueryTimeZoneInformation", "RtlRaiseException", "RtlRaiseStatus", "RtlRandom",
    "RtlRandomEx", "RtlReAllocateHeap", "RtlRealPredecessor", "RtlRealSuccessor", "RtlReleaseActivationContext", "RtlReleasePath",
    "RtlReleasePebLock", "RtlReleasePrivilege", "RtlReleaseRelativeName", "RtlReleaseResource", "RtlReleaseSRWLockExclusive", "RtlReleaseSRWLockShared",
    "RtlRemoveVectoredContinueHandler", "RtlRemoveVectoredExceptionHandler", "RtlResetRtlTranslations", "RtlRestoreLastWin32Error", "RtlRevertSecurityDescriptor", "RtlRunDecodeUnicodeString",
    "RtlRunEncodeUnicodeString", "RtlSecondsSince1970ToTime", "RtlSelfRelativeToAbsoluteSD", "RtlSetAllBits", "RtlSetAttributesSecurityDescriptor", "RtlSetBits",
    "RtlSetControlSecurityDescriptor", "RtlSetCriticalSectionSpinCount", "RtlSetCurrentDirectory", "RtlSetDaclSecurityDescriptor", "RtlSetEnvironmentVar", "RtlSetGroupSecurityDescriptor",
    "RtlSetIoCompletionCallback", "RtlSetLastWin32Error", "RtlSetLastWin32ErrorAndNtStatusFromNtStatus", "RtlSetProcessIsCritical", "RtlSetSaclSecurityDescriptor", "RtlSetSearchPathMode",
    "RtlSetThreadIsCritical", "RtlSetTimeZoneInformation", "RtlSetUnbiasedInterruptTime", "RtlSetUnicodeCallouts", "RtlSetUserFlagsHeap", "RtlSetUserValueHeap",
    "RtlSizeHeap", "RtlSplay", "RtlStartRXact", "RtlStringFromGUID", "RtlSubAuthorityCountSid", "RtlSubAuthoritySid",
    "RtlSystemTimeToLocalTime", "RtlTimeFieldsToTime", "RtlTimeToElapsedTimeFields", "RtlTimeToSecondsSince1970", "RtlTimeToTimeFields", "RtlTryEnterCriticalSection",
    "RtlUlongByteSwapToUlong", "RtlUlonglongByteSwapToUlonglong", "RtlUnhandledExceptionFilter", "RtlUnicodeStringToAnsiString", "RtlUnicodeStringToCountedOemString", "RtlUnicodeStringToInteger",
    "RtlUnicodeStringToOemString", "RtlUnicodeToMultiByteN", "RtlUnicodeToMultiByteSize", "RtlUnicodeToOemN", "RtlUniform", "RtlUnlockHeap",
    "RtlUnlockModuleSection", "RtlUnwind", "RtlUnwindEx", "RtlUpcaseUnicodeChar", "RtlUpcaseUnicodeString", "RtlUpcaseUnicodeStringToAnsiString",
    "RtlUpcaseUnicodeStringToCountedOemString", "RtlUpcaseUnicodeStringToOemString", "RtlUpcaseUnicodeToMultiByteN", "RtlUpcaseUnicodeToOemN", "RtlUpdateTimer", "RtlUpperChar",
    "RtlUpperString", "RtlUpperUnicodeString", "RtlUsageHeap", "RtlValidAcl", "RtlValidProcessProtection", "RtlValidRelativeSecurityDescriptor",
    "RtlValidSecurityDescriptor", "RtlValidSid", "RtlValidateHeap", "RtlValidateProcessHeaps", "RtlVerifyVersionInfo", "RtlWalkFrameChain",
    "RtlWalkHeap", "RtlWriteRegistryValue", "RtlZeroHeap", "RtlZeroMemory", "RtlxAnsiStringToUnicodeSize", "RtlxUnicodeStringToAnsiSize",
    "RtlxUnicodeStringToOemSize", "ZwAcceptConnectPort", "ZwAccessCheck", "ZwAccessCheckAndAuditAlarm", "ZwAddAtom", "ZwAdjustGroupsToken",
    "ZwAdjustPrivilegesToken", "ZwAlertResumeThread", "ZwAlertThread", "ZwAllocateLocallyUniqueId", "ZwAllocateUserPhysicalPages", "ZwAllocateUuids",
    "ZwAllocateVirtualMemory", "ZwAreMappedFilesTheSame", "ZwAssignProcessToJobObject", "ZwCallbackReturn", "ZwCancelIoFile", "ZwCancelTimer",
    "ZwClearEvent", "ZwClose", "ZwCloseObjectAuditAlarm", "ZwConnectPort", "ZwCreateDirectoryObject", "ZwCreateEvent",
    "ZwCreateFile", "ZwCreateIoCompletion", "ZwCreateJobObject", "ZwCreateKey", "ZwCreateMailslotFile", "ZwCreateMutant",
    "ZwCreateNamedPipeFile", "ZwCreatePagingFile", "ZwCreatePort", "ZwCreateProcess", "ZwCreateProcessEx", "ZwCreateProfile",
    "ZwCreateSection", "ZwCreateSemaphore", "ZwCreateSymbolicLinkObject", "ZwCreateThread", "ZwCreateThreadEx", "ZwCreateTimer",
    "ZwCreateToken", "ZwCreateWaitablePort", "ZwDelayExecution", "ZwDeleteAtom", "ZwDeleteFile", "ZwDeviceIoControlFile",
    "ZwDisplayString", "ZwDuplicateObject", "ZwDuplicateToken", "ZwEnumerateBus", "ZwEnumerateKey", "ZwEnumerateValueKey",
    "ZwExtendSection", "ZwFilterToken", "ZwFindAtom", "ZwFlushBuffersFile", "ZwFlushInstructionCache", "ZwFlushKey",
    "ZwFlushVirtualMemory", "ZwFlushWriteBuffer", "ZwFreeUserPhysicalPages", "ZwFreeVirtualMemory", "ZwGetContextThread", "ZwGetCurrentProcessorNumber",
    "ZwGetNlsSectionPtr", "ZwGetTickCount", "ZwGetWriteWatch", "ZwImpersonateAnonymousToken", "ZwImpersonateClientOfPort", "ZwInitializeRegistry",
    "ZwInitiatePowerAction", "ZwIsProcessInJob", "ZwListenPort", "ZwLoadDriver", "ZwLoadKey", "ZwLockFile",
    "ZwLockVirtualMemory", "ZwMakePermanentObject", "ZwMakeTemporaryObject", "ZwMapViewOfSection", "ZwMapViewOfSectionEx", "ZwNotifyChangeDirectoryFile",
    "ZwNotifyChangeKey", "ZwOpenDirectoryObject", "ZwOpenEvent", "ZwOpenFile", "ZwOpenIoCompletion", "ZwOpenJobObject",
    "ZwOpenKey", "ZwOpenMutant", "ZwOpenObjectAuditAlarm", "ZwOpenProcess", "ZwOpenProcessToken", "ZwOpenProcessTokenEx",
    "ZwOpenSection", "ZwOpenSemaphore", "ZwOpenSymbolicLinkObject", "ZwOpenThread", "ZwOpenThreadToken", "ZwOpenThreadTokenEx",
    "ZwOpenTimer", "ZwPowerInformation", "ZwPrivilegeCheck", "ZwPrivilegeObjectAuditAlarm", "ZwPrivilegedServiceAuditAlarm", "ZwProtectVirtualMemory",
    "ZwPulseEvent", "ZwQueryAttributesFile", "ZwQueryDefaultLocale", "ZwQueryDirectoryFile", "ZwQueryDirectoryObject", "ZwQueryEvent",
    "ZwQueryFullAttributesFile", "ZwQueryInformationAtom", "ZwQueryInformationFile", "ZwQueryInformationJobObject", "ZwQueryInformationPort", "ZwQueryInformationProcess",
    "ZwQueryInformationThread", "ZwQueryInformationToken", "ZwQueryIntervalProfile", "ZwQueryIoCompletion", "ZwQueryKey", "ZwQueryLicenseValue",
    "ZwQueryMultipleValueKey", "ZwQueryMutant", "ZwQueryObject", "ZwQueryOpenSubKeys", "ZwQueryPerformanceCounter", "ZwQueryPortInformationProcess",
    "ZwQueryQuotaInformationFile", "ZwQuerySection", "ZwQuerySecurityAttributesToken", "ZwQuerySecurityObject", "ZwQuerySemaphore", "ZwQuerySymbolicLinkObject",
    "ZwQuerySystemEnvironmentValue", "ZwQuerySystemInformation", "ZwQuerySystemInformationEx", "ZwQuerySystemTime", "ZwQueryThreadCycleTime", "ZwQueryTimer",
    "ZwQueryTimerResolution", "ZwQueryValueKey", "ZwQueryVirtualMemory", "ZwQueryVolumeInformationFile", "ZwQueueApcThread", "ZwRaiseException",
    "ZwRaiseHardError", "ZwReadFile", "ZwReadFileScatter", "ZwReadRequestData", "ZwReadVirtualMemory", "ZwRegisterThreadTerminatePort",
    "ZwReleaseMutant", "ZwReleaseSemaphore", "ZwRemoveIoCompletion", "ZwRemoveProcessDebug", "ZwRenameKey", "ZwReplaceKey",
    "ZwReplyPort", "ZwReplyWaitReceivePort", "ZwReplyWaitReceivePortEx", "ZwRequestPort", "ZwRequestWaitReplyPort", "ZwResetEvent",
    "ZwResetWriteWatch", "ZwRestoreKey", "ZwResumeProcess", "ZwResumeThread", "ZwSaveKey", "ZwSetContextThread",
    "ZwSetDefaultLocale", "ZwSetDefaultUILanguage", "ZwSetEvent", "ZwSetHighEventPair", "ZwSetHighWaitLowEventPair", "ZwSetInformationFile",
    "ZwSetInformationJobObject", "ZwSetInformationKey", "ZwSetInformationObject", "ZwSetInformationProcess", "ZwSetInformationThread", "ZwSetInformationToken",
    "ZwSetIntervalProfile", "ZwSetIoCompletion", "ZwSetLdtEntries", "ZwSetLowEventPair", "ZwSetLowWaitHighEventPair", "ZwSetQuotaInformationFile",
    "ZwSetSecurityObject", "ZwSetSystemEnvironmentValue", "ZwSetSystemInformation", "ZwSetSystemPowerState", "ZwSetSystemTime", "ZwSetThreadExecutionTime",
    "ZwSetTimer", "ZwSetTimerResolution", "ZwSetUuidSeed", "ZwSetValueKey", "ZwSetVolumeInformationFile", "ZwShutdownSystem",
    "ZwSignalAndWaitForSingleObject", "ZwStartProfile", "ZwStopProfile", "ZwSuspendProcess", "ZwSuspendThread", "ZwSystemDebugControl",
    "ZwTerminateJobObject", "ZwTerminateProcess", "ZwTerminateThread", "ZwTestAlert", "ZwTraceControl", "ZwTraceEvent",
    "ZwUnloadDriver", "ZwUnloadKey", "ZwUnlockFile", "ZwUnlockVirtualMemory", "ZwUnmapViewOfSection", "ZwVdmControl",
    "ZwWaitForDebugEvent", "ZwWaitForMultipleObjects", "ZwWaitForSingleObject", "ZwWaitHighEventPair", "ZwWaitLowEventPair", "ZwWriteFile",
    "ZwWriteFileGather", "ZwWriteRequestData", "ZwWriteVirtualMemory", "ZwYieldExecution", "_alldiv", "_allmul",
    "_allrem", "_allshl", "_allshr", "_aulldiv", "_aullrem", "_aullshl",
    "_aullshr", "iswalpha", "iswctype", "iswdigit", "iswlower", "iswspace",
    "iswupper", "iswxdigit", "memcmp", "memcpy", "memmove", "memset",
    "strcat", "strchr", "strcmp", "strcpy", "strlen", "strncat",
    "strncmp", "strncpy", "strrchr", "towlower", "towupper", "wcscat",
    "wcschr", "wcscpy", "wcslen", "wcsncmp", "wcsncpy"
};
const char* kUser32Exports[] = {
    "CharLowerA", "CharUpperA", "ClientToScreen", "FindWindowA", "FindWindowW",
    "GetAsyncKeyState", "GetCursorPos", "GetDC", "GetForegroundWindow",
    "GetKeyState", "GetKeyboardLayout", "GetMessageW", "GetSystemMetrics",
    "GetWindowThreadProcessId", "IsWindowVisible", "MessageBoxA",
    "MessageBoxW", "MonitorFromWindow", "MsgWaitForMultipleObjects",
    "PeekMessageA", "PostQuitMessage", "RegisterClassExA", "ReleaseDC",
    "ScreenToClient", "SendMessageA", "wsprintfA", "wvsprintfA",
};
const char* kCrtExports[] = {
    "_beginthreadex", "_configthreadlocale", "_crt_at_quick_exit", "_endthreadex",
    "_except1", "_except_handler4_common", "__p__commode", "_snprintf",
    "atof", "atoi", "fclose", "fopen", "fread", "free", "fwrite", "malloc",
    "printf", "qsort", "rand", "sprintf", "srand", "strcpy", "strlen",
    "strncpy",
};
} // namespace

PebTebBuilder::PebTebBuilder(Emulator& emu, const PE& pe, const SimConfig& cfg)
    : emu_(emu), pe_(pe), cfg_(cfg) {
    is64_ = (pe.GetArch() == Arch::X86_64);
}

// ---------------------------------------------------------------------------
// yardımcılar
// ---------------------------------------------------------------------------
u64 PebTebBuilder::WriteZeroBlock(size_t n) {
    u64 va = emu_.AllocHeap(n);
    if (va) {
        std::vector<u8> z(n, 0);
        emu_.WriteMem(va, z.data(), n);
    }
    return va;
}

u64 PebTebBuilder::WriteUtf16Heap(const std::string& ascii) {
    std::vector<u8> w;
    w.reserve(ascii.size() * 2 + 2);
    for (char c : ascii) { w.push_back((u8)c); w.push_back(0); }
    w.push_back(0); w.push_back(0);
    u64 va = emu_.AllocHeap(w.size());
    if (va) emu_.WriteMem(va, w.data(), w.size());
    return va;
}

// ---------------------------------------------------------------------------
// TEB ortak alanlar (x64/x86 ofsetleriyle)
// ---------------------------------------------------------------------------
void PebTebBuilder::FillTebCommon(u64 teb, u64 stackBase, u64 stackLimit, u32 tid) {
    const u64 ps = is64_ ? 8 : 4;
    u64 one = is64_ ? 0ull : 0xFFFFFFFFull;      // ExceptionList boş: x64=0, x86=-1
    emu_.WriteMem(teb + (is64_ ? 0x00 : 0x00), (u8*)&one, ps);
    emu_.WriteMem(teb + (is64_ ? 0x08 : 0x04), (u8*)&stackBase, ps);
    emu_.WriteMem(teb + (is64_ ? 0x10 : 0x08), (u8*)&stackLimit, ps);
    u64 self = teb;
    emu_.WriteMem(teb + (is64_ ? 0x30 : 0x18), (u8*)&self, ps);
    u64 pid = cfg_.fakePid;
    emu_.WriteMem(teb + (is64_ ? 0x40 : 0x20), (u8*)&pid, ps);
    u64 tidV = tid;
    emu_.WriteMem(teb + (is64_ ? 0x48 : 0x24), (u8*)&tidV, ps);
    u32 lastErr = 0;
    emu_.WriteMem(teb + (is64_ ? 0x68 : 0x34), (u8*)&lastErr, 4);
    // EnvironmentPointer (x64: 0x38, x86: 0x1C) — ProcessParams içinde de var
    // GDI/soft: Win32ThreadInfo = 0
    u64 zero = 0;
    emu_.WriteMem(teb + (is64_ ? 0x78 : 0x40), (u8*)&zero, ps);
}

// ---------------------------------------------------------------------------
// ana kurulum
// ---------------------------------------------------------------------------
bool PebTebBuilder::Build(u64 mainStackBase, u64 mainStackLimit) {
    const u64 teb = emu_.TebVa();
    const u64 peb = emu_.PebVa();
    const u64 ps = is64_ ? 8 : 4;

    // 1) TEB — ana thread kimliği
    FillTebCommon(teb, mainStackBase, mainStackLimit, cfg_.firstTid);
    emu_.WriteMem(teb + (is64_ ? 0x60 : 0x30), (u8*)&peb, ps);

    // 2) ProcessHeap (exe için varsayılan yığın): PEB+0x30(x64)/+0x18(x86)
    processHeapHandle_ = emu_.HeapBase();
    emu_.WriteMem(peb + (is64_ ? 0x30 : 0x18), (u8*)&processHeapHandle_, ps);

    // 3) NtGlobalFlag: PEB+0xBC(x64)/+0x68(x86) — 0 (debugger yok)
    u32 gflags = 0;
    emu_.WriteMem(peb + (is64_ ? 0xBC : 0x68), (u8*)&gflags, 4);
    u8 being = 0;
    emu_.WriteMem(peb + 0x02, &being, 1);

    // v10 (D21-c): OSBuildNumber BILINMEYEN (0) birakildi — KASITLI. VMP
    // loader'i bilinen build icin DOGRUDAN SYSCALL vekilini kullanir
    // ("syscall | sc_num" — paket verideki vekil tabani bozuk cozuluyor,
    // PC=0x5'e dusuyor). Bilinmeyen build -> GPA yolu (NtProtectVirtualMemory
    // vb. sahte export tablolarimizdan cozulur — shim isler). Win10 iddiasi
    // GetVersion shim'inde suruyor.
    {
        u32 osMajor = 10, osMinor = 0;
        u16 osBuild = 0;   // 0 = bilinmeyen → loader GPA yolunu secer
        emu_.WriteMem(peb + (is64_ ? 0x118 : 0xA4), (u8*)&osMajor, 4);
        emu_.WriteMem(peb + (is64_ ? 0x11C : 0xA8), (u8*)&osMinor, 4);
        emu_.WriteMem(peb + (is64_ ? 0x120 : 0xAC), (u8*)&osBuild, 2);
    }

    // 4) ImageBase
    u64 imgBase = pe_.ImageBase();
    emu_.WriteMem(peb + (is64_ ? 0x10 : 0x08), (u8*)&imgBase, ps);

    // 5) PEB_LDR_DATA (heap) + üç liste kafası
    ldr_ = WriteZeroBlock(0x60);
    if (!ldr_) return false;
    // PEB_LDR_DATA: +0x00 Length, +0x04 Initialized, +0x10 InLoadOrderModuleList,
    // +0x20 InMemoryOrder, +0x30 InInitializationOrder
    u32 len = 0x60, inited = 1;
    emu_.WriteMem(ldr_ + 0x00, (u8*)&len, 4);
    emu_.WriteMem(ldr_ + 0x04, (u8*)&inited, 4);
    emu_.WriteMem(peb + (is64_ ? 0x18 : 0x0C), (u8*)&ldr_, ps);

    // 6) sahte modüller: exe + sistem DLL'leri (MZ başlıklarıyla!)
    struct Def { const char* name; u64 base; u64 base32; const char* const* exps; size_t expN; };
    Def defs[] = {
        { "ntdll.dll",    kFakeNtdllBase,    kFakeNtdllBase32,    kNtdllExports,  sizeof kNtdllExports / sizeof kNtdllExports[0] },
        { "kernel32.dll", kFakeKernel32Base, kFakeKernel32Base32, kK32Exports,    sizeof kK32Exports / sizeof kK32Exports[0] },
        { "kernelbase.dll", kFakeKernelBase, kFakeKernelBase32,   kK32Exports,    sizeof kK32Exports / sizeof kK32Exports[0] },
        { "user32.dll",   kFakeUser32Base,   kFakeUser32Base32,   kUser32Exports, sizeof kUser32Exports / sizeof kUser32Exports[0] },
        { "ws2_32.dll",   kFakeWs2_32Base,   kFakeWs2_32Base32,   nullptr, 0 },
        { "ucrtbase.dll", kFakeUcrtBase,     kFakeUcrtBase32,     kCrtExports,    sizeof kCrtExports / sizeof kCrtExports[0] },
        { "msvcrt.dll",   kFakeMsvcrtBase,   kFakeMsvcrtBase32,   kCrtExports,    sizeof kCrtExports / sizeof kCrtExports[0] },
        { "advapi32.dll", kFakeAdvapi32Base, kFakeAdvapi32Base32, nullptr, 0 },
    };
    // exe ilk entry (Windows'ta sıra: exe → ntdll → kernel32 ...)
    // liste kafaları: LIST_ENTRY adresleri (Flink, Blink çifti)
    u64 loadHead = ldr_ + (is64_ ? 0x10 : 0x0C);
    u64 memHead  = ldr_ + (is64_ ? 0x20 : 0x14);
    u64 initHead = ldr_ + (is64_ ? 0x30 : 0x1C);

    // çembersel çift bağlantılı listeye kuyruğa ekle:
    //   node->Flink = head; node->Blink = last; last->Flink = node; head->Blink = node
    auto appendList = [&](u64 head, u64 nodeVa) {
        u64 last = 0;
        emu_.ReadMem(head + ps, (u8*)&last, ps);      // head->Blink
        if (last == 0) last = head;                    // boş liste → head
        emu_.WriteMem(last, (u8*)&nodeVa, ps);         // last->Flink = node
        emu_.WriteMem(nodeVa + ps, (u8*)&last, ps);    // node->Blink  = last
        emu_.WriteMem(nodeVa, (u8*)&head, ps);         // node->Flink  = head
        emu_.WriteMem(head + ps, (u8*)&nodeVa, ps);    // head->Blink  = node
    };

    auto addModule = [&](const std::string& name, u64 base, u64 size, u64 entry,
                         const char* const* exps = nullptr, size_t expN = 0) {
        const bool isRealExe = (base == pe_.ImageBase());
        // sahte görüntü bölgesini map'le + MZ yaz (gezici kod okuyabilsin)
        if (base && !isRealExe) {
            emu_.MapRegion(base, size);
            u8 mz[2] = { 'M', 'Z' };
            emu_.WriteMem(base, mz, 2);
            u32 lfanew = 0xF0;                          // e_lfanew
            emu_.WriteMem(base + 0x3C, (u8*)&lfanew, 4);
        }
        // v10 (D21) DÜZELTME: exe girişinde gerçek görüntünün e_lfanew'ini
        // 0xF0 ile ÖNCEDEN EZİYORDU (proc yolunda gizli bozukluk) — exe'nin
        // başlığı zaten map'li, dokunma. 32-bit sistem modüllerine VMP-gezici
        // uyumlu export tablosu yaz.
        if (!is64_ && !isRealExe && exps && expN) {
            std::vector<const char*> v(exps, exps + expN);
            BuildFakeExports(base, name, v);
        }
        u64 entryVa = WriteZeroBlock(0x90);   // LDR_DATA_TABLE_ENTRY
        // v10 (D21-a): shim'e de kaydet — LoadLibrary*/GetModuleHandle* bu
        // tabanı döndürsün (paker HMODULE'ü elle tarayabilsin)
        emu_.RegisterModuleBase(ToLower(name), base);
        // x64: +0x00 InLoad, +0x10 InMemory, +0x20 InInit, +0x30 DllBase,
        //      +0x38 EntryPoint, +0x40 SizeOfImage, +0x48 FullDllName(US),
        //      +0x58 BaseDllName(US)
        // x86: +0x00 InLoad, +0x08 InMemory, +0x10 InInit, +0x18 DllBase,
        //      +0x1C EntryPoint, +0x20 SizeOfImage, +0x24 FullDllName,
        //      +0x2C BaseDllName
        u64 dllBaseOff  = is64_ ? 0x30 : 0x18;
        u64 entryPtOff  = is64_ ? 0x38 : 0x1C;
        u64 sizeImgOff  = is64_ ? 0x40 : 0x20;
        u64 fullUsOff   = is64_ ? 0x48 : 0x24;
        u64 baseUsOff   = is64_ ? 0x58 : 0x2C;
        emu_.WriteMem(entryVa + dllBaseOff, (u8*)&base, ps);
        emu_.WriteMem(entryVa + entryPtOff, (u8*)&entry, ps);
        emu_.WriteMem(entryVa + sizeImgOff, (u8*)&size, is64_ ? 8 : 4);
        // UNICODE_STRING: u16 Length, u16 Max, (pad), ptr Buffer
        u64 fullBuf = WriteUtf16Heap("C:\\sim\\" + name);
        u64 baseBuf = WriteUtf16Heap(name);
        u16 fullLen = (u16)(name.size() * 2 + 12);
        u16 baseLen = (u16)(name.size() * 2);
        u16 fullMax = (u16)(fullLen + 2), baseMax = (u16)(baseLen + 2);
        emu_.WriteMem(entryVa + fullUsOff, (u8*)&fullLen, 2);
        emu_.WriteMem(entryVa + fullUsOff + 2, (u8*)&fullMax, 2);
        // v10 (D21) DÜZELTME: x86 UNICODE_STRING = {u16 Len, u16 Max, u32 Buf}
        // → Buffer +4'te; +8 x64 düzenidir. 32-bit gezici Buffer=0 okuyup
        // ad karma döngüsünde 0x0'dan geniş karakter okuyordu (0x1d14f82).
        emu_.WriteMem(entryVa + fullUsOff + (is64_ ? 8 : 4), (u8*)&fullBuf, ps);
        emu_.WriteMem(entryVa + baseUsOff, (u8*)&baseLen, 2);
        emu_.WriteMem(entryVa + baseUsOff + 2, (u8*)&baseMax, 2);
        emu_.WriteMem(entryVa + baseUsOff + (is64_ ? 8 : 4), (u8*)&baseBuf, ps);

        // üç listeye de bağla
        appendList(loadHead, entryVa + (is64_ ? 0x00 : 0x00));
        appendList(memHead,  entryVa + (is64_ ? 0x10 : 0x08));
        appendList(initHead, entryVa + (is64_ ? 0x20 : 0x10));

        LdrModuleInfo mi;
        mi.name = name;
        mi.fakeBase = base;
        mi.sizeOfImage = size;
        mi.entryVa = entry;
        modules_.push_back(mi);
    };

    // exe (DllBase = gerçek ImageBase, EntryPoint = gerçek EP)
    addModule("sim_target.exe", pe_.ImageBase(), pe_.ImageSize(), pe_.EntryPoint());
    for (auto& d : defs)
        addModule(d.name, is64_ ? d.base : d.base32, 0x11000 /*SizeOfImage sahte*/, 0,
                  d.exps, d.expN);

    // 7) RTL_USER_PROCESS_PARAMETERS (heap) + PEB'e bağla
    params_ = WriteZeroBlock(0x400);
    if (!params_) return false;
    emu_.WriteMem(peb + (is64_ ? 0x20 : 0x10), (u8*)&params_, ps);

    std::string exeName = "sim_target.exe";
    std::string cmd = cfg_.cmdlineOverride.empty()
                          ? ("\"C:\\sim\\" + exeName + "\"")
                          : cfg_.cmdlineOverride;
    u64 cmdBuf = WriteUtf16Heap(cmd);
    u64 imgPathBuf = WriteUtf16Heap("C:\\sim\\" + exeName);
    u64 curDirBuf = WriteUtf16Heap("C:\\sim");
    u64 dllPathBuf = WriteUtf16Heap("C:\\sim;C:\\Windows\\System32");
    u64 envBuf = WriteUtf16Heap("PATH=C:\\sim;C:\\Windows\\System32\0USERNAME=sim\0");

    // UNICODE_STRING yazıcı (u16 Len, u16 Max, pad, u64 ptr)
    auto writeUs = [&](u64 va, u64 buf, u32 bytes) {
        u16 l = (u16)bytes, m = (u16)(bytes + 2);
        emu_.WriteMem(va, (u8*)&l, 2);
        emu_.WriteMem(va + 2, (u8*)&m, 2);
        // v10 (D21): x86'da Buffer +4 (x64: +8)
        emu_.WriteMem(va + (is64_ ? 8 : 4), (u8*)&buf, ps);
    };
    u32 maxL = 0x400, l400 = 0x390;
    emu_.WriteMem(params_ + 0x00, (u8*)&maxL, 4);
    emu_.WriteMem(params_ + 0x04, (u8*)&l400, 4);
    // StandardInput/Output/Error (Console handle değerleri — process.cpp
    // gerçek handle tablosuyla eşleşik değerleri sonradan yazar)
    // CurrentDirectory: x64 +0x38 (CURDIR: US + Handle), x86 +0x24
    // DllPath: x64 +0x50, x86 +0x30
    // ImagePathName: x64 +0x60, x86 +0x38 ; CommandLine: x64 +0x70, x86 +0x40
    if (is64_) {
        writeUs(params_ + 0x38, curDirBuf, (u32)(9 * 2));
        writeUs(params_ + 0x50, dllPathBuf, (u32)(dllPathBuf ? 70 : 0));
        writeUs(params_ + 0x60, imgPathBuf, (u32)((9 + exeName.size()) * 2));
        writeUs(params_ + 0x70, cmdBuf, (u32)(cmd.size() * 2));
        emu_.WriteMem(params_ + 0x80, (u8*)&envBuf, 8);   // Environment (UTF-16 blok)
    } else {
        writeUs(params_ + 0x24, curDirBuf, (u32)(9 * 2));
        writeUs(params_ + 0x30, dllPathBuf, (u32)(dllPathBuf ? 70 : 0));
        writeUs(params_ + 0x38, imgPathBuf, (u32)((9 + exeName.size()) * 2));
        writeUs(params_ + 0x40, cmdBuf, (u32)(cmd.size() * 2));
        emu_.WriteMem(params_ + 0x48, (u8*)&envBuf, 4);
    }

    return true;
}

// ---------------------------------------------------------------------------
// v10 (D21 — VMP gezici uyumu): 32-bit sahte modül export tablosu
// ---------------------------------------------------------------------------
// Modül bölgesi içine (base+0x1000..) gerçek çözümlenebilir PE export yapısı
// yazar: MZ→PE→FILE_HEADER→OPTIONAL_HEADER(ExportDD)→.exp section →
// IMAGE_EXPORT_DIRECTORY + fonksiyon RVA dizileri + ASCII isimler.
// Fonksiyon adresleri MakeDynApiStub(dll,ad) çağrılabilir stub'ları — hedef
// kod bunları ÇAĞIRDIĞINDA HookCode→DispatchApi→shim zinciri işler.
// RVA'lar (u32)(stubVa - base) olarak sarmalanır: 32-bit aritmetik mod-2^32
// doğal olarak doğru mutlak adrese geri sarar.
void PebTebBuilder::BuildFakeExports(u64 base, const std::string& dllName,
                                     const std::vector<const char*>& names) {
    if (!base || names.empty()) return;
    // isimleri alfabetik sırala (binary-search yapan geziciler için)
    std::vector<const char*> srt(names.begin(), names.end());
    std::sort(srt.begin(), srt.end(),
              [](const char* a, const char* b) { return strcmp(a, b) < 0; });
    const size_t n = srt.size();

    auto W8  = [&](u64 off, u8  v) { emu_.WriteMem(base + off, &v, 1); };
    auto W16 = [&](u64 off, u16 v) { emu_.WriteMem(base + off, (u8*)&v, 2); };
    auto W32 = [&](u64 off, u32 v) { emu_.WriteMem(base + off, (u8*)&v, 4); };

    // --- DOS/PE başlığı (32-bit) ---
    W8(0x00, 'M'); W8(0x01, 'Z');
    W32(0x3C, 0x100);                                   // e_lfanew
    emu_.WriteMem(base + 0x100, (const u8*)"PE\0\0", 4);
    W16(0x104, 0x014C);                                 // Machine = i386
    W16(0x106, 1);                                      // NumberOfSections
    W32(0x108, 0);                                      // TimeDateStamp
    W32(0x10C, 0); W32(0x110, 0);                       // sembol tablosu
    W16(0x114, 0xE0);                                   // SizeOfOptionalHeader
    W16(0x116, 0x2102);                                 // Characteristics (DLL|32BIT)
    // OPTIONAL_HEADER32 @0x118
    W16(0x118, 0x010B);                                 // Magic = PE32
    W32(0x138, 0x1000);                                 // SectionAlignment
    W32(0x13C, 0x200);                                  // FileAlignment
    W32(0x150, 0x11000);                                // SizeOfImage
    W32(0x154, 0x200);                                  // SizeOfHeaders
    W32(0x178, 0x2000);                                 // DataDir[0].VirtualAddress (Export)
    W32(0x17C, (u32)(0x4800 - 0x2000));                 // DataDir[0].Size
    // SECTION_HEADER @0x1F8: ".exp"
    emu_.WriteMem(base + 0x1F8, (const u8*)".exp\0\0\0\0", 8);
    W32(0x200, 0x4800 - 0x2000);                        // VirtualSize
    W32(0x204, 0x2000);                                 // VirtualAddress
    W32(0x208, 0x4800 - 0x2000);                        // SizeOfRawData
    W32(0x20C, 0x2000);                                 // PointerToRawData
    W32(0x21C, 0x40000040);                             // Characteristics (initialized|read)

    // --- string alanı @0x4800: modül adı + fonksiyon isimleri ---
    u64 strOff = 0x4800;
    const u32 nameRva = (u32)strOff;
    {
        std::string dn = dllName;
        emu_.WriteMem(base + strOff, (const u8*)dn.c_str(), dn.size() + 1);
        strOff += dn.size() + 1;
    }
    std::vector<u32> nameRvas(n);
    for (size_t i = 0; i < n; i++) {
        nameRvas[i] = (u32)strOff;
        size_t len = strlen(srt[i]);
        emu_.WriteMem(base + strOff, (const u8*)srt[i], len + 1);
        strOff += len + 1;
    }
    if (strOff >= 0x11000) return;                      // bölge taşması (olmamalı)

    // --- IMAGE_EXPORT_DIRECTORY @0x2000 ---
    W32(0x2000 + 0x00, 0);                              // Characteristics
    W32(0x2000 + 0x04, 0);                              // TimeDateStamp
    W16(0x2000 + 0x08, 0); W16(0x2000 + 0x0A, 0);       // sürüm
    W32(0x2000 + 0x0C, nameRva);                        // Name
    W32(0x2000 + 0x10, 1);                              // Base = 1
    W32(0x2000 + 0x14, (u32)n);                         // NumberOfFunctions
    W32(0x2000 + 0x18, (u32)n);                         // NumberOfNames
    W32(0x2000 + 0x1C, 0x2100);                         // AddressOfFunctions
    W32(0x2000 + 0x20, 0x3000);                         // AddressOfNames
    W32(0x2000 + 0x24, 0x3E00);                         // AddressOfNameOrdinals

    // --- diziler: fonksiyon RVA'ları @0x2100, isim RVA'ları @0x3000,
    //     ordinar'lar @0x3E00 (u16) ---
    for (size_t i = 0; i < n; i++) {
        u64 stub = emu_.MakeDynApiStub(dllName, srt[i]);
        u32 frva = stub ? (u32)(stub - base) : 0;       // mod-2^32 sarma
        W32(0x2100 + 4 * (u64)i, frva);
        W32(0x3000 + 4 * (u64)i, nameRvas[i]);
        W16(0x3E00 + 2 * (u64)i, (u16)i);
    }
}

// ---------------------------------------------------------------------------
// thread TEB'i (yeni sayfa — scheduler'ın TEB alanından)
// ---------------------------------------------------------------------------
u64 PebTebBuilder::BuildThreadTeb(u64 stackBase, u64 stackLimit, u32 tid) {
    const u64 teb = 0x7FE100000000ull;      // TEB alanı (scheduler ile aynı sabit)
    // scheduler map'lemiş olmalı; biz yalnız dolduruyoruz
    FillTebCommon(teb, stackBase, stackLimit, tid);
    u64 peb = emu_.PebVa();
    const u64 ps = is64_ ? 8 : 4;
    emu_.WriteMem(teb + (is64_ ? 0x60 : 0x30), (u8*)&peb, ps);
    return teb;
}

// ---------------------------------------------------------------------------
// TLS: __tls_index = 0 + TEB->ThreadLocalStoragePointer + şablon kopyası
// ---------------------------------------------------------------------------
bool PebTebBuilder::SetupTlsForTeb(u64 teb) {
    auto tls = pe_.TLS();
    const u64 ps = is64_ ? 8 : 4;
    if (!tls.present) return true;

    // 1) __tls_index = 0 (loader davranışı — exe hep 0)
    if (tls.indexVa) {
        u64 zero = 0;
        emu_.WriteMem(tls.indexVa, (u8*)&zero, ps);
    }

    // 2) TLS slot dizisi: [0] = thread'e özel TLS bloğu (şablon kopyası)
    u64 tlsArray = WriteZeroBlock(0x20);
    u64 tlsBlock = WriteZeroBlock(tls.rawSize + 0x40);
    if (!tlsArray || !tlsBlock) return false;

    // şablonu kopyala (StartAddressOfRawData → thread bloğunun başına)
    if (tls.rawSize && tls.rawStartVa) {
        std::vector<u8> tpl(tls.rawSize);
        if (emu_.ReadMem(tls.rawStartVa, tpl.data(), tls.rawSize))
            emu_.WriteMem(tlsBlock, tpl.data(), tls.rawSize);
    }
    emu_.WriteMem(tlsArray, (u8*)&tlsBlock, ps);       // slot[0] → blok
    emu_.WriteMem(teb + (is64_ ? 0x58 : 0x2C), (u8*)&tlsArray, ps);
    return true;
}

std::string PebTebBuilder::Dump() const {
    std::string s;
    char b[160];
    snprintf(b, sizeof b, "  PEB/TEB: TEB=0x%llx PEB=0x%llx Ldr=0x%llx Params=0x%llx\n",
             (unsigned long long)emu_.TebVa(), (unsigned long long)emu_.PebVa(),
             (unsigned long long)ldr_, (unsigned long long)params_);
    s += b;
    snprintf(b, sizeof b, "  Ldr modulleri (%zu): ", modules_.size());
    s += b;
    for (auto& m : modules_) {
        snprintf(b, sizeof b, "%s@0x%llx ", m.name.c_str(), (unsigned long long)m.fakeBase);
        s += b;
    }
    s += "\n";
    return s;
}

} // namespace gt
