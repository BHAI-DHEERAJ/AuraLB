# Solstice source security scan

Scope: `surukotonai/solstice` @ `cc6463d` (repo describes itself as `26.65 solstice for paster`) and the previous `solstice-26.6X-main` snapshot that was first pushed as `af17c64`.

Result: no embedded executable payload, no downloader, no process injection into third-party processes, no persistence, no credential stealer, and no hidden runtime decoder was found in the project source. The heavy obfuscation is compile-time string hiding (`xorstr`) used across the cheat, not a concealed second stage.

## Network surface

| Endpoint | Source | Status | What it does |
|---|---|---|---|
| `https://dllserver.solstice.works/` | `src/Utils/OAuthUtils.hpp`, `OAuthUtils.cpp` | Active helpers; token check is commented out in IRC | License/auth and update metadata. `getToken()` reads `uniqueId.txt`; `hasValidToken()` sends it as `?id=<token>`. No file upload. |
| `https://www.timeapi.io/api/Time/current/zone?timeZone=UTC` | `Authorization.hpp`, `Solstice.cpp` | Commented out | Anti-tamper time check, dead code. |
| `http://yx5ye3.aitianhu.com/api/please-donot-reverse-engineering-me-thank-you` | `src/Utils/ChatGPT.cpp` | Dead code; `ChatGPT::getResponse` has no call sites | Sends a prompt to a third-party Chinese proxy using a shared API key and base64-decodes the reply. Suspicious-looking, but inert in this build. |
| `ws://ircserver.solstice.works:33651` | `src/Features/IRC/IrcClient.hpp`, `IrcClient.cpp` | Compiled, but the `IRC` module is commented out of `ModuleManager.cpp` | Chat relay. If enabled, sends HWID hash, `uniqueId.txt` token, XUID, gamertag, and base64 skin image; accepts `Eject`, `DeleteMod`, and `ExecCommand` opcodes. |
| `https://api.playhive.com/...`, `https://cdn.playhive.com/...` | Hive stats/report modules | Active | Public stats and avatar URLs. |

## Findings

1. **Remote command channel present, dormant.** `IrcClient::onReceiveOp` handles `OpCode::ExecCommand` by passing server-provided text into `CommandManager::handleCommand`, `DeleteMod` removes a module, and `Eject` unloads. This is a real remote-control surface. In the shipped source it is only reachable when the `IRC` module is enabled, and that module is commented out of `ModuleManager.cpp`. It is still compiled into the binary and can be re-enabled without patching.

2. **Device identity disclosure, dormant with the same module.** `GET_HWID()` hashes CPU name/ID/vendor, BIOS/baseboard/product/SKU/family, disk enum, Windows install date, and ProductId. `IrcClient::onConnected` sends that hash plus `OAuthUtils::getToken()` to the IRC server over plaintext `ws://`. It also sends XUID, gamertag, and the full skin texture as base64. Again gated behind the disabled IRC module.

3. **Unused third-party AI endpoint.** `ChatGPT.cpp` posts to an unofficial proxy with a shared `sk-AItianhuFreeForEveryone` key. No code calls it. Safe to remove; its presence explains the most alarming-looking string in the tree.

4. **License gate is mostly disabled.** `Auth::init`, `isPrivateUser`, `getOnlineTime`, and the `__fastfail(0)` time gate are inside a block comment. `OAuthUtils` still contains active helpers, but the IRC token check that used them is commented out.

5. **Obfuscation is normal for this genre.** `xorstr_` is compile-time string encryption used for literals. `StringUtils::fromBase64`, `Base64`, and Crypto++ AES helpers serve chat skin data and config strings. The only long base64 literal is a skin animation JSON in `DeviceSpoof.cpp`. No encoded blob is decoded into executed memory anywhere in `src/`.

6. **No classic malware indicators.** No `CreateProcess`, `WinExec`, `ShellExecute`, `URLDownloadToFile`, `CreateRemoteThread`, `WriteProcessMemory`, `VirtualAllocEx`, `RegSetValue*`, Run-key persistence, scheduled task creation, PowerShell invocation, or self-copy/delete-on-reboot logic appears in project-owned `src/`. `LoadLibrary`/`GetProcAddress` hits are DirectX, XInput, and CRT allocation resolution. Vendored Luau tests and ImGui/Kiero/minhook code contain generic `system`/`popen`/`LoadLibrary` calls in their own test/demo paths.

7. **Vendored dependencies match their upstream projects.** ImGui, Kiero, Luau, minhook, safetyhook, libhat, entt, and nlohmann json are present as source. No `.exe`, `.dll`, `.script`, `.ps1`, or unknown binary blob shipped in `resources/`; only WAV, PNG, GIF, and a text file.

## Recommendation

Treat the IRC code as an optional backdoor-shaped feature rather than a virus. If privacy matters, delete `src/Features/IRC/`, `src/Utils/ChatGPT.cpp`, and the `OAuthUtils` token helpers from the build before compiling. Otherwise the source is what it claims to be: a Minecraft Bedrock cheat with license/update plumbing.

## Version note

The public repo is labelled 26.65. The previous private snapshot's `README.md` says `solstice 26.45 src by negritik and loury`, and its code differs from 26.65 in only three files: `AnimationHooks.cpp`, `GameMode.cpp`, and `SigManager.hpp` (signature/hook fixes). The 26.65 tree replaces the older private snapshot; the previous commit is preserved on branch `archive-26.6X`.
