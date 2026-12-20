# Licensing and provenance
Stack-chan declares Apache-2.0 in its package metadata (local version 2.1.0). See https://github.com/stack-chan/stack-chan and https://www.apache.org/licenses/LICENSE-2.0 .
Moddable source changes in patches retain applicable upstream terms: LGPL-3.0-or-later for files-vfs.c, setup-target.js and xsPlatform.c, with additional Apache-2.0 notices in xsPlatform.c (Moddable Tech, Inc.; Shinya Ishikawa; Marvell; Kinoma). See https://github.com/Moddable-OpenSource/moddable/tree/2d54ac4308501a03f45d4fcfe33beee45ee44ac4/licenses . Preserve upstream headers when applying patches. License texts and NOTICE are provided here. No complete upstream firmware, binary, private MOD or credentials are distributed.
Original research notes and standalone diagnostic/test contributions are released under Apache-2.0; changes to upstream files follow their upstream licensing. No warranty. See LICENSE.

## Audio research patches

`audio-research/patches/01-moddable-audio-output.patch` modifies the Moddable `audioout-esp32.c` driver (© 2024–2026 Moddable Tech, Inc., LGPL-3.0-or-later). `02-stackchan-opus-output.patch` modifies `esp32-opus-decoder.c` (© 2026 Shinya Ishikawa, Apache-2.0). Preserve headers on application. The standalone FIFO/tempo examples, tests and original research text follow the repository license.
