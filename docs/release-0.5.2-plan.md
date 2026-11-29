# Everything Search 0.5.2 release plan

The 0.5.2 package builds on commit `3d08903`, the published 0.5.1 release. [Published 0.5.1 release and installation ZIP](https://github.com/majklvi/Salamander-Everything-plugin/releases/tag/v0.5.1)

## Changes since 0.5.1

- Everything Search follows the interface language selected in Samandarin. The installation ZIP includes 33 language modules for Samandarin 0.17 and retains compatibility with 0.16. Menus, the search field, Settings, Advanced Properties and plugin messages use the selected language. Additional property names and saved filters use the names supplied by Everything. The offline CHM manual is in English.
- The empty search field has a more readable hint in the dark theme. It stays visible when the field receives focus and returns as soon as the query is cleared.
- Settings groups **Advanced** with the result columns. The result limit has a hints link, and **Defaults** restores all settings in the dialog when confirmed with **OK**. The Plugins submenu separates search actions from Settings and Help.

## Verification to carry forward

Windows resource checks verified 129 strings, both dialogs, language IDs and version metadata for each of the 33 modules. The Czech menu, field and dialogs were inspected in both hosts. The final hint was tested with focus, typing and clearing in 0.16 and in a development build of 0.17 containing PR 890. That PR identifies the host used for testing. [Live test notes](build-and-test.md#czech-interface-verification-in-samandarin-016-and-017)

## Release steps

The localization, dark search hint and Settings changes have separate commits. The x64 ZIP passed its archive integrity check. The extracted plugin and all 33 language modules carry version 0.5.2.0. Resource checks verified 128 strings and both dialogs per module. The packaged English CHM matched the compiled manual byte for byte.

### Installation and upgrade checks

Tested the x64 ZIP from commit `b9c726f` (SHA-256 `a9825592377adb5b4a40275587c2a2b2ac5ec22e28ecd7b917b128f9a7358c79`) in two isolated portable Samandarin 0.17 profiles.

- **Clean installation, Czech host.** The test profile started without plugin files, registration or saved Everything Search settings. After extraction, **Add** in Plugins Manager registered the SPL as version 0.5.2. Ctrl+Shift+E focused **Hledat v Everything**. F1 opened the English **Getting started** topic from the installation's `help/english/EverythingSearch.chm` (`search.htm`). A separate **Open Salamander Help** window was also present.
- **Upgrade, Slovak host.** The 0.5.1 Settings dialog showed Everything 1.5, a result limit of 731 and a network retry delay of 11 seconds. With the test host closed, the 0.5.2 ZIP from that commit was extracted over the existing installation. The profile file was byte-for-byte unchanged by extraction. On restart, the registered plugin opened **Hľadať v Everything** and the Slovak **Nastavenia** dialog showed the same three values. F1 in Settings displayed the English **Everything Search Settings** topic from the upgraded installation's CHM (`settings.htm`).

The search-field F1 fix was verified separately in Samandarin 0.16 and 0.17 with both manuals installed. Each test opened a single Everything Search Help window on the English Getting started topic. [F1 verification](build-and-test.md#f1-in-the-search-field)

The rebuilt 0.5.2 x64 ZIP from commit `03ef733` (SHA-256 `ae675b853a2106e5cb3f1249af98af55be9eaf5c4f13c0c36bbc35ff769328d7`) passed clean installation in Czech Samandarin 0.16 x64 and Slovak Samandarin 0.17 x64. Each isolated profile started without Everything Search files, registration or settings. After extraction and registration through Plugins Manager, version 0.5.2 displayed the search field in the host language. In each instance, F1 from the focused search field opened exactly one window on the English Getting started topic from the packaged CHM. Both installations had the host manual available.

Before publishing:

1. Review translations in context, including a right-to-left language and a CJK language.
2. Check the dark hint and a real query on Everything 1.4 and 1.5. If catalog installation is offered, verify the manager installs the complete language directory and CHM.
3. Once approved for publication, tag the verified commit `v0.5.2`, attach the tested ZIP and publish the English notes. Compare the uploaded asset checksum with the tested ZIP.
