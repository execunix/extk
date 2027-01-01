# libec2 · libex2 · libexux Reference

[한국어](README.md)

Console apps use [libec2](../../libex2/CORE.en.md) for communication and event processing.
For graphical apps, [libex2](../../libex2/extk/extk2.h) provides the same APIs. The library also delivers input to widgets and updates the display.
Add [libexux](../../libex2/exux/README.en.md) for buttons, list views, and dialogs.

See [Integrated design and migration](../devnote/en/22_Integrated_Design.md) for library
selection and widget inheritance.
The [design guide](../../../DESIGN.en.md) covers storage lifetimes and the order of operations on
each thread.

| Category | Korean | English | See also |
| --- | --- | --- | --- |
| Fixed storage | [소스 SDK](../../libex2/SDK.md) · [워치](ko/api/ExWatch.md#init) · [큐](ko/api/ExWatch.md#post) · [스트림](ko/api/ExStream.md#preparebuffers) | [Source SDK](../../libex2/SDK.en.md) · [Watch](en/api/ExWatch.md#init) · [Queue](en/api/ExWatch.md#post) · [Streams](en/api/ExStream.md#preparebuffers) | Caller-owned I/O slots, post queues, and stream buffers |
| API | [API titles](ko/index-api.md) · [API index](ko/api/README.md) | [API titles](en/index-api.md) · [API index](en/api/README.md) | Public headers, call order, classes and members, arguments, return values, and C++17 examples |
| Console · libec2 | [Initialization](ko/api/ExModule.md#init) · [appcore](ko/app/appcore.md) | [Initialization](en/api/ExModule.md#init) · [appcore](en/app/appcore.md) | Common APIs in [excu2.h](../../libex2/excu/excu2.h) and communication tests |
| UX · libex2 | [Getting started](ko/api/README.md#libex2-시작하기) · [appdemo](ko/app/appdemo.md) | [Getting started](en/api/README.md#getting-started-with-libex2) · [appdemo](en/app/appdemo.md) | Window creation, widget input, focus, and screen updates |
| Input and callbacks | [ExPolyFunc](ko/api/ExCallback.md#expolyfunc) · [ExCallbackPool](ko/api/ExCallback.md#excallbackpool) · [Callback types](ko/api/ExCallback.md#excallbacktype) · [Input sequence](ko/api/ExCallback.md#ex_cbactivate) | [ExPolyFunc](en/api/ExCallback.md#expolyfunc) · [ExCallbackPool](en/api/ExCallback.md#excallbackpool) · [Callback types](en/api/ExCallback.md#excallbacktype) · [Input sequence](en/api/ExCallback.md#ex_cbactivate) | Event types, callback arguments, and return codes |
| Threads and synchronization | [Watch](ko/api/ExWatch.md) · [Threads](ko/api/ExThread.md) · [Mutexes](ko/api/ExMutex.md) · [ExEvCnt](ko/api/ExEvCnt.md) | [Watch](en/api/ExWatch.md) · [Threads](en/api/ExThread.md) · [Mutexes](en/api/ExMutex.md) · [ExEvCnt](en/api/ExEvCnt.md) | I/O monitoring, worker threads, and locking |
| Coordinates and images | [Rectangles](ko/api/ExBox.md) · [Regions](ko/api/ExRegion.md) · [Canvas](ko/api/ExCanvas.md) · [Images](ko/api/ExImage.md) | [Rectangles](en/api/ExBox.md) · [Regions](en/api/ExRegion.md) · [Canvas](en/api/ExCanvas.md) · [Images](en/api/ExImage.md) | Region operations, drawing buffers, and pixel copies |
| Class hierarchy | [libex2](ko/api/ClassHierarchy.md#libex2) · [Toolkit](ko/api/ClassHierarchy.md#libexux) | [libex2](en/api/ClassHierarchy.md#libex2) · [Toolkit](en/api/ClassHierarchy.md#libexux) | Base and derived classes, widget trees, and type information |
| libec2 / libex2 | [UTF-8](ko/api/ExIconv.md) · [ExModule](ko/api/ExModule.md) · [ExPath](ko/api/ExPath.md) · [Platform functions](ko/api/Platform.md) | [UTF-8](en/api/ExIconv.md) · [ExModule](en/api/ExModule.md) · [ExPath](en/api/ExPath.md) · [Platform functions](en/api/Platform.md) |
| libex2 | [Window titles](ko/api/ExWindow.md#settitle) · [Full screen](ko/api/ExWindow.md#showfullscreen) · [Links](ko/api/ExLink.md) · [Lifetimes](ko/api/ExLife.md) · [Streams](ko/api/ExStream.md) · [Sockets](ko/api/ExSocket.md) · [Focus](ko/api/ExFocusScope.md) · [Screen transforms](ko/api/ExScreenTransform.md) | [Window titles](en/api/ExWindow.md#settitle) · [Full screen](en/api/ExWindow.md#showfullscreen) · [Links](en/api/ExLink.md) · [Lifetimes](en/api/ExLife.md) · [Streams](en/api/ExStream.md) · [Sockets](en/api/ExSocket.md) · [Focus](en/api/ExFocusScope.md) · [Screen transforms](en/api/ExScreenTransform.md) | Common and UX-specific APIs in [extk2.h](../../libex2/extk/extk2.h) |
| libexux | [Buttons](ko/api/ExButton.md) · [Button groups](ko/api/ExButtonGroup.md) · [Dialogs](ko/api/ExDialog.md) | [Buttons](en/api/ExButton.md) · [Button groups](en/api/ExButtonGroup.md) · [Dialogs](en/api/ExDialog.md) | Toolkit API in [exux2.h](../../libex2/exux/exux2.h) |
| Hangul and UTF-8 | [Input events](ko/api/ExTextInput.md) · [Keyboard](ko/api/ExHangulInput.md) · [Field](ko/api/ExTextField.md) · [Layout](ko/api/ExTextLayout.md) · [Host](ko/api/ExHost.md) | [Input events](en/api/ExTextInput.md) · [Keyboard](en/api/ExHangulInput.md) · [Field](en/api/ExTextField.md) · [Layout](en/api/ExTextLayout.md) · [Host](en/api/ExHost.md) | Composition, commit, cancellation, grapheme boundaries, and drawing |
| Document editing | [Editor](ko/api/ExTextEditor.md) · [Document](ko/api/ExTextDocument.md) · [Clipboard](ko/api/ExClipboard.md) | [Editor](en/api/ExTextEditor.md) · [Document](en/api/ExTextDocument.md) · [Clipboard](en/api/ExClipboard.md) | Line numbers, selection, search, replacement, and undo |
| EXGL · Cairo | [AppGl](ko/api/AppGl.md) · [ExglSurface](ko/api/ExglSurface.md) · [Text alignment](ko/api/ExglText.md#align) · [Edit pixels](ko/api/AppGl.md#examples) | [AppGl](en/api/AppGl.md) · [ExglSurface](en/api/ExglSurface.md) · [Text alignment](en/api/ExglText.md#align) · [Edit pixels](en/api/AppGl.md#examples) | Partial redraws, pixel access, PNG input and output, and glyph conversion |
| Example | [Render buttons to PNG](ko/api/README.md#examples) | [Render buttons to PNG](en/api/README.md#examples) | Build and run [buttons.cpp](examples/buttons.cpp) and compare results at different window sizes |
| C++17 | [Run standalone examples](ko/api/README.md#독립-예제-실행) | [Run standalone examples](en/api/README.md#run-standalone-examples) | Extract and run any of 29 examples covering input, threads, messages, streams, sockets, drawing, and other topics |
| Applications | [App titles](ko/index-app.md) · [App reference](ko/app/README.md) | [App titles](en/index-app.md) · [App reference](en/app/README.md) | Syntax, options, controls, settings, files, exit status, and build and run examples |

## Build and input checks

| What to check | Korean | English |
| --- | --- | --- |
| Text layout and ICU settings by platform | [Build environments](ko/app/README.md#글자-배치와-빌드-환경) | [Build environments](en/app/README.md#text-layout-by-build-environment) |
| Halfwidth Hangul jamo and NFC normalization | [Run the C++17 example](ko/api/ExTextLayout.md#한글-자모와-nfc-확인하기) | [Run the C++17 example](en/api/ExTextLayout.md#check-hangul-and-nfc) |
| Focus navigation and saving edits | [Validation](ko/api/ExTextField.md#commit) · [Editor search](ko/app/extkbldr.md#텍스트-파일-열기와-검색) | [Validation](en/api/ExTextField.md#commit) · [Editor search](en/app/extkbldr.md#open-and-search-text-files) |

The [EXTK.API examples and related APIs](../extk.api/README.en.md#read-the-code-alongside-the-examples) illustrate widget coordinates, image queries, timers, and input playback.

## Applications

Each app walkthrough traces the sequence of function calls that handle a communication request or an input event. The source code linked from each installment shows how the app stores its state and which algorithms process the data.

- [appcore](en/app/appcore.md) tests `libec2` event handling and communication without a GUI. [TCP round trip (Korean)](ko/app/appcore-01.md) · [TCP round trip (English)](en/app/appcore-01.md)
- [appdemo](en/app/appdemo.md) demonstrates the basic widget tree, events, menus, and popups. [EXGL packs and build options (Korean)](ko/app/appdemo.md#exgl) · [EXGL packs and build options (English)](en/app/appdemo.md#exgl) · [Code walkthroughs (Korean)](ko/app/appdemo.md#구현-따라가기) · [Code walkthroughs (English)](en/app/appdemo.md#implementation-walkthrough)
- [appdemo2](en/app/appdemo2.md) demonstrates list views, robot animation, and input recording and playback on X11, fb0, and Windows. [Code walkthroughs (Korean)](ko/app/appdemo2.md#구현-따라가기) · [Code walkthroughs (English)](en/app/appdemo2.md#implementation-walkthrough)
- [appcai](en/app/appcai.md) displays video streams in a grid and plays audio from the selected channel. [Grid layout and audio channel selection (Korean)](ko/app/appcai-01.md) · [Grid layout and audio channel selection (English)](en/app/appcai-01.md)
- Play [apptetris](en/app/apptetris.md) with the keyboard and buttons on X11 and [Windows](en/app/apptetris.md#build-and-run-on-windows), or save the initial screen with a fixed seed. [Code walkthroughs (Korean)](ko/app/apptetris.md#구현-따라가기) · [Code walkthroughs (English)](en/app/apptetris.md#implementation-walkthrough)
- [extkbldr](en/app/extkbldr.md) validates XML screens, renders PNG images, and generates C++ code. [Code walkthroughs (Korean)](ko/app/extkbldr.md#구현-따라가기) · [Code walkthroughs (English)](en/app/extkbldr.md#implementation-walkthrough)

## Development history

[Building and publishing the bilingual GnuBoard reference](web/README.en.md)

[Build and use](../../libex2/exux/README.en.md) · [Change log](libexux.en.md) · [Implementation notes](../../libex2/exux/workmemo.en.md) · [Development notes and rendering experiments](../devnote/en/README.md)
