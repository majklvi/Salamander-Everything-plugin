# Build and run Everything Search

Everything Search 0.5.4 has x64 packages for Altap Salamander 4.0, Open Salamander 5.0 and Open Samandarin 0.17. It queries a running Everything 1.4 or 1.5 instance selected in Settings. Both SDK clients and their license notices are built into the plugin. Install and run an IPC-capable Everything edition in the same Windows session. [Everything SDK](https://www.voidtools.com/support/everything/sdk/) · [File action and sort tests](milestone-4.md)

## Build

Use Windows x64 with Visual Studio 2026, its Desktop development with C++ workload, a Windows SDK, Python 3 and CMake 4.2 or later for the Visual Studio 2026 generator. Run these PowerShell commands from the plugin repository. The checkout supplies the headers. CMake checks the contents of the seven headers against the pinned revision. [Visual Studio generator](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2018%202026.html) · [Upstream native plugin SDK](https://github.com/KRtkovo-eu-AI/salamander/tree/7382688b9ba1c9471a27b19f36beba65825b2940/src/plugins/shared)

```powershell
git clone --filter=blob:none --sparse --branch 5.0-samandarin-0.16 https://github.com/KRtkovo-eu-AI/salamander.git out/samandarin
git -C out/samandarin sparse-checkout set src/plugins/shared
git -C out/samandarin checkout --detach 7382688b9ba1c9471a27b19f36beba65825b2940
$sdk = (Resolve-Path 'out/samandarin/src/plugins/shared').Path
cmake -S . -B out/build -G "Visual Studio 18 2026" -A x64 "-DSAMANDARIN_SDK_DIR:PATH=$sdk"
cmake --build out/build --config Release --target EverythingSearch --parallel 1
```

If you already have the pinned headers, set `$sdk` to that directory and run the last two commands. The loadable file is **`out/build/Release/everything-search.spl`**.

## Interface languages

Building the plugin also builds 33 resource-only DLLs in `Release/lang`. Keep this directory beside the SPL. Both use the same numeric file version. The plugin calls the 0.16 SDK�s `LoadLanguageModule` at startup. Samandarin chooses the module for its active language and owns its lifetime. Samandarin 0.17 supports this layout for third-party plugins. [Host language loader](https://github.com/KRtkovo-eu-AI/salamander/blob/0e9401c18bc17b7d24db069e93160b82d1fa36d2/src/langpack.cpp)

Edit the UTF-8 catalogs under `lang/`. Keep each catalog�s keys in sync with English and preserve numbered placeholders such as `{1}`. The resource generator validates these before compiling the string table and the two dialog templates. `locales.json` records the module names and Windows language IDs used by Samandarin. Build and install the SPL and SLGs together after changing a catalog. The manual is compiled separately in English. Run `python tests/localization/verify.py out/build/Release/everything-search.spl` to compare every compiled string with its catalog, check the dialog resources and verify the language and version records.

### Altap Salamander 4.0 and Open Salamander 5.0

Use one source tree and a separate build directory for each host. CMake verifies the seven SDK headers for the selected revision. The two classic builds share the two-panel editor and file-action adaptations. Each checks the host interface version at startup.

| CMake host | Plugin interface | Pinned SDK directory |
| --- | --- | --- |
| `altap4` | 102 | [Altap 4.0 headers, tag SDK-4.0](https://github.com/lejcik/as-sdk4-unofficial/tree/39f867849800df4c47c8ae769c849b76694cd971/salamand/plugins/shared) |
| `open5` | 103 | [Open Salamander 5.0 headers](https://github.com/OpenSalamander/salamander/tree/a201fa3cc708c74dc1f4eea7032e0758840447a1/src/plugins/shared) |
| `samandarin` (default) | 106 | [Open Samandarin 0.16 headers](https://github.com/KRtkovo-eu-AI/salamander/tree/7382688b9ba1c9471a27b19f36beba65825b2940/src/plugins/shared) |

```powershell
git clone --depth 1 --branch SDK-4.0 https://github.com/lejcik/as-sdk4-unofficial.git out/sdk-altap4
git clone --filter=blob:none --sparse https://github.com/OpenSalamander/salamander.git out/sdk-open5
git -C out/sdk-open5 sparse-checkout set src/plugins/shared
git -C out/sdk-open5 checkout --detach a201fa3cc708c74dc1f4eea7032e0758840447a1
$sdkDirs = @{altap4 = 'out/sdk-altap4/salamand/plugins/shared'; open5 = 'out/sdk-open5/src/plugins/shared'}
foreach ($target in $sdkDirs.Keys) {
    $sdk = (Resolve-Path $sdkDirs[$target]).Path
    $build = "out/ports/build/$target"
    cmake -S . -B $build -G "Visual Studio 18 2026" -A x64 "-DSALAMANDER_HOST=$target" "-DSALAMANDER_SDK_DIR:PATH=$sdk"
    cmake --build $build --config Release --target EverythingSearch --parallel 1
}
```

Each build produces `Release/everything-search.spl` and a sibling `lang/` directory. With an HTML Help compiler configured, run `cpack -C Release --config "$build/CPackConfig.cmake" -B "$build"` for each target. Each ZIP filename includes the host name, host version and x64 architecture. Extract the appropriate ZIP into the corresponding host installation.

### Version 0.5.3 drive menus and viewer navigation

Altap Salamander 4.0 x64 initially showed the cached 0.5.2 registration after updating the files. **Test** in Plugins Manager loaded 0.5.3 and enabled **Show Everything Search item in Change Drive menu and Drive bar**. Unchecking it, unloading and loading the plugin again preserved the unchecked state. Re-enabling it restored the magnifier in the drive bar and the item in both menus. Alt+F1 opened the search in the left panel and Alt+F2 opened an independent search on the right. Open Salamander 5.0 x64 also opened both menus and retained separate queries. F1 in its search field displayed the new drive-menu instructions from the English CHM.

Samandarin's development branch `release/5.0-samandarin-0.17` was checked at `0e9401c18bc17b7d24db069e93160b82d1fa36d2`. PictView and the internal viewer can navigate a disk Branch View. Opening a file from a plugin file system passes a source ID and file index of `-1`. The public viewer enumeration service reads an existing source and has no method for registering an Everything result list. [Disk Branch View viewer support](https://github.com/KRtkovo-eu-AI/salamander/pull/864) | [FS viewer launch](https://github.com/KRtkovo-eu-AI/salamander/blob/0e9401c18bc17b7d24db069e93160b82d1fa36d2/src/zip.cpp#L6575-L6585) | [Enumeration service](https://github.com/KRtkovo-eu-AI/salamander/blob/0e9401c18bc17b7d24db069e93160b82d1fa36d2/src/plugins/shared/spl_gen.h#L918-L945)

The same Samandarin ZIP opened independent left and right queries through the drive menus in 0.16 and 0.17. Clicking the drive-bar magnifier in 0.16 returned focus to the current query. On the 0.17 revision above, a test index contained two different bitmaps called `ES053Viewer.bmp` in `Alpha-red` and `Beta-green`. From disk Branch View, Space in PictView moved from Alpha-red to Beta-green, and Backspace returned to Alpha-red. From the Everything FS, F3 opened the configured PictView on the correct file. With both matches visible in the panel, PictView reported `No more images available`. Choosing PictView through View With gave the same result. The internal viewer also kept the original file after Next and Previous.

### Samandarin 0.17 FS viewer source

Samandarin 0.17 includes the FS viewer source service. The SDK header `src/plugins/shared/spl_fsviewersource.h` declares `Salamander.FSViewerSource` 1.0. Everything Search 0.5.4 queries it at runtime and still builds against the pinned 0.16 SDK. The service adds no methods to existing SDK interfaces. It copies the visible files and marks, starts the viewer chosen by the normal F3 or View With command, and serves the existing viewer enumeration API. Each Everything search panel owns a source. A successful open on a different list of at least two files replaces it. Leaving the search path or closing the search releases it.

#### Released Samandarin 0.17 acceptance, December 9, 2026

The official Open Samandarin 0.17 x64 ZIP ran with Everything Search installed from `EverythingSearch-0.5.4-dev-Open-Samandarin-0.17-x64.zip` in an isolated portable configuration. The plugin ZIP SHA-256 was `c7950ea7b1a253dac3baf08c7f130c99f4befb27d4af0f4392be212101f228af`. The host recorded plugin version 0.5.4. The result-identity test, the missing-source test and the compiled resource check for all 33 language modules passed. [Open Samandarin 0.17 release](https://github.com/KRtkovo-eu-AI/salamander/releases/tag/5.0-samandarin-0.17)

- **PictView 2.29.** `exact:ES053Viewer.bmp` returned two valid images with the same name in different folders. F3 opened the green image in Beta-green. Space opened the red image in Alpha-red. Backspace returned to the green image. The full path and image changed on each transition.
- **Internal Viewer.** `exact:ES053DriveMenu.txt` returned two documents in different folders. F3, Space and Backspace showed Beta-green, Alpha-red and Beta-green, respectively. The full path and displayed text matched on each transition.
- **English help.** F1 in the query field and Help in the plugin menu opened the packaged CHM. The Working with results topic described version 0.5.4 and both navigation shortcuts.

#### Initial SDK integration acceptance

| Samandarin 0.17 x64 test | Observed result |
| --- | --- |
| F3 on the first of two `ES053Viewer.bmp` matches in different folders | PictView 2.28 opened Beta-green. Space opened Alpha-red. Backspace returned to Beta-green. |
| F3 on the first of two `ES053DriveMenu.txt` matches | Internal Viewer showed Beta-green, Alpha-red and Beta-green again after Space and Backspace. The full path and text changed together. |
| PictView with bitmap and text matches in one list | Backspace at the first image skipped the preceding text files. After leaving the Everything path, Space kept the current image and reported that no more images were available. |
| Same development plugin in upstream 0.17 without the service | F3 opened the focused result in PictView using the single-file path. |

F1 opened the installed CHM. The Working with results topic included the new Space and Backspace instructions.

#### Merged 0.17 branch acceptance, December 1, 2026

The unmodified Samandarin development branch at `3a4ef3d1bfbad280fb1bbde62780f62cf40d6c3e` was built in Release x64. Everything Search was installed from `EverythingSearch-Samandarin-0.17-viewer-qa-x64.zip` in a portable profile. The ZIP SHA-256 was `904a51194633addd942cb48de01e64c285fc342a499316e76310e16249bde5d2`. PictView 2.28 used the same viewer binary as the earlier local test. Its source was unchanged between the two tested revisions. All 33 language modules in the extracted ZIP passed the compiled resource check.

- **PictView.** From `exact:ES053Viewer.bmp`, F3 opened the first match in Beta-green. Space opened Alpha-red and Backspace returned to Beta-green. The title showed each full path.
- **Internal Viewer.** From `exact:ES053DriveMenu.txt`, F3 opened Beta-green. Space opened Alpha-red and Backspace returned to Beta-green. The full path and visible document text matched on both transitions.
- **Two viewers from one panel.** With PictView open, changing the same panel's query from the bitmap matches to the text matches still let PictView navigate its original list. Opening the text viewer from the new list invalidated the earlier source. The first PictView window stayed on Beta-green and displayed `No more images available` on Space while the text viewer could navigate its list.

### Classic x64 acceptance checks, November 29, 2026

Each host loaded the SPL and English SLG from its extracted 0.5.2 ZIP. A named Everything 1.4.1.1032 instance indexed two real text files in a test folder. The directory in the opposite panel was kept separate from that folder.

| Host | Open search | Query and observed result | Open file |
| --- | --- | --- | --- |
| Altap Salamander 4.0 x64 | Plugins > Everything Search > Open search, left panel | `exact:ES-Altap40-panel-verify.txt` returned 1 of 1, 88 bytes, with its indexed parent directory | Down focused the native list. Enter opened the file in Notepad. Its title and document text identified the Altap fixture. |
| Open Salamander 5.0 x64 | Ctrl+Shift+E, right panel | `exact:ES-Open50-panel-verify.txt` returned 1 of 1, 87 bytes, with its indexed parent directory | Down focused the native list. Enter opened the file in Notepad. Its title and document text identified the Open Salamander fixture. |

Altap used the original Fine-signed executable from the 4.0 x64 distribution. Its bundled Encrypt & Decrypt plugin occupied the default search shortcut. Open Salamander used the upstream SDK revision listed above for both host and plugin. The test host changed one configuration-root string in `src/mainwnd2.cpp` to keep its registry settings separate from the existing 5.0 profile. All other host source files matched upstream, including the plugin loader and panels. Both editors opened the installed English Getting started topic with F1. The Altap Plugins menu opened the same manual through Help.

With a narrow left panel in Detailed view, the query `ESCompactQA` returned two long filenames that differed only at the end. With **Shorten long names and parent folders** enabled, both hosts showed the same name prefix followed by three dots and kept the end of the parent folder visible. Clearing the option widened Name and restored horizontal scrolling. Re-enabling it and selecting **Extension** displayed `txt` in a separate Ext column on both rows. Enter opened the second row (`BETA.txt` suffix) from Altap and the first (`ALPHA.txt` suffix) from Open Salamander. The titles and document contents in Notepad confirmed both identities. In Altap, F1 in Settings opened the updated shortening instructions from the packaged CHM.

Both classic packages passed the 33-language resource check, and their SPL exports returned 102 and 103 respectively. The Samandarin control build returned 106. The result-identity and prerequisite regression suites passed for all three targets.

## Install and open

### Plugins menu icon

Open Samandarin 0.16 x64 loaded the same Release plugin in three isolated profiles. With both Everything versions running, the **Everything Search** entry in the **Plugins** menu showed an orange magnifier for the explicit 1.4.1.1032 source and a red-orange magnifier for the explicit 1.5.0.1424b source. A third profile explicitly selected 1.4 and loaded the plugin after the portable 1.4 instance exited. The menu entry had no icon even though 1.5 was still running.

1. Copy the `.spl` and the adjacent `lang` directory to a directory where they can stay. In the x64 host, open **Plugins → Plugins Manager**, choose **Add**, and select the file. [Open Samandarin 0.16 release](https://github.com/KRtkovo-eu-AI/salamander/releases/tag/5.0-samandarin-0.16)
2. Activate the desired panel. Invoke **Plugins → Everything Search → Open search**. The empty field invites you to type. To move an existing search into its own window, detach its unlocked tab or detach the right panel. [Detached panel instructions](milestone-2.md#reproduce-the-first-click-test)
3. Type an Everything expression such as `ext:pdf invoice` or `exact:salamand.exe`. The results depend on your index. The plugin requests the first 200 hits in name order and clearing the text clears the list. If the panel reports that the index is loading or Everything is unavailable, restore the default instance and invoke **Open search** again to retry the same text. Navigate to a disk folder to leave the search. Use Plugins Manager to unload the plugin before replacing its binary.

Press **Ctrl+Shift+E** to open the search field in the active panel. From the results, the same shortcut resumes the existing query. While editing, **Down** or **Enter** focuses the first result in the current sort order. An empty result set leaves the caret in the field. **Esc** returns focus to the list and preserves the query. **Tab** switches panels. **Alt+Left** goes back one entry in the active panel's directory history, including while typing.

Before the 0.5.4 fix, setting the left panel to Brief on the released Samandarin 0.17 x64 (the Altap 4.0 export stores `View Type` 1) opened the Everything file system without a search field. Switching the open panel to Detailed restored the field, and `exact:ES053DriveMenu.txt` returned both test files. Turning off Left > Show > Header Line also hid the field. Turning it back on restored the field with the same query.

The corrected 0.5.4 development ZIP (SHA-256 `500d1a342ddffe8f0a2858c2777744d119a0c12eb6f8a10ef0e11806a940b8e2`) was checked in the official Samandarin 0.17 x64 release. In the left panel, the export values `View Type` 1 and `Header Line` 1 selected Brief. In the right panel, Detailed was set with `Header Line` 0. Ctrl+Shift+E opened and focused the field in each panel without changing its layout. Each query returned two files, and both queries remained visible. F3 followed by Space and Backspace navigated the text results in Internal Viewer and the bitmaps in PictView. Switching the live left panel to Detailed with visible headings preserved the query and results. The packaged English help opened from F1 and the plugin menu.

### Keyboard checks in Open Samandarin 0.16 x64

The x64 Release plugin was tested in the main window of an isolated 0.16 installation on November 27, 2026. Its SHA-256 was `03E580C52DB962BBCD1022E1F35766E8D7624EE15FB3C569358B036552D1318E`.

| Check | Observed result |
| --- | --- |
| Open with Ctrl+Shift+E | From the left disk folder, the shortcut opened the search. Typing immediately entered `exact:salamand.exe` in the focused edit. |
| Enter results with Down | With that query populated, Down moved keyboard focus from the edit to the left native results list (control 950). |
| Resume with Ctrl+Shift+E | From the results list, the shortcut focused the existing edit. Typing appended ` file:` to the original query. |
| Switch with Tab | From the edit, Tab focused the right disk panel. A second Tab returned to the left results list with the query intact. |
| Go back while typing | After resuming the edit and appending `s`, the focused field contained `exact:salamand.exe file:s`. A single Alt+Left returned to the original disk folder, `out\host-test\left`, with the left list focused and the search field gone. |

With a result focused in the list, **Enter** opens that file or navigates into that directory. Use **Plugins → Everything Search → Open containing folder** to focus the item in its parent disk folder. **Plugins → Everything Search → Settings… → Current search order** selects which 200 results Everything returns. Choose any result column and use the **Descending** checkbox to reverse its order. For most opened first, choose **Run count** and check **Descending**. [Run-count ordering and live tests](result-metadata.md#most-opened-first) · [Ordering and row identity](milestone-4.md)

To change which file details appear, use **Plugins → Everything Search → Settings…**. A check mark means the column is enabled in all Everything Search panels. A fresh profile shows Name and Date modified. Date modified, Date created and Date accessed can be enabled independently. Size, Parent folder and the remaining fields are opt-in. Choose **OK** to apply the selected columns to open searches. Samandarin saves the choice with its configuration. [Column descriptions and examples](result-metadata.md)

## Reproduce the focus check

Use two indexed filenames that share a prefix, then type enough of the prefix to show both. Click and release **once** on Name and observe the new order before pressing another key. Type the next shared character without clicking the field. Verify the updated field value and both filenames. Earlier versions used fixed invoice fixtures. [Original focus tests](milestone-2.md) · [Live query tests](milestone-3.md)

## Observations in the 0.16 host

The following observations are from milestone 1, version 0.1.0. Tests ran on Windows in an isolated portable copy of Open Samandarin 0.16 x64, using a separate profile and empty disk folders. The Release artifact built with MSVC 19.51, CMake 4.4.3 and Windows SDK 10.0.26100.0. Its SHA-256 was `04c630e1b21c99a722f56e5f3200a03ac60f2ee6fb62a8d5a4d3e97ab69f4373`. Inspection of the binary confirmed x64 and the three SDK exports, `SalamanderPluginEntry`, `SalamanderPluginGetReqVer` and `SalamanderPluginGetSDKVer`. [Milestone 2 report](milestone-2.md)

| Check | Observed result |
| --- | --- |
| Load and open | The host loaded the plugin and exposed **Everything Search → Open search**. Invoking it on the left opened the results filesystem, with the edit above the original Name heading and all three entries visible. The right panel continued showing its disk folder. |
| First click and next character | With `invoic` in the edit, the order was `invoice-a.pdf`, `invoice-b.pdf`. One click on Name reversed it. The focused control was still the edit. Pressing `e` without clicking again produced `invoice` and kept both rows in the reversed order. |
| Filtering and text editing | `invoice-a` showed one fully visible file. Keypad `+` appended a literal character and produced the empty-list message. Selecting and deleting that suffix restored the single match. Copying the last `a`, moving to the end and pasting produced `invoice-aa`. |
| Resize and switch | Two splitter drags changed the panel width while the header and first row stayed at the same height. Maximizing the frame from 1764 × 836 to 2370 × 1152 and restoring it preserved a single strip. Switching to the opposite panel withdrew the strip. Returning restored the query. |
| Right panel and tabs | Opening search on a second right-side tab and typing `note` showed only the `notes` folder. Its sibling disk tab used the full list rectangle. Returning to the search tab restored the field, query and folder on the right, with keyboard focus still in the list. |
| Change the view | Brief view removed the field and used the freed row. Selecting Detailed again restored one strip, the original query and the sole result. |
| Close, unload and reload | Back returned to the disk folder. The two panel headers aligned again. Plugins Manager changed the plugin's loaded state from Yes to No after unload. Invoking Open search reloaded it and restored the three samples with a fresh focused field. |
| F5 and F8 | On the Release build, both keys left the edit focused with the same query and neither opened a host dialog. The separate diagnostic check below verified delivery. |

Two checks used a separate instrumented build of the same plugin in the isolated host. The diagnostic edit received F5 and F8 as `WM_KEYDOWN` values 116 and 119 while it had focus and the popup was active. The frame's command trace recorded zero Copy or Delete commands during that sequence. For selection, a diagnostic key requested a real filesystem refresh through `PostRefreshPanelFS`. Before the refresh the selection spanned offsets 0 through 9 (exclusive). After `ListCurrentPath` completed and control returned to the message loop, both offsets, keyboard focus and popup activation were unchanged. The Release artifact identified above is the uninstrumented build.

## Native panel filter

Ctrl+F12 opens Samandarin's Filter dialog from the query field or the results. The mask applies to the results returned by Everything (up to 200 by default, configurable under **Maximum results**). To restrict the entire index before Everything selects the page, include the condition in the query field (for example, `ext:pdf`). With a panel mask active, the information line reports the visible count against the total returned by Everything.

In Open Samandarin 0.16 x64, a file-only query for the test installation directory returned 47 files. Opening Ctrl+F12 while the query field had focus and applying `*.exe;vcruntime*` left exactly `salamand.exe` and `vcruntime140.dll`. The information line showed **2 of 47**. Clicking **Size** placed the 124,544-byte DLL first in ascending order and the 3,420,160-byte executable first in descending order. Both rows kept their original filenames throughout.

## Configurable result limit

With a running Everything 1.5 instance, a test using the plugin search worker queried `file: ext:dll` and found 506 matches. Maximum results values of 1, 200, 500 and 0 returned 1, 200, 500 and 506 rows respectively. The SDK v2 reply regression used a 1,250-row fixture to check both bounded and unlimited requests. These checks measured result counts. Panel rendering time was not benchmarked.

### Changing the limit during an open search

In Open Samandarin 0.16 x64 with Everything 1.5, the query `file: ext:dll` stayed open throughout the test. Changing **Maximum results** from 200 to 500 and then to 0 refreshed the panel after each confirmation. With the panel filter disabled, Ctrl+A selected 200, 500 and 506 rows respectively. The total stayed at 506.

### Filtering beyond the first 500

Everything returned `wuceffectsi.dll` at position 506 in ascending name order. At a limit of 500, the exact Ctrl+F12 mask `wuceffectsi.dll` showed zero rows. With that mask still active, changing the limit to 0 immediately displayed the file and the status line read **1 of 506 results**. Disabling the mask exposed all 506 rows. Reapplying it showed the same single file.

## Search field while Settings is open

In Open Samandarin 0.16 x64, opening Everything Search Settings with the original build in the light Open Samandarin scheme hid the search field and exposed an empty strip above the column headers. The plugin had hidden its popup whenever the modal dialog disabled the main frame. The corrected build disables input to the popup and keeps it visible in its reserved row.

In the corrected build, the empty field retained its “Search Everything” prompt behind Settings. After closing Settings, typing `vcruntime` returned 15 results. With the same search open, the host scheme was changed four times in sequence: Windows Dark Mode (experimental), Windows Explorer, Windows Dark Mode (experimental), and Norton Commander. Everything Search Settings was opened after each change. The query remained readable above the headers in all four observations and the panel retained all 15 results. Both dark-mode checks showed a dark field. Windows Explorer and Norton Commander showed a light field, including alongside the blue Norton Commander panel.

## Ctrl+F12 saved Everything filters

Open Samandarin 0.16 x64 was tested with a running Everything 1.5 instance. Without a user CSV, the dialog listed the built-in filters. A second host used an isolated roaming profile so the test could edit Filters.csv while Samandarin remained open. The dropdown displayed both a saved override of Executable and the custom name `Knihovny, "DLL"` with its definition `ext:dll`. Selecting the custom filter with an empty query returned 200 of 506 matches. Typing `vcruntime` retained the filter and returned 15 matches.

With the same panel open, adding `Pouze debug DLL` to the CSV and reopening Ctrl+F12 from the search field exposed the new entry immediately. Selecting its expression `ext:dll *d.dll` narrowed the existing query to 10 results. Switching to the native **Use filter** option with the exact mask `vcruntime140.dll` showed three files. **Do not use filter** restored all 15 results and preserved the query text. These UI checks covered Everything 1.5 only.

### Everything 1.4 verification

Open Samandarin 0.16 x64 used the portable Everything 1.4.1.1032 instance `dual-plugin-qa` with its four-file index. Samandarin read `%APPDATA%\Everything\Filters.csv` from an isolated test profile. The search field stayed empty throughout the checks.

| Ctrl+F12 check | Observed result |
| --- | --- |
| Choose the built-in **Executable** filter. | The panel showed **1 of 1** and listed only `everything.exe`. |
| Choose the custom **QA files** filter with the expression `ext:lng`. | The panel showed **1 of 1** and listed only `Everything.lng`. |
| With the panel open, edit the same CSV entry to `ext:ini;db` and reopen Ctrl+F12. | The dropdown retained **QA files** and immediately displayed its new expression. Pressing Enter applied it without reselecting the filter. The panel showed **2 of 2** and listed `Everything-dual-plugin-qa.ini` and `Everything-dual-plugin-qa.db`. |

### Active filter in the panel title

In Open Samandarin 0.16 x64 with Everything 1.4.1.1032, selecting the custom **QA files** filter updated the directory line and tab caption to `everything:\QA files`. Switching to the built-in **Folder** filter changed both to `everything:\Folder`. Choosing **Do not use filter** restored `everything:\`. All three changes appeared immediately after confirming Ctrl+F12.

### Shift+F3 opens the containing folder

In Open Samandarin 0.16 x64, pressing Shift+F3 from the query field with the single result `everything.exe` opened `out\dual-test-14` in the same panel. The caret rested on `everything.exe`. The row was unmarked and the status line displayed the file details.

## HTML Help

The English user manual lives in `help/`. Its breadcrumb, topic headings, navigation links and typography follow the bundled Open Salamander plugin manuals. The Contents and Index belong to Everything Search so the manual can also be opened on its own.

Install Microsoft HTML Help Workshop or pass the path to `hhc.exe` with `-DHHC_EXECUTABLE:FILEPATH=...` when configuring CMake. With the compiler present, building the plugin also builds the manual. To rebuild just the manual, run:

```powershell
cmake --build out/build --config Release --target EverythingSearchHelp
```

Distribute `out/build/help/english/EverythingSearch.chm` alongside the plugin release. Copy it to the host's `help/english/` directory under the directory containing `salamand.exe`. If the host already uses another help-language directory, put the CHM beside that directory's `salamand.chm`. The plugin registers the filename with the host. Building the plugin alone remains possible without a help compiler.

For a Free Pascal toolchain, set `CHMCMD_EXECUTABLE` to a compiler that writes archive-relative URLs for numeric contexts. Stock chmcmd 3.2.2 embeds the build directory in those URLs. In that version the fix in `chmfilewriter.pas` is to pass `files[i]` as the URL to `Writer.AddContext`. Running `chmls extractalias EverythingSearch.chm` should produce five mappings to HTML filenames that contain no drive or build directory.

### Keeping the help current

Update the corresponding English topic in the same change as any user-visible command, shortcut, dialog or default. Each new topic needs an entry in the project file and contents, suitable index keywords and a link from a related page. For context help, assign a stable ID in `help/topics.h`, map it in the project's ALIAS section and use that ID in the plugin callback. Verify the installed CHM through the plugin menu and F1 from the affected control. Record observed behavior separately from usage instructions.

In Open Samandarin 0.16 x64, pressing F1 with the caret in the search field opened **Getting started** in the Windows HTML Help viewer. The Contents tab listed all five topics and the viewer displayed Index and Search tabs. The compiled archive contained the five numeric context IDs mapped to their respective relative topic filenames.

## Native Change Attributes dialog

Open Samandarin 0.16 dispatches Ctrl+F2 to the active panel. Its disk-panel branch creates the native dialog. Its plugin-filesystem branch checks `FS_SERVICE_CHANGEATTRS` and calls the plugin’s `ChangeAttributes` callback. The SDK expects the plugin to supply its own dialog and does not expose the disk dialog for a list of absolute paths. Everything Search leaves this service disabled. Use Shift+F3 followed by Ctrl+F2 to change the focused item’s attributes in the disk panel.

Verified in Open Samandarin 0.16 x64 with the current Release plugin. With the sole result of `exact:Everything.lng` focused, Ctrl+F2 opened no dialog and **Files > Change Attributes** was disabled. Shift+F3 opened the parent disk folder and focused `Everything.lng` without marking it. Ctrl+F2 then opened the native **Change Attributes** dialog with Archive checked and the file date and time controls visible. The dialog was left open without applying changes.

## Native panel sort commands

Verified in Open Samandarin 0.16 x64 with Everything 1.5.0.1424b. Both panels searched the same eight files with a four-result limit. Size, Date and the separate Extension column were hidden. Each row below gives the file stems in their observed display order. All eight files had distinct extensions, sizes and modification dates.

| Sort By command | Active-panel shortcut | Ascending | Descending |
| --- | --- | --- | --- |
| Name | Ctrl+F3 | a b c d | h g f e |
| Extension | Ctrl+F4 | h g f e | a b c d |
| Time (date modified) | Ctrl+F5 | e c g a | b f d h |
| Size | Ctrl+F6 | b d f h | a c e g |

Selected each command twice in **Left > Sort By** and **Right > Sort By**, then tested both directions with the corresponding shortcut in each active panel. All 32 checks returned the expected four files in order. The Left menu also targeted the left search while the right panel had focus. For every key the opposite direction returned the other four matches, confirming that Everything applied the sort to the full query before the limit.

With Extension, Size and Date displayed as separate columns, both Sort By menus listed Name, Extension, Time and Size once each. Clicking the Date header changed the page to the four oldest files in modification order.

## Function-key bar and directory commands (Samandarin 0.16)

The plugin disables Compare, Find and DirMenu at command dispatch and updates the host menu. The function-key bar has its own state. In the pinned host, CBottomToolBar::SetState selects Compare for Ctrl+F10, Find for Alt+F7 and DirMenu for Alt+Shift+F10, enables the buttons and copies their enable conditions from ToolBarButtons. All three entries have a null enable condition. CMainWindow::UpdateBottomToolBar then refreshes the toolbar directly. The plugin SDK provides no accessor for changing these buttons on the host-owned toolbar.

Source inspection confirms the missing disabled indication. A Computer Use check reached the open results panel but did not capture the three held-modifier states. A native fix needs a host-side availability check shared with the plugin. Compare depends on both panels, while Find and DirMenu depend on the active panel.

### Result icons in Open Samandarin 0.16 x64

In the RealIcons test instance, the query `"\5.0-samandarin-0.2\" exact:salamand.exe` returned one file (3,420,160 bytes). The result showed the yellow and black application icon. With the result focused, Shift+F3 opened its desktop folder and focused the same executable. Its icon in Detailed view visually matched the focused search result. The release plugin and English CHM built successfully, and the result identity regression passed.

### Unavailable result icons in Open Samandarin 0.16 x64

The release build was tested in Detailed view with Computer Use. Everything 1.4.1.1032 returned an indexed file and folder from an EFU pointing to an absent local SMB share. Both rows received a red cross. Everything 1.5.0.1424b retained the root and seven files from a previously indexed SMB share that Windows no longer published. All eight rows appeared and then gained crosses with the editor still focused.

A separate instrumented build held the UNC worker immediately after the Windows call on that same 1.5 share. The first screenshot already showed eight rows. With the worker confirmed to be waiting, appending ` tar` narrowed the panel to `targeted-tags.mkv`. The screenshots arrived within 453 ms and 465 ms of sending the respective text, including automation and capture overhead. After the 12.1-second hold was released, the single current row gained its cross and the editor retained the full query. The release binary contains no test delay.

The result identity regression also checks a real temporary file through present, missing, and present again across background probes. The SDK metadata regression and Release build passed.

### Closing Samandarin with an Everything panel open

Windows Application Error events recorded access violations in the unloaded EverythingSearch.spl. In the affected panel-sort build, the reported offset 0xe5d2 is the return address immediately after the host window subclass delegates to DefSubclassProc. Samandarin can unload the plugin inside that call while processing a window close. Removing the subclass during Release prevents future calls but leaves an existing return address on the stack. For unhandled messages the x64 dispatcher now unwinds the plugin frame and jumps directly to DefSubclassProc. Handled messages retain their result, including the synchronous header-sort and menu callbacks.

On Open Samandarin 0.16 x64, launch an isolated portable profile that restores an Everything panel. Verify the SPL is loaded, send a normal main-window close, and collect the exit code. The original binary returned 1 on three runs. The fixed Release binary returned 0 on five consecutive runs. Two further interactive runs also returned 0:

- Search for `exact:salamand.exe`, click Size, verify all seven results are sorted with their icons visible, then click the title-bar close button.
- Search an unavailable UNC share, verify the folder and seven files show red crosses, press Down to focus the results and close with Alt+F4.

### Toggling availability checks with a live query

In Open Samandarin 0.16 x64 with Everything 1.5, the query `\\localhost\MkvMetaEfuE2E$` displayed one unavailable folder and seven unavailable files. All eight icons had red crosses. Clearing **Check availability and mark unavailable items** and confirming with **OK** removed all eight crosses. Reopening Settings showed the checkbox cleared. Enabling it and confirming restored all eight crosses. The query was entered only once, and the status line showed eight of eight results after each change.

In the revised Settings dialog, three horizontal rules follow the Result columns, Search results, and Availability captions. In the dark Samandarin 0.16 x64 test window, all three appeared as subdued single-pixel lines aligned with the captions. Their dark color matches the native Panels configuration page (RGB 56, 56, 56).

### Network availability confirmation

Two worker-level checks used Windows SMB on localhost. A path on a nonexistent share reached Missing after 60.06 seconds. A missing file on an accessible share was still Pending after three seconds. Creating that file before the retry produced Present at 60.06 seconds, without a new query. The listing regression checked the pending overlay index and the disabled setting. Windows loaded both overlay resources from the release binary at 16, 32 and 48 pixels. These checks used loopback SMB rather than a physical NAS.

With the configurable retry delay, a missing file on loopback SMB reached Missing after 5.031 seconds at the new default. Changing an outstanding 60-second wait to 2 seconds after its first second completed the check at 2.031 seconds from the start. Setting the delay to zero completed both attempts in 16 milliseconds.

### Automatic availability badge refresh

Open Samandarin 0.16 preserves an item's previous overlay index by name when refreshing a listing. This could leave a question mark on screen after the background check finished. The plugin now chooses the icon at paint time using the availability recorded for the full path.

With Everything 1.5 and the default five-second retry delay, the test query `\\localhost\MkvMetaEfuE2E$ | WidthCheck27` returned nine items. One disconnected network folder and seven files initially showed question marks. All eight changed to red crosses while the query field retained focus. The accessible local file kept its normal icon. No input, column changes or manual refresh were needed.

### Sorting visually identical compact names

In Open Samandarin 0.16 x64 with Everything 1.5, the query `esCompactProbe27` returned three files. Their names differed only in the middle (`Alpha`, `Mike`, and `Zulu`). With **Shorten long names and parent folders** enabled, all three displayed labels were identical. The disk panel established their respective sizes as 19, 31, and 7 bytes.

The Everything panel showed 19, 31, and 7 bytes in ascending Name order. Clicking the Name header changed the status to descending and the sizes to 7, 31, and 19 bytes. Clicking it again restored ascending order and the original sequence.

### Compact labels at different panel widths

The result-listing regression uses a Win32 viewport with Name and Parent folder visible. At 320 pixels both labels were shortened and kept their suffixes. Widening the same viewport to 1800 pixels triggered a layout update and both full values reappeared for the same result. The Name sort callback returned the original filename.

In Open Samandarin 0.16 x64 with Everything 1.5, the live query `WidthCheck27` returned one file named `WidthCheck27 - Annual catalogue for the November exhibition - approved.txt` in `C:\Users\majkl\Desktop\PanelWidthCheck\November archive\Final proofs`. The initial live check found that the host clipped the extension because the Name cell reserved two pixels less padding than the renderer. After correcting the padding, dragging the splitter to about 365 pixels shortened both labels in the middle. Dragging it back to about 1350 pixels restored the exact full filename, including .txt, and the full parent path in the same row. The query was not re-entered or manually refreshed.

### Switching away from a visible search panel

In Open Samandarin 0.16 x64, pressing Tab from the left query field activated the right disk panel. The left query `WidthCheck27`, its column headings and its single result stayed at the same screen positions. Opening a second search on the right showed both fields side by side. Clicking the inactive left field and appending ` ext:txt` preserved the right query `exact:salamand.exe` and its seven results.

### Hiding unavailable results

The result-listing regression builds a page with two identically named files in different locations and two directories. With hiding enabled, the confirmed missing file and directory are omitted. The available namesake and the directory with an inconclusive check remain visible. Clearing the preference restores all four rows from the same page.

### Sort arrows on Everything columns

In Open Samandarin 0.16 x64 with Everything 1.5, the query `exact:salamand.exe` returned seven files. Clicking Parent folder moved the arrow from Name to Parent folder. A second click reversed the arrow and the directory order. After enabling Run count, the first click on its header moved the arrow there and pointed it down (most opened first). The second click pointed it up (least opened first). All seven counts were zero, so this live case verified the indicator and status text for tied values.

The result identity regression also checks both native sort-key directions for a dynamic property with equal values and more than 32 displayed custom columns. Samandarin exposes 32 custom sort commands per side. A selected property beyond that range moves to the last addressable custom column so the host can indicate its order.

### Scrolling away from the focused result

In Open Samandarin 0.16 x64, the query `ext:dll` returned 506 results. With Name sorted ascending and the first `7z.dll` focused, scrolling with the mouse wheel brought `api-ms-win-core-interlocked-l1-1-0.dll` to the top of the viewport. It stayed there after a pause and after Ctrl+R refreshed the listing. Pressing Down then moved focus to the second `7z.dll` near the start of the list, confirming that scrolling had preserved the original keyboard focus.

### Returning from a result folder or a revealed file

The result identity regression opens the second of two folders with the same name. Returning through panel history restores the query and focuses that folder by full path. The file reveal regression opens the containing folder for a focused report.pdf. On return, the simulated index delivers two identically named files in a different order. The original query, focused path and mark are restored.

### Result limit controls

In Settings, Default puts 200 back in the Maximum results field. OK applies the value to open searches. The hints link explains when to use a larger limit or request all matches. The bottom row uses four buttons of equal width.

### Panel edge clearance for compact labels

Automatic Name and Parent folder widths reserve at least 12 pixels at 96 DPI, scaled for the current display. The layout regression checks the clearance on a narrow panel.

### Shell menus for search results

For one item or several siblings, the plugin requests the item menu from the disk folder with GetUIObjectOf. A selection spanning folders uses a shell results folder to preserve every item identity. The plugin passes the resulting menu to the Samandarin SDK popup renderer and forwards shell submenu messages. The SDK exposes the popup renderer but keeps disk-panel-only commands and its panel-specific font override internal.

In the MenuCompareResults instance of Open Samandarin 0.16 x64, a right-click on the SalBuild2 copy of salamand.exe in Everything showed the same dark menu and sequence of top-level commands as a right-click after revealing that file with Shift+F3, except for Rename. The disk panel placed Rename between Delete and Properties. The result menu went directly from Delete to Properties. Both ordinary menus already included Copy as path, Give access to and Send to. The comparison covered the top-level entries only.

With Shift held during the right-click, both panels added Run as different user immediately below Run as administrator. Rename remained available only in the disk panel. The other visible top-level commands and their order matched in both comparisons.
## Czech interface verification in Samandarin 0.16 and 0.17

On November 29, 2026, both x64 hosts loaded the same plugin and Czech language module from the local installation ZIP. Each test used an isolated file-based host profile with Czech selected, a dark color scheme, an open Everything panel in Detailed view and Everything 1.5 as the source. The following checks were performed in each running host at the desktop's current font and display settings.

| Surface | Observed in both versions |
| --- | --- |
| Plugins menu | Under **Pluginy → Everything Search**, all four commands fit: **Otevřít hledání**, **Otevřít nadřazenou složku**, **Nastavení...** and **Nápověda**. The first command showed **Ctrl+Shift+E** beside its caption. The containing-folder command was disabled with an empty result list. |
| Search field | The full cue **Hledat v Everything** appeared above the column headings. The empty panel displayed **Zadejte dotaz pro Everything.** The cue had low contrast in the dark theme. |
| Settings | **Nastavení Everything Search** displayed both columns of checkboxes. The long option **Zkracovat dlouhé názvy a cesty k nadřazeným složkám** fit on one line. **Výchozí**, **0 = bez omezení** and **tipy** remained distinct on the limit row. The four bottom buttons had equal widths and their captions fit. |
| Advanced | **Pokročilé vlastnosti** opened from Settings. **Filtrovat vlastnosti**, **Zobrazit jako sloupec výsledků** and **Řadit podle vlastnosti** fit without clipping or overlap. The list showed Czech built-in names such as **Název**, **Nadřazená složka** and **Počet spuštění** alongside names supplied by Everything in English, including **Type**, **Width** and **Height**. |

The 0.17 host was built locally from revision `0e9401c18bc17b7d24db069e93160b82d1fa36d2`. Its Czech translation archive lacked four empty control records in host dialogs 640 and 641. The test host's language module was built after adding those records from the matching English resource export. The plugin's Czech module was used directly from the ZIP. The development host also reported that its optional crash reporter was unavailable at startup. Both host windows were left open after inspection.

### Dark search hint after the contrast adjustment

On November 29, 2026, the Czech dark-theme check was repeated in Open Samandarin 0.16 x64 and a local 0.17 x64 build from the head of [PR 890](https://github.com/KRtkovo-eu-AI/salamander/pull/890), revision `03fb7f4098203b2b8a4f5fb76fc875da9842270b`. Both hosts used the same updated plugin. The empty search field draws its localized hint in `#BEBEBE` against `#2A2A2A`.

In each running host, **Hledat v Everything** was legible above the results before and after clicking the empty field. Typing **salamand** replaced the hint with the query. Selecting the query with Ctrl+A and clearing it with Backspace immediately restored the light gray hint with the caret still in the field. Windows accessibility continued to expose the Czech cue as the edit control's description. Both test windows were left open.

### Settings layout and Defaults for 0.5.2

The native Advanced Find dialog (`IDD_FINDADVANCED`) uses **Reset, OK, Cancel, Help**. Everything Search follows that order with **Defaults** for the reset action. In a Czech Samandarin 0.16 x64 test, the plugin submenu showed a separator above Settings and Help. The Settings window placed Advanced below the column choices and the hints link beside Maximum results. Defaults changed the source from Everything 1.5 to Automatic and replaced Run count with Parent folder. After Cancel, reopening Settings showed the original source and columns. Repeating Defaults and clicking OK updated the open panel to show Parent folder. The x64 build produced the English CHM and all 33 language modules passed the compiled resource check.

### Result limit hint paragraphs

In Samandarin 0.17 x64, the English, Czech and Slovak Settings dialogs displayed three paragraphs when the hint beside the result limit was clicked. Each popup showed two lines about the default of 200, two about the tested limit of 5,000 and three about unlimited searches, with a blank line between paragraphs. The English text and line breaks matched the original tooltip.

### F1 in the search field

Samandarin's SDK opens the host manual before opening a plugin CHM to reuse the viewer window. Everything Search has its own viewer window, so the search field now opens its English context directly with HtmlHelpW. Tested with both CHMs installed and no help windows initially open in each test instance. Pressing F1 with the Czech query field focused in 0.16 x64 and the Slovak query field focused in 0.17 x64 opened exactly one Everything Search Help window per instance. Both displayed the English Getting started topic from help/english/EverythingSearch.chm (search.htm).
