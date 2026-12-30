# Passport 

Password helper written in pure C and only uses the Win32 API.

![App Screenshot](img/screenshot.png)

# Debug Notes

* `term1$ wine Z:/usr/share/win64/gdbserver.exe --multi localhost:12345`
* `term2$ f=passport; x86_64-w64-mingw32-gdb -ex "set remote exec-file $f.exe" -ex 'b main.c:OpenJsonConfigThreadProc' -ex 'b main.c:OpenJsonConfig' -ex 'b main.c:WindowProc_CUSTOM_WM_OPEN_JSON_CONFIG_DONE' -ex 'set args ./sample_config.nqjson' -ex 'run' $f.exe`

