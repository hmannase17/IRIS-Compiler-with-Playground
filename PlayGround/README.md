<img align="right" src="client/src/assets/images/iris-logo.png" alt="IRIS logo" width="76">

# Run the IRIS playground locally

[Project overview](../README.md) · [Language reference](../docs/language.md) · [Run API](#run-api) · [Troubleshooting](#troubleshooting)

The playground uses React and Monaco for editing, Express for the run endpoint and a Windows launcher for executing compiled programs. Use two PowerShell terminals, both starting at the repository root.

## Prerequisites

- Windows x64 with AppContainer support.
- MinGW-w64 with 64-bit `g++` and `gcc` available on PATH.
- Node.js 22.12 or later and npm. The local example was tested with Node.js 22.14.

## Terminal 1 — build and start the server

```powershell
g++ -std=c++17 IRIS-Compiler/src/main.cpp -o IRIS-Compiler/src/iris.exe
Set-Location PlayGround/server
npm.cmd ci
npm.cmd run build:sandbox
```

Create or update `PlayGround/server/.env` with these two entries. The origin must match the address in your browser, including the port and without a trailing slash.

```dotenv
PORT=3000
FRONTEND_URL=http://localhost:5173
```

Start the server from `PlayGround/server`.

```powershell
npm.cmd start
```

For automatic restarts while editing the server, use `npm.cmd run run` instead. Rebuild `sandbox.exe` after changing [sandbox.cpp](server/sandbox.cpp).

## Terminal 2 — start the editor

Create or update `PlayGround/client/.env`. The Docs link opens the bundled guide in a new tab. The playground and docs share the same theme preference.

```dotenv
VITE_API_URL=http://127.0.0.1:3000/api/run
VITE_DOCS_URL=/docs/
```

```powershell
Set-Location PlayGround/client
npm.cmd ci
npm.cmd run dev -- --port 5173 --strictPort
```

Open the [IRIS homepage](http://localhost:5173/) and select **Playground**, or go straight to the [editor](http://localhost:5173/playground/). After changing an environment file, restart the corresponding process.

Open [IRIS Docs](http://localhost:5173/docs/) or click **Docs** in the header. Press `/` to search, then Enter to open the first matching topic.

## Try a run

1. Open **Input → Examples** and select **Functions**. Selecting an example replaces the code in the editor.
2. In **Input**, put `3` and `7` on separate lines. Click **Run**. The program reads both values and prints **7**.
3. Change the first value to `31` and run again. The output changes to **31**.

When you type your own input, switching examples keeps it. Clear the input before selecting an example to restore its suggested values. Each run sends all input at once. The server closes the input pipe after writing it, so a final newline is optional.

## Run API

[The server](server/app.js) listens on `127.0.0.1`. It accepts a JSON POST at `/api/run` with a nonempty `source` string and an optional `input` string. Omitted input defaults to an empty string. The server checks the `Origin` header even for command-line clients.

Try this from a third PowerShell terminal while the server is running.

```powershell
$body = @{
    source = "start -> int() {`n    int x = get();`n    print(x * 2);`n    return 0;`n}"
    input = '5'
} | ConvertTo-Json

Invoke-RestMethod -Method Post -Uri 'http://127.0.0.1:3000/api/run' -Headers @{ Origin = 'http://localhost:5173' } -ContentType 'application/json' -Body $body
```

An example success response is shown below. Timing varies by run.

```json
{
  "status": "SUCCESS",
  "output": "10\r\n",
  "message": "Executed in 89ms",
  "time": 89
}
```

The console shows `message` separately from the program's `output`. The timer includes launcher startup and execution. Compilation and linking finish before timing begins.

| HTTP | Status | Meaning |
| --- | --- | --- |
| 200 | `SUCCESS` | The program returned zero. |
| 200 | `CE` | A build diagnostic is available in `message`. |
| 200 | `RE` | The program exited abnormally, returned a nonzero value or exceeded the output buffer. |
| 200 | `TLE` | The execution or launcher timeout was reached. |
| 400 | `ERROR` | The source or input failed validation. |
| 403 | Plain text | The request origin was missing or different from `FRONTEND_URL`. |
| 500 | `ERROR` | The server could not build or launch the program. |

## Execution limits

Each request gets a temporary directory for `input.iris`, `assembly.asm` and `program.exe`. The server runs IRIS and GCC there, then starts the generated executable through [sandbox.exe](server/sandbox.cpp).

| Stage | Limit |
| --- | --- |
| IRIS compiler and GCC | 5 seconds each |
| Sandbox launcher | 5 seconds including startup |
| Generated program | 3 seconds, one process, 128 MiB of committed memory |
| Captured output | 1 MiB each for standard output and standard error |

A memory allocation failure can surface as a runtime error. The launcher does not report a distinct memory-limit status. **Cancel** aborts the request. Closing the last job handle terminates a running child. The server attempts to remove the AppContainer profile and temporary directory after the run.

Keep this setup local. The origin check does not authenticate callers. Only the generated program runs inside the AppContainer. Both build tools process submitted source or assembly with the server account's permissions.

## Building the website

From `PlayGround/client`, run `npm.cmd run build`. The build puts the homepage at `dist/index.html`, the editor at `dist/playground/index.html` and the guide at `dist/docs/index.html`. Build from the repository checkout so Vite can read `docs/language.md` and both README files. The static site still needs a running Windows API to execute programs.

## Troubleshooting

| Symptom | Check |
| --- | --- |
| The editor loads but Run fails | Confirm the server is listening on port 3000 and the client URL includes `/api/run`. |
| A request returns 403 | Open the exact origin in the server configuration. `localhost` and `127.0.0.1` count as different hosts. |
| The server cannot launch a program | Check `IRIS-Compiler/src/iris.exe`, `PlayGround/server/sandbox.exe` and `Get-Command gcc.exe` in the server terminal. |
| The output looks like an earlier example | Clear your custom input, then select the example again. |
| The program prints correctly in a terminal but the playground reports RE | Check that `start` ends with `return 0;`. Use `print` to display results. |
