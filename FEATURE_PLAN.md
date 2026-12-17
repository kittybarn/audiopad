# AudioPad voice and soundboard fork plan

This fork keeps AudioPad as the desktop router and soundboard, and adds voice
processing as a separate local engine. MaskCue informs the desktop controls and
standard effects; OpenVoiceChanger is the reference for real-time RVC/ONNX
conversion and model management.

## First hotkey

`Numpad .` is reserved as a global stop-all-sounds key. The existing configurable
stop hotkey remains available as an alternative. `Numpad -` and `Numpad +`
change pitch by one semitone, and `Numpad *` resets it to zero. The setting
chooses the soundboard or voice target; it defaults to soundboard so a hotkey
never changes a live voice unexpectedly.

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
- The OpenVoiceChanger fork supplies adjustable DSP effects, RVC/ONNX AI
  conversion, manual model uploads, and a Hugging Face browser with model cards
  and repository demo media.
- AudioPad now has a Myinstants sound browser with search, preview, explicit MP3
  import into a chosen soundboard folder, and a source metadata sidecar.
- One packaged app and direct in-process voice-engine integration remain future
  work; AudioPad currently launches the separate local OpenVoiceChanger studio.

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
- **Voice/model catalog:** the OpenVoiceChanger fork searches public Hugging Face
  repositories, shows tags, popularity and license metadata, displays `README.md`
  and repository audio/video, and imports explicitly selected supported files.
  Expanded hardware-readiness badges and runtime-aware recommendations remain
  useful next steps.
- **Soundboard catalog:** AudioPad now offers user-triggered Myinstants search,
  preview, source-page linking, multi-select MP3 import into a chosen folder,
  and per-clip source metadata. Whole-board import, creator details, and optional
  audio normalization remain future polish.

## Suggested delivery order

1. [x] Consolidate microphone and soundboard output onto one shared mic
   endpoint without changing speaker outputs; retain a safe rollback path.
2. [partial] Add live pitch changes for already-playing clips and polish the
   voice/soundboard target controls. Voice pitch updates live; soundboard pitch
   currently applies to newly started clips.
3. [partial] Use OpenVoiceChanger's DSP effects and voice presets through its
   local studio; direct in-process monitor integration remains future work.
4. [partial] Integrate the local OpenVoiceChanger studio and manual model
   import. The service remains a separate process that must be started first.
5. [x] Add the Hugging Face model catalog and demo viewer, plus Myinstants
   discovery, preview and multi-clip import.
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
