// Windows only. The WAV is a native resource with process lifetime.
#include <windows.h>
#include <mmsystem.h>
void playAboutKnock() {
  PlaySoundW(MAKEINTRESOURCEW(201), GetModuleHandleW(nullptr),
             SND_RESOURCE | SND_ASYNC | SND_NODEFAULT);
}
