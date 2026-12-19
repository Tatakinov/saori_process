#include "saori_windows.h"

#include <iostream>
#include <string>

#include "saori.h"

int WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID reserved) {
  switch (reason) {
    case DLL_PROCESS_ATTACH:
      {
        __initialize();
      }
      break;
    case DLL_PROCESS_DETACH:
      {
        __finalize();
      }
      break;
    case DLL_THREAD_ATTACH:
      {
      }
      break;
    case DLL_THREAD_DETACH:
      {
      }
      break;
    default:
      break;
  }

  return TRUE;
}

__declspec(dllexport) BOOL __cdecl load(HGLOBAL h, long len) {
  char *p = static_cast<char *>(h);
  BOOL  ret = FALSE;
  std::string path(p, len);
  if (GlobalFree(h) != NULL) {
    std::cout << "Error in GlobalFree()" << std::endl;
    // TODO error
    return FALSE;
  }
  ret = static_cast<BOOL>(__load(path));
  return ret;
}

__declspec(dllexport) BOOL __cdecl unload() {
  BOOL  ret = FALSE;
  ret = static_cast<BOOL>(__unload());
  return ret;
}

__declspec(dllexport) HGLOBAL __cdecl request(HGLOBAL h, long *len) {
  char *p = static_cast<char *>(h);
  std::string str(p, *len);
  if (GlobalFree(h) != NULL) {
    std::cout << "Error in GlobalFree()" << std::endl;
    *len  = 0;
    return NULL;
  }
  str = __request(str);
  h = GlobalAlloc(GMEM_FIXED, sizeof(char) * str.length());
  if (h == NULL) {
    std::cout << "Error in GlobalAlloc()" << std::endl;
    *len  = 0;
    return NULL;
  }
  *len  = str.length();
  memmove(h, str.c_str(), *len);
  return h;
}
