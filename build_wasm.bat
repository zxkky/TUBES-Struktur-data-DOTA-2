@echo off
setlocal
echo =======================================================
echo Compiling DOTA 2 C++ Engine to WebAssembly (Emscripten)...
echo =======================================================

where em++ >nul 2>nul
if %ERRORLEVEL% NEQ 0 (
    if exist "C:\emsdk\emsdk_env.bat" (
        call "C:\emsdk\emsdk_env.bat" >nul
    ) else if exist "%USERPROFILE%\emsdk\emsdk_env.bat" (
        call "%USERPROFILE%\emsdk\emsdk_env.bat" >nul
    )
)

if not exist web\wasm mkdir web\wasm

call em++ -std=c++17 -O2 src/WasmBridge.cpp src/DotaEngine.cpp src/Graph.cpp src/Queue.cpp ^
  -o web/wasm/dota_engine.js ^
  -s MODULARIZE=1 ^
  -s EXPORT_NAME=createDotaWasm ^
  -s ALLOW_MEMORY_GROWTH=1 ^
  -s EXPORTED_RUNTIME_METHODS=ccall,UTF8ToString ^
  -s EXPORTED_FUNCTIONS=_wasm_get_state_json,_wasm_order_item,_wasm_move_hero,_wasm_cancel_order,_wasm_deliver_next,_wasm_return_to_base,_wasm_dijkstra,_wasm_bfs,_wasm_tick,_wasm_reset_state,_wasm_set_match_meta,_wasm_set_hero_state,_wasm_append_saved_order,_wasm_append_saved_history

if %ERRORLEVEL% EQU 0 (
    echo.
    echo [WASM BUILD SUCCESS] web\wasm\dota_engine.js dan dota_engine.wasm siap!
    exit /b 0
) else (
    echo.
    echo [WASM BUILD ERROR] Pastikan Emscripten ^(emsdk^) aktif di terminal!
    exit /b 1
)
