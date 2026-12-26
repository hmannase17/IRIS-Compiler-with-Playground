#define _WIN32_WINNT 0x0A00  // minimum windows APIversion
#include <windows.h>
#include <aclapi.h>   // access control list, managing permissions
#include <userenv.h>  // to create userProfile
#include <cstdio>  // for i/p and o/p
#include <string>
#include <vector>

// w means wide, example wstring -> windows API use this convention

int wmain(int argc, wchar_t** argv){
    // check the incoming CLI commands
    if(argc != 3) {
        fprintf(stderr, "Wrong command in the sandbox");
        return 125;
    }
    
    std::wstring profile = argv[1];
    
    if(wcscmp(argv[2], L"--cleanup") == 0){  // delete profile and return
        HRESULT res = DeleteAppContainerProfile(profile.c_str());
        
        if(FAILED(res)){   // MACRO
            fprintf(stderr, "Could not cleanup and remove profile");
            return 125;
        }
        return 0;
    }

    std::wstring path = argv[2];   

    SECURITY_CAPABILITIES securityCapabilities{};   // capabilities
    HRESULT result = CreateAppContainerProfile(profile.c_str(), profile.c_str(), L"description", nullptr, 0, &securityCapabilities.AppContainerSid);

    if (FAILED(result)) {  // HRESULT is data type tells failure(negative value) or success(positive value), FAILED macro tells the sign
        fprintf(stderr, "Failed to create AppContainer profile. HRESULT: 0x%08lX\n",static_cast<unsigned long>(result));
        return 125;
    }

    // We need to grant permission to this AppContainer to read and execute program.exe
    EXPLICIT_ACCESS_W access{};   // permission entry

    access.grfAccessPermissions = FILE_GENERIC_READ | FILE_GENERIC_EXECUTE;  // OR for both, it is a set of flags, kind of like a mask
    access.grfAccessMode = GRANT_ACCESS;
    access.grfInheritance = NO_INHERITANCE;
    BuildTrusteeWithSidW(&access.Trustee, securityCapabilities.AppContainerSid);  // both have differnet types, need conversion
 
    // Now let's apply our prepared permission
    // Get Existing Permissions
    
    PACL oldACL = nullptr;  // exisiting file permissions, to pass in getNamedSecurityInfoW
    PSECURITY_DESCRIPTOR descriptor = nullptr;   // oldAcl points to memory owned by descriptor so no need to free them separately
    DWORD get = GetNamedSecurityInfoW(path.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, &oldACL, nullptr, &descriptor);   // return a DWORD, bits
    
    if(get != ERROR_SUCCESS){
        fprintf(stderr, "Could not read file permissions (error %lu)\n", get);
        FreeSid(securityCapabilities.AppContainerSid);
        return 125;
    }

    // Merge new permissions with Existing Permissions
    PACL newACL = nullptr;
    DWORD merge = SetEntriesInAclW(1, &access, oldACL, &newACL);
    LocalFree(descriptor);  // oldACL is no longer needed after the merge

    if(merge != ERROR_SUCCESS){
        fprintf(stderr, "Could not merge file permissions (error %lu)\n", merge);
        FreeSid(securityCapabilities.AppContainerSid);
        return 125;
    }

    // Update new Permissions
    DWORD update = SetNamedSecurityInfoW(path.data(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION, nullptr, nullptr, newACL, nullptr);
    LocalFree(newACL);

    if(update != ERROR_SUCCESS){
        fprintf(stderr, "Could not apply file permissions (error %lu)\n", update);
        FreeSid(securityCapabilities.AppContainerSid);
        return 125;
    }

    // Create Windows Job Object to enforce resource restrictions on program.exe
    HANDLE job = CreateJobObjectW(nullptr, nullptr);  // returns reference to the window's object

    if(!job){
        fprintf(stderr, "Failed to create Job Object. Error: %lu\n", GetLastError());      // GetLastError() return DWORD
        return 125;
    }

    // Configure resources limit
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION jobObj{};  // called Zero initialze{}, else unused members will have garbage values 

    jobObj.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_ACTIVE_PROCESS | JOB_OBJECT_LIMIT_PROCESS_MEMORY | JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    jobObj.BasicLimitInformation.ActiveProcessLimit = 1;
    jobObj.ProcessMemoryLimit = 128*1024*1024;  // 128 MB

    // Appky to the job now
    BOOL set = SetInformationJobObject(job, JobObjectExtendedLimitInformation, &jobObj, sizeof(jobObj));
    
    if(!set){
        fprintf(stderr, "Failed to create Job Object. Error: %lu\n", GetLastError());      // GetLastError() return DWORD
        CloseHandle(job);
        FreeSid(securityCapabilities.AppContainerSid);
        return 125;
    }

    // Configure std input and output now
    STARTUPINFOEXW startup{};  // zero -initalization

    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;

    // Retrieve standard handles inherited from Node.js
    HANDLE pipes[] = {
        GetStdHandle(STD_INPUT_HANDLE),
        GetStdHandle(STD_OUTPUT_HANDLE),
        GetStdHandle(STD_ERROR_HANDLE)
    };

    // Pass these handles to program.exe
    startup.StartupInfo.hStdInput = pipes[0];
    startup.StartupInfo.hStdOutput = pipes[1];
    startup.StartupInfo.hStdError = pipes[2];

    // attach these attributes to program.exe
    SIZE_T bytes = 0;  // determine required memory to store three attributes
    InitializeProcThreadAttributeList(nullptr, 3, 0, &bytes);  // this just determines the size

    std::vector<BYTE> buffer(bytes);
    startup.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(buffer.data());

    // Initialize the actual list, using second all
    if (!InitializeProcThreadAttributeList(startup.lpAttributeList, 3, 0, &bytes)) {
        fprintf(stderr, "Failed to initialize attribute list. Error: %lu\n", GetLastError());
        CloseHandle(job);
        FreeSid(securityCapabilities.AppContainerSid);
        return 125;
    }

    // The attribute list holds pointers to our data. Delete it before freeing
    // the SID. Node deletes the actual profile separately using --cleanup.
    auto releaseStartup = [&]() {
        DeleteProcThreadAttributeList(startup.lpAttributeList);
        FreeSid(securityCapabilities.AppContainerSid);
    };

    // Save the Windows error before cleanup calls can change GetLastError().
    auto startupFailure = [&](const char* step, DWORD error) {
        fprintf(stderr, "Failed to %s. Error: %lu\n", step, error);
        releaseStartup();
        CloseHandle(job);
        return 125;
    };

    // Use the AppContainer identity when Windows creates program.exe.
    if (!UpdateProcThreadAttribute(startup.lpAttributeList, 0,
            PROC_THREAD_ATTRIBUTE_SECURITY_CAPABILITIES, &securityCapabilities,
            sizeof(securityCapabilities), nullptr, nullptr)) {
        return startupFailure("set AppContainer identity", GetLastError());
    }

    // Only inherit the three standard handles. get() reads Node's input
    // pipe and print() writes directly to the output pipe that Node captures.
    if (!UpdateProcThreadAttribute(startup.lpAttributeList, 0,
            PROC_THREAD_ATTRIBUTE_HANDLE_LIST, pipes, sizeof(pipes), nullptr, nullptr)) {
        return startupFailure("set standard handles", GetLastError());
    }

    // Attach the job at creation so the limits apply before any user code runs.
    if (!UpdateProcThreadAttribute(startup.lpAttributeList, 0,
            PROC_THREAD_ATTRIBUTE_JOB_LIST, &job, sizeof(job), nullptr, nullptr)) {
        return startupFailure("attach the Job Object", GetLastError());
    }

    // Use a working directory the AppContainer can access. Node supplies
    // the absolute path to program.exe, so we don't need to search for it.
    wchar_t root[MAX_PATH];
    UINT length = GetSystemWindowsDirectoryW(root, MAX_PATH);
    if (!length || length >= MAX_PATH) {
        return startupFailure("get Windows directory", length ? ERROR_INSUFFICIENT_BUFFER : GetLastError());
    }

    // TRUE allows the handle list above. The extended startup flag tells
    // Windows to use all three attributes. Never retry without them.
    PROCESS_INFORMATION process{};
    DWORD flags = EXTENDED_STARTUPINFO_PRESENT | CREATE_NO_WINDOW | CREATE_UNICODE_ENVIRONMENT;
    if (!CreateProcessW(path.c_str(), nullptr, nullptr, nullptr, TRUE, flags,nullptr, root, &startup.StartupInfo, &process)) {
        return startupFailure("start program.exe", GetLastError());
    }

    // Windows has applied the settings. We only need the process handle
    // to wait for completion, so we can close the primary thread handle.
    releaseStartup();
    CloseHandle(process.hThread);

    // Give the program three seconds. Keep launcher failures separate from
    // runtime errors so app.js can report the right status.
    DWORD wait = WaitForSingleObject(process.hProcess, 3000);
    int status = 125;
    if (wait == WAIT_TIMEOUT) status = 124;
    else if (wait == WAIT_OBJECT_0) {
        DWORD exitCode;
        // Reserve 124 and 125 for the launcher, even if the program returns them.
        if (GetExitCodeProcess(process.hProcess, &exitCode)) status = (exitCode == 0) ? 0 : 1;
        else fprintf(stderr, "Could not read program exit code. Error: %lu\n", GetLastError());
    } 
    else fprintf(stderr, "Could not wait for program. Error: %lu\n", GetLastError());

    // On timeout, closing the last job handle kills the remaining process.
    // Windows also closes this handle if Node cancels the launcher.
    CloseHandle(job);
    CloseHandle(process.hProcess);
    return status;
}

// Error codes ->
//  0 - Success
//  1 - Runtime error
//  124 - Timeout
//  125 - Sandbox failure
