/* Optional, per-Windows-user DPAPI store. Only explicit feedback leaves RAM.
   Save a bounded snapshot on the UI timer, never from a hook. */
#ifndef KS_WIN32SIM
#include <dpapi.h>
static wchar_t feedback_path[MAX_PATH];
static int persist_feedback;
static int feedback_file(int load) {
    wchar_t tmp[MAX_PATH];
    DATA_BLOB raw={(DWORD)sizeof(adaptive),(BYTE*)&adaptive},sealed={0,NULL};
    DWORD n=0;
    HANDLE f;
    int ok=0;
    if (!feedback_path[0]) return 0;
    if (!persist_feedback) {
        if (load) return 1;
        return DeleteFileW(feedback_path) || GetLastError()==ERROR_FILE_NOT_FOUND;
    }
    if (load) {
        f=CreateFileW(feedback_path,GENERIC_READ,FILE_SHARE_READ,NULL,OPEN_EXISTING,0,NULL);
        if (f==INVALID_HANDLE_VALUE) return GetLastError()==ERROR_FILE_NOT_FOUND;
        sealed.cbData=GetFileSize(f,NULL);
        if (sealed.cbData && sealed.cbData<sizeof(adaptive)+65536) {
            sealed.pbData=HeapAlloc(GetProcessHeap(),0,sealed.cbData);
            raw.pbData=NULL;raw.cbData=0;
            if (sealed.pbData && ReadFile(f,sealed.pbData,sealed.cbData,&n,NULL) && n==sealed.cbData &&
                CryptUnprotectData(&sealed,NULL,NULL,NULL,NULL,CRYPTPROTECT_UI_FORBIDDEN,&raw)) {
                if (raw.cbData==sizeof(adaptive)) {
                    KS_ADAPT *a=(KS_ADAPT*)raw.pbData;
                    ok=1;
                    for (int i=0;i<128;i++) if (a->entries[i].app[127] ||
                        a->entries[i].word[KS_MAX_WORD] || a->entries[i].score < -30 ||
                        a->entries[i].score>12) ok=0;
                    if (ok) adaptive=*a;
                }
                SecureZeroMemory(raw.pbData,raw.cbData);LocalFree(raw.pbData);
            }
            if (sealed.pbData) HeapFree(GetProcessHeap(),0,sealed.pbData);
        }
        CloseHandle(f);
        return ok;
    }
    if (!path_join(tmp,MAX_PATH,feedback_path,L"",L".tmp") ||
        !CryptProtectData(&raw,L"KeySwitchFix decisions",NULL,NULL,NULL,CRYPTPROTECT_UI_FORBIDDEN,&sealed)) return 0;
    f=CreateFileW(tmp,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if (f!=INVALID_HANDLE_VALUE) {
        ok=WriteFile(f,sealed.pbData,sealed.cbData,&n,NULL) && n==sealed.cbData && FlushFileBuffers(f);
        CloseHandle(f);
        if (ok) ok=MoveFileExW(tmp,feedback_path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
        if (!ok) DeleteFileW(tmp);
    }
    LocalFree(sealed.pbData);return ok;
}
static void flush_feedback(void) {
    if (!feedback_dirty) return;
    if (feedback_file(0)) feedback_dirty=0;
    else set_activity(L"Could not update saved decisions. Check access to the data directory.");
}
#else
static void flush_feedback(void) {}
#endif
