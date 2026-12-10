# psobb_patches

Patches for Phantasy Star Online: Blue Burst (2004) PC Game.

These patches are designed to work with the [MTethVer12513](https://github.com/anzz1/TethVer12513_Multi/releases/latest) (1.25.13) multilingual client.

To install, simply extract [psobb_patches.zip](https://github.com/anzz1/psobb_patches/releases/latest/download/psobb_patches.zip) archive to the game folder.

## BetterSleep
Significantly lowers CPU usage by replacing the frame limiter's busy loop with a smart sleep algorithm using the [precisesleep](https://github.com/anzz1/precisesleep) technique.

## MoreSaveSlots
Increases the number of save slots from 4 to 20. Configurable to up to 127 slots by changing the [SLOT_COUNT](https://github.com/anzz1/psobb_patches/blob/master/psobb_moresaveslots/dllmain.c#L14) definition and recompiling.
Requires a compatible server such as [newserv](https://github.com/fuzziqersoftware/newserv).

Credits to [fuzziqersoftware](https://github.com/fuzziqersoftware) for the patch.

## WideScreen
Runs the game in borderless fullscreen mode for improved compatibility with modern systems and multiple displays, allows the use of widescreen resolutions, and upgrades DirectX 8 to DirectX 9 for improved performance and shader support.

### Display mode
Set `DisplayMode` in `widescreen.cfg`, or pick it in the options menu:

- **`borderless`** (default) — a borderless window filling the monitor the game launches on, with a windowed D3D9 device behind it. Alt-tabs instantly and ignores `WindowWidth`/`WindowHeight`.
- **`fullscreen`** — switches the *display* to `WindowWidth` x `WindowHeight` (highest refresh rate available at that size) and fills it. Use it to run below your desktop resolution and let the monitor scale. The desktop is restored when you quit. If the adapter has no such mode, it stays at the desktop resolution, which is simply borderless. Note this is not an *exclusive-mode* device — see `notes/psobb-client-map.md` for why that cannot work on this client — so alt-tab is as safe here as anywhere else.
- **`windowed`** — a fixed-size titled window of `WindowWidth` x `WindowHeight`, centred.

The older `Windowed=0/1` key is still read for existing configs; `DisplayMode` wins when both are present.

Credits to [tofuman](https://github.com/tofuman0) for the offsets and [crosire](https://github.com/crosire) for the d3d8to9 project used as the base.

Several post-processing effects are implemented via shaders to improve graphical fidelity.  
These effects can be toggled by editing `widescreen.cfg`.

- **MSAA** (Multisampling Anti-Aliasing)  
Reduces aliasing, smoothing jagged edges.

- **SMAA** (Subpixel Morphological Anti-Aliasing)  
Further reduces aliasing at a subpixel level. More information in the [original research](https://www.iryoku.com/smaa/).

- **SSAO** (Screen Space Ambient Occlusion)  
Improves shadows by occluding ambient light according to the scene geometry.

- **Cel Shading**  
Improves the contrast of models and textures by emphasizing dark lines.

- **Depth of Field**  
Simulates a natural look by making far-away objects appear subtly out-of-focus while in contrast closer objects appear sharper.

- **High Dynamic Range Tone Mapping**  
Adjusts the color range of the scene to darken blacks and brighten whites, to more accurately replicate the deeper colors of a [CRT](https://en.wikipedia.org/wiki/Cathode-ray_tube) display for which the game's art was originally designed for. Colors will appear more vivid and less washed out on a modern LCD display. If you are using a CRT display, you might want to turn this feature off.

## LargeAssets
Increases the asset size limit from 0.59MB to 100MB. Allows loading large custom assets such as high definition texture packs and custom maps.

Credits to [Solybum](https://github.com/Solybum) for the patch.

## RightStickCamera
Adds right-stick camera control. Base PSO has no free camera — the right stick only navigates menus and the pad config's "Camera" binding is re-centre — so this is a camera being built, not a binding being exposed.

It does **not** rotate the view matrix. The client already has a full third-person follow camera with its own smoothing and map-geometry collision; this plugin hooks one call inside that camera's per-frame update and rotates the eye point the auto-camera just chose, about the point it is looking at. Everything downstream is derived from those two points, so the wall collision, the smoothing, the minimap heading, sprite billboarding, and camera-relative movement and lock-on all follow with no extra work.

It holds an **absolute world angle**, not an offset. The chase camera re-aims itself as you move, so an additive offset swings the view on its own -- harmful in combat. While the stick is deflected the plugin also rotates the eye directly onto that angle, **preserving whatever distance and height the client has chosen**, which is what makes it stop dead when you let go instead of rubber-banding. Distance, height and wall collision stay entirely the client's business.

Settings live in `widescreen.cfg`:

| Key | Default | Meaning |
|---|---|---|
| `RightStickCamera` | `0` | Master on/off. **Off by default** -- the right stick doing nothing is this client's existing behaviour, so players opt in. Exposed in the launcher as **Right-stick camera (modern controls)** and in `corellia-options.sh` on the Deck. Applied live. |
| `ChaseCam` | `0` | `0` Enabled -- eases back behind you as you move (25 deg/s, measured off Ephinea at 26). `1` Disabled -- holds the angle you give it. A stale `2` from the old three-mode list is migrated to Disabled. |
| `RightStickSensitivity` | `100` | Percent, scaling both turn speeds. |
| `RightStickSpeedSlow` / `RightStickSpeedFast` | `78` / `162` | Degrees/second below and above the split. |
| `RightStickSpeedSplit` | `50` | Percent deflection at which the speed steps up. |
| `RightStickDeadzone` | `10` | Percent of full stick travel ignored around centre. |
| `RightStickInvertX` / `RightStickInvertY` | `0` | Invert each axis. |
| `RightStickPitch` | `0` | Vertical look. Off by default -- see below. |
| `RightStickSnapWhileSteering` | `1` | Rotate `camera_source` directly while the stick is deflected, preserving the client's distance and height. This is what removes the lag; `0` falls back to commanding the desired point only, which trails ~25 deg behind the stick. |
| `RightStickSnapFrames` | `5` | Frames to ease onto the commanded angle when steering starts. Rotating the eye moves it sideways, so correcting the accumulated follow lag in one frame reads as a whip. |
| `RightStickRequireAttachedCamera` | `1` | Do not drive the camera when there is no character to follow -- the hook runs in **every** scene, so without this the stick swings the title screen, character select, ship select and the loading screen. |
| `RightStickAttachedFrames` | `10` | Frames the camera must have nothing attached before we believe it. Debounced so a transient null during a warp cannot drop the held angle mid-play. |
| `RightStickYieldToFocusCamera` | `1` | Hand the camera back whenever the client is directing it itself -- the close-up during a focused NPC conversation, and the focus camera a quest takes on entry. Detected two ways: the client zeroing its look-at lerp (`+0x1B8`), and the active camera controller switching to snap mode (neither lerp bit set at controller `+0x38`). The angle you held beforehand is resumed afterwards. |
| `RightStickYieldToMenus` | `1` | Ignore the pad while the **Start menu** is up, including anything opened from it (item pack, Pad Button Config). There the right stick navigates the menu, as it does on Ephinea, and the camera behaves exactly as if the stick were untouched. The chat menu and the Quick menu (R+Y) deliberately keep camera control. Detected from the main menu's own view state (`0x00A97F44`), the value that slides the 3D view aside when the menu opens. |
| `RightStickSteerHoldDistance` | `1` | While you steer **and** move, hold the camera's distance steady instead of following the client's own, which swings as you run. Without it, rotating continuously while running pumped the camera in and out (distance 8-88, four times the frame-to-frame movement of running with the stick idle). Seeded from the camera's actual distance when steering starts and released the moment either stops, so ordinary following and hits are unaffected. |
| `RightStickOrbitCharacter` | `1` | While you steer, rotate the camera around your **character** rather than around the point the game aims ahead of you while running (measured about 31 units ahead). Orbiting that look-ahead point made the camera's distance to you swing with the angle -- further when the camera was ahead of you, closer when behind -- which was the remaining pumping when rotating while running. The view still looks ahead; only the pivot changes, eased in and out. |
| `RightStickOrbitWhileHolding` | `1` | Keep that pivot on your character while the camera is merely **holding** an angle, not only while you steer, at the resting distance of **your zoom level** (read from the game's camera controller). Without it, running with the camera behind you in ChaseCam Disabled placed the camera around the look-ahead point on the far side of your character, so it sat far too close: median 27 units while running, against about 60 for an ordinary chase camera. Orbiting at the game's own distance instead overshot the other way (median 71, zooming out by ~30 every time you started moving), because that distance grows the moment you start running; the zoom level's distance does not. |
| `RightStickLagCompensation` | `100` | Percent. While the camera holds an angle around your character, aim it ahead along your movement by the amount it is about to trail behind, so it stays at your zoom level's distance while you run instead of drifting out when you run away from it (and in when you run toward it). Measured trailing: 0.279 s × your speed, about 11-13 units at a normal run. Capped at 25 units and switched off for warps and knockbacks. `0` turns it off. |
| `RightStickCameraLerp` | `0` | Override the client's own camera lerp (`+0x1BC`), percent per frame. **Leave at 0.** It is the distance/collision smoothing, not the angular lag; forcing it drives the eye into scenery. |
| `RightStickFollowNear` / `RightStickFollowFar` | `100` / `100` | Follow band, as a percentage of the chase camera's distance. Both `100` (the default, and the only configuration that has been measured) means the camera tracks rigidly at the client's own distance. |
| `RightStickFreezeChase` | `0` | Hold the eye distance and height while steering. Off -- the client owning distance is what fixed the framing jumping about between runs. |
| `RightStickReturnSpeed` | `25` | Degrees/second the camera drifts back behind you **while moving**. Set from `ChaseCam`; `0` holds the angle indefinitely. |
| `RightStickYawLimit` | `180` | Degrees the camera may sit from behind you. `180` (default) = no limit. |
| `RightStickAlwaysEngaged` | `0` | Take the camera immediately instead of on first stick touch. Set from `ChaseCam`. |
| `RightStickRecentreTrigger` | `1` | Which trigger recentres: `0` none, `1` LT, `2` RT, `3` either. |
| `RightStickRecentreMask` | `0` | Raw XInput button bitmask that also recentres, if a trigger is not what you want. |
| `RightStickSuppressMask` | `0x820` | Menu-state bits that mean "leave the camera alone". |
| `RightStickWallCollision` | `1` | Keep the camera out of walls while you are turning it. The game clamps the camera against a wall only when the path it was already heading along hit one, so swinging the camera sideways into a wall -- common in small rooms, rare outdoors -- used to put it inside the geometry and then snap it back. This runs the game's own wall test on the position each turn asks for. |
| `RightStickDoorCollision` | `1` | Stop the camera at doors and laser fences. The game's own camera collision only tests the level's fixed geometry, so panels are invisible to it; this tests the line from you to the camera against the same solid shapes that stop your **character**, which means an open door releases the camera automatically. Map objects only, so enemies never block it, and the camera is never pulled closer than 18 units. |
| `RightStickClientPadFallback` | `1` | When XInput reports no pad, read the sticks from the client's own decoded pad instead. This is what makes the camera work on a DualSense and other DirectInput-only controllers, which XInput cannot see at all. Sticks, buttons and the L2/R2 triggers, so the recentre control works here too — but `RightStickRecentreMask` then takes the **client's** bits, not XInput's. `0` = XInput only. |

### PS5 (DualSense) controllers — reproduced and fixed 2026-09-28

**The camera never engaged on a DualSense, because the pad is invisible to XInput.** Measured with one
connected: `XInputGetState` reports `ERROR_DEVICE_NOT_CONNECTED` for all four slots while the game plays
with that very pad, and the legacy joystick API sees it as Sony `054C:0CE6`. It is a DirectInput device,
so the plugin's XInput reads could never see it, whatever the plugin did.

**The fix reads the sticks from the client itself.** PSOBB decodes every pad it supports into its own
record, so using that covers DualSense and any other DirectInput controller at once. XInput stays the
primary source, so Xbox-style pads keep the behaviour they were tuned with; the client's record is used
only when XInput reports no pad. `RightStickClientPadFallback=0` restores XInput-only behaviour.

⚠ **If the camera spins on its own, or menus scroll by themselves, check your Right Analog bindings.**
Blue Burst stores the pad config **per character, on the server**, so one character can have Right Analog
bound to axes the pad never drives while another is fine with the same controller. The client then reads
those axes as permanently pegged: its own menus scroll (that happens with or without this plugin) and the
camera follows the stuck values. Set **Right Analog Left/Right = `PAD Z Axis`** and **Right Analog
Forward/Backward = `PAD Z Rotate`** in Options → Pad Button Config. The plugin also guards against this:
it will not use the client's pad until it has seen the sticks at rest at least once, so a stuck axis gives
a camera that does nothing rather than one that spins, and says so in the log.

**The recentre control works there too.** The same record carries the buttons, so L2 and R2 are mapped
onto the trigger fields and `RightStickRecentreTrigger` keeps its usual meaning. ⚠ `RightStickRecentreMask`
is the exception: on this path the bits are the **client's**, not XInput's — known ones are `0x0010` L1,
`0x0020` R1, `0x0040` L2, `0x0080` R2.

Two older notes this corrects: Xidi presenting an XInput pad *to the game's DirectInput* never made the
physical controller an XInput device for our own reads, and a fallback did **not** need its own
DirectInput enumeration — the client had already decoded the pad. (`g_joyState` remains a dead end: it is
the Pad Config capture buffer and freezes when that screen closes.)

**Vertical look is off by default.** It works and is clamped, but stacked on the chase camera's own
pitch the two end up solving for height at the same time and it reads oddly in play. Set
`RightStickPitch=1` to try it.

**The Start menu keeps the right stick.** While the Start menu is up — or anything opened from it, such
as the item pack or Pad Button Config — the camera ignores the pad entirely and behaves exactly as if the
stick were untouched, so the stick navigates the menu instead. That matches Ephinea. The chat menu (Y) and
the Quick menu (R+Y) are different on purpose: camera control stays live in both.

It is also why the **Right Analog** rows in Pad Button Config are ordinary, mappable bindings. An earlier
build greyed them out and labelled them `-- Camera --`, on the reasoning that the camera had taken the
stick. With the menu handed back, those bindings are live again wherever they matter. Nothing was ever
written to your key config either way.

**Turning is two fixed speeds, not proportional control.** Past the deadzone the camera turns at a
constant slow speed, stepping up to a constant fast speed past half deflection. That is measured from
Ephinea rather than invented: binning their camera's turn rate against actual stick deflection gives
two flat plateaus (~78°/s and ~162°/s) with a step near half, not a ramp.

It matters more than it sounds. Proportional control means a small nudge barely moves the camera and
the rate changes constantly under your thumb; two fixed speeds give a decisive, predictable rate for
fine aiming and a second one for spinning round.

**The toggle applies while the game is running.** Every setting here is re-read a few seconds after
`widescreen.cfg` changes, so switching between classic and modern controls in the launcher's Options
window takes effect without restarting the client and without reinstalling or re-patching anything.
Switched off, the plugin leaves the client's camera entirely alone — the hook stays in place so the
setting remains changeable, but it returns before reading or writing any camera state.

**The camera holds a world-space position, and only follows you loosely.** Inside the follow band it
does not move at all — you walk around inside a still frame, growing and shrinking, rather than being
welded to the middle of the screen. Only when you reach the near or far edge of the band does it move,
and only enough to put you back on the edge.

That distinction matters more than any of the rates. Recomputing the eye as *character + offset* every
frame looks identical while you stand still and is completely different in motion: it pins you to one
screen position and swings the whole world around you. `RightStickFollowNear`/`Far` set to `100` both
restores that older rigid behaviour if you want to compare.

## Two settings, not four

Only two decisions matter, and the launcher exposes exactly those:

- **Right-stick camera** — on or off. Off is classic PSO, and nothing is patched into the camera path.
- **Chase cam** — how the chase camera and you share control:

| Mode | Behaviour |
|---|---|
| **Enabled** | The chase camera stays in charge. You can swing the view, but it is reclaimed in under a second. Closest to stock PSO with a nudgeable camera. |
| **Hybrid** *(default)* | You aim it, and it eases back behind you over a few seconds of running. Holds while you stand still. |
| **Disabled** | The camera holds the angle you give it and never reclaims it. The chase camera still chooses distance and height. |

The individual keys (`RightStickReturnSpeed`, `RightStickAlwaysEngaged`, `RightStickFreezeChase`)
still work and **override** whatever the mode selected — the mode only supplies their defaults — so
tuning stays possible without adding more positions to the dropdown.

**The camera holds an absolute world angle, and it is not an offset from the chase camera.** Each
frame the plugin reads the angle the chase camera just chose and cancels it, so the view stays
exactly where you aimed it while you run and turn. The chase camera keeps full control of distance
and height; only yaw is taken over, and only once you have actually touched the right stick — until
then the client behaves exactly as it does without this plugin.

That is the point of a right-stick camera: aim the view with one thumb while positioning the
character with the other. An earlier build added a fixed *offset* to the chase camera's yaw instead,
which meant the view swung around on its own as the chase camera re-aimed itself — mildly odd while
exploring, actively harmful in combat.

`RightStickFreezeChase` (on by default) takes the chase camera out of the picture almost entirely:
once you take control, the eye holds the distance and height it had at that moment, so the camera
simply orbits your character. Measured over a play session, the chase camera moves the eye's height
barely at all (6–8 units) but swings its distance from 19 to 77 — that constant push-and-pull is
what makes the camera feel like it is fighting you, and this is what stops it.

Note what it does **not** turn off, deliberately: the look-at point still tracks your character, and
the client's own wall collision and camera smoothing still run downstream. Those are the parts of the
chase camera worth keeping.

`RightStickReturnSpeed` eases the held angle back behind you while you move, then hands the camera
to the chase cam once it arrives. It holds while you stand still, so looking around stationary works.
The default of 25°/s takes roughly 3–4 seconds to recover a 90° turn — matching the feel of Ephinea's
"Chase Cam: Hybrid". An earlier build shipped this at 90°/s, which was fast enough to fight the
player; the idea was sound, the rate was not. `0` disables the drift entirely.

`RightStickAlwaysEngaged=1` takes the camera on the first frame rather than waiting for you to touch
the stick, and re-frames on area changes. Combined with `RightStickFreezeChase=0` this approximates
Ephinea's "Chase Cam: Disabled" — a fixed world angle with the framing still chosen by the game.

**Recentring** hangs off the client's own Camera binding (`PAD BUTTON7` in the default pad config).
Because the offset is added on top of the chase camera, a recentre that does not also clear the
offset lands somewhere arbitrary; clearing it on the same press puts the camera where the player
expects. PSO sees Xidi's virtual pad, so "BUTTON7" is a Xidi mapper index rather than an XInput
button — under `StandardGamepad` that numbering puts the triggers at 7 and 8, which matches PSO's
defaults (Prev/Next Page on the shoulders), hence left trigger as the default.

Input comes from **XInput**, read directly, not from the game's own controller state. PSOBB's DirectInput device is opened `DISCL_EXCLUSIVE` so it cannot be shared, and the client's `DIJOYSTATE2` buffer turns out to be the Pad Button Config screen's binding-capture buffer — refreshed only while that screen is open, then frozen at its last value. Since this install ships Xidi (which exists to present an XInput pad to a DirectInput game), the physical controller is an XInput device by construction.

With no controller attached the plugin does nothing: XInput reports connection state explicitly, so "no pad" and "pad at rest" are different answers.

## PadChat

Send chat shortcuts from the pad, the way PSO GameCube did. Hold **RB** and press a D-pad direction:

| Chord | Shortcut | Corellia default |
|---|---|---|
| RB + Up | 13 | `$openbank` |
| RB + Right | 14 | `$what` |
| RB + Down | 15 | `$bank toggle` |
| RB + Left | 16 | `$killcount` |

A second chord, **LB** + D-pad, sends fixed text from `widescreen.cfg` instead of a shortcut slot
(all 16 slots are already taken by F1-F12 and the RB chord):

| Chord | Corellia default |
|---|---|
| LB + Up | `$openshop` (the tool shop, anywhere in a game) |
| LB + Down | `$opentekker` (the tekker, anywhere in a game) |
| LB + Left / Right | unset |

If both modifiers are held, the RB chord wins.

Blue Burst's pad cannot send chat shortcuts at all (its Pad Button Config has no chat action), and
nothing sends shortcuts 13-16 — F1-F12 cover 1-12. Text shortcuts go out as ordinary chat, so a
shortcut holding a server command runs it: this is how pad-only and Steam Deck players reach chat
commands. The defaults come from the server (newserv `BBDefaultChatShortcuts`), which fills only
*empty* slots; players can change any slot on the main menu's Shortcut screen, including to a Word
Select phrase or a Symbol Chat.

The chord runs right after the client's own F-key handler and passes the same checks (no menu, no
chat window, a local player), stands down while the Start menu is open, and goes through the
client's chat cooldown. Buttons are read from the client's own decoded pad, so any pad the game can
use works, DualSense included.

| Setting (`widescreen.cfg`) | Default | |
|---|---|---|
| `PadChat` | `1` | `0` turns the chord off |
| `PadChatModifier` | `0x20` | pad bit(s) to hold: `0x20` RB, `0x10` LB, `0x100` Back |
| `PadChatTextModifier` | `0x10` | the text chord's modifier; `0` turns it off |
| `PadChatTextUp`, `PadChatTextRight`, `PadChatTextDown`, `PadChatTextLeft` | `$openshop`, empty, `$opentekker`, empty | text to send (ASCII, up to 79 characters); empty sends nothing |
