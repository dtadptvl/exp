# MapDrawer: Non-blocking Drawing Feasibility Study

## Verdict

**Do not ship this as concurrent drawing.** The tested Dota 2 client accepts window-directed minimap ink, even while the actual Windows pointer is elsewhere. That is not an independent gameplay channel. In the armed physical-input trial, the same active-demo `STOP FEEDING MID` plan that was readable with the player idle did not yield readable text while the player used the real pointer. Window message diagnostics all reported success. There is no qualified non-blocking transport in this study, not a proof that every supported interface is impossible.

The study used one paused/unpaused Lycan Demo Hero session, Dota ClientVersion 7007 with one occupied player slot observed. No public match, peer automation, game memory access, injection, driver work, input fabrication below Win32 messages, network interception, or anti-cheat evasion was used. Production MapDrawer 1.1.1, its existing process, calibration, config and timing profiles were left intact. Dota was left paused with its original 1920 × 1080 monitor-resolution Borderless setting.

## What the client accepted

| Win32 mechanism | Observed result | Qualification |
|---|---|---|
| `PostMessageW`, window-local mouse messages only | A targeted click opened Dota Video/Settings while the real pointer was elsewhere. The flag-only minimap drag steered the camera, rather than drawing. | UI hit-testing and movement were accepted; `MK_CONTROL` by itself was not enough for ink. The camera action is disqualifying. |
| `SendMessageTimeoutW`, same mouse-only input | The synchronous targeted click also opened settings. The flag-only drawing control again affected the camera with no intended ink line. | Synchronous dispatch was not a substitute for a Ctrl transition. |
| Posted mouse events plus window-local `WM_KEYDOWN/WM_KEYUP(VK_CONTROL)` | Actual lines, vertical lines, zigzag, rectangles, disconnected strokes, all four text inputs and all three emojis were drawn in Borderless. One `GO` trial lost its full O stroke; a clean repeat did not. | Cursor-independent ink at rest, not guaranteed idle fidelity and not concurrent gameplay. |
| Synchronous mouse events plus window-local Ctrl | Actual line and two-stroke shapes in the tested settings. | A second transport confirming the same message-level behavior, not a separate pointer channel. |
| Frozen production `SendInput` | Positive control produced readable line, GO, heart and long text with the usual cursor excursion and restoration. | A working control, not non-blocking. |

The addressed candidates used the 1.1.1 Balanced schedule translated to coordinate-bearing Win32 messages, with pacing between submissions rather than catch-up bursts. The sender checked the exact foreground window/PID/geometry. The window messages did not move the OS pointer: zero measured excursion in hands-off addressed trials, and sampled OS Ctrl and the mouse button remained low. The client can still have different *logical* button and modifier state from what Windows reports.

| Borderless input, representative run | Frozen SendInput wall time / 3 px coverage | Posted with window-local Ctrl wall time / coverage |
|---|---:|---:|
| Horizontal line | 0.306 s / 100.0% | 0.384 s / 100.0% |
| GO | 1.277 s / 99.54% | 2.066 s / 49.54%, repeat 2.067 s / 99.54% |
| Heart | 0.988 s / 97.37% | 1.447 s / 100.0% |
| STOP FEEDING MID | 7.672 s / 99.95% | 11.495 s / 99.32% |

These are single runs except the GO repeat; this prototype includes Windows sleep and message dispatch overhead and was not optimized. Include timing only as an observed comparison, not a recommended new profile.

## Concurrent physical-input gate

Paired controls used the same unpaused, Borderless Demo Hero and the same long phrase. The 559 scheduled messages were submitted in both conditions.

| Condition | Actual wall time | Mean per-stroke 3 px ink proxy | Worst stroke | OS pointer excursion |
|---|---:|---:|---:|---:|
| Active game, player idle | 11.474 s | 99.29% | 97.32% | 0 px |
| Armed physical-input check | 11.469 s | 27.64% | 0% | 1092 px |

