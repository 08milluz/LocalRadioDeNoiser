# Third-Party Notices

This project's own source code is licensed under the MIT License. The project
also depends on third-party software with separate license terms.

## Included in the built application

### RNNoise

This project builds and links RNNoise into the application when
`DENOISE_ENABLE_RNNOISE=ON`.

- Upstream project: `https://github.com/xiph/rnnoise`
- Integrated via `FetchContent` in [CMakeLists.txt](C:\Users\edroc\Documents\Denoise RF Signal App\CMakeLists.txt:1)
- License: BSD 3-Clause style license as provided by the upstream `COPYING` file

Required notice text from RNNoise:

```text
Copyright (c) 2007-2017, 2024 Jean-Marc Valin
Copyright (c) 2023 Amazon
Copyright (c) 2017, Mozilla
Copyright (c) 2005-2017, Xiph.Org Foundation
Copyright (c) 2003-2004, Mark Borgerding

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

- Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.

- Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in the
documentation and/or other materials provided with the distribution.

- Neither the name of the Xiph.Org Foundation nor the names of its
contributors may be used to endorse or promote products derived from
this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE FOUNDATION
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

The RNNoise model data fetched during the build is distributed as part of the
RNNoise upstream package flow used by this project. When redistributing a build
that includes RNNoise, carry this RNNoise notice alongside your binary package.

### SpeexDSP

This project builds and links the SpeexDSP preprocessor/noise suppressor into
the application when `DENOISE_ENABLE_SPEEXDSP=ON`.

- Upstream project: `https://github.com/xiph/speexdsp`
- Integrated via `FetchContent` in [CMakeLists.txt](C:\Users\edroc\Documents\Denoise RF Signal App\CMakeLists.txt:1)
- License: BSD 3-Clause style license as provided by the upstream `COPYING` file

Required notice text from SpeexDSP:

```text
Copyright 2002-2008  Xiph.org Foundation
Copyright 2002-2008  Jean-Marc Valin
Copyright 2005-2007  Analog Devices Inc.
Copyright 2005-2008  Commonwealth Scientific and Industrial Research
                        Organisation (CSIRO)
Copyright 1993, 2002, 2006 David Rowe
Copyright 2003       EpicGames
Copyright 1992-1994  Jutta Degener, Carsten Bormann

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions
are met:

- Redistributions of source code must retain the above copyright
notice, this list of conditions and the following disclaimer.

- Redistributions in binary form must reproduce the above copyright
notice, this list of conditions and the following disclaimer in the
documentation and/or other materials provided with the distribution.

- Neither the name of the Xiph.org Foundation nor the names of its
contributors may be used to endorse or promote products derived from
this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
A PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE FOUNDATION
OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

## Listed but not included in the built application

### DeepFilterNet and DeepFilterNet3

This project includes a runtime adapter for DeepFilterNet and DeepFilterNet3,
but this repository does not compile or distribute DeepFilterNet source code,
model files, binaries, or Python/Rust packages.

- Upstream project: `https://github.com/Rikorose/DeepFilterNet`
- Upstream license: dual MIT or Apache-2.0

If a binary package bundles DeepFilterNet code, model files, or binaries, include
the applicable MIT or Apache-2.0 license text from that upstream project.

### RFWhisper

RFWhisper is not included, linked, copied, or distributed by this project.

- Upstream project: `https://github.com/JakenHerman/RFWhisper`
- Upstream license: GPLv3

RFWhisper can be useful as prior art and implementation inspiration, but direct
integration would require GPL-compatible licensing decisions for this app.

## External runtime dependency

### Qt 6

This project links against Qt 6 modules such as `Qt6::Widgets` and
`Qt6::Multimedia`, but this repository does not vendor Qt source code or Qt
binary packages.

- Upstream project: `https://www.qt.io/`
- Licensing model: commercial or open-source community licensing

Important redistribution note:

If you distribute binaries that bundle Qt libraries, you must also comply with
the license terms for the Qt build you used. For Qt Community Edition, the Qt
Company states that Qt is available under GPL or LGPL terms with associated
obligations, while commercial Qt is available under a separate commercial
license. In practice, that usually means carrying forward Qt's own license
texts and satisfying the requirements of the specific Qt license you selected.

Reference:

- Qt Licensing Overview: `https://www.qt.io/development/qt-framework/qt-licensing`

## Practical summary

- Your application code: MIT
- RNNoise code linked into the app: preserve the RNNoise notice above
- SpeexDSP code linked into the app: preserve the SpeexDSP notice above
- DeepFilterNet/DeepFilterNet3 adapter: no upstream DeepFilterNet code is
  distributed by this repo; include upstream MIT or Apache-2.0 notices if a
  packaged build bundles the runtime or model files
- RFWhisper: not included because direct integration would bring GPLv3 terms
- Qt runtime libraries you may ship with the app: include the Qt license texts
  from your Qt installation/package and comply with the chosen Qt license
