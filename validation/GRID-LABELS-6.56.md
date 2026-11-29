# Device names on the routing grid

November 29, 2026. Parent candidate fc63061ae292cccc7c6324eab014fdd742f99769. The four grid rows now use the former Gig View space while editing. Every populated slot draws its device name below the rounded-square icon. Names can wrap to two lines. Inactive status appears beneath the name. Empty slots leave the signal line visible. The header grid-engine shortcut, slot bypass and preset selectors remain available.

The native Linux JUCE 8.0.10 Review executable was rebuilt, including all four project translation units after the editor header changed. The processor audio suite passed, including sample-offset MIDI and preset recall. The focused voicing review passed and the full GUI review with the explicit --headless-layout option passed, producing 204 PNGs. That option omits only the standalone native window test. The normal review invocation still stops at F11 fullscreen entry in this headless environment. Default CI retains the assertion.

Snapshot checks now verify that each populated cell has room for its name and renders visible pixels there. The updated category regression checks every category ID through Chordal Resonator. The GUI suite also exercised wire selection and editing, parameter controls, bypass, removal, and the Shred Lead preset round trip.

- [Voicing at 2560 × 1440](grid-labels/chord-voicing-2560.png)
- [Voicing at 822 × 600](grid-labels/chord-voicing-822.png)

Physical fullscreen and Windows package validation remain pending. No DSP or preset-format changes, Windows run, branch promotion or installer release in this candidate. Next verification includes a real Windows window manager, pluginval, startup, installer and artifact checks after the Actions quota hold.
