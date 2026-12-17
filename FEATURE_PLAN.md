# AudioPad voice and soundboard fork plan

This fork keeps AudioPad as the desktop router and soundboard, and adds voice
processing as a separate local engine. MaskCue informs the desktop controls and
standard effects; OpenVoiceChanger is the reference for real-time RVC/ONNX
conversion and model management.

## First hotkey

`Numpad .` is reserved as a global stop-all-sounds key. The existing configurable
stop hotkey remains available as an alternative. Pitch controls should follow as
`Numpad -` (down one semitone), `Numpad +` (up one semitone), and `Numpad *`
(reset to zero). Keep the pitch target explicit with a setting for soundboard,
voice, or both; default it to soundboard so a hotkey never changes a live voice
unexpectedly.

## Current implementation

- Windows routes the selected physical mic and soundboard through one shared
  VB-Audio Cable endpoint. The speaker default stays unchanged, and additional
  virtual mic outputs are filtered out of AudioPad's output selection.
- `Numpad .` stops soundboards without stopping live mic passthrough.
- `Numpad -`, `Numpad +`, and `Numpad *` lower, raise, and reset pitch. Settings
  choose the soundboard or voice stream as the target. Soundboard pitch applies
  to newly started clips; the voice target synchronizes with the local engine.
- The Windows settings panel can disable raw mic loopback while OpenVoiceChanger
  is in use, then open the local studio with the selected mic and shared cable
  endpoint and saved pitch preselected. OpenVoiceChanger remains a separate
  process for now.
- Standard voice effects inside AudioPad, the model catalog, and Myinstants
  importing remain follow-up work described below.

## Product shape

- **Routing:** use one shared virtual microphone endpoint for the real mic,
  converted voice, and soundboard mix. Never chain multiple virtual cables.
  Leave Windows speaker/output defaults alone; the communication app selects
  this single mic endpoint once. AudioPad currently configures VB-Audio Cable
  and mirrors the selected physical mic into it. The setup now selects that
  exact same cable endpoint for soundboard injection. Add a loopback test and a
  clear restore action around that route.
- **Standard voice effects:** add low-latency pitch and formant controls, then
  noise gate, denoise, EQ, compressor, robot, telephone/radio, chorus, echo,
  and reverb. Save these as editable voice presets. Keep soundboard pitch and
  microphone pitch independent, and provide a monitor/mute control for each.
- **AI conversion:** run the OpenVoiceChanger inference service locally and
  connect it to AudioPad through a narrow audio-stream interface. Start with
  ONNX and RVC models; report unavailable runtimes before the user starts a
  stream. Keep model inference optional so the standard effects and soundboard
  still work without model downloads or a GPU.
- **Voice/model catalog:** provide searchable cards with model name, creator,
  framework, language, tags, hardware needs, license, and source link. Let users
  read the model's Markdown description in-app and preview supplied audio/video
  demos. Require explicit download/import, show file size and provenance, and
  never present a model as usable until its runtime requirements are met.
- **Soundboard catalog:** add a user-triggered Myinstants search/import flow.
  Preview before import, retain the source page and creator/title metadata,
  normalize audio on request, and save a local copy into the chosen soundboard
  folder. Keep manual file/folder import as the fallback for local clips.

## Suggested delivery order

1. Consolidate microphone, soundboard, and voice output onto one shared mic
   endpoint without changing speaker outputs; retain a safe rollback path.
2. Add live pitch changes for already-playing clips and polish the voice/soundboard target controls.
3. Add DSP voice presets and a low-latency monitor path.
4. Integrate the local OpenVoiceChanger engine and manual model import.
5. Add the model catalog and demo viewer, then Myinstants discovery/import.
6. Add per-game profiles, hotkey conflict checks, audio-device recovery,
   backups/export, and performance/latency diagnostics.

## More quality-of-life ideas

- Per-game profiles with automatic switching and profile-specific hotkeys.
- Hold-to-play, toggle/loop, fade-in/out, trim, and per-clip loudness matching.
- Per-sound local/remote volume, duck soundboards while speaking, and a
  separate monitor mute so previews never leak into chat.
- Search, tags, favorites, recently used clips, duplicate detection, and bulk
  rename/import.
- Hotkey conflict warnings, editable key capture, MIDI/Stream Deck support,
  and a visible panic-stop control.
- Input/output meters, clipping warnings, latency/CPU/GPU readouts, and a
  one-click audio self-test after device changes.
- Exportable profiles and model manifests so a backup can be restored without
  silently losing licenses, source links, or required model files.

## Licensing and provenance

AudioPad and MaskCue are GPL-3.0 projects. OpenVoiceChanger is MIT-licensed.
Keep upstream notices and licenses with reused code, and attach license/source
metadata to every imported voice model and sound. The combined application
should preserve the GPL-3.0 obligations for the AudioPad-derived distribution.