In the physical condition the footage shows hero/camera motion and the captures sampled real desktop right-button state high on 39 frames; window-local Ctrl never raised the sampled desktop Ctrl bit, and final Ctrl/LMB/RMB were clear. The map showed a moving camera footprint, not the intended readable strokes. The blue-ink proxy can count moving map UI as a false hit, so the 27.64% is not evidence of legible partial text. These observations do not certify every left click, attack, ability, item, or keyboard operation as independent. An earlier separately driven desktop-control attempt never entered the draw after its foreground guard fired; its later movement/cast observations are not a simultaneous test. A first hardware countdown also safely refused to dispatch at preflight. No further attack or item automation was justified after the visual acceptance gate failed.

The visual proxy uses clean-background subtraction from lossless minimap frames, thin blue novelty, and 3 px proximity to sampled planned segments. Camera lighting, glyph shifts, cursor overlays and readiness can alter the score; intermediate frames retain faded early ink. The archived gameplay clips contain fixed crops of the scene and ability strip, not the full desktop or chat.

## Display mode compatibility

| In-game selection | Calibrated area | Observed with player idle |
|---|---:|---|
| Borderless Window, 1920 × 1080 | 217 × 218 | Window click, both Ctrl-bearing ink paths, full requested corpus and SendInput controls. Concurrent physical gate failed here. |
| Windowed, 1760 × 990 | 199 × 200 | Posted settings click and posted Ctrl line/two/GO; synchronous Ctrl zigzag rendered with rougher coverage (83.9%); SendInput line control passed. |
| Exclusive Fullscreen selected, 1920 × 1080 | 217 × 218 | Posted settings click, posted Ctrl line/zigzag, synchronous Ctrl two and SendInput line control all visibly worked at rest. Exclusive is the Dota setting observed, not an independent graphics presentation trace. |

Windowed and Exclusive were idle compatibility screens, not physical-concurrency qualification.

## Separate fallback: interruptible SendInput

A short-lived, non-consuming observer requested abort on the first non-owned mouse movement. Three Demo tests used separately tagged ordinary Windows mouse movement as the interrupt stimulus, not the user's hardware. The frozen engine returned in 3.08–6.00 ms after hook detection, released its held mouse/Ctrl, and left the pointer at the interrupt destination within one pixel instead of restoring an old drawing position. This preserves later input, not the first event under every condition.

The same fallback's isolated Win32 canvas button test exposes the important race: the first independently injected left-down was delivered with `MK_CONTROL | MK_LBUTTON` (flags 9) before cleanup. Therefore a click-triggered handoff cannot be advertised as an ordinary unmodified click. The early observer also falsely aborted on its own release: the x64 hook delivered `0xa19c73e5` rather than the complete frozen tag `0x4d445257a19c73e5`. A test-only match for the observed injected short form corrected the experiment without swallowing arbitrary externally injected events. No production hook behavior changed.

**Recommended next step:** leave 1.1.1 unchanged. If separately authorized, prototype an explicitly interruptible, movement-first drawing mode, with a way to cancel proactively and dedicated tests for the first click/modifier collision, focus loss, and real hardware/remote-device behavior. Do not market it as concurrent play. Do not investigate spoofed Raw Input handles, drivers, process integration, or bypasses.

## References and limits

- Microsoft: [PostMessageW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-postmessagew), [SendMessageTimeoutW](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendmessagetimeoutw), [WM_MOUSEMOVE](https://learn.microsoft.com/en-us/windows/win32/inputdev/wm-mousemove), [SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput), [Raw Input](https://learn.microsoft.com/en-us/windows/win32/inputdev/about-raw-input). API returns establish dispatch, not rendering, input acceptance, or per-device separation. The experiment did not determine the exact Dota internal input path.
- Valve: [Steam Subscriber Agreement, section 4](https://store.steampowered.com/subscriber_agreement/#4) and [VAC support information](https://help.steampowered.com/en/faqs/view/571A-97DA-70E9-FF74). A private test is not Valve authorization or a VAC assurance. No conclusion is offered for public matches or different client builds.
