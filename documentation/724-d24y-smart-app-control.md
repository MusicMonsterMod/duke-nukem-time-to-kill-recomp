# D24Y - Smart App Control on Windows 11

Date: 2026-12-29. For v0.1.0-alpha.4. Answers D24Y1 (what it allows), D24Y2 (what it blocks), D24Y5 (what the player is told) and D24Y6 (what others do).

## In short

- Smart App Control asks Microsoft's cloud about each program and library as it is loaded. It stops one that has no valid signature and no good answer. Windows cannot allow a single program or folder.
- Measured with it on (Windows 11 25H2, build 26200.9974, virtual machine): the 24 programs and libraries of the v0.1.0-alpha.3 .zip, in five rounds from the same snapshot, had 1, 0, 2, 2 and 2 blocked:
  **`duke-ttk.exe`**, the small starter, in four rounds and the compiler's `libwinpthread-1.dll` in three. With it off or evaluating: none.
- The answer is not fixed. In one whole run past the starter, everything up to the game's first film was allowed. The finished game is a new file on every PC, so it can be stopped too; an older one was.
- Nobody else has a way through: of 23 comparable projects none signs its main program, and the three that explain it tell the player the same as we do now.
- Built for alpha.4: a true page for each cause at every step, nothing lost by a refusal, and a guide in `README-windows.txt`. Signing (D24Y3) and another setup design (D24Y4) stay parked.

## What Windows does

| Question | Answer | Certainty |
| --- | --- | --- |
| Which computers | Windows 11 from 22H2. It starts by evaluating and turns itself on or off. Windows 10 does not have it | [Microsoft][abc] |
| Allow one program or folder | No | [Microsoft's FAQ][faq] |
| "Unblock" in the file's properties | No effect on it | measured |
| Its window | "Smart App Control blocked an app that may be unsafe", with Okay and Get apps from the Store only | measured |
| SmartScreen ("Windows protected your PC", More info, Run anyway) | Comes only while Smart App Control is off | measured |
| Turning it on again without a new installation | Yes on current 25H2 and 26H2 | [Microsoft's FAQ][faq]; measured on one machine |
| The game after turning it on again | Started, also after a restart. One machine, so nobody is promised it | measured |
| What our process gets | Error 4551 for a program or library; exit code 0xC0E90002 when a started program is refused a library; an `ImportError` without a number for a Python module | measured |
| Its state | `HKLM\SYSTEM\CurrentControlSet\Control\CI\Policy`, `VerifiedAndReputablePolicyState`: 0 off, 1 on, 2 evaluating. Readable without administrator rights. We only read it | measured; name and values from [Microsoft][ac] |

[abc]: https://support.microsoft.com/en-us/windows/security/windows-security/app-browser-control-in-the-windows-security-app
[faq]: https://support.microsoft.com/en-us/windows/security/threat-malware-protection/smart-app-control-frequently-asked-questions
[ac]: https://learn.microsoft.com/en-us/windows/security/application-security/application-control/app-control-for-business/appcontrol

## What the program does now

`game_code.refused_by` sorts a refusal by its error into an antivirus program (225, 226), a rule of the computer (1260) or a code integrity policy (4551, 4556 to 4559, 4580 to 4582, exit codes 0xC0E9xxxx).
`setup_engine.blocked` has a page for each; Smart App Control is named only when it is really on.

| Where | v0.1.0-alpha.3 | Now |
| --- | --- | --- |
| Any setup step | "A file could not be used" or "The setup did not work", finished work thrown away | The true cause; TRY AGAIN goes on from there |
| The finished game's check | "Allow this folder", which Smart App Control cannot do | The true cause and the choice |
| The setup's own window | The setup worked on for minutes and nobody saw it | A message box; the setup stops |
| A module of the packed Python | "Please start the game again" | The true cause |
| `pythonw.exe` | "Please start it again" | Says that a rule stopped it, and where to read on |
| A later start, after a changed setting | "Something went wrong: OSError" | The true cause |
| `duke-ttk.exe` itself | Windows' own window only | The same: nothing of ours runs. `README.txt` explains it |

When the compiler was refused, the setup also stood still for 120 seconds before its page came: `compile_all` had left its own log open, and Windows does not delete an open file. Fixed.

Not covered: the two libraries for the original's movie and geometry routines, which are made on the computer too. The game only loads them; when Windows refuses one it does not say so and does
that work the slower way (read from the code).

A warning before the setup was built and taken out again: the measurement showed that the game often does run with Smart App Control on.

## The finished v0.1.0-alpha.4 on Windows 11 (2026-12-30, the same virtual machine)

| Case | What happened |
| --- | --- |
| Smart App Control on, first start | It refused our window program (`Duke_Nukem__Time_to_Kill_Recompiled.exe`), a real block. The message box named Smart App Control and the choice; alpha.3 showed nothing in this case. Of 24 files two were refused, this time not `duke-ttk.exe` |
| Refused by a test policy, one at a time: `pythonw.exe`, `_ctypes.pyd`, `psxrecomp-game.exe`, `clang-23.exe`, `libLLVM-23.dll`, `ld.lld.exe`, the installed game | The true cause each time. `_ctypes.pyd` first showed "Something went wrong" and was fixed for the final download |
| The compiler refused | Its page came at once; alpha.3 stood still for 120 seconds |
| Smart App Control off, whole setup from nothing | Finished (compiling 285 seconds on the virtual machine) and the first movie played |
| Smart App Control turned on again afterwards | The installed game started |

## Beside other projects (same machine)

| Download | Smart App Control on | SmartScreen page with it off | Steps to the first picture |
| --- | --- | --- | --- |
| Zelda 64, Duke Nukem: Zero Hour | start | no | 3, and 2 more for a Visual C++ package on a fresh Windows |
| Unleashed Recompiled, Ship of Harkinian | start | no | 3 |
| EDuke32 | starts | yes | 5 |
| DuckStation | starts, one library blocked in one of two rounds | yes | 5, and 2 more for the Visual C++ package |
| LARecomp (builds on the PC, as we do) | did not come up, files blocked | yes | 4 |
| Ours | starter blocked in four of five rounds | yes | 5 or 6, then the setup |

They were started with Smart App Control on first, which may have affected the SmartScreen column. Limits: one machine, one evening; single blocked files came from an own test policy with the same error code.

## Left for the user to decide

`duke-ttk.exe` was the file blocked most. Ways to change that: signatures for the few unsigned files (D24Y3), or files that stay the same from version to version so that they can earn a reputation (an idea, not tested). Starting the
signed Python directly would also have worked, but that is a way around the check, and we do not do that.
