#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>
#include <errno.h>

#ifdef _WIN32
#include <windows.h>
#include <direct.h>
#include <sys/types.h>
#include <sys/stat.h>
#define MKDIR(dir) _mkdir(dir)
#define PATH_SEP "\\"
#else
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#define MKDIR(dir) mkdir(dir, 0775)
#define PATH_SEP "/"
#endif

// Shared Definitions
void create_directory_if_missing(const char* path);
void log_error_line(const char* softwareType, const char* logMessage);
void runAppLogic();

// --- Windows Service Code ---
#ifdef _WIN32

SERVICE_STATUS        g_ServiceStatus = {0};
SERVICE_STATUS_HANDLE g_StatusHandle = NULL;
HANDLE                g_ServiceStopEvent = NULL;

#define SERVICE_NAME  "EasyCommsServer"
#define DISPLAY_NAME  "Easy Pump Comms EasyCommsServer"

DWORD WINAPI ServiceWorkerThread(LPVOID lpParam);
void WINAPI ServiceCtrlHandler(DWORD ctrlCode);
void ServiceMain(int argc, char** argv);

void ServiceMain(int argc, char** argv) {
    g_StatusHandle = RegisterServiceCtrlHandler(SERVICE_NAME, ServiceCtrlHandler);
    if (!g_StatusHandle) return;

    ZeroMemory(&g_ServiceStatus, sizeof(g_ServiceStatus));
    g_ServiceStatus.dwServiceType = SERVICE_WIN32_OWN_PROCESS;
    g_ServiceStatus.dwControlsAccepted = 0;
    g_ServiceStatus.dwCurrentState = SERVICE_START_PENDING;

    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    g_ServiceStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (!g_ServiceStopEvent) {
        g_ServiceStatus.dwCurrentState = SERVICE_STOPPED;
        SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
        return;
    }

    g_ServiceStatus.dwControlsAccepted = SERVICE_ACCEPT_STOP;
    g_ServiceStatus.dwCurrentState = SERVICE_RUNNING;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);

    HANDLE hThread = CreateThread(NULL, 0, ServiceWorkerThread, NULL, 0, NULL);
    WaitForSingleObject(hThread, INFINITE);

    g_ServiceStatus.dwCurrentState = SERVICE_STOPPED;
    SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
}

void WINAPI ServiceCtrlHandler(DWORD ctrlCode) {
    if (ctrlCode == SERVICE_CONTROL_STOP) {
        g_ServiceStatus.dwCurrentState = SERVICE_STOP_PENDING;
        SetServiceStatus(g_StatusHandle, &g_ServiceStatus);
        SetEvent(g_ServiceStopEvent);
    }
}

DWORD WINAPI ServiceWorkerThread(LPVOID lpParam) {
    while (WaitForSingleObject(g_ServiceStopEvent, 0) != WAIT_OBJECT_0) {
        log_error_line("EasyCommsServer", "Service is alive and logging test message...");
        Sleep(5000);
    }
    return 0;
}

#else // --- Linux Daemon Code ---

volatile sig_atomic_t keepRunning = 1;

void intHandler(int dummy) {
    keepRunning = 0;
}

void daemonize() {
    pid_t pid = fork();
    if (pid < 0) exit(EXIT_FAILURE);
    if (pid > 0) exit(EXIT_SUCCESS); // Parent exits

    umask(0);
    setsid();

    if (chdir("/") < 0) exit(EXIT_FAILURE);

    fclose(stdin);
    fclose(stdout);
    fclose(stderr);
}

#endif // End platform sections

// --- Shared Functions ---

void create_directory_if_missing(const char* path) {
    struct stat st = {0};
    if (stat(path, &st) == -1) {
        MKDIR(path);
    }
}

void log_error_line(const char* softwareType, const char* logMessage) {
    time_t rawtime;
    struct tm * timeinfo;
    char year[5], month[3], day[3];
    char basePath[1024], fullPath[1024], timestamp[64];
    char path[1024];

    time(&rawtime);
    timeinfo = localtime(&rawtime);
    strftime(year, 5, "%Y", timeinfo);
    strftime(month, 3, "%m", timeinfo);
    strftime(day, 3, "%d", timeinfo);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", timeinfo);

#ifdef _WIN32
    snprintf(basePath, sizeof(basePath), "C:\\MasterFuel\\ErrorLogs");
#else
    snprintf(basePath, sizeof(basePath), "/var/log/masterfuel");
#endif

    snprintf(path, sizeof(path), "%s%s%s", basePath, PATH_SEP, year);
    create_directory_if_missing(path);
    snprintf(path, sizeof(path), "%s%s%s", path, PATH_SEP, month);
    create_directory_if_missing(path);
    snprintf(path, sizeof(path), "%s%s%s", path, PATH_SEP, day);
    create_directory_if_missing(path);
    snprintf(path, sizeof(path), "%s%s%s", path, PATH_SEP, softwareType);
    create_directory_if_missing(path);

    snprintf(fullPath, sizeof(fullPath), "%s%sTest.txt", path, PATH_SEP);

    FILE *f = fopen(fullPath, "a");
    if (f) {
        fprintf(f, "%s  %s\n", timestamp, logMessage);
        fclose(f);
    }
}

void runAppLogic() {
    while (1) {
        log_error_line("EasyCommsServer", "Daemon is alive and logging test message...");
#ifdef _WIN32
        Sleep(5000);
#else
        sleep(5);
        if (!keepRunning) break;
#endif
    }
}

int main(int argc, char** argv) {
#ifdef _WIN32
    SERVICE_TABLE_ENTRY ServiceTable[] = {
        { SERVICE_NAME, (LPSERVICE_MAIN_FUNCTION)ServiceMain },
        { NULL, NULL }
    };
    if (!StartServiceCtrlDispatcher(ServiceTable)) {
        log_error_line("EasyCommsServer", "Service failed to start via dispatcher.");
    }
#else
    signal(SIGINT, intHandler);
    signal(SIGTERM, intHandler);
    daemonize();
    runAppLogic();
#endif
    return 0;
}
