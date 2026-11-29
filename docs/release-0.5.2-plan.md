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

Before publishing:

1. Review translations in context, including a right-to-left language and a CJK language.
2. Verify F1 opens the packaged English CHM.
3. Test a clean install and an upgrade over the published 0.5.1 ZIP in isolated profiles. Check saved settings, language selection, the dark hint and a real query on Everything 1.4 and 1.5. Include the released 0.16 host and record the exact 0.17 revision tested. If catalog installation is offered, verify the manager installs the complete language directory and CHM.
4. Once approved for publication, tag the verified commit `v0.5.2`, attach the tested ZIP and publish the English notes. Compare the uploaded asset checksum with the tested ZIP.
